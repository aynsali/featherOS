// Part of the monitor: what happens to the child's files and to USB drives, whichever program does it.
// The kernel reports every create, change, rename, delete and open in the watched folders, with the process.
#pragma once
#include "monitor_common.hpp"
#include <deque>
#include <functional>
#include <map>
#include <set>
#include <sys/fanotify.h>
#include <sys/statfs.h>
#include <unordered_map>

namespace mon {

struct Files {
    std::string home;                     // the child's home folder
    std::string dir;                      // where the log goes
    int fd = -1;
    // filesystem id -> a folder on it, to turn the kernel's reference into a path. It is only held open for a moment,
    // so a drive can still be unplugged safely.
    std::map<std::pair<int, int>, std::string> disks;
    std::map<std::string, std::string> drives;  // mount point -> drive name, as "USB: NAME" or "Drive: NAME"
    std::set<std::string> marked;
    bool full = false;
    // who did it: [account, program], and whether to leave it out
    std::function<bool(pid_t, std::string &, std::string &)> who;
    std::function<void(const std::string &, const std::string &)> drive;  // mount point, name ("" when removed)
    std::function<void(pid_t, const std::string &)> wrote;  // a file was saved or renamed into place

    struct Recent { std::string path; long long size; double at; };
    std::unordered_map<pid_t, std::deque<Recent>> opened;
    std::map<std::string, std::pair<double, pid_t>> fresh;  // created, not yet closed
    std::map<std::string, double> said;
    FILE *out = nullptr;
    std::string day;

    static bool hidden(const std::string &rel) {
        // caches and settings are not the child's files; the bin is
        if (rel.rfind(".local/share/Trash/files", 0) == 0) return false;
        return (!rel.empty() && rel[0] == '.') || rel.find("/.") != std::string::npos;
    }
    bool start() {
        fd = fanotify_init(FAN_CLASS_NOTIF | FAN_REPORT_DFID_NAME | FAN_NONBLOCK | FAN_CLOEXEC | FAN_UNLIMITED_MARKS | FAN_UNLIMITED_QUEUE, O_RDONLY);
        if (fd < 0) return false;
        onDisk(home);
        watchTree(home);
        for (const char *d : {"/.local", "/.local/share", "/.local/share/Trash", "/.local/share/Trash/files"}) mkdirAs(home + d);
        watchTree(home + "/.local/share/Trash/files");
        // the shared scratch folders, one level only, so a download cannot be parked there and copied in
        for (const char *d : {"/tmp", "/var/tmp", "/dev/shm"}) {
            onDisk(d);
            fanotify_mark(fd, FAN_MARK_ADD | FAN_MARK_DONT_FOLLOW | FAN_MARK_ONLYDIR, FAN_CLOSE_WRITE | FAN_RENAME | FAN_EVENT_ON_CHILD, AT_FDCWD, d);
        }
        return true;
    }
    void onDisk(const std::string &folder) {
        struct statfs s{};
        if (statfs(folder.c_str(), &s) != 0) return;
        disks.emplace(std::make_pair(s.f_fsid.__val[0], s.f_fsid.__val[1]), folder);
    }
    void mkdirAs(const std::string &path) {
        struct stat st;
        if (stat(home.c_str(), &st) == 0 && mkdir(path.c_str(), 0700) == 0 && lchown(path.c_str(), st.st_uid, st.st_gid) != 0) {}
    }
    // one mark for each folder; hidden folders are left alone
    void watchTree(const std::string &top, int depth = 0) {
        if (fd < 0 || depth > 16 || marked.size() >= 20000) { if (marked.size() >= 20000) full = true; return; }
        if (fanotify_mark(fd, FAN_MARK_ADD | FAN_MARK_DONT_FOLLOW | FAN_MARK_ONLYDIR,
                          FAN_CREATE | FAN_DELETE | FAN_RENAME | FAN_CLOSE_WRITE | FAN_OPEN | FAN_ONDIR | FAN_EVENT_ON_CHILD, AT_FDCWD, top.c_str()) != 0)
            return;
        marked.insert(top);
        DIR *d = opendir(top.c_str());
        if (!d) return;
        while (dirent *e = readdir(d)) {
            std::string n = e->d_name;
            if (n == "." || n == ".." || n[0] == '.') continue;
            std::string path = top + "/" + n;
            struct stat st;
            if (lstat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) watchTree(path, depth + 1);
        }
        closedir(d);
    }
    // USB sticks and other drives that are plugged in
    void mounts(bool first) {
        std::map<std::string, std::string> now;
        for (auto &[at, usb] : extraMounts()) now[at] = (usb ? "USB: " : "Drive: ") + at.substr(at.rfind('/') + 1);
        for (auto &[at, name] : now)
            if (!drives.count(at)) {
                drives[at] = name;
                onDisk(at);
                watchTree(at);
                if (!first) {
                    entry("system", "System", "drive connected", name, "", -1, onStick(at));
                    if (drive && onStick(at)) drive(at, name.substr(5));
                }
            }
        for (auto &[at, name] : drives)
            if (!now.count(at)) {
                disks.clear();
                onDisk(home);
                for (auto &[still, n] : now) onDisk(still);
                entry("system", "System", "drive removed", name, "", -1, name.rfind("USB", 0) == 0);
                for (auto it = marked.begin(); it != marked.end();) it = it->rfind(at, 0) == 0 ? marked.erase(it) : std::next(it);
            }
        drives = now;
    }
    bool onStick(const std::string &path) const {
        for (auto &[at, name] : drives)
            if (name.rfind("USB", 0) == 0 && (path == at || path.rfind(at + "/", 0) == 0)) return true;
        return false;
    }
    // the name the parent sees, or "" for a path that is not the child's
    std::string shown(const std::string &path) const {
        for (auto &[at, name] : drives)
            if (path.rfind(at + "/", 0) == 0) return hidden(path.substr(at.size() + 1)) ? "" : name + "/" + path.substr(at.size() + 1);
        if (path.rfind(home + "/", 0) != 0) return "";
        std::string rel = path.substr(home.size() + 1);
        if (hidden(rel)) return "";
        if (rel.rfind(".local/share/Trash/files/", 0) == 0) return "Bin/" + rel.substr(25);
        return rel;
    }
    void entry(const std::string &user, const std::string &app, const std::string &action, const std::string &path, const std::string &other, long long size, bool usb) {
        std::string d = dayString();
        if (!out || d != day) {
            if (out) std::fclose(out);
            day = d;
            std::string file = dir + "/files-" + d + ".tsv";
            struct stat st;
            out = nullptr;
            if (stat(file.c_str(), &st) == 0 && st.st_size > NET_DAY_BYTES) return;
            int f = ::open(file.c_str(), O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0600);
            out = f < 0 ? nullptr : fdopen(f, "a");
        }
        if (!out) return;
        std::fprintf(out, "%.0f\t%s\t%s\t%s\t%s\t%s\t%lld\t%d\n", nowSec(), clean(user, 40).c_str(), clean(app, 60).c_str(), action.c_str(),
                     clean(path, 400).c_str(), clean(other, 400).c_str(), size, usb ? 1 : 0);
    }
    // a name in a folder handle, as a full path
    std::string path(const fanotify_event_info_fid *info) {
        file_handle *h = (file_handle *)info->handle;
        auto disk = disks.find({info->fsid.val[0], info->fsid.val[1]});
        if (disk == disks.end()) return "";
        int mount = ::open(disk->second.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        if (mount < 0) return "";
        int d = open_by_handle_at(mount, h, O_PATH | O_CLOEXEC);
        close(mount);
        if (d < 0) return "";
        char link[64], buf[4096];
        std::snprintf(link, sizeof link, "/proc/self/fd/%d", d);
        ssize_t n = readlink(link, buf, sizeof buf - 1);
        close(d);
        if (n <= 0) return "";
        std::string out(buf, n);
        const char *name = (const char *)h->f_handle + h->handle_bytes;
        if (std::strcmp(name, ".")) out += std::string("/") + name;
        return out;
    }
    bool quietly(const std::string &key, double seconds) {
        double now = nowSec();
        if (said.size() > 4000) said.clear();
        auto it = said.find(key);
        if (it != said.end() && now - it->second < seconds) return true;
        said[key] = now;
        return false;
    }
    void read() {
        alignas(fanotify_event_metadata) char buf[16384];
        for (int round = 0; round < 64; ++round) {
            ssize_t n = ::read(fd, buf, sizeof buf);
            if (n <= 0) break;
            for (auto *m = (fanotify_event_metadata *)buf; FAN_EVENT_OK(m, n); m = FAN_EVENT_NEXT(m, n)) event(m);
        }
        if (out) std::fflush(out);
    }
    void event(const fanotify_event_metadata *m) {
        if (m->vers != FANOTIFY_METADATA_VERSION) return;
        if (m->pid == getpid()) return;
        std::string at, from, to;
        const char *p = (const char *)(m + 1), *end = (const char *)m + m->event_len;
        while (p + sizeof(fanotify_event_info_header) <= end) {
            auto *h = (const fanotify_event_info_header *)p;
            auto *info = (const fanotify_event_info_fid *)p;
            if (h->info_type == FAN_EVENT_INFO_TYPE_DFID_NAME) at = path(info);
            else if (h->info_type == FAN_EVENT_INFO_TYPE_OLD_DFID_NAME) from = path(info);
            else if (h->info_type == FAN_EVENT_INFO_TYPE_NEW_DFID_NAME) to = path(info);
            if (!h->len) break;
            p += h->len;
        }
        uint64_t mask = m->mask;
        bool folder = mask & FAN_ONDIR;
        std::string user, app;
        bool known = who && who(m->pid, user, app);
        if (!known) { user = "unknown"; app = "Unknown (closed at once)"; }
        struct stat st{};
        if (mask & FAN_RENAME) {
            if (folder && to.rfind(home + "/", 0) == 0) watchTree(to);
            if (!folder && !to.empty() && wrote) wrote(m->pid, to);
            std::string a = from.empty() ? "" : shown(from), b = to.empty() ? "" : shown(to);
            if (a.empty() && b.empty()) return;
            long long size = !to.empty() && lstat(to.c_str(), &st) == 0 && !folder ? st.st_size : -1;
            bool usb = onStick(from) || onStick(to);
            std::string action = b.rfind("Bin/", 0) == 0 && a.rfind("Bin/", 0) != 0 ? "moved to the bin"
                               : a.rfind("Bin/", 0) == 0 && b.rfind("Bin/", 0) != 0 && !b.empty() ? "restored from the bin"
                               : b.empty() ? "moved away"
                               : a.empty() ? "moved here"
                               : a.substr(0, a.rfind('/') + 1) == b.substr(0, b.rfind('/') + 1) ? "renamed" : "moved";
            // a program saving a file writes a temporary one and renames it over the old one
            if (action == "renamed" && fresh.count(from)) {
                fresh.erase(from);
                entry(user, app, "saved", b, "", size, usb);
                return;
            }
            entry(user, app, folder ? action + " (folder)" : action, b.empty() ? a : b, b.empty() || a.empty() ? "" : a, size, usb);
            return;
        }
        if (at.empty()) return;
        if ((mask & FAN_CLOSE_WRITE) && !folder && wrote) wrote(m->pid, at);
        std::string name = shown(at);
        if (mask & FAN_CREATE && folder) watchTree(at);
        if (name.empty()) return;
        bool usb = onStick(at);
        if (folder) {
            if (mask & FAN_CREATE) entry(user, app, "created (folder)", name, "", -1, usb);
            if (mask & FAN_DELETE) entry(user, app, "deleted (folder)", name, "", -1, usb);
            return;
        }
        bool there = lstat(at.c_str(), &st) == 0;
        long long size = there ? st.st_size : -1;
        double now = nowSec();
        if (mask & FAN_CREATE) fresh[at] = {now, m->pid};
        if ((mask & FAN_OPEN) && !(mask & FAN_CREATE) && !fresh.count(at)) {
            auto &list = opened[m->pid];
            list.push_back({at, size, now});
            while (list.size() > 64) list.pop_front();
            if (opened.size() > 500) opened.clear();
            // the desktop opens pictures to draw their small previews; that is not the child opening them
            if (app != "Feather desktop" && !quietly("open|" + app + "|" + at, 300)) entry(user, app, "opened", name, "", size, usb);
        }
        if (mask & FAN_CLOSE_WRITE) {
            auto f = fresh.find(at);
            if (f != fresh.end()) {
                fresh.erase(f);
                // the same program read a file of the same size just before: it is a copy
                std::string source;
                auto list = opened.find(m->pid);
                if (list != opened.end())
                    for (auto it = list->second.rbegin(); it != list->second.rend(); ++it) {
                        if (it->path == at || it->size != size || size <= 0) continue;
                        if (it->path.substr(it->path.rfind('/')) == at.substr(at.rfind('/')) || app == "cp") { source = it->path; break; }
                    }
                if (!source.empty()) {
                    std::string s = shown(source);
                    bool fromDrive = onStick(source);
                    entry(user, app, usb && !fromDrive ? "copied to USB" : fromDrive && !usb ? "copied from USB" : "copied", name, s.empty() ? source : s, size, usb || fromDrive);
                } else
                    entry(user, app, usb ? "created on USB" : "created", name, "", size, usb);
            } else if (!quietly("change|" + app + "|" + at, 60))
                entry(user, app, "changed", name, "", size, usb);
        }
        if (mask & FAN_DELETE) {
            if (fresh.erase(at)) return;  // a temporary file that came and went
            entry(user, app, usb ? "deleted from USB" : "deleted", name, "", -1, usb);
        }
    }
    // files created but never closed by a writer (touch of an empty file, links)
    void tick() {
        double now = nowSec();
        for (auto it = fresh.begin(); it != fresh.end();)
            if (now - it->second.first > 120) {
                std::string name = shown(it->first), user = "unknown", app = "Unknown";
                if (who) who(it->second.second, user, app);
                if (!name.empty()) entry(user, app, "created", name, "", -1, onStick(it->first));
                it = fresh.erase(it);
            } else
                ++it;
        if (out) std::fflush(out);
    }
    void stop() {
        if (out) std::fclose(out);
        if (fd >= 0) close(fd);
    }
};

}  // namespace mon
