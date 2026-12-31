// YouTube class links. The parent writes a link on the dashboard, the child presses Download, and only this
// service fetches it, as its own locked-down account, with yt-dlp. The child never types or sees an address.
#pragma once
#include "common.hpp"
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <functional>
#include <grp.h>
#include <poll.h>
#include <pwd.h>
#include <sys/stat.h>
#include <sys/wait.h>

namespace yt {

// The video's 11-character id, or empty when this is not the address of one YouTube video.
inline std::string videoId(std::string url) {
    while (!url.empty() && std::isspace((unsigned char)url.back())) url.pop_back();
    while (!url.empty() && std::isspace((unsigned char)url.front())) url.erase(0, 1);
    for (const char *p : {"https://", "http://"})
        if (url.rfind(p, 0) == 0) { url.erase(0, std::strlen(p)); break; }
    const size_t slash = url.find('/');
    if (slash == std::string::npos) return "";
    std::string host = url.substr(0, slash), rest = url.substr(slash + 1), id;
    for (char &c : host) c = std::tolower((unsigned char)c);
    if (host == "youtu.be")
        id = rest;
    else if (host == "youtube.com" || host == "www.youtube.com" || host == "m.youtube.com") {
        if (rest.rfind("watch?", 0) == 0) {
            const std::string query = "&" + rest.substr(6);
            const size_t v = query.find("&v=");
            if (v != std::string::npos) id = query.substr(v + 3);
        } else
            for (const char *p : {"shorts/", "embed/", "live/"})
                if (rest.rfind(p, 0) == 0) id = rest.substr(std::strlen(p));
    }
    if (id.size() < 11) return "";
    for (int i = 0; i < 11; ++i)
        if (!std::isalnum((unsigned char)id[i]) && id[i] != '-' && id[i] != '_') return "";
    if (id.size() > 11 && !std::strchr("?&#/", id[11])) return "";
    return id.substr(0, 11);
}
// only ever this shape of address reaches the downloader, whatever was typed
inline std::string canonical(const std::string &id) { return "https://www.youtube.com/watch?v=" + id; }

// Runs a program as the download account (when there is one), passing each line it prints to `line`.
// Returns its exit code, or -1 if it could not run or took too long.
inline int run(const std::vector<std::string> &args, const std::string &home, const passwd *as, int seconds, const std::function<void(const std::string &)> &line) {
    int out[2];
    if (pipe2(out, O_CLOEXEC) != 0) return -1;
    const uid_t uid = as ? as->pw_uid : 0;
    const gid_t gid = as ? as->pw_gid : 0;
    std::vector<char *> argv;
    for (const auto &a : args) argv.push_back(const_cast<char *>(a.c_str()));
    argv.push_back(nullptr);
    const std::string homeVar = "HOME=" + home;
    const char *env[] = {"PATH=/usr/local/bin:/usr/bin:/bin", homeVar.c_str(), "LANG=C.UTF-8", nullptr};
    const pid_t pid = fork();
    if (pid == 0) {
        setpgid(0, 0);
        dup2(out[1], 1);
        dup2(out[1], 2);
        const int none = open("/dev/null", O_RDONLY);
        dup2(none, 0);
        for (int fd = 3; fd < 1024; ++fd) close(fd);
        if (as && geteuid() == 0 && (setgroups(0, nullptr) != 0 || setgid(gid) != 0 || setuid(uid) != 0)) _exit(126);
        if (chdir(home.c_str()) != 0) _exit(126);
        execve(argv[0], argv.data(), const_cast<char *const *>(env));
        _exit(127);
    }
    close(out[1]);
    if (pid < 0) { close(out[0]); return -1; }
    const time_t deadline = time(nullptr) + seconds;
    std::string pending;
    bool late = false;
    for (;;) {
        pollfd p{out[0], POLLIN, 0};
        if (time(nullptr) > deadline) { late = true; break; }
        if (poll(&p, 1, 1000) <= 0) continue;
        char buf[4096];
        const ssize_t n = read(out[0], buf, sizeof buf);
        if (n <= 0) break;
        for (ssize_t i = 0; i < n; ++i) {
            if (buf[i] == '\n' || buf[i] == '\r') {
                if (!pending.empty()) line(pending);
                pending.clear();
            } else if (pending.size() < 2000)
                pending += buf[i];
        }
    }
    if (!pending.empty()) line(pending);
    close(out[0]);
    if (late) kill(-pid, SIGKILL);
    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    kill(-pid, SIGKILL);   // nothing it started stays behind
    return late || !WIFEXITED(status) ? -1 : WEXITSTATUS(status);
}

struct Result {
    std::string file, title, error;   // file: where the video is, still owned by the download account
};

// yt-dlp goes stale quickly as YouTube changes, so it lives in its own Python folder and is renewed from PyPI
// when more than three days old.
inline void renew(const std::string &dir, const passwd *as) {
    const std::string python = dir + "/venv/bin/python3", stamp = dir + "/renewed";
    struct stat st;
    if (stat(stamp.c_str(), &st) == 0 && time(nullptr) - st.st_mtime < 3 * 24 * 3600) return;
    auto quiet = [](const std::string &) {};
    mkdir((dir + "/venv").c_str(), 0755);   // the download account may write only inside its own folders
    mkdir((dir + "/cache").c_str(), 0755);
    if (as && geteuid() == 0)
        for (const char *sub : {"/venv", "/cache"})
            if (lchown((dir + sub).c_str(), as->pw_uid, as->pw_gid) != 0) return;
    if (access(python.c_str(), X_OK) != 0 && run({"/usr/bin/python3", "-m", "venv", dir + "/venv"}, dir, as, 300, quiet) != 0) return;
    if (run({python, "-m", "pip", "install", "--upgrade", "--no-cache-dir", "--disable-pip-version-check", "yt-dlp[default]"}, dir, as, 600, quiet) != 0) return;
    const int fd = open(stamp.c_str(), O_WRONLY | O_CREAT | O_NOFOLLOW | O_CLOEXEC, 0644);
    if (fd >= 0) { futimens(fd, nullptr); close(fd); }
}

// Downloads one video, at most 720p, into dir/out. `percent` is told how far it has come.
inline Result fetch(const std::string &tool, const std::string &dir, const passwd *as, const std::string &id, const std::function<void(int)> &percent) {
    Result r;
    const std::string out = dir + "/out";
    mkdir(out.c_str(), 0700);
    if (as && geteuid() == 0 && lchown(out.c_str(), as->pw_uid, as->pw_gid) != 0) { r.error = "The download folder could not be made."; return r; }
    auto sweep = [&out](const std::string &keep) {
        if (DIR *d = opendir(out.c_str())) {
            while (dirent *e = readdir(d))
                if (e->d_name[0] != '.' && keep != e->d_name) unlink((out + "/" + e->d_name).c_str());
            closedir(d);
        }
    };
    sweep("");
    std::vector<std::string> args{tool, "--ignore-config", "--no-playlist", "--no-mtime", "--cache-dir", dir + "/cache",
                                  "-f", "bv*[height<=720][ext=mp4]+ba[ext=m4a]/b[height<=720][ext=mp4]/bv*[height<=720]+ba/b[height<=720]",
                                  "--merge-output-format", "mp4", "--max-filesize", "3G", "-o", out + "/" + id + ".%(ext)s",
                                  "--no-simulate", "--newline", "--progress", "--progress-template", "download:FP %(progress._percent_str)s",
                                  "--print", "before_dl:FT %(title)s"};
    if (access("/usr/bin/qjs", X_OK) == 0) { args.push_back("--js-runtimes"); args.push_back("quickjs:/usr/bin/qjs"); }   // YouTube needs one
    args.push_back("--");
    args.push_back(canonical(id));
    std::string last;
    const int code = run(args, dir, as, 2 * 3600, [&](const std::string &l) {
        if (l.rfind("FP ", 0) == 0) percent(std::max(0, std::min(100, std::atoi(l.c_str() + 3))));
        else if (l.rfind("FT ", 0) == 0) r.title = l.substr(3);
        else if (l.rfind("ERROR:", 0) == 0) last = l.substr(6);
    });
    for (const char *ext : {"mp4", "mkv", "webm"}) {
        const std::string path = out + "/" + id + "." + ext;
        struct stat st;
        // a plain file of the download account's own, never a link to something else
        if (code == 0 && lstat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode) && st.st_nlink == 1 && (!as || st.st_uid == as->pw_uid)) {
            r.file = path;
            sweep(id + "." + ext);
            return r;
        }
    }
    sweep("");
    r.error = code == 0 ? "That video is too large, or nothing came." : code < 0 ? "The download took too long." : "The download did not work.";
    if (!last.empty()) r.error += " (" + trim(last).substr(0, 160) + ")";
    return r;
}

}  // namespace yt
