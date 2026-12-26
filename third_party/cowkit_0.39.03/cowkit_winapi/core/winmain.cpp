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
// A Windows program begins at wWinMain or WinMain; everything else at main (CowKit 0.38.08).  The target CowKit::WinApiMain.
#include <windows.h>
#include <string>
__attribute__((weak)) int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int);
__attribute__((weak)) int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int);
int main(int argc, char **argv) {
    std::string line; // the arguments as Windows hands them over: one text, those with blanks in quotes
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        bool quotes = a.empty() || a.find_first_of(" \t\"") != a.npos;
        line += i > 1 ? " " : "";
        if (quotes)
            line += '"';
        size_t slashes = 0;
        for (char c : a) {
            if (c == '"')
                line.append(slashes + 1, '\\');
            slashes = c == '\\' ? slashes + 1 : 0;
            line += c;
        }
        if (quotes) {
            line.append(slashes, '\\');
            line += '"';
        }
    }
    if (!wWinMain) { // the program has the other one
        line += '\0';
        return WinMain(GetModuleHandleW(nullptr), nullptr, &line[0], SW_SHOWNORMAL);
    }
    std::wstring w(line.size() + 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, line.c_str(), -1, &w[0], int(w.size()));
    return wWinMain(GetModuleHandleW(nullptr), nullptr, &w[0], SW_SHOWNORMAL);
}
