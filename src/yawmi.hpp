// Yawmi (My day): habits, routines and to-dos laid out around the five prayers, and the Calendar's days. The
// child may add their own and tick them; what a parent adds only a parent can change. Lessons, tests, goals and
// to-do tutorials appear by themselves and are ticked by doing them.
#pragma once
#include "salah.hpp"
#include <regex>

struct Yawmi : Salah {
    static constexpr int KEEP_DAYS = 400, MOST_ITEMS = 120, CHILD_PAID_A_DAY = 5;

    // ---------- what is kept ----------
    json &yawmi() {
        json &y = s["yawmi"];
        if (!y.is_object()) y = json::object();
        if (!y["items"].is_array()) y["items"] = json::array();
        if (!y["done"].is_object()) y["done"] = json::object();
        return y;
    }
    static bool habitArt(const std::string &name) {
        static const std::set<std::string> all = {"book", "water", "bed", "run", "tooth", "tidy", "plant", "pencil", "heart", "star"};
        return all.count(name) > 0;
    }
    static int mondayFirst(long day) { return (int)(((day + 3) % 7 + 7) % 7); }   // 0 is Monday
    json *item(const std::string &id) {
        for (auto &it : yawmi()["items"])
            if (it.value("id", "") == id) return &it;
        return nullptr;
    }
    // is this one of the things of that date?
    static bool dueOn(const json &it, const std::string &date, const std::string &today) {
        if (date < it.value("made", "")) return false;
        const std::string kind = it.value("kind", "");
        const long day = prayer::dayNumber(date);
        if (kind != "task") return it["days"].is_array() && (int)it["days"].size() == 7 && it["days"][mondayFirst(day)].get<bool>();
        const std::string due = it.value("due", ""), repeat = it.value("repeat", ""), done = it.value("done_on", "");
        if (repeat == "daily") return date >= due;
        if (repeat == "weekly") return date >= due && mondayFirst(day) == mondayFirst(prayer::dayNumber(due));
        if (!done.empty()) return date == done;
        return due.empty() ? date == today : date == due || (date == today && due < today);   // an overdue one comes along
    }
    const json *record(const std::string &date, const std::string &id) const {
        if (!s.contains("yawmi") || !s["yawmi"].contains("done")) return nullptr;
        const json &done = s["yawmi"]["done"];
        if (!done.contains(date) || !done[date].contains(id)) return nullptr;
        return &done[date][id];
    }
    // done, and not still with the parent: only these count for streaks, the week and the day's bonus
    bool ticked(const std::string &date, const json &it) const {
        const json *r = record(date, it.value("id", ""));
        return r && r->value("done", false) && r->value("state", "") != "waiting";
    }
    // days in a row this habit was done, counting only the days it is meant for; today still open does not end it
    int habitStreak(const json &it, const std::string &today) const {
        int run = 0;
        const long from = prayer::dayNumber(today);
        for (long back = 0; back < KEEP_DAYS; ++back) {
            const std::string date = dateOf(from - back);
            if (date < it.value("made", "")) break;
            if (!dueOn(it, date, today)) continue;
            const json *r = record(date, it.value("id", ""));
            if (ticked(date, it)) ++run;
            else if (back && !(r && r->value("done", false))) break;   // one still with the parent does not end it
        }
        return run;
    }

    // ---------- adding and changing ----------
    void daySave(const json &a, bool parent) {
        json &items = yawmi()["items"];
        const std::string id = a.contains("id") && a["id"].is_string() ? a["id"].get<std::string>() : "";
        json *old = id.empty() ? nullptr : item(id);
        if (!id.empty() && !old) throw Refused{"That one is gone."};
        if (old && !parent && old->value("by", "") == "parent") throw Refused{"Your parent added this. Only they can change it."};
        auto text = [&](const char *k, const std::string &was) { return a.contains(k) && a[k].is_string() ? a[k].get<std::string>() : was; };
        json it = old ? *old : json{{"by", parent ? "parent" : "child"}, {"made", todayDate()}, {"done_on", ""}};
        it["kind"] = text("kind", it.value("kind", "task"));
        if (it["kind"] != "habit" && it["kind"] != "routine" && it["kind"] != "task") throw Refused{"Pick a habit, a routine or a to-do."};
        it["title"] = cut(trim(text("title", it.value("title", ""))), 60);
        if (it["title"].get<std::string>().empty()) throw Refused{"Give it a name."};
        it["block"] = text("block", it.value("block", "any"));
        if (it["block"] != "any" && whichOf(it["block"].get<std::string>()) < 0) it["block"] = "any";
        const std::string art = text("icon", it.value("icon", "star"));
        it["icon"] = habitArt(art) ? art : "star";
        if (!it["days"].is_array() || it["days"].size() != 7) it["days"] = {true, true, true, true, true, true, true};
        if (a.contains("days") && a["days"].is_array() && a["days"].size() == 7) {
            bool any = false;
            for (int i = 0; i < 7; ++i) any = (it["days"][i] = a["days"][i].is_boolean() && a["days"][i].get<bool>()).get<bool>() || any;
            if (!any) throw Refused{"Pick at least one day."};
        }
        std::string due = text("due", it.value("due", ""));
        if (!due.empty() && !std::regex_match(due, std::regex("20\\d\\d-(0[1-9]|1[0-2])-(0[1-9]|[12]\\d|3[01])"))) throw Refused{"That date is not right."};
        std::string repeat = text("repeat", it.value("repeat", ""));
        if (repeat != "daily" && repeat != "weekly") repeat = "";
        if (!repeat.empty() && due.empty()) due = todayDate();
        it["due"] = due;
        it["repeat"] = repeat;
        it["priority"] = (int)std::max(0L, std::min(2L, a.contains("priority") ? integer(a, "priority", 0) : (long)it.value("priority", 0)));
        json steps = it["steps"].is_array() ? it["steps"] : json::array();
        if (a.contains("steps") && a["steps"].is_array()) {
            steps = json::array();
            for (auto &x : a["steps"])
                if (x.is_string() && steps.size() < 12 && !trim(x.get<std::string>()).empty()) steps.push_back(cut(trim(x.get<std::string>()), 60));
        }
        it["steps"] = it["kind"] == "routine" ? steps : json::array();
        if (parent && a.contains("approve")) it["approve"] = truth(a, "approve");
        if (old) *old = it;
        else {
            int mine = 0;
            for (auto &x : items) mine += x.value("by", "") == (parent ? "parent" : "child");
            if (mine >= MOST_ITEMS) throw Refused{"That is a lot already. Remove one first."};
            it["id"] = "y-" + randomHex(5);
            items.push_back(it);
        }
        if (parent && !old) {
            message("Your parent added \"" + it["title"].get<std::string>() + "\" to your day.", "notice");
            log("Parent added to My day: " + it["title"].get<std::string>());
        }
        dirty = true;
    }
    void dayDelete(const std::string &id, bool parent) {
        json &items = yawmi()["items"];
        for (size_t i = 0; i < items.size(); ++i) {
            if (items[i].value("id", "") != id) continue;
            if (!parent && items[i].value("by", "") == "parent") throw Refused{"Your parent added this. Only they can remove it."};
            if (parent) log("Parent removed from My day: " + items[i].value("title", ""));
            items.erase(i);
            dirty = true;
            return;
        }
        throw Refused{"That one is gone."};
    }

    // ---------- ticking ----------
    // Only today's things can be ticked. A tick is only a click, so it pays nothing until a parent says yes: it
    // waits, and the parent approves it or sends it back. A parent may add something that needs no yes; it is
    // simply done, and pays nothing.
    json dayTick(const std::string &id, bool on, long step) {
        const std::string today = todayDate();
        json *it = item(id);
        if (!it || !dueOn(*it, today, today)) throw Refused{"That is not one of today's."};
        json &r = yawmi()["done"][today][id];
        if (!r.is_object()) r = {{"done", false}, {"paid", false}, {"steps", json::array()}};
        const std::string was = r.value("state", "");
        const size_t steps = (*it)["steps"].size();
        if (steps) {
            while (r["steps"].size() < steps) r["steps"].push_back(false);
            if (step >= 0 && step < (long)steps) r["steps"][step] = on;
            else for (size_t i = 0; i < steps; ++i) r["steps"][i] = on;
            bool all = true;
            for (size_t i = 0; i < steps; ++i) all = all && r["steps"][i].get<bool>();
            r["done"] = all;
        } else
            r["done"] = on;
        const bool done = r["done"], needs = it->value("approve", true);
        if ((*it)["kind"] == "task" && it->value("repeat", "").empty()) (*it)["done_on"] = done ? today : "";
        dirty = true;
        if (needs && !r.value("paid", false) && was != "approved") {
            if (done) {   // kept as it was when ticked, so that changing it later changes nothing here
                r["state"] = "waiting";
                r["title"] = (*it)["title"];
                r["kind"] = (*it)["kind"];
                r["by"] = it->value("by", "");
                r["priority"] = it->value("priority", 0);
                if (was != "waiting") log("Ticked in My day, waiting for a parent: " + (*it)["title"].get<std::string>());
            } else if (was == "waiting")
                r["state"] = "";
        }
        if (done && !needs) dayDone(today);
        return {{"done", done}, {"xp", 0}, {"coins", 0}, {"waiting", done && r.value("state", "") == "waiting"}};
    }
    // everything of a day done and agreed: once a day, and only when there was a day's worth
    void dayDone(const std::string &date) {
        int all = 0, fin = 0, agreed = 0;
        for (auto &x : yawmi()["items"]) {
            if (!dueOn(x, date, todayDate())) continue;
            ++all, fin += ticked(date, x);
            const json *r = record(date, x.value("id", ""));
            agreed += r && r->value("state", "") == "approved";
        }
        json &full = yawmi()["full"];
        if (!full.is_string()) full = "";
        if (all < 3 || fin != all || !agreed || full.get<std::string>() >= date) return;
        full = date;
        award(50, "Everything in My day");
        chest("Everything in My day", {{"s", 3}}, false);
        moment("yawmi", "Your whole day is done", "Everything in My day is ticked.", 3);
    }
    // what waits for a parent, oldest first
    json dayWaiting() {
        json out = json::array();
        for (auto &[date, list] : yawmi()["done"].items())
            for (auto &[id, r] : list.items())
                if (r.value("done", false) && r.value("state", "") == "waiting")
                    out.push_back({{"date", date}, {"id", id}, {"title", r.value("title", "")}, {"kind", r.value("kind", "task")},
                                   {"by", r.value("by", "")}});
        return out;
    }
    // The parent's answer. What a child made up themselves pays less, and only a few times a day, so that adding
    // easy ones is no way to farm coins.
    void dayReview(const std::string &date, const std::string &id, bool approve, bool quiet) {
        json &done = yawmi()["done"];
        if (!done.contains(date) || !done[date].contains(id) || done[date][id].value("state", "") != "waiting" || !done[date][id].value("done", false))
            throw Refused{"That one is not waiting for you."};
        json &r = done[date][id];
        const std::string title = r.value("title", ""), kind = r.value("kind", "task");
        dirty = true;
        if (!approve) {
            r["done"] = false;
            r["state"] = "back";
            for (auto &x : r["steps"]) x = false;
            if (json *it = item(id); it && (*it)["kind"] == "task" && it->value("repeat", "").empty()) (*it)["done_on"] = "";
            message("Your parent sent back: " + title, "notice");
            log("Parent sent back: " + title);
            return;
        }
        r["state"] = "approved";
        log("Parent approved: " + title);
        if (!quiet) message("Your parent approved: " + title, "notice");
        const bool parents = r.value("by", "") == "parent";
        int mine = 0;
        for (auto &[other, x] : done[date].items()) mine += x.value("paid", false) && x.value("by", "") != "parent";
        if (parents || mine < CHILD_PAID_A_DAY) {
            int xp = kind == "routine" ? 15 : 10, coins = kind == "task" ? 5 : kind == "routine" ? 8 : 4;
            if (parents) xp *= 2, coins *= 3;
            if (kind == "task" && r.value("priority", 0) == 2) xp *= 2, coins *= 2;
            r["paid"] = true;
            award(xp, "Done: " + title);
            chest("Done: " + title, {{"s", coins / 10}, {"b", coins % 10}}, false);
        }
        if (json *it = item(id); it && kind == "habit") {
            const int run = habitStreak(*it, todayDate());
            if (run > 0 && run % 7 == 0 && date == todayDate()) chest(std::to_string(run) + " days of " + title, {{"s", 5}}, false);
        }
        dayDone(date);
    }
    // when a new stretch of the day begins, one line about what waits in it
    void dayRemind() {
        const std::string today = todayDate();
        if (today.empty() || !appAllowed("yawmi")) return;
        json &y = yawmi();
        for (auto &b : dayBlocks(prayer::dayNumber(today))) {
            if (!b["here"].get<bool>()) continue;
            const std::string key = today + " " + b["key"].get<std::string>();
            if (y.value("told", "") == key) return;
            y["told"] = key;
            dirty = true;
            std::vector<std::string> open;
            for (auto &it : y["items"])
                if (it.value("block", "") == b["key"] && dueOn(it, today, today)) {
                    const json *r = record(today, it.value("id", ""));
                    if (!r || !r->value("done", false)) open.push_back(it.value("title", ""));
                }
            const std::string when = (b["now"].get<bool>() ? "" : "After ") + b["name"].get<std::string>() + " in My day: ";
            if (open.size() == 1) message(when + open[0], "info");
            else if (!open.empty()) message(when + std::to_string(open.size()) + " things, starting with " + open[0], "info");
            return;
        }
    }
    void yawmiPrune() {   // once a day: very old ticks and finished to-dos go
        json &y = yawmi();
        const std::string today = todayDate(), oldest = dateOf(prayer::dayNumber(today) - KEEP_DAYS),
                          month = dateOf(prayer::dayNumber(today) - 60);
        for (auto it = y["done"].begin(); it != y["done"].end();) it = it.key() < oldest ? y["done"].erase(it) : std::next(it);
        for (size_t i = 0; i < y["items"].size();) {
            const json &x = y["items"][i];
            if (x.value("kind", "") == "task" && x.value("repeat", "").empty() && !x.value("done_on", "").empty() && x.value("done_on", "") < month)
                y["items"].erase(i);
            else ++i;
        }
    }

    // ---------- what the rest of Feather has for today ----------
    // lessons, tests, goals and to-do tutorials; v already holds the study and goal views
    json autoItems(const json &v) {
        json out = json::array();
        const std::string today = todayDate();
        auto add = [&](const std::string &id, const std::string &kind, const std::string &title, const std::string &note, const std::string &app, bool done) {
            out.push_back({{"id", id}, {"kind", kind}, {"title", title}, {"note", note}, {"app", app}, {"done", done}});
        };
        static const std::vector<std::pair<std::string, std::string>> apps = {{"academic", "Academic"}, {"ilm", "Ilm"}, {"build", "Build"},
                                                                              {"english", "English"}, {"arabic", "Arabic"}, {"typing", "Typing"}};
        const json &tally = s.contains("tally") ? s["tally"] : json::object();
        for (auto &[app, name] : apps) {
            if (!v.contains("learn") || !v["learn"].contains(app) || v["learn"][app]["subjects"].empty() || !appAllowed(app)) continue;
            bool lately = false, now = false;   // only apps really in use: studied in the last two weeks
            for (long back = 0; back < 14; ++back) {
                const std::string date = dateOf(prayer::dayNumber(today) - back);
                if (tally.contains(date) && tally[date].contains(app) && tally[date][app].value("xp", 0) > 0) { lately = true; now = now || !back; }
            }
            if (lately || app == "academic") add("a-" + app, "lesson", "One lesson in " + name, "", app, now);
        }
        if (v.contains("exams")) {
            int n = 0;
            for (auto &e : v["exams"]) {
                bool sat = false;
                for (auto &r : s["results"]) sat = sat || (r.value("exam", "") == e.value("id", "") && dateOfTime(r.value("at", 0.0)) == today);
                if (sat || (e.value("best", -1) < 0 && e.value("left", 0) > 0 && !e.value("closed", false) && n < 3))
                    add("e-" + e.value("id", ""), "test", "Test: " + e.value("title", ""), e.value("subject", ""),
                        e.value("kind", "") == "deeni" ? "ilm" : e.value("kind", "") == "extra" ? "build" : "academic", sat), ++n;
            }
        }
        if (v.contains("goals"))
            for (auto &g : v["goals"])
                if (g.value("status", "") == "open") {
                    const int left = g.value("days_left", 0);
                    add("g-" + g.value("id", ""), "goal", g.value("title", ""),
                        g.value("what", "") + (left <= 0 ? ", due today" : left == 1 ? ", 1 day left" : ", " + std::to_string(left) + " days left"), "academic", false);
                }
        int checks = 0;
        for (auto &x : s["subjects"])
            for (auto &c : x["chapters"])
                for (auto &t : c["topics"])
                    if (t.contains("checks"))
                        for (auto &k : t["checks"]) {
                            const std::string kid = k.value("id", "");
                            const std::string state = s["checks"].contains(kid) ? s["checks"][kid].value("state", "") : "";
                            if (state == "approved" || state == "waiting" || checks >= 3 || closed(t.value("id", ""))) continue;
                            ++checks;
                            add("k-" + kid, "todo", k.value("title", ""), x.value("title", ""), appFolder(x["kind"]), false);
                        }
        return out;
    }
    static std::string dateOfTime(double at) {
        const time_t t = (time_t)at;
        std::tm tm{};
        localtime_r(&t, &tm);
        char out[16];
        std::strftime(out, sizeof out, "%Y-%m-%d", &tm);
        return out;
    }

    // ---------- views ----------
    json itemView(const json &it, const std::string &today) const {
        json row = it;
        const json *r = record(today, it.value("id", ""));
        row["done"] = r && r->value("done", false);
        row["waiting"] = r && r->value("done", false) && r->value("state", "") == "waiting";
        row["back"] = r && !r->value("done", false) && r->value("state", "") == "back";
        json ticks = json::array();
        for (size_t i = 0; i < it["steps"].size(); ++i) ticks.push_back(r && i < (*r)["steps"].size() && (*r)["steps"][i].get<bool>());
        row["ticks"] = ticks;
        row["late"] = it.value("kind", "") == "task" && it.value("repeat", "").empty() && !it.value("due", "").empty() && it.value("due", "") < today && !row["done"].get<bool>();
        if (it.value("kind", "") == "habit") row["streak"] = habitStreak(it, today);
        return row;
    }
    // The five stretches of the day, each from one prayer to the next. A prayer's own time can end sooner: Fajr
    // ends at sunrise. "end" and "now" are about the prayer, "here" about the stretch that things are listed under.
    json dayBlocks(long day) const {
        const json c = salahSettings();
        const prayer::Place p = placeOf(c);
        const prayer::Day d = prayer::times(day, p);
        const double now = nowSec();
        json out = json::array();
        for (int i = 0; i < prayer::COUNT; ++i) {
            std::tm tm{};
            const time_t at = (time_t)d.start[i];
            localtime_r(&at, &tm);
            const std::string name = i == prayer::DHUHR && tm.tm_wday == 5 ? "Jumu'ah" : prayer::NAMES[i];
            const double end = prayer::ends(day, i, p), next = i + 1 < prayer::COUNT ? d.start[i + 1] : prayer::times(day + 1, p).start[0];
            out.push_back({{"key", prayer::KEYS[i]}, {"name", name}, {"start", (long)d.start[i]}, {"end", (long)end}, {"now", now >= d.start[i] && now < end},
                           {"here", now >= d.start[i] && now < next}});
        }
        return out;
    }
    void yawmiView(json &v, bool parent) {
        const std::string today = todayDate();
        if (today.empty()) return;
        const long day = prayer::dayNumber(today);
        const json c = salahSettings();
        json &y = yawmi();
        json items = json::array(), habits = json::array(), tasks = json::array();
        for (auto &it : y["items"]) {
            if (dueOn(it, today, today)) items.push_back(itemView(it, today));
            if (it.value("kind", "") == "habit") {
                json row = itemView(it, today);
                json weeks = json::array();   // the last four weeks from a Monday, up to today: -1 not meant for it, 0 not done, 1 done
                for (long back = 21 + mondayFirst(day); back >= 0; --back) {
                    const std::string date = dateOf(day - back);
                    weeks.push_back(!dueOn(it, date, today) ? -1 : ticked(date, it) ? 1 : 0);
                }
                row["weeks"] = weeks;
                habits.push_back(row);
            }
            if (it.value("kind", "") == "task" && (it.value("done_on", "").empty() || it.value("done_on", "") == today)) tasks.push_back(itemView(it, today));
        }
        json out = {{"day", today}, {"blocks", dayBlocks(day)}, {"items", items}, {"auto", autoItems(v)}, {"habits", habits}, {"tasks", tasks}, {"hijri", hijriOf(day, c)}};
        out["waiting"] = dayWaiting().size();
        if (parent) {   // how the last week went
            json week = json::array();
            for (long back = 6; back >= 0; --back) {
                const std::string date = dateOf(day - back);
                int all = 0, fin = 0;
                for (auto &it : y["items"])
                    if (dueOn(it, date, today)) ++all, fin += ticked(date, it);
                week.push_back({{"date", date}, {"done", fin}, {"all", all}});
            }
            out["week"] = week;
            out["items_all"] = y["items"];
            out["review"] = dayWaiting();
        }
        v["yawmi"] = out;
    }

    // ---------- the Calendar app ----------
    // a month of days with their Hijri date and a mark for what is on them, and one day in full
    json calendarView(const std::string &month, std::string chosen, const json &v) {
        const std::string today = todayDate();
        if (!std::regex_match(month, std::regex("20\\d\\d-(0[1-9]|1[0-2])"))) throw Refused{"That month is not right."};
        const json c = salahSettings();
        const long first = prayer::dayNumber(month + "-01");
        if (chosen.size() != 10 || chosen.substr(0, 7) != month) chosen = today.substr(0, 7) == month ? today : month + "-01";
        auto eventsOn = [&](const std::string &date, const json &y) {
            json out = json::array();
            for (auto &it : y["items"])
                if (it.value("kind", "") == "task" && (dueOn(it, date, today) || (it.value("done_on", "").empty() && it.value("due", "") == date)))
                    out.push_back({{"kind", "task"}, {"title", it["title"]}, {"done", ticked(date, it)}});
            if (v.contains("goals"))
                for (auto &g : v["goals"])
                    if (g.value("due", "") == date) out.push_back({{"kind", "goal"}, {"title", g["title"]}, {"done", g.value("status", "") == "done"}});
            for (auto &r : s["results"])
                if (dateOfTime(r.value("at", 0.0)) == date) out.push_back({{"kind", "test"}, {"title", r.value("title", "Test")}, {"done", true}});
            if (v.contains("journey") && v["journey"].contains("season")) {
                const json &season = v["journey"]["season"];
                if (season.value("start", "") == date) out.push_back({{"kind", "season"}, {"title", "A new season starts"}, {"done", false}});
                if (season.value("end", "") == date) out.push_back({{"kind", "season"}, {"title", "The season ends"}, {"done", false}});
            }
            return out;
        };
        json &y = yawmi();
        json days = json::array();
        for (long d = first; d < first + 31 && dateOf(d).substr(0, 7) == month; ++d) {
            const std::string date = dateOf(d);
            json h = hijriOf(d, c), kinds = json::array();
            for (auto &e : eventsOn(date, y))
                if (!has(kinds, e["kind"].get<std::string>())) kinds.push_back(e["kind"]);
            days.push_back({{"date", date}, {"d", (int)(d - first) + 1}, {"hijri", h["day"]}, {"hijri_name", h["name"]}, {"hijri_year", h["year"]}, {"marks", kinds}});
        }
        const long at = prayer::dayNumber(chosen);
        json habits = json::array();
        for (auto &it : y["items"])
            if (it.value("kind", "") != "task" && dueOn(it, chosen, today)) habits.push_back({{"title", it["title"]}, {"done", ticked(chosen, it)}});
        return {{"month", month}, {"today", today}, {"first_weekday", mondayFirst(first)}, {"days", days},
                {"day", {{"date", chosen}, {"hijri", hijriOf(at, c)}, {"prayers", dayBlocks(at)}, {"events", eventsOn(chosen, y)}, {"habits", habits}}}};
    }
};
