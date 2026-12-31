// Where things are kept, and the move from where older versions kept them.
#pragma once
#include "content.hpp"
#include <atomic>
#include <dirent.h>
#include <iostream>
#include <pwd.h>
#include <sys/statvfs.h>
#include <thread>

namespace storage {

// Private data (progress, rules, logs, backups) moved from /var/lib/feather to /var/lib/featherOS.
// The move is one rename, which keeps owner and permissions, and a link is left behind so that an older
// version still finds its data. Returns the folder to use.
inline std::string moveState(const std::string &from, const std::string &to) {
    if (from.empty() || from == to) { mkdir(to.c_str(), 0700); return to; }
    struct stat old {};
    bool there = lstat(from.c_str(), &old) == 0;
    if (there && S_ISDIR(old.st_mode)) {
        rmdir(to.c_str());  // only ever removes an empty folder
        if (rename(from.c_str(), to.c_str()) != 0) {
            struct stat st;
            bool newer = stat((to + "/state.json").c_str(), &st) == 0;
            std::cerr << "private data stayed where it was: " << std::strerror(errno) << std::endl;
            return newer ? to : from;
        }
        there = false;
    }
    mkdir(to.c_str(), 0700);
    chmod(to.c_str(), 0700);
    if (!there && symlink(to.c_str(), from.c_str()) != 0 && errno != EEXIST) std::cerr << "no link for older versions" << std::endl;
    return to;
}

// Makes the lesson folders. Root owns them, so the child can watch and never change.
inline void prepareContent(const std::string &root, uid_t web, gid_t webGroup) {
    auto folder = [](const std::string &path, mode_t mode, uid_t owner, gid_t group) {
        mkdir(path.c_str(), mode);
        struct stat st;
        if (lstat(path.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) return;
        if ((st.st_uid != owner || st.st_gid != group) && lchown(path.c_str(), owner, group) != 0) return;
        if ((st.st_mode & 07777) != mode) chmod(path.c_str(), mode);
    };
    for (auto &app : contentApps()) {
        if (contentMissing(root, app)) continue;
        folder(root, 0755, geteuid(), getegid());
        folder(root + "/" + app, 0755, geteuid(), getegid());
        folder(root + "/" + app + "/videos", 0755, geteuid(), getegid());
        folder(root + "/" + app + "/audio", 0755, geteuid(), getegid());
        folder(root + "/" + app + "/.upload", 0700, web, webGroup);  // where the dashboard drops an upload
    }
}

// uploads that never finished, or were never attached to a topic
inline void clearOldUploads(const std::string &root) {
    for (auto &app : contentApps()) {
        std::string dir = root + "/" + app + "/.upload";
        DIR *d = opendir(dir.c_str());
        if (!d) continue;
        while (dirent *e = readdir(d)) {
            struct stat st;
            std::string path = dir + "/" + e->d_name;
            if (lstat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode) && time(nullptr) - st.st_mtime > 86400) unlink(path.c_str());
        }
        closedir(d);
    }
}

inline bool sameBytes(const std::string &a, const std::string &b) {
    std::ifstream x(a, std::ios::binary), y(b, std::ios::binary);
    if (!x || !y) return false;
    std::vector<char> m(1 << 18), n(1 << 18);
    for (;;) {
        x.read(m.data(), m.size());
        y.read(n.data(), n.size());
        if (x.gcount() != y.gcount() || std::memcmp(m.data(), n.data(), x.gcount()) != 0) return false;
        if (x.eof() || y.eof()) return x.eof() && y.eof();
        if (x.bad() || y.bad()) return false;
    }
}

// Copies to another disk. The original goes only after the copy is on the disk and reads back the same.
inline bool copyThenRemove(const std::string &from, const std::string &to) {
    struct stat st, done;
    if (lstat(from.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) return false;
    if (lstat(to.c_str(), &done) == 0)  // already there: a second name for the same file, or an equal copy
        return ((st.st_dev == done.st_dev && st.st_ino == done.st_ino) || sameBytes(from, to)) && unlink(from.c_str()) == 0;
    struct statvfs space;
    std::string dir = to.substr(0, to.rfind('/'));
    if (statvfs(dir.c_str(), &space) != 0 || (long long)space.f_bavail * (long long)space.f_frsize < (long long)st.st_size + (1ll << 29)) return false;
    std::string part = to + ".part";
    int in = open(from.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    int out = open(part.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    bool fine = in >= 0 && out >= 0;
    std::vector<char> buf(1 << 18);
    while (fine) {
        ssize_t n = read(in, buf.data(), buf.size());
        if (n == 0) break;
        for (ssize_t done_ = 0; fine && n > 0 && done_ < n;) {
            ssize_t w = write(out, buf.data() + done_, n - done_);
            if (w <= 0) fine = false;
            else done_ += w;
        }
        if (n < 0) fine = false;
    }
    if (fine && (fchmod(out, 0644) != 0 || fsync(out) != 0)) fine = false;
    if (out >= 0) {
        posix_fadvise(out, 0, 0, POSIX_FADV_DONTNEED);  // so the check reads the disk, not the memory
        close(out);
    }
    if (in >= 0) close(in);
    if (!fine || !sameBytes(from, part) || rename(part.c_str(), to.c_str()) != 0) {
        unlink(part.c_str());
        return false;
    }
    return unlink(from.c_str()) == 0;
}

// Moves a file, also across disks.
inline bool moveFile(const std::string &from, const std::string &to) {
    if (rename(from.c_str(), to.c_str()) == 0) return true;
    return errno == EXDEV && copyThenRemove(from, to);
}

// Class videos of older versions. appOf says which app a file belongs to.
// On the same disk the move is instant; to another disk it is copied in the background, and the
// file keeps playing from its old place until the copy has been checked.
template <class AppOf> void moveOldClasses(const std::string &old, const std::string &root, AppOf appOf) {
    static std::atomic<bool> copying{false};
    if (old.empty() || old == root || copying) return;
    DIR *d = opendir(old.c_str());
    if (!d) return;
    std::vector<std::pair<std::string, std::string>> later;
    while (dirent *e = readdir(d)) {
        std::string name = e->d_name, from = old + "/" + name;
        struct stat st;
        if (name.empty() || name[0] == '.' || lstat(from.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) continue;
        std::string app = appOf(name);
        if (contentMissing(root, app)) continue;
        std::string to = root + "/" + app + "/videos/" + name;
        struct stat there;
        if (lstat(to.c_str(), &there) != 0 && rename(from.c_str(), to.c_str()) == 0) chmod(to.c_str(), 0644);
        else later.push_back({from, to});
    }
    closedir(d);
    if (later.empty()) { rmdir(old.c_str()); return; }  // stays if something in it was not ours
    // try again only now and then: a file that cannot be moved must not be read over and over
    static double last = -1e9;
    double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    if (now - last < 3600) return;
    last = now;
    copying = true;
    std::thread([later] {
        for (auto &[from, to] : later)
            if (!copyThenRemove(from, to)) std::cerr << "a class video could not be moved yet: " << from << std::endl;
        copying = false;
    }).detach();
}

}  // namespace storage
