// Updates, progress backups and the computer's health, as featherd sees them.
// The work of updating is done by the separate feather-update program; this only starts it and reads what it wrote.
#pragma once
#include <fcntl.h>
#include <sys/file.h>
#include "common.hpp"
#include <algorithm>
#include <csignal>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/statvfs.h>

namespace upd {

inline json readObject(const std::string &path, const json &otherwise) {
    json v = json::parse(fileText(path), nullptr, false);
    return v.is_discarded() || v.type() != otherwise.type() ? otherwise : v;
}
inline std::string text(const json &o, const char *k) { return o.contains(k) && o[k].is_string() ? o[k].get<std::string>() : ""; }
inline long number(const json &o, const char *k) { return o.contains(k) && o[k].is_number() ? o[k].get<long>() : 0; }

// what the updater last said, made safe to read even if it died half way
// the updater holds this lock while it works; after a restart its old process number may belong to anything
inline bool running(const std::string &var) {
    const int fd = open((var + "/update/lock").c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;
    const bool held = flock(fd, LOCK_SH | LOCK_NB) != 0;
    close(fd);
    return held;
}
inline json status(const std::string &var) {
    json s = readObject(var + "/update/status.json", json::object());
    std::string state = text(s, "state");
    bool working = state == "checking" || state == "downloading" || state == "installing" || state == "building" || state == "waiting";
    pid_t pid = (pid_t)number(s, "pid");
    if (working && (pid <= 0 || kill(pid, 0) != 0 || !running(var))) {
        s["state"] = "failed";
        s["error"] = "The last update did not finish.";
        working = false;
    }
    s["busy"] = working;
    return s;
}

// the kind of file a backup is allowed to be called
inline bool backupName(const std::string &n) {
    if (n.size() > 80 || n.size() < 9 || n.compare(n.size() - 5, 5, ".json") != 0 || n.find('/') != std::string::npos) return false;
    for (const char *start : {"day-", "before-", "manual-"})
        if (n.rfind(start, 0) == 0) return true;
    return false;
}

struct Backup { std::string name; time_t at; long size; };

inline std::vector<Backup> backups(const std::string &var) {  // newest first
    std::vector<Backup> out;
    if (DIR *d = opendir((var + "/backups").c_str())) {
        while (dirent *e = readdir(d)) {
            struct stat st;
            if (backupName(e->d_name) && stat((var + "/backups/" + e->d_name).c_str(), &st) == 0)
                out.push_back({e->d_name, st.st_mtime, (long)st.st_size});
        }
        closedir(d);
    }
    std::sort(out.begin(), out.end(), [](const Backup &a, const Backup &b) { return a.at != b.at ? a.at > b.at : a.name > b.name; });
    return out;
}

inline void trimBackups(const std::string &var, const std::string &start, size_t keep) {
    size_t seen = 0;
    for (auto &b : backups(var))
        if (b.name.rfind(start, 0) == 0 && ++seen > keep) unlink((var + "/backups/" + b.name).c_str());
}

inline json health() {
    json h = json::object();
    struct statvfs d;
    if (statvfs("/", &d) == 0) {
        h["disk_free"] = (double)d.f_bavail * d.f_frsize;
        h["disk_total"] = (double)d.f_blocks * d.f_frsize;
    }
    for (auto &line : lines(fileText("/proc/meminfo"))) {
        double kb = 0;
        if (sscanf(line.c_str(), "MemTotal: %lf", &kb) == 1) h["mem_total"] = kb * 1024;
        else if (sscanf(line.c_str(), "MemAvailable: %lf", &kb) == 1) h["mem_free"] = kb * 1024;
    }
    h["up"] = std::atof(fileText("/proc/uptime").c_str());
    return h;
}

}  // namespace upd
