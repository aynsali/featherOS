// The five prayers: what the child or a parent says about each, what that earns, and what a missed one closes.
// A parent switches it on; counting starts with the next prayer after that, so there is never a backlog on the
// first day. An answer of the child's is final. Only a parent can change it.
#pragma once
#include "prayer.hpp"
#include "review.hpp"

struct Salah : Review {
    static constexpr int PENDING_DAYS = 7, QADHA_WAIT = 300;   // seconds between Missed and the Qadha button
    double salahCarry = 0;

    // ---------- settings (every number is a parent's to change) ----------
    static json salahDefaults() {
        return {{"on", false}, {"mode", "self"}, {"since", 0.0}, {"place", "Savar, Dhaka"}, {"lat", 23.8583}, {"lng", 90.2667},
                {"fajr_angle", 18.0}, {"isha_angle", 18.0}, {"asr", 2}, {"shift", {0, 0, 0, 0, 0}},
                {"reward_xp", 50}, {"reward_coins", 20}, {"day_xp", 100}, {"day_coins", 100}, {"week_coins", 300},
                {"qadha_cost", 10}, {"false_cost", 100}, {"decay_first", 30}, {"decay_rate", 3}, {"browser", false},
                {"hijri_at_maghrib", false}, {"hijri", json::object()}};
    }
    json salahSettings() const {
        json out = salahDefaults();
        if (s.contains("salah") && s["salah"].is_object()) out.update(s["salah"]);
        return out;
    }
    static prayer::Place placeOf(const json &c) {
        prayer::Place p;
        p.lat = c.value("lat", p.lat), p.lng = c.value("lng", p.lng);
        p.fajr = c.value("fajr_angle", p.fajr), p.isha = c.value("isha_angle", p.isha);
        p.asr = c.value("asr", 2) == 1 ? 1 : 2;
        for (int i = 0; i < prayer::COUNT; ++i) p.shift[i] = c["shift"].is_array() && i < (int)c["shift"].size() ? c["shift"][i].get<int>() : 0;
        return p;
    }

    // ---------- one prayer of one day ----------
    struct When { std::string date; int which; double start, end; };
    static std::string dateOf(long day) {
        const time_t t = (time_t)(day * 86400 + 43200);
        std::tm tm{};
        gmtime_r(&t, &tm);
        char out[16];
        std::strftime(out, sizeof out, "%Y-%m-%d", &tm);
        return out;
    }
    static int whichOf(const std::string &key) {
        for (int i = 0; i < prayer::COUNT; ++i)
            if (key == prayer::KEYS[i]) return i;
        return -1;
    }
    When whenOf(const std::string &date, int which, const prayer::Place &p) const {
        const long day = prayer::dayNumber(date);
        return {date, which, prayer::times(day, p).start[which], prayer::ends(day, which, p)};
    }
    // every counted prayer that has begun, oldest first, going back a week
    std::vector<When> begun() const {
        const json c = salahSettings();
        std::vector<When> out;
        if (!c["on"].get<bool>()) return out;
        const prayer::Place p = placeOf(c);
        const long today = prayer::dayNumber(dayString(0));
        const double now = nowSec(), since = c.value("since", 0.0);
        for (long day = today - PENDING_DAYS; day <= today; ++day) {
            const prayer::Day d = prayer::times(day, p);
            for (int i = 0; i < prayer::COUNT; ++i)
                if (d.start[i] <= now && d.start[i] >= since) out.push_back({dateOf(day), i, d.start[i], prayer::ends(day, i, p)});
        }
        return out;
    }
    const json *answerOf(const std::string &date, int which) const {
        if (!s.contains("salah_days") || !s["salah_days"].contains(date)) return nullptr;
        const json &day = s["salah_days"][date];
        return day.contains(prayer::KEYS[which]) ? &day[prayer::KEYS[which]] : nullptr;
    }
    json &rowOf(const std::string &date, int which) {
        json &days = s["salah_days"];
        if (!days.is_object()) days = json::object();
        while (days.size() > 420) days.erase(days.begin());   // dates, oldest first
        return days[date][prayer::KEYS[which]];
    }
    static std::string word(const std::string &state) {
        return state == "ontime" ? "On time" : state == "qadha" ? "Qadha" : state == "missed" ? "Missed" : state == "excused" ? "Excused" : "Not answered";
    }

    // ---------- coins and XP taken: never below zero, and never a level lost ----------
    void takePoints(int n) {
        if (n <= 0) return;
        json &w = s["wallet"];
        const long value = w["g"].get<long>() * 100 + w["s"].get<long>() * 10 + w["b"].get<long>();
        if (w["b"].get<long>() >= n) w["b"] = w["b"].get<long>() - n;
        else {
            const long left = std::max(0L, value - n);
            w["g"] = left / 100, w["s"] = left % 100 / 10, w["b"] = left % 10;
        }
        auto lower = [n](json &xp) { const int now = xp.get<int>(); xp = std::max(xpAt(levelOf(now)), now - n); };
        lower(s["xp"]);
        lower(season()["xp"]);
        dirty = true;
    }

    // ---------- what an answer earns ----------
    void payPrayer(json &row, const std::string &date, int which) {
        if (row.value("paid", false)) return;
        row["paid"] = true;
        const json c = salahSettings();
        const std::string name = prayer::NAMES[which];
        award(c["reward_xp"].get<int>(), name + " prayed on time");
        const int coins = c["reward_coins"];
        if (coins > 0) chest(name + " prayed on time", {{"s", coins / 10}, {"b", coins % 10}}, false);
        payDay(date, c);
    }
    // all five of a day on time (an excused one doesn't count against it); every seventh such day in a row pays more
    bool fullDay(const std::string &date) const {
        int on = 0;
        for (int i = 0; i < prayer::COUNT; ++i) {
            const json *r = answerOf(date, i);
            if (!r) return false;
            const std::string st = r->value("state", "");
            if (st == "ontime" && r->value("review", "") != "waiting") ++on;
            else if (st != "excused") return false;
        }
        return on > 0;
    }
    void payDay(const std::string &date, const json &c) {
        json &done = s["salah_full"];
        if (!done.is_array()) done = json::array();
        if (has(done, date) || !fullDay(date)) return;
        done.push_back(date);
        while (done.size() > 420) done.erase(0);
        award(c["day_xp"].get<int>(), "All five prayers on time");
        const int coins = c["day_coins"];
        chest("All five prayers on time", {{"g", coins / 100}, {"s", coins % 100 / 10}, {"b", coins % 10}}, false);
        int run = 0;
        for (long day = prayer::dayNumber(date); run < 7 && has(done, dateOf(day)); --day) ++run;
        const int week = c["week_coins"];
        if (run == 7 && (done.size() < 8 || !has(done, dateOf(prayer::dayNumber(date) - 7))))
            chest("Seven days of all five prayers", {{"g", week / 100}, {"s", week % 100 / 10}, {"b", week % 10}}, false);
        moment("salah", "All five prayers today", "MashaAllah. A big reward is waiting in Feather.", 3);
    }

    // every answer of the child's is kept for the parent until they have seen it
    // "31 Dec", for sentences a parent reads
    static std::string shortDay(const std::string &date) {
        static const char *months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        int y = 0, m = 0, d = 0;
        if (std::sscanf(date.c_str(), "%d-%d-%d", &y, &m, &d) != 3 || m < 1 || m > 12) return date;
        return std::to_string(d) + " " + months[m - 1];
    }
    void news(const std::string &text) {
        json &list = s["salah_news"];
        if (!list.is_array()) list = json::array();
        list.push_back({{"at", (long)nowSec()}, {"text", text}});
        while (list.size() > 60) list.erase(0);
    }
    // ---------- the child's answers ----------
    void salahAnswer(const std::string &date, const std::string &key, const std::string &answer) {
        const json c = salahSettings();
        const int which = whichOf(key);
        if (!c["on"].get<bool>() || which < 0) throw Refused{"Prayers are not switched on."};
        if (c["mode"] == "full") throw Refused{"Your parent marks your prayers."};
        const double now = nowSec();
        const When *w = nullptr;
        const auto list = begun();
        for (auto &x : list)
            if (x.date == date && x.which == which) w = &x;
        if (!w) throw Refused{"That prayer is not waiting for an answer."};
        if (answerOf(date, which)) throw Refused{"That prayer is answered. Only your parent can change it."};
        const bool running = now < w->end;
        if (answer != "ontime" && (running || (answer != "qadha" && answer != "missed"))) throw Refused{"Its time is still running."};
        json &row = rowOf(date, which);
        const bool partial = c["mode"] == "partial";
        row = {{"state", answer}, {"at", (long)now}, {"by", "child"}, {"late", !running},
               {"review", partial || (!running && answer == "ontime") ? "waiting" : ""}};
        const std::string name = prayer::NAMES[which];
        const std::string said = name + " (" + shortDay(date) + "): your child chose " + word(answer) + (running ? "" : ", after its time");
        log(said);
        news(said);
        if (answer == "ontime" && !partial) payPrayer(row, date, which);
        if (answer == "qadha") takePoints(c["qadha_cost"]);
        if (answer == "missed") missed(row, name);
        salahBlocks();
        dirty = true;
    }
    void missed(json &row, const std::string &name) {
        row["missed_at"] = (long)nowSec();
        takePoints(salahSettings()["decay_first"]);
        message(name + " is missed. Build and games are closed until you pray it as qadha. Coins and XP go down while you use the computer.", "info");
    }
    void salahQadha(const std::string &date, const std::string &key) {
        const int which = whichOf(key);
        const json *r = which < 0 ? nullptr : answerOf(date, which);
        if (!r || r->value("state", "") != "missed") throw Refused{"That prayer is not marked as missed."};
        if (salahSettings()["mode"] == "full") throw Refused{"Your parent marks your prayers."};
        const double wait = r->value("missed_at", 0.0) + (testMode() ? 2 : QADHA_WAIT) - nowSec();
        if (wait > 0) throw Refused{"Pray first. Qadha opens in " + std::to_string((int)std::ceil(wait / 60)) + " min."};
        json &row = rowOf(date, which);
        row["state"] = "qadha", row["was"] = "missed", row["at"] = (long)nowSec();
        if (salahSettings()["mode"] == "partial") row["review"] = "waiting";
        log(std::string(prayer::NAMES[which]) + " (" + shortDay(date) + "): your child prayed it as qadha");
        news(std::string(prayer::NAMES[which]) + " (" + shortDay(date) + "): your child prayed it as qadha");
        salahBlocks();
        dirty = true;
    }

    // ---------- the parent's word ----------
    void salahSet(const std::string &date, const std::string &key, const std::string &state) {
        const json c = salahSettings();
        const int which = whichOf(key);
        if (which < 0 || date.size() != 10 || (state != "ontime" && state != "qadha" && state != "missed" && state != "excused"))
            throw Refused{"Choose a prayer and what happened."};
        const long day = prayer::dayNumber(date), today = prayer::dayNumber(dayString(0));
        if (dateOf(day) != date || day < today - 400 || day > today) throw Refused{"That date cannot be changed."};
        if (whenOf(date, which, placeOf(c)).start > nowSec()) throw Refused{"Its time has not come."};
        auto rank = [](const std::string &st) { return st == "ontime" ? 2 : st == "qadha" ? 1 : 0; };
        json &row = rowOf(date, which);
        const std::string before = row.is_object() ? row.value("state", "") : "";
        const bool childSaid = row.is_object() && row.value("by", "") == "child" && !row.value("fined", false);
        const std::string name = prayer::NAMES[which];
        if (!row.is_object()) row = json::object();
        // a child's answer that was better than the truth costs; an honest correction the other way does not
        if (childSaid && state != "excused" && rank(state) < rank(before)) {
            takePoints(c["false_cost"]);
            row["fined"] = true;
            message("Your parent changed " + name + " to " + word(state) + ". That costs " + std::to_string(c["false_cost"].get<int>()) + " coins.", "info");
        }
        row["state"] = state, row["at"] = (long)nowSec(), row["by"] = "parent", row["review"] = "";
        log("Parent set " + name + " (" + shortDay(date) + ") to " + word(state));
        if (state == "ontime") {
            payPrayer(row, date, which);
            if (c["mode"] == "full" || before != "ontime")
                moment("salah", "MashaAllah, you have prayed " + name + ".", "Your parent marked it. Your reward is in Feather.", 3);
        }
        if (state == "missed" && before != "missed") missed(row, name);
        if (state == "excused") payDay(date, c);
        salahBlocks();
        dirty = true;
    }
    void salahApprove(const std::string &date, const std::string &key) {
        const int which = whichOf(key);
        if (which < 0 || !answerOf(date, which)) throw Refused{"That answer is gone."};
        json &row = rowOf(date, which);
        row["review"] = "";
        if (row.value("state", "") == "ontime") payPrayer(row, date, which);
        log(std::string("Parent agreed: ") + prayer::NAMES[which] + " (" + shortDay(date) + "), " + word(row.value("state", "")));
        dirty = true;
    }

    // ---------- what a missed prayer closes ----------
    struct Open { std::string date; int which; };
    std::vector<Open> missedNow() const {
        std::vector<Open> out;
        if (!s.contains("salah_days") || !salahSettings()["on"].get<bool>()) return out;
        for (auto &[date, day] : s["salah_days"].items())
            for (int i = 0; i < prayer::COUNT; ++i)
                if (day.contains(prayer::KEYS[i]) && day[prayer::KEYS[i]].value("state", "") == "missed") out.push_back({date, i});
        return out;
    }
    void block(const std::string &id, const std::string &what, const std::string &reason, long until) {
        for (auto &b : s["blocks"])
            if (b.value("id", "") == id) {
                if (b.value("reason", "") != reason) b["reason"] = reason, dirty = true;
                return;
            }
        s["blocks"].push_back({{"id", id}, {"what", what}, {"reason", reason}, {"since", (long)nowSec()}, {"until", until}, {"by", "prayer"}});
        dirty = true;
    }
    static std::vector<std::string> closedBy(const json &c) {
        std::vector<std::string> out = {"group:build", "group:play"};
        if (c["browser"].get<bool>()) out.push_back("app:browser");
        return out;
    }
    void salahBlocks() {
        const json c = salahSettings();
        const auto targets = closedBy(c);
        std::map<std::string, std::string> names;   // what is closed, and the prayers that close it
        for (auto &m : missedNow()) {
            const json *r = answerOf(m.date, m.which);
            const json lifted = r->value("lifted", json::array());
            for (auto &t : targets)
                if (!has(lifted, t)) names[t] += (names[t].empty() ? "" : ", ") + std::string(prayer::NAMES[m.which]);
        }
        for (size_t i = 0; i < s["blocks"].size();) {
            const std::string id = s["blocks"][i].value("id", "");
            if (id.rfind("salah-missed-", 0) == 0 && !names.count(id.substr(13))) s["blocks"].erase(i), dirty = true;
            else ++i;
        }
        for (auto &[t, which] : names) block("salah-missed-" + t, t, "Missed prayer: " + which + ". Pray it as qadha, then choose Qadha", 0);
    }
    // a parent lifted a block that a missed prayer made: it stays lifted
    void salahLifted(const std::string &id) {
        if (id.rfind("salah-missed-", 0) != 0) return;
        for (auto &m : missedNow()) {
            json &lifted = rowOf(m.date, m.which)["lifted"];
            if (!lifted.is_array()) lifted = json::array();
            lifted.push_back(id.substr(13));
        }
    }
    // onScreen: seconds the desktop was in use since the last call (none while locked, on a break or asleep)
    void salahTick(double onScreen) {
        const json c = salahSettings();
        if (!c["on"].get<bool>()) return;
        const prayer::Place p = placeOf(c);
        const double now = nowSec();
        // still missed when the next day's Fajr began: build and games close for a whole day
        for (auto &m : missedNow()) {
            json &row = rowOf(m.date, m.which);
            if (row.value("left", false) || now < prayer::times(prayer::dayNumber(m.date) + 1, p).start[prayer::FAJR]) continue;
            row["left"] = true;
            const std::string reason = std::string(prayer::NAMES[m.which]) + " of " + shortDay(m.date) + " was left unprayed. Only your parent can lift this sooner";
            for (auto &t : closedBy(c)) {
                bool running = false;   // one day's block at a time
                for (auto &b : s["blocks"]) running = running || (b.value("id", "").rfind("salah-left", 0) == 0 && b.value("what", "") == t && b.value("until", 0.0) > now);
                if (!running) block("salah-left-" + t + "-" + m.date, t, reason, (long)now + 86400);
            }
            log("A prayer was left from " + m.date + ": build and games are closed for 24 hours");
        }
        salahBlocks();
        if (onScreen > 0 && !missedNow().empty()) {
            salahCarry += onScreen;
            const double minute = testMode() ? 2 : 60;
            while (salahCarry >= minute) salahCarry -= minute, takePoints(c["decay_rate"]);
        } else if (missedNow().empty())
            salahCarry = 0;
    }

    // ---------- what the screens and the dashboard are told ----------
    json hijriOf(long day, const json &c) const {
        const json &shift = c["hijri"];
        const auto h = prayer::hijri(day, [&](int y, int m) { return shift.value(std::to_string(y) + "-" + std::to_string(m), 0); });
        return {{"day", h.day}, {"month", h.month}, {"name", h.month ? prayer::MONTHS[h.month - 1] : ""}, {"year", h.year}, {"length", h.length}};
    }
    json rowView(const When &w, double now) const {
        const json *r = answerOf(w.date, w.which);
        json out = {{"date", w.date}, {"key", prayer::KEYS[w.which]}, {"name", prayer::NAMES[w.which]}, {"start", (long)w.start}, {"end", (long)w.end},
                    {"state", r ? r->value("state", "") : ""}, {"running", now >= w.start && now < w.end}};
        if (r) {
            out["by"] = r->value("by", ""), out["review"] = r->value("review", ""), out["late"] = r->value("late", false);
            if (r->value("state", "") == "missed") out["qadha_at"] = (long)(r->value("missed_at", 0.0) + (testMode() ? 2 : QADHA_WAIT));
        }
        std::tm tm{};
        const time_t at = (time_t)prayer::dayNumber(w.date) * 86400 + 43200;
        gmtime_r(&at, &tm);
        if (w.which == prayer::DHUHR && tm.tm_wday == 5) out["name"] = "Jumu'ah";
        return out;
    }
    void salahView(json &v, bool parent) {
        const json c = salahSettings();
        const prayer::Place p = placeOf(c);
        const double now = nowSec();
        const long today = prayer::dayNumber(dayString(0));
        const prayer::Day d = prayer::times(today, p);
        json out = {{"on", c["on"]}, {"mode", c["mode"]}, {"place", c["place"]}, {"sunrise", (long)d.sunrise},
                    {"hijri", hijriOf(today + (c["hijri_at_maghrib"].get<bool>() && now >= d.start[prayer::MAGHRIB] ? 1 : 0), c)}};
        json day = json::array(), ask = json::array(), open = json::array();
        for (int i = 0; i < prayer::COUNT; ++i) day.push_back(rowView({dayString(0), i, d.start[i], prayer::ends(today, i, p)}, now));
        out["today"] = day;
        // what the popup asks: every ended prayer with no answer, then the one running now if it is not ticked
        for (auto &w : begun())
            if (!answerOf(w.date, w.which)) ask.push_back(rowView(w, now));
        out["ask"] = c["mode"] == "full" ? json::array() : ask;
        out["waiting"] = c["mode"] == "full" ? ask.size() : 0;
        for (auto &m : missedNow()) open.push_back(rowView(whenOf(m.date, m.which, p), now));
        out["missed"] = open;
        if (parent) {
            out["settings"] = c;
            json history = json::array(), review = json::array();
            for (long back = 0; back < 31; ++back) {
                const std::string date = dateOf(today - back);
                json rows = json::array();
                for (int i = 0; i < prayer::COUNT; ++i) {
                    const When w = whenOf(date, i, p);
                    if (w.start > now || (!answerOf(date, i) && (!c["on"].get<bool>() || w.start < c.value("since", 0.0)))) continue;
                    rows.push_back(rowView(w, now));
                    if (rows.back().value("review", "") == "waiting" || (c["mode"] == "full" && !answerOf(date, i))) review.push_back(rows.back());
                }
                if (!rows.empty()) history.push_back({{"date", date}, {"rows", rows}});
            }
            out["history"] = history;
            out["news"] = s.contains("salah_news") ? s["salah_news"] : json::array();
            out["review"] = review;
        }
        v["salah"] = out;
    }

    // ---------- the parent's settings ----------
    void salahSave(const json &a) {
        json c = salahSettings();
        const bool was = c["on"].get<bool>();
        for (auto &[k, v] : a.items()) {
            if ((k == "on" || k == "browser" || k == "hijri_at_maghrib") && v.is_boolean()) c[k] = v;
            else if (k == "mode" && (v == "self" || v == "partial" || v == "full")) c[k] = v;
            else if (k == "place" && v.is_string()) c[k] = v.get<std::string>().substr(0, 60);
            else if ((k == "lat" || k == "lng") && v.is_number()) c[k] = std::max(k == "lat" ? -60.0 : -180.0, std::min(k == "lat" ? 60.0 : 180.0, v.get<double>()));
            else if ((k == "fajr_angle" || k == "isha_angle") && v.is_number()) c[k] = std::max(10.0, std::min(22.0, v.get<double>()));
            else if (k == "asr" && v.is_number()) c[k] = v.get<int>() == 1 ? 1 : 2;
            else if (k == "shift" && v.is_array() && v.size() == prayer::COUNT) {
                for (int i = 0; i < prayer::COUNT; ++i) c["shift"][i] = v[i].is_number() ? std::max(-30, std::min(30, v[i].get<int>())) : 0;
            } else if ((k == "reward_xp" || k == "reward_coins" || k == "day_xp" || k == "day_coins" || k == "week_coins" || k == "qadha_cost" ||
                        k == "false_cost" || k == "decay_first" || k == "decay_rate") && v.is_number())
                c[k] = std::max(0, std::min(2000, v.get<int>()));
        }
        if (a.contains("hijri_month") && a.contains("hijri_shift") && a["hijri_month"].is_string() && a["hijri_shift"].is_number()) {
            const std::string m = a["hijri_month"].get<std::string>().substr(0, 8);
            const int by = std::max(-2, std::min(2, a["hijri_shift"].get<int>()));
            if (by) c["hijri"][m] = by; else c["hijri"].erase(m);
        }
        if (c["on"].get<bool>() && !was) c["since"] = nowSec();
        s["salah"] = c;
        if (!c["on"].get<bool>())   // switched off: nothing a prayer closed stays closed
            for (size_t i = 0; i < s["blocks"].size();)
                if (s["blocks"][i].value("by", "") == "prayer") s["blocks"].erase(i);
                else ++i;
        log(std::string("Parent changed the prayer settings: ") + (c["on"].get<bool>() ? "on" : "off"));
        dirty = true;
    }
};
