// Apps that come as packages of their own (feather-app-*.deb). Each is a folder under /usr/share/feather-apps
// with app.json and, for a learning app, lessons.json. The folders belong to root: the child cannot change them.
// A broken or half-removed package is skipped; it never stops Feather.
#pragma once
#include "common.hpp"
#include <algorithm>
#include <dirent.h>
#include <nlohmann/json.hpp>
#include <regex>
#include <set>

// The version of what Feather offers an app (docs/api.md). It goes up only when something an app already
// uses changes; new things are added without raising it. A package that asks for a newer one is not loaded.
constexpr int APP_API = 1;

struct Package {
    std::string id, name, note, type, version, qml, dir;   // type: "learning", "game", "tool" or "screens"
    std::string group;   // "study", "build", "play" or "tool": what a lock or study rule takes in one go
    nlohmann::json lessons = nlohmann::json::array();
};

inline std::string appsRoot() {
    const std::string shipped = testMode() ? envOr("FEATHER_SHARE", "/usr/share/feather") + "/apps" : "/usr/share/feather-apps";
    return testMode() ? envOr("FEATHER_APPS", shipped.c_str()) : shipped;
}

inline bool goodLesson(const nlohmann::json &l) {
    auto text = [](const nlohmann::json &o, const char *k) { return o.contains(k) && o[k].is_string(); };
    auto number = [](const nlohmann::json &o, const char *k) { return o.contains(k) && o[k].is_number_integer(); };
    auto list = [](const nlohmann::json &o, const char *k) {
        if (!o.contains(k) || !o[k].is_array() || o[k].empty()) return false;
        for (auto &x : o[k]) if (!x.is_string()) return false;
        return true;
    };
    if (!l.is_object() || !text(l, "id") || !text(l, "track") || !text(l, "title") || !number(l, "xp") || !number(l, "mins") || !number(l, "level")) return false;
    if (!l.contains("cards") || !l["cards"].is_array() || l["cards"].empty()) return false;
    for (auto &c : l["cards"]) {
        if (!c.is_object() || !text(c, "type")) return false;
        const std::string t = c["type"];
        const bool ok = t == "learn" ? text(c, "text") : t == "choice" ? text(c, "q") && text(c, "answer") && list(c, "options")
                        : t == "type" ? text(c, "q") && text(c, "answer") : t == "order" ? text(c, "q") && text(c, "answer") && text(c, "sep") && list(c, "tiles")
                        : t == "drill" ? text(c, "q") && text(c, "text") && number(c, "wpm") && number(c, "acc") : false;
        if (!ok) return false;
    }
    return true;
}

// every folder that holds an app.json, at the top or one group down (games/puzzles)
inline std::vector<std::string> packageDirs(const std::string &root) {
    std::vector<std::string> out;
    auto names = [](const std::string &dir) {
        std::vector<std::string> list;
        if (DIR *d = opendir(dir.c_str())) {
            while (dirent *e = readdir(d))
                if (e->d_name[0] != '.') list.push_back(e->d_name);
            closedir(d);
        }
        std::sort(list.begin(), list.end());
        return list;
    };
    for (auto &a : names(root)) {
        const std::string dir = root + "/" + a;
        if (access((dir + "/app.json").c_str(), R_OK) == 0) out.push_back(dir);
        else
            for (auto &b : names(dir))
                if (access((dir + "/" + b + "/app.json").c_str(), R_OK) == 0) out.push_back(dir + "/" + b);
    }
    return out;
}

// changes when a package is added, removed or updated
inline std::string packageSignature(const std::string &root) {
    std::string out;
    for (auto &dir : packageDirs(root))
        for (const char *f : {"/app.json", "/lessons.json"}) {
            struct stat st{};
            if (stat((dir + f).c_str(), &st) == 0) out += dir + f + ":" + std::to_string(st.st_mtime) + ":" + std::to_string(st.st_size) + ";";
        }
    return out;
}

inline std::vector<Package> scanPackages(const std::string &root) {
    std::vector<Package> out;
    std::set<std::string> ids = {"academic", "ilm", "build", "any"}, lessonIds;
    for (auto &dir : packageDirs(root)) {
        const nlohmann::json m = nlohmann::json::parse(fileText(dir + "/app.json"), nullptr, false);
        if (!m.is_object()) continue;
        auto text = [&](const char *k, size_t most) {
            std::string v = m.contains(k) && m[k].is_string() ? m[k].get<std::string>() : "";
            return v.size() > most ? std::string() : v;
        };
        Package p;
        p.id = text("id", 20), p.name = text("name", 30), p.note = text("note", 60), p.type = text("type", 10), p.version = text("version", 20), p.qml = text("qml", 40), p.dir = dir;
        if (!std::regex_match(p.id, std::regex("[a-z][a-z0-9]*")) || p.name.empty() || (p.type != "learning" && p.type != "game" && p.type != "screens" && p.type != "tool") || ids.count(p.id)) continue;
        if (!p.qml.empty() && !std::regex_match(p.qml, std::regex("[A-Za-z]+\\.qml"))) continue;
        if (m.contains("api") && (!m["api"].is_number_integer() || m["api"].get<int>() > APP_API)) continue;
        p.group = text("group", 5);
        if (p.group != "study" && p.group != "build" && p.group != "play" && p.group != "tool")
            p.group = p.type == "game" ? "play" : p.type == "learning" ? "study" : "tool";
        if (p.type == "learning") {
            const nlohmann::json all = nlohmann::json::parse(fileText(dir + "/lessons.json"), nullptr, false);
            if (!all.is_array()) continue;
            for (auto l : all)
                if (goodLesson(l) && !lessonIds.count(l["id"].get<std::string>())) {
                    lessonIds.insert(l["id"].get<std::string>());
                    l["app"] = p.id;
                    p.lessons.push_back(l);
                }
        }
        ids.insert(p.id);
        out.push_back(p);
    }
    return out;
}
