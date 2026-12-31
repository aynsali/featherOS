// The one folder that holds lessons. Each learning app has its own part in it, so a disk can be mounted
// on the whole folder or on one part.
#pragma once
#include "common.hpp"

inline std::string contentRoot() {
    std::string at = envOr("FEATHER_MEDIA", "");
    if (at.empty()) at = trim(fileText(envOr("FEATHER_ETC", "/etc/feather") + "/content-dir"));  // the one setting
    while (at.size() > 1 && at.back() == '/') at.pop_back();
    return at.size() > 1 && at[0] == '/' ? at : "/featherOS";
}

inline const std::vector<std::string> &contentApps() {
    static const std::vector<std::string> apps = {"academic", "ilm", "build"};
    return apps;
}
// the app a subject of this kind belongs to
inline std::string appFolder(const std::string &kind) { return kind == "deeni" ? "ilm" : kind == "extra" ? "build" : "academic"; }

// True when /etc/fstab lists a disk for this folder (or one app's part of it) and that disk is not there.
// Writing then would quietly fill the system disk, so nothing is written.
inline bool contentMissing(const std::string &root, const std::string &app = "") {
    std::vector<std::string> wanted;
    const std::string part = app.empty() ? root : root + "/" + app;
    for (auto &l : lines(fileText(envOr("FEATHER_FSTAB", "/etc/fstab")))) {
        std::istringstream in(l);
        std::string device, at;
        in >> device >> at;
        if (device.empty() || device[0] == '#') continue;
        while (at.size() > 1 && at.back() == '/') at.pop_back();
        if (at == root || at == part || at.rfind(part + "/", 0) == 0) wanted.push_back(at);
    }
    if (wanted.empty()) return false;
    const std::string table = fileText(envOr("FEATHER_MOUNTS", "/proc/self/mountinfo"));
    for (auto &at : wanted) {
        bool here = false;
        for (auto &l : lines(table)) {
            std::istringstream in(l);
            std::string id, parent, device, sub, where;
            in >> id >> parent >> device >> sub >> where;
            if (where == at) { here = true; break; }
        }
        if (!here) return true;
    }
    return false;
}
