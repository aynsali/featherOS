// Small POSIX helpers shared by the Feather programs. No shell is ever used.
#pragma once
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <poll.h>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

inline bool testMode() { const char *t = std::getenv("FEATHER_TEST"); return t && *t; }
// Overrides from the environment count only in test mode.
inline std::string envOr(const char *name, const char *fallback) {
    const char *v = testMode() ? std::getenv(name) : nullptr;
    return v && *v ? v : fallback;
}
inline std::string socketPath() { return envOr("FEATHER_RUN", "/run/feather") + "/featherd.sock"; }

inline bool readFile(const std::string &path, std::string &out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::ostringstream s;
    s << f.rdbuf();
    out = s.str();
    return true;
}
inline std::string fileText(const std::string &path) { std::string s; readFile(path, s); return s; }

inline std::string trim(const std::string &s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
inline std::vector<std::string> lines(const std::string &s) {
    std::vector<std::string> out;
    std::istringstream in(s);
    for (std::string l; std::getline(in, l);) out.push_back(l);
    return out;
}

inline bool onPath(const std::string &name) {
    if (name.find('/') != std::string::npos) return access(name.c_str(), X_OK) == 0;
    const char *p = std::getenv("PATH");
    std::istringstream in(p ? p : "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin");
    for (std::string d; std::getline(in, d, ':');)
        if (!d.empty() && access((d + "/" + name).c_str(), X_OK) == 0) return true;
    return false;
}

// antiX puts its own scripts named connmanctl and mpv in /usr/local/bin. The connmanctl one prints a page of hints
// before the real answer, and the mpv one leaves the player running when it is told to stop. So the real programs
// are used. (Test mode keeps the plain name, so stand-ins are found.)
inline std::string systemTool(const std::string &name) {
    std::string full = "/usr/bin/" + name;
    return !testMode() && access(full.c_str(), X_OK) == 0 ? full : name;
}

struct Ran { int code; std::string out; };
// Runs a program directly (never through a shell) with a time limit.
inline Ran runCmd(const std::vector<std::string> &args, int timeoutSec = 15) {
    int fd[2];
    if (pipe2(fd, O_CLOEXEC) != 0) return {1, ""};
    std::vector<char *> argv;
    for (auto &a : args) argv.push_back(const_cast<char *>(a.c_str()));
    argv.push_back(nullptr);
    pid_t pid = fork();
    if (pid == 0) {
        dup2(fd[1], 1);
        int null = open("/dev/null", O_RDWR);
        dup2(null, 0);
        dup2(null, 2);
        execvp(argv[0], argv.data());
        _exit(127);
    }
    close(fd[1]);
    if (pid < 0) { close(fd[0]); return {1, ""}; }
    std::string out;
    auto end = std::chrono::steady_clock::now() + std::chrono::seconds(timeoutSec);
    bool late = false;
    for (;;) {
        auto left = std::chrono::duration_cast<std::chrono::milliseconds>(end - std::chrono::steady_clock::now()).count();
        if (left <= 0) { late = true; break; }
        pollfd p{fd[0], POLLIN, 0};
        if (poll(&p, 1, (int)left) <= 0) continue;
        char buf[4096];
        ssize_t n = read(fd[0], buf, sizeof buf);
        if (n <= 0) break;
        if (out.size() < 200000) out.append(buf, n);
    }
    close(fd[0]);
    if (late) kill(pid, SIGKILL);
    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    return {late || !WIFEXITED(status) ? 1 : WEXITSTATUS(status), out};
}

// Starts a program and forgets it (double fork, so nothing is left to reap).
inline bool spawnDetached(const std::vector<std::string> &args, const std::string &cwd = "") {
    std::vector<char *> argv;
    for (auto &a : args) argv.push_back(const_cast<char *>(a.c_str()));
    argv.push_back(nullptr);
    pid_t pid = fork();
    if (pid == 0) {
        setsid();
        if (fork() != 0) _exit(0);
        if (!cwd.empty() && chdir(cwd.c_str()) != 0) {}
        int null = open("/dev/null", O_RDWR);
        dup2(null, 0); dup2(null, 1); dup2(null, 2);
        for (int f = 3; f < 1024; ++f) close(f);
        execvp(argv[0], argv.data());
        _exit(127);
    }
    if (pid < 0) return false;
    waitpid(pid, nullptr, 0);
    return true;
}

// The same, saying which process the program became, or -1.
inline pid_t spawnFor(const std::vector<std::string> &args, const std::string &cwd = "") {
    std::vector<char *> argv;
    for (auto &a : args) argv.push_back(const_cast<char *>(a.c_str()));
    argv.push_back(nullptr);
    int back[2];
    if (pipe2(back, O_CLOEXEC) != 0) return -1;
    pid_t pid = fork();
    if (pid == 0) {
        setsid();
        const pid_t program = fork();
        if (program != 0) {
            if (write(back[1], &program, sizeof program) != sizeof program) {}
            _exit(0);
        }
        if (!cwd.empty() && chdir(cwd.c_str()) != 0) {}
        int null = open("/dev/null", O_RDWR);
        dup2(null, 0); dup2(null, 1); dup2(null, 2);
        for (int f = 3; f < 1024; ++f) close(f);
        execvp(argv[0], argv.data());
        _exit(127);
    }
    close(back[1]);
    pid_t program = -1;
    if (pid < 0 || read(back[0], &program, sizeof program) != sizeof program) program = -1;
    close(back[0]);
    if (pid > 0) waitpid(pid, nullptr, 0);
    return program;
}

inline bool sendAll(int fd, const std::string &s) {
    size_t done = 0;
    while (done < s.size()) {
        ssize_t n = send(fd, s.data() + done, s.size() - done, MSG_NOSIGNAL);
        if (n <= 0) return false;
        done += n;
    }
    return true;
}
// overall: seconds allowed for the whole line, for a server that must not be held by someone sending slowly
inline bool recvLine(int fd, std::string &line, size_t limit, int overall = 0) {
    char buf[4096];
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(overall);
    while (line.size() < limit) {
        if (overall && std::chrono::steady_clock::now() > end) return false;
        ssize_t n = recv(fd, buf, sizeof buf, 0);
        if (n <= 0) break;
        line.append(buf, n);
        size_t nl = line.find('\n');
        if (nl != std::string::npos) { line.resize(nl); return true; }
    }
    return !line.empty();
}
// JSON nested very deeply would exhaust the stack when it is written out again, so it is refused unread
inline bool shallow(const std::string &text, int most = 32) {
    int depth = 0;
    bool quoted = false;
    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (quoted) {
            if (c == '\\') ++i;
            else if (c == '"') quoted = false;
        } else if (c == '"')
            quoted = true;
        else if (c == '[' || c == '{') {
            if (++depth > most) return false;
        } else if (c == ']' || c == '}')
            --depth;
    }
    return true;
}
inline void setTimeouts(int fd, int sec) {
    timeval t{sec, 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t);
}
inline int unixAddress(const std::string &path, sockaddr_un &a) {
    a = {};
    a.sun_family = AF_UNIX;
    std::strncpy(a.sun_path, path.c_str(), sizeof a.sun_path - 1);
    return socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
}
// One request, one answer, one line each.
inline bool askSocket(const std::string &path, const std::string &request, std::string &reply, int timeoutSec) {
    sockaddr_un a;
    int fd = unixAddress(path, a);
    if (fd < 0) return false;
    setTimeouts(fd, timeoutSec);
    bool ok = connect(fd, (sockaddr *)&a, sizeof a) == 0 && sendAll(fd, request + "\n") && recvLine(fd, reply, 16u << 20);
    close(fd);
    return ok;
}
