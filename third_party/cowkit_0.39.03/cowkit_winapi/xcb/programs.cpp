/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
// The system's own dialog and programs, without Qt or GTK in this one (W8, CowKit 0.38.08): zenity or kdialog, which the
// desktops bring along, and xdg-open.
#include "../core/drawing.h"
#include "platform.h"
#include <cctype>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
namespace yours::platform {
namespace {
bool there(const char *name) {
    auto path = std::getenv("PATH");
    std::string all = path ? path : "/usr/bin:/bin";
    for (size_t at = 0; at <= all.size();) {
        auto end = std::min(all.find(':', at), all.size());
        if (!access((all.substr(at, end - at) + "/" + name).c_str(), X_OK))
            return true;
        at = end + 1;
    }
    return false;
}
pid_t start(const std::vector<std::string> &words, int out) {
    std::vector<char *> argv;
    for (auto &w : words)
        argv.push_back(const_cast<char *>(w.c_str()));
    argv.push_back(nullptr);
    posix_spawn_file_actions_t f;
    posix_spawn_file_actions_init(&f);
    if (out >= 0)
        posix_spawn_file_actions_adddup2(&f, out, 1);
    pid_t pid = -1;
    if (posix_spawnp(&pid, argv[0], &f, nullptr, argv.data(), environ))
        pid = -1;
    posix_spawn_file_actions_destroy(&f);
    return pid;
}
std::wstring wide(const std::string &s) {
    std::wstring w(size_t(MultiByteToWideChar(CP_UTF8, 0, s.c_str(), int(s.size()), nullptr, 0)), 0);
    if (!w.empty())
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), int(s.size()), &w[0], int(w.size()));
    return w;
}
} // namespace
Answer chooseFile(FileAsk &a, std::wstring &path) {
    auto desk = std::getenv("XDG_CURRENT_DESKTOP");
    const bool kde = desk && std::strstr(desk, "KDE");
    const bool k = there("kdialog") && (kde || !there("zenity"));
    if (!k && !there("zenity")) {

        return Answer::Impossible;
    }
    auto from = utf8(a.folder);
    if (!from.empty() && from.back() != '/')
        from += '/';
    auto name = utf8(a.name);
    from = !name.empty() && name[0] == '/' ? name : from + name;
    auto patterns = [](std::wstring s) { // "*.fits;*.fit" -> "*.fits *.fit"
        std::replace(s.begin(), s.end(), L';', L' ');
        auto u = utf8(s);
        if (u == "*.*")
            return std::string("*");
        std::string both; // .NES as well as .nes: Windows' names do not care, these dialogs do
        for (char c : u) {
            const char low = c >= 'A' && c <= 'Z' ? char(c + 32) : c;
            if (low >= 'a' && low <= 'z')
                both += {'[', low, char(low - 32), ']'};
            else
                both += c;
        }
        return both;
    };
    std::vector<std::string> words;
    if (k) {
        words = {"kdialog", a.directory ? "--getexistingdirectory" : a.save ? "--getsavefilename" : "--getopenfilename", from.empty() ? "." : from};
        std::string all;
        for (size_t i = 0; i < a.filters.size(); ++i) // the one to begin with goes first
            for (size_t n = (i + size_t(a.filter)) % a.filters.size(), once = 1; once; once = 0)
                all += (all.empty() ? "" : "\n") + utf8(a.filters[n].first) + " (" + patterns(a.filters[n].second) + ")";
        if (!all.empty())
            words.push_back(all);
        if (!a.title.empty())
            words.insert(words.end(), {"--title", utf8(a.title)});
    } else {
        words = {"zenity", "--file-selection"};
        if (a.directory)
            words.push_back("--directory");
        words.push_back("--title=" + (!a.title.empty() ? utf8(a.title) : a.directory ? "Browse for Folder" : a.save ? "Save As" : "Open"));
        // zenity 4 takes a folder alone for a file of the folder above, and then shows no filter either: with a name behind
        // it that is not there, it goes in (CowKit 0.38.10; seen by Forrest Cowcat on WSLg)
        if (!from.empty())
            words.push_back("--filename=" + from + (from.back() == '/' && !a.directory && !a.save ? " " : ""));
        if (a.save) {
            words.push_back("--save");
            if (a.overwrite)
                words.push_back("--confirm-overwrite"); // the newer ones always ask
        }
        for (size_t i = 0; i < a.filters.size(); ++i) {
            auto &f = a.filters[(i + size_t(a.filter)) % a.filters.size()];
            words.push_back("--file-filter=" + utf8(f.first) + " | " + patterns(f.second));
        }
    }
    int out[2];
    if (pipe2(out, O_CLOEXEC))
        return Answer::Impossible;
    auto pid = start(words, out[1]);
    close(out[1]);
    if (pid < 0) {
        close(out[0]);
        return Answer::Impossible;
    }
    fcntl(out[0], F_SETFL, O_NONBLOCK);
    std::string got;
    int state = 0;
    for (bool done = false; !done;) {
        done = waitpid(pid, &state, WNOHANG) == pid;
        char b[4096];
        for (ssize_t n; (n = read(out[0], b, sizeof b)) > 0;)
            got.append(b, size_t(n));
        if (done)
            break;
        MSG m{}; // our windows go on: painting, clocks
        if (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) {
                PostQuitMessage(int(m.wParam));
                kill(pid, SIGTERM);
                waitpid(pid, &state, 0);
                break;
            }
            TranslateMessage(&m);
            DispatchMessageW(&m);
        } else
            pump(30);
    }
    close(out[0]);
    while (!got.empty() && got.back() == '\n')
        got.pop_back();
    if (!WIFEXITED(state) || WEXITSTATUS(state) || got.empty())
        return Answer::Cancelled;
    path = wide(got);
    return Answer::Chosen;
}
namespace {
// CowKit 0.38.16, requested by Forrest Cowcat ("没有就啥也没发生？"): WSL seldom has a browser, or a player, of its own, and Windows
// is right there.  Its programs are on the PATH, or where they always are
std::string windowsProgram(const char *name) {
    if (!std::getenv("WSL_DISTRO_NAME") && !std::getenv("WSL_INTEROP") && access("/mnt/wslg", F_OK))
        return {};
    if (there(name))
        return name;
    const auto usual = std::string("/mnt/c/Windows/System32/") + name;
    return access(usual.c_str(), X_OK) ? std::string() : usual;
}
bool isLink(const std::string &s) { // what goes to Windows as a link: nothing that could be a program there
    for (const char *p : {"https://", "http://", "mailto:", "spotify:"})
        if (!s.compare(0, std::strlen(p), p))
            return true;
    return false;
}
// It starts the browser and ends.  Not waited for long: some stay as long as the browser does
bool started(pid_t pid) {
    if (pid < 0)
        return false;
    int state = 0;
    for (int i = 0; i < 120; ++i) {
        if (waitpid(pid, &state, WNOHANG) == pid)
            return WIFEXITED(state) && !WEXITSTATUS(state);
        usleep(25000);
    }
    return true;
}
std::string windowsPath(const std::string &file) {
    int out[2];
    if (!there("wslpath") || pipe2(out, O_CLOEXEC))
        return {};
    const auto pid = start({"wslpath", "-w", file}, out[1]);
    close(out[1]);
    std::string got;
    char some[512];
    for (ssize_t n; pid > 0 && (n = read(out[0], some, sizeof some)) > 0;)
        got.append(some, size_t(n));
    close(out[0]);
    if (!started(pid))
        return {};
    while (!got.empty() && (got.back() == '\n' || got.back() == '\r'))
        got.pop_back();
    return got;
}
} // namespace
bool openWith(const std::wstring &what) {
    auto name = utf8(what);
    const bool link = isLink(name);
    const auto handler = windowsProgram("rundll32.exe");
    // a link in WSL: Windows' browser at once, unless $BROWSER names another
    if (link && !handler.empty() && !std::getenv("BROWSER") && started(start({handler, "url.dll,FileProtocolHandler", name}, -1)))
        return true;
    if (!name.empty() && name[0] == '-') // a file of that name, not an option
        name = "./" + name;
    if (there("xdg-open") && started(start({"xdg-open", name}, -1)))
        return true;
    std::string local = name; // file:///a%20b.html#part: the file
    if (!local.compare(0, 7, "file://")) {
        local.erase(0, 7);
        local.erase(std::min(local.find('#'), local.size()));
        for (size_t at = 0; (at = local.find('%', at)) != local.npos && at + 2 < local.size(); ++at)
            if (std::isxdigit(static_cast<unsigned char>(local[at + 1])) && std::isxdigit(static_cast<unsigned char>(local[at + 2])))
                local.replace(at, 3, 1, char(std::strtol(local.substr(at + 1, 2).c_str(), nullptr, 16)));
    }
    if (!link && !handler.empty() && !access(local.c_str(), R_OK)) {
        const auto file = windowsPath(local);
        if (!file.empty() && started(start({handler, "url.dll,FileProtocolHandler", file}, -1)))
            return true;
    }
    std::fprintf(stderr, "YOURS: nothing here opens %s\n", name.c_str());
    return false;
}
} // namespace yours::platform
