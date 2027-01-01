// The three study apps: Academic, Ilm and Build. They are three views of the parent's subjects (academic, deeni,
// extra-curricular) plus two things a topic did not have before: a note to read, and checklists of offline study
// that pay only after the parent approves. The built-in Python and Linux paths live in Build.
#pragma once

struct Apps : Study {
    virtual void chapterView(const json &, const json &, json &) {}   // what the curriculum adds to a chapter
    virtual void learnView(json &) {}
    static constexpr int NOTE_XP = 10, CLASS_XP = 15, LEVEL_XP = 150;

    static std::string appOf(const std::string &kind) { return appFolder(kind); }

    json *ownerOf(const std::string &checkId, json **check) {
        for (auto &x : s["subjects"])
            for (auto &c : x["chapters"])
                for (auto &t : c["topics"]) {
                    if (!t.contains("checks")) continue;
                    for (auto &k : t["checks"])
                        if (k["id"] == checkId) { *check = &k; return &t; }
                }
        return nullptr;
    }
    static std::string noteOf(const json &t) { return t.contains("note") && t["note"].is_string() ? t["note"].get<std::string>() : ""; }
    json &progress(const std::string &checkId, size_t steps) {
        json &p = s["checks"][checkId];
        if (!p.is_object()) p = {{"ticks", json::array()}, {"state", ""}};
        while (p["ticks"].size() < steps) p["ticks"].push_back(false);
        while (p["ticks"].size() > steps) p["ticks"].erase(p["ticks"].size() - 1);
        return p;
    }

    // ---------- the parent ----------
    bool parentApps(const std::string &op, const json &a) {
        if (op == "note_save") {
            json *t = topic(word(a, "topic", 80));
            if (!t) throw Refused{"That topic is gone."};
            std::string text = word(a, "text", 12000);
            if (text != noteOf(*t)) {   // a new note has not been read, or revised
                s["notes_read"].erase((*t)["id"].get<std::string>());
                s["revised"].erase("n:" + (*t)["id"].get<std::string>());
            }
            (*t)["note"] = text;
            changed();
        } else if (op == "check_save") {
            json *t = topic(word(a, "topic", 80));
            if (!t) throw Refused{"That topic is gone."};
            std::string title = word(a, "title", 200), id = word(a, "id", 80);
            if (title.empty()) throw Refused{"Give the checklist a name."};
            json steps = json::array();
            if (a.contains("steps") && a["steps"].is_array())
                for (auto &v : a["steps"]) {
                    std::string step = v.is_string() ? cut(trim(v.get<std::string>()), 120) : "";
                    if (!step.empty()) steps.push_back(step);
                }
            if (steps.empty()) steps.push_back(title);
            if (steps.size() > 12) throw Refused{"Twelve steps at most."};
            int xp = (int)std::max(5L, std::min(50L, integer(a, "xp", 20)));
            if (!(*t).contains("checks")) (*t)["checks"] = json::array();
            if (id.empty()) {
                if ((*t)["checks"].size() >= 8) throw Refused{"Eight checklists in a topic at most."};
                (*t)["checks"].push_back({{"id", "k" + randomHex(5)}, {"title", title}, {"steps", steps}, {"xp", xp}});
                message("New offline study: " + title, "info");
            } else {
                json *k = nullptr;
                if (ownerOf(id, &k) != t) throw Refused{"That checklist is gone."};
                if ((*k)["steps"] != steps && s["checks"].contains(id) && s["checks"][id]["state"] != "approved") s["checks"].erase(id);
                *k = {{"id", id}, {"title", title}, {"steps", steps}, {"xp", xp}};
            }
            changed();
        } else if (op == "check_delete") {
            std::string id = word(a, "id", 80);
            json *k = nullptr, *t = ownerOf(id, &k);
            if (!t) throw Refused{"That is already gone."};
            json keep = json::array();
            for (auto &x : (*t)["checks"]) if (x["id"] != id) keep.push_back(x);
            (*t)["checks"] = keep;
            s["checks"].erase(id);
            changed();
        } else if (op == "check_review") {
            std::string id = word(a, "id", 80);
            json *k = nullptr;
            if (!ownerOf(id, &k)) throw Refused{"That checklist is gone."};
            json &p = progress(id, (*k)["steps"].size());
            if (p["state"] != "waiting") throw Refused{"That one is not waiting for you."};
            std::string title = (*k)["title"];
            if (truth(a, "approve")) {
                p["state"] = "approved";
                tally(appOfCheck(id), "checks", 1, id);
                chest("Offline study: " + title, {{"b", 2}});
                award((*k)["xp"], "Offline study: " + title, appOfCheck(id));
                message("Your parent approved: " + title, "info");
            } else {
                p["state"] = "back";
                for (auto &tick : p["ticks"]) tick = false;
                message("Have another go: " + title, "info");
            }
            dirty = true;
        } else
            return false;
        return true;
    }

    // ---------- the child ----------
    std::map<std::string, double> noteOpened;
    // about how long reading it through takes, in seconds
    double readingTime(const json &t) {
        if (testMode()) return 1;
        const std::string text = noteOf(t);
        const int words = 1 + (int)std::count_if(text.begin(), text.end(), [](char c) { return c == ' ' || c == '\n'; });
        return std::clamp(words / 4, 10, 90);
    }
    json noteOpen(const std::string &topicId) {
        json *t = topic(topicId);
        if (!t || noteOf(*t).empty()) throw Refused{"That note is gone."};
        noteOpened[topicId] = nowSec();
        const bool again = s["notes_read"].contains(topicId) && mayRevise("n:" + topicId, s["notes_read"][topicId].get<std::string>());
        return {{"revise", again}, {"need", (int)readingTime(*t)}};
    }
    json noteRead(const std::string &topicId) {
        json *t = topic(topicId);
        if (!t || noteOf(*t).empty()) throw Refused{"That note is gone."};
        if (closed(topicId)) throw Refused{"Your parent has locked this for now."};
        if (s["notes_read"].contains(topicId)) {
            // read again: it counts when the note has been open long enough to have been read through
            json out = {{"gained", 0}};
            if (noteOpened.count(topicId) && nowSec() - noteOpened[topicId] >= readingTime(*t) && revise("n:" + topicId, s["notes_read"][topicId].get<std::string>())) {
                active(std::min(nowSec() - noteOpened[topicId], 2 * readingTime(*t)), appOfTopic(topicId));
                noteOpened.erase(topicId);
                out["revised"] = revisions("n:" + topicId);
                save(true);
            }
            return out;
        }
        s["notes_read"][topicId] = todayDate();
        if (noteOpened.count(topicId)) active(std::min(nowSec() - noteOpened[topicId], 2 * readingTime(*t)), appOfTopic(topicId));
        noteOpened.erase(topicId);
        tally(appOfTopic(topicId), "notes", 1, topicId);
        // a note pays once, however often the parent rewrites it
        int gained = s["credit"].contains("n:" + topicId) ? 0 : studyXp(NOTE_XP);
        credit("n:" + topicId, appOfTopic(topicId), NOTE_XP, todayDate());
        if (gained) award(gained, "Read a note: " + (*t)["title"].get<std::string>(), appOfTopic(topicId));
        save(true);
        return {{"gained", gained}};
    }
    json checkTick(const std::string &id, int step, bool on) {
        json *k = nullptr, *owner = ownerOf(id, &k);
        if (!owner) throw Refused{"That checklist is gone."};
        if (closed((*owner)["id"])) throw Refused{"Your parent has locked this for now."};
        json &p = progress(id, (*k)["steps"].size());
        if (p["state"] == "waiting" || p["state"] == "approved") return true;
        if (step < 0 || step >= (int)p["ticks"].size()) throw Refused{"That step is gone."};
        p["ticks"][step] = on;
        dirty = true;
        return true;
    }
    json checkSend(const std::string &id) {
        json *k = nullptr, *owner = ownerOf(id, &k);
        if (!owner) throw Refused{"That checklist is gone."};
        if (closed((*owner)["id"])) throw Refused{"Your parent has locked this for now."};
        json &p = progress(id, (*k)["steps"].size());
        if (p["state"] == "waiting" || p["state"] == "approved") return true;
        for (auto &tick : p["ticks"]) if (!tick.get<bool>()) throw Refused{"Tick every step first."};
        if (!k->value("approve", true)) {   // the parent asked for no checking on this one
            p["state"] = "approved";
            tally(appOfCheck(id), "checks", 1, id);
            award(studyXp((*k)["xp"]), "Offline study: " + (*k)["title"].get<std::string>(), appOfCheck(id));
            save(true);
            return true;
        }
        p["state"] = "waiting";
        log("Asked the parent to approve: " + (*k)["title"].get<std::string>());
        save(true);
        return true;
    }
    // A class with questions under it pays for the class on its own; a class alone is paid by classReport.
    void classPaid(const std::string &topicId, json &out) {
        if (!out.value("done", false) || s["credit"].contains("c:" + topicId)) return;
        json *t = topic(topicId);
        if (!t || (*t)["cards"].empty()) return;
        credit("c:" + topicId, appOfTopic(topicId), CLASS_XP, todayDate());
        const int xp = studyXp(CLASS_XP);
        award(xp, "Watched a class: " + (*t)["title"].get<std::string>(), appOfTopic(topicId));
        out["gained"] = xp;
        save(true);
    }
    std::string appOfTopic(const std::string &id) override {
        for (auto &x : s["subjects"])
            for (auto &c : x["chapters"])
                for (auto &t : c["topics"])
                    if (t["id"] == id) return appOf(x["kind"]);
        return Game::appOfTopic(id);
    }

    std::string appOfCheck(const std::string &id) {
        for (auto &x : s["subjects"])
            for (auto &c : x["chapters"])
                for (auto &t : c["topics"])
                    if (t.contains("checks"))
                        for (auto &k : t["checks"])
                            if (k["id"] == id) return appOf(x["kind"]);
        return "build";
    }

    // ---------- progress ----------
    // Each app keeps its own XP and level. Whatever has been finished is written down once, so removing a lesson
    // later does not take a level away, and progress made before these apps existed is counted.
    void credit(const std::string &key, const std::string &app, int xp, const std::string &day) {
        if (s["credit"].contains(key)) return;
        s["credit"][key] = {{"app", app}, {"xp", xp}, {"day", day}};
        dirty = true;
    }

    json studyApps() {
        std::set<std::string> openNext, locked;
        std::map<std::string, const json *> built;
        for (auto &les : all) {
            std::string id = les["id"], track = les["track"];
            bool done = s["done"].contains(id);
            if (closed(id)) { locked.insert(id); continue; }
            if (les.value("free", false)) continue;   // tutorials open in any order
            if (!done && openNext.count(track)) locked.insert(id);
            if (!done) openNext.insert(track);
        }
        json out = json::object();
        for (auto &app : appIds()) out[app] = {{"subjects", json::array()}};

        auto practice = [&](const std::string &id, const std::string &app, const json &cards, int xp) -> json {
            if (cards.empty()) return nullptr;
            bool done = s["done"].contains(id);
            if (done) credit("p:" + id, app, xp, s["done"][id].get<std::string>());
            json row = {{"cards", cards.size()}, {"done", done}, {"locked", locked.count(id) > 0}, {"stars", num(s["stars"], id)}, {"xp", xp}};
            if (revisions("p:" + id)) row["revised"] = revisions("p:" + id);
            return row;
        };

        for (auto &x : s["subjects"]) {
            std::string app = appOf(x["kind"]);
            json chapters = json::array();
            for (auto &c : x["chapters"]) {
                json topics = json::array();
                int done = 0, total = 0;
                for (auto &t : c["topics"]) {
                    std::string id = t["id"];
                    const bool direct = t.value("direct", false);
                    json row = {{"id", id}, {"title", direct ? json("Whole chapter") : t["title"]}, {"direct", direct}, {"video", nullptr}, {"note", nullptr}, {"checks", json::array()}};
                    if (t.contains("tut")) {
                        row["tut"] = t["tut"];
                        row["head"] = t.value("head", "");
                        if (t.contains("pass")) row["pass"] = t["pass"];
                    }
                    row["practice"] = practice(id, app, t["cards"], TOPIC_XP);
                    if (!row["practice"].is_null()) { ++total; done += row["practice"]["done"].get<bool>(); }
                    if (t["video"].is_object()) {
                        const json *w = s["watch"].contains(id) ? &s["watch"][id] : nullptr;
                        bool watched = w && !(*w)["done"].get<std::string>().empty();
                        if (watched) credit("c:" + id, app, CLASS_XP, (*w)["done"].get<std::string>());
                        row["video"] = {{"percent", w ? percentOf(*w) : 0}, {"done", watched}, {"locked", locked.count(id) > 0},
                                        {"spent", w ? (int)(*w)["spent"].get<double>() : 0}};
                        if (revisions("c:" + id)) row["video"]["revised"] = revisions("c:" + id);
                        ++total; done += watched;
                    } else if (pendingLink(t)) {
                        const json d = downloadState(id);
                        row["video"] = {{"percent", 0}, {"done", false}, {"locked", false}, {"spent", 0}, {"link", true}, {"busy", d["busy"]}, {"got", d["percent"]}, {"error", d["error"]}};
                        ++total;
                    }
                    if (!noteOf(t).empty()) {
                        bool read = s["notes_read"].contains(id);
                        if (read) credit("n:" + id, app, NOTE_XP, s["notes_read"][id].get<std::string>());
                        row["note"] = {{"text", noteOf(t)}, {"read", read}};
                        if (revisions("n:" + id)) row["note"]["revised"] = revisions("n:" + id);
                        ++total; done += read;
                    }
                    if (t.contains("checks"))
                        for (auto &k : t["checks"]) {
                            std::string kid = k["id"];
                            json &p = progress(kid, k["steps"].size());
                            if (p["state"] == "approved") credit("k:" + kid, app, k["xp"], todayDate());
                            row["checks"].push_back({{"id", kid}, {"title", k["title"]}, {"steps", k["steps"]}, {"xp", k["xp"]}, {"approve", k.value("approve", true)},
                                                     {"ticks", p["ticks"]}, {"state", p["state"]}});
                            ++total; done += p["state"] == "approved";
                        }
                    if (!direct || !row["practice"].is_null() || !row["video"].is_null() || !row["note"].is_null() || !row["checks"].empty()) topics.push_back(row);
                }
                std::string module;
                for (auto &m : x["modules"])
                    if (m["id"] == c.value("module", "")) module = m["title"];
                chapters.push_back({{"id", c["id"]}, {"title", c["title"]}, {"module", c.value("module", "")}, {"module_title", module}, {"closed", closedChapter(c)},
                                    {"topics", topics}, {"done", done}, {"total", total}});
                chapterView(x, c, chapters.back());
            }
            // chapters in the order of their modules
            std::vector<json> sorted(chapters.begin(), chapters.end());
            auto place = [&](const json &c) {
                size_t i = 0;
                while (i < x["modules"].size() && x["modules"][i]["id"] != c["module"]) ++i;
                return i;
            };
            std::stable_sort(sorted.begin(), sorted.end(), [&](const json &l, const json &r) { return place(l) < place(r); });
            json entry = {{"id", x["id"]}, {"title", x["title"]}, {"chapters", sorted}};
            if (x.contains("builtin")) {
                entry["builtin"] = x["builtin"];
                entry["title_bn"] = x.value("title_bn", "");
                entry["type"] = x.value("type", "");
                entry["parts"] = x.value("parts", json::array());
                int complete = 0;
                for (auto &c : sorted) complete += c.value("complete", false);
                entry["complete"] = complete;
            }
            out[app]["subjects"].push_back(entry);
        }

        // the paths that come with Feather
        std::vector<std::string> tracks;
        for (auto &les : all)
            if (!les.contains("subject") && std::find(tracks.begin(), tracks.end(), les["track"]) == tracks.end()) tracks.push_back(les["track"]);
        // each built-in path is a curriculum of its own app, the language apps' levels being its modules
        for (auto &track : tracks) {
            json chapters = json::array();
            std::string app = "build";
            for (auto &les : all) {
                if (les.contains("subject") || les["track"] != track) continue;
                app = les.value("app", "build");
                const int level = les.value("level", 1);
                // the Python and Linux paths name their own modules and chapters; a language app goes by level
                const std::string base = "path-" + track;
                const bool named = les.contains("chapter_id");
                const std::string id = base + "-" + (named ? les["chapter_id"].get<std::string>() : std::to_string(level));
                const std::string part = base + (named ? "-m-" + les["module_id"].get<std::string>() : "-m" + std::to_string(level));
                if (chapters.empty() || chapters.back()["id"] != id)
                    chapters.push_back({{"id", id}, {"title", les.value("chapter", track + " path")}, {"module", part},
                                        {"module_title", named ? les["module"].get<std::string>() : "Level " + std::to_string(level)},
                                        {"closed", lockedId(id) || lockedId(part)}, {"topics", json::array()}, {"done", 0}, {"total", 0}});
                json &chapter = chapters.back();
                json row = {{"id", les["id"]}, {"title", les["title"]}, {"direct", false}, {"video", nullptr}, {"note", nullptr}, {"checks", json::array()}};
                row["practice"] = practice(les["id"], app, les["cards"], les["xp"]);
                chapter["total"] = chapter["total"].get<int>() + 1;
                chapter["done"] = chapter["done"].get<int>() + (int)s["done"].contains(les["id"].get<std::string>());
                chapter["topics"].push_back(row);
            }
            out[app]["subjects"].push_back({{"id", "path-" + track}, {"title", track}, {"chapters", chapters}});
        }

        // exams pay their XP once, on the first try
        for (auto it = s["results"].rbegin(); it != s["results"].rend(); ++it) {
            std::string id = (*it)["exam"];
            json *e = exam(id);
            if (!e || s["credit"].contains("x:" + id)) continue;
            json *x = subject((*e)["subject"]);
            int total = (*it)["total"], score = (*it)["score"];
            credit("x:" + id, x ? appOf((*x)["kind"]) : "academic", total ? (EXAM_XP * score + total / 2) / total : 0, todayDate());
        }

        for (auto &app : appIds()) {
            int xp = 0, count = 0;
            json week = {0, 0, 0, 0, 0, 0, 0};
            std::string day[7];
            for (int i = 0; i < 7; ++i) day[i] = dayString(6 - i);
            for (auto &[key, row] : s["credit"].items()) {
                if (row["app"] != app || row.value("tut", false)) continue;
                xp += row["xp"].get<int>();
                ++count;
                for (int i = 0; i < 7; ++i)
                    if (row["day"] == day[i]) week[i] = week[i].get<int>() + row["xp"].get<int>();
            }
            out[app].update({{"xp", xp}, {"level", 1 + xp / LEVEL_XP}, {"into", xp % LEVEL_XP}, {"need", LEVEL_XP}, {"count", count}, {"week", week}, {"streak", streakOf(app)}});
        }
        learnView(out);
        return out;
    }
};
