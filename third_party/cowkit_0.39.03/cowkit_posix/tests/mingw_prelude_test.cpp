// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
// 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
//
// cowkit_posix/tests/mingw_prelude_test.cpp -- CowKit 0.37.37.00, requested by Forrest Cowcat (2026-12-22 20:51
// "你知道我说的 要补的是 mingw支持吧"): the POSIX prelude with MinGW-w64.  What MinGW-w64 lacks and the prelude gives
// (uname, flock, fcntl locks, mkdir with a mode, getcwd with '/', setenv, realpath, regcomp, fnmatch, strptime, the
// user ids, getppid, fork's refusal, kill / waitpid, the socket calls, localtime_r / ctime_r, drand48), used beside
// what MinGW-w64 has itself (opendir, sleep, basename, pthreads), in one program, as a ported program uses them.
//
// Build (the prelude forced in, as a program does; every warning shown), then run -- it also runs under Wine:
//   x86_64-w64-mingw32-g++ -std=gnu++17 -Wall -Wextra -D_FILE_OFFSET_BITS=64 -Iprelude/include
//       -include prelude/include/cowkit_posix_prelude.h tests/mingw_prelude_test.cpp prelude/src/posix_files_compat.cpp
//       prelude/src/posix_win32_compat.cpp prelude/src/posix_text_compat.cpp prelude/src/pthread_compat.cpp
//       -o mingw_prelude_test.exe -lws2_32 -lpthread -static
// (-lpthread: this test calls MinGW-w64's pthreads itself; gcc's posix thread model links it anyway, its win32 model
// does not.  A program that uses no pthreads needs none.)
// (i686-w64-mingw32-g++ the same.)  Prints one line per group and "MINGW PRELUDE TEST: PASS", exit code 0.
#include <unistd.h>
#include <dirent.h>
#include <libgen.h>
#include <pthread.h>
#include <pwd.h>
#include <regex.h>
#include <fnmatch.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/utsname.h>
#include <sys/file.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/param.h>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>

static int nFailed = 0;
#define CHECK(expr) do { if (!(expr)) { std::printf("FAIL line %d: %s\n", __LINE__, #expr); ++nFailed; } } while (false)

static void *threadBody(void *p) { *static_cast<int *>(p) = 7; return p; }

int main()
{
    // ---- uname, the user, the parent
    struct utsname u;
    CHECK(uname(&u) == 0 && std::strcmp(u.sysname, "Windows_NT") == 0 && u.release[0] && u.machine[0]);
    CHECK(getuid() == geteuid() && getgid() == getegid());
    const struct passwd *pw = getpwuid(getuid());
    CHECK(pw && pw->pw_name && pw->pw_name[0] && pw->pw_dir);
    CHECK(getppid() >= 0 && getpid() > 0);
    errno = 0;
    CHECK(fork() == -1 && errno == ENOSYS);
    CHECK(kill(getpid(), 0) == 0);
    std::printf("uname %s %s %s; user %s; fork refused: ok\n", u.sysname, u.release, u.machine, pw ? pw->pw_name : "?");

    // ---- directories and paths: getcwd with '/', mkdir with a mode, MinGW-w64's own opendir beside them
    char szCwd[MAXPATHLEN + 1];
    CHECK(getcwd(szCwd, sizeof(szCwd)) && !std::strchr(szCwd, '\\'));
    const std::string soDir = std::string(szCwd) + "/cowkit_mingw_prelude_test_dir";
    const std::string soFile = soDir + "/a file.txt";
    remove(soFile.c_str()); rmdir(soDir.c_str());
    CHECK(mkdir(soDir.c_str(), 0755) == 0);
    FILE *f = fopen(soFile.c_str(), "w");
    CHECK(f != NULL);
    if (f) { fputs("line\n", f); fclose(f); }
    int nSeen = 0;
    if (DIR *d = opendir(soDir.c_str())) {
        while (struct dirent *e = readdir(d)) if (std::strcmp(e->d_name, "a file.txt") == 0) ++nSeen;
        closedir(d);
    }
    CHECK(nSeen == 1);
    char szReal[MAXPATHLEN + 1];
    CHECK(realpath(soFile.c_str(), szReal) && !std::strchr(szReal, '\\') && std::strstr(szReal, "a file.txt"));
    char szPath[] = "/one/two/three.txt";
    CHECK(std::strcmp(basename(szPath), "three.txt") == 0);
    struct stat st;
    CHECK(stat(soFile.c_str(), &st) == 0 && S_ISREG(st.st_mode) && st.st_size == 6);   // "line\r\n": written in text mode
    std::printf("getcwd, mkdir( path, mode ), opendir, realpath, basename, stat: ok\n");

    // ---- locks: flock and fcntl's record locks
    int fd = open(soFile.c_str(), O_RDWR);
    CHECK(fd >= 0);
    CHECK(flock(fd, LOCK_EX) == 0);
    CHECK(flock(fd, LOCK_UN) == 0);
    CHECK(flock(fd, LOCK_SH | LOCK_NB) == 0 && flock(fd, LOCK_UN) == 0);
    struct flock lock;
    std::memset(&lock, 0, sizeof(lock));
    lock.l_type = F_WRLCK; lock.l_whence = SEEK_SET;
    CHECK(fcntl(fd, F_SETLK, &lock) == 0);
    lock.l_type = F_UNLCK;
    CHECK(fcntl(fd, F_SETLK, &lock) == 0);
    close(fd);
    std::printf("flock LOCK_EX / LOCK_SH / LOCK_UN, fcntl F_SETLK: ok\n");

    // ---- the environment, time, text
    CHECK(setenv("COWKIT_MINGW_TEST", "one", 1) == 0 && getenv("COWKIT_MINGW_TEST") && std::strcmp(getenv("COWKIT_MINGW_TEST"), "one") == 0);
    CHECK(setenv("COWKIT_MINGW_TEST", "two", 0) == 0 && std::strcmp(getenv("COWKIT_MINGW_TEST"), "one") == 0);
    CHECK(unsetenv("COWKIT_MINGW_TEST") == 0 && !getenv("COWKIT_MINGW_TEST"));
    const time_t t = 86400 * 365;
    struct tm tmLocal;
    char szTime[26];
    CHECK(localtime_r(&t, &tmLocal) == &tmLocal && tmLocal.tm_year >= 70 && tmLocal.tm_year <= 71);
    CHECK(ctime_r(&t, szTime) == szTime && std::strlen(szTime) == 25);
    struct tm tmParsed;
    std::memset(&tmParsed, 0, sizeof(tmParsed));
    CHECK(strptime("2026-12-22 20:51", "%Y-%m-%d %H:%M", &tmParsed) && tmParsed.tm_year == 126 && tmParsed.tm_mon == 11 && tmParsed.tm_mday == 22 && tmParsed.tm_min == 51);
    regex_t re;
    regmatch_t aMatch[2];
    CHECK(regcomp(&re, "con(tig[0-9]+)", REG_EXTENDED) == 0);
    CHECK(regexec(&re, "in Contig12 and contig345.", 2, aMatch, 0) == 0 && aMatch[0].rm_so == 16 && aMatch[1].rm_so == 19 && aMatch[1].rm_eo == 25);   // "contig345": case matters, so not "Contig12"
    CHECK(regexec(&re, "no such thing", 0, NULL, 0) == REG_NOMATCH);
    regfree(&re);
    CHECK(fnmatch("*.ace.[0-9]", "test.ace.1", 0) == 0 && fnmatch("*.ace.[0-9]", "test.ace.x", 0) == FNM_NOMATCH);
    srand48(12345);
    const double d = drand48();
    CHECK(d >= 0.0 && d < 1.0 && lrand48() >= 0);
    std::printf("setenv / unsetenv, localtime_r / ctime_r, strptime, regcomp / regexec, fnmatch, drand48: ok\n");

    // ---- sockets on this computer: cowkit_socket_read / cowkit_socket_close (Consed's socket code)
    WSADATA wsa;
    CHECK(WSAStartup(MAKEWORD(2, 2), &wsa) == 0);
    const int nListen = (int) socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;
    CHECK(nListen >= 0 && bind(nListen, (struct sockaddr *) &addr, sizeof(addr)) == 0 && listen(nListen, 1) == 0);
    socklen_t nLen = sizeof(addr);
    CHECK(getsockname(nListen, (struct sockaddr *) &addr, &nLen) == 0 && addr.sin_port != 0);
    const int nClient = (int) socket(AF_INET, SOCK_STREAM, 0);
    CHECK(connect(nClient, (struct sockaddr *) &addr, sizeof(addr)) == 0);
    const int nServer = (int) accept(nListen, NULL, NULL);
    CHECK(nServer >= 0 && send(nClient, "Scroll Contig1 1000\n", 20, 0) == 20);
    char szGot[32];
    std::memset(szGot, 0, sizeof(szGot));
    CHECK(cowkit_socket_read(nServer, szGot, 20) == 20 && std::strcmp(szGot, "Scroll Contig1 1000\n") == 0);
    CHECK(cowkit_socket_close(nClient) == 0);
    CHECK(cowkit_socket_read(nServer, szGot, 20) == 0);          // the other end closed: end of file, as read()
    CHECK(cowkit_socket_close(nServer) == 0 && cowkit_socket_close(nListen) == 0);
    std::printf("socket: cowkit_socket_read 20 bytes, end of file after the close, cowkit_socket_close: ok\n");

    // ---- a child process: waitpid on its id, its exit code
    const intptr_t nChild = _spawnlp(_P_NOWAIT, "cmd.exe", "cmd.exe", "/c", "exit 3", (char *) NULL);
    if (nChild != -1) {
        const pid_t pidChild = (pid_t) GetProcessId((HANDLE) nChild);
        int nStatus = 0;
        CHECK(waitpid(pidChild, &nStatus, 0) == pidChild && WIFEXITED(nStatus) && WEXITSTATUS(nStatus) == 3);
        CloseHandle((HANDLE) nChild);
        std::printf("waitpid: the child's exit code 3: ok\n");
    } else
        std::printf("waitpid: NOT RUN (cmd.exe could not be started here)\n");

    // ---- MinGW-w64's own pthreads and sleep still work with the prelude's headers first on the path
    pthread_t thread;
    int nValue = 0;
    void *pResult = NULL;
    CHECK(pthread_create(&thread, NULL, threadBody, &nValue) == 0 && pthread_join(thread, &pResult) == 0 && nValue == 7 && pResult == &nValue);
    CHECK(sleep(0) == 0);
    std::printf("MinGW-w64's own pthread_create / pthread_join, sleep: ok\n");

    remove(soFile.c_str());
    CHECK(rmdir(soDir.c_str()) == 0);
    std::printf(nFailed ? "MINGW PRELUDE TEST: FAIL (%d)\n" : "MINGW PRELUDE TEST: PASS\n", nFailed);
    return nFailed ? 1 : 0;
}
