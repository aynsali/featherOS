// The long game: named ranks, three-month seasons, the 2x boost for real study, the growth curve and the profile.
// Every number is in this file, and the ones a parent may change are listed in journeyDefaults().
//
// Study time here is only time spent doing something: a class that is playing, an answer being worked out, a note
// being read. A window left open counts for nothing, so there is nothing to gain by leaving the laptop on.
#pragma once
#include "quests.hpp"

struct Journey : Quests {
    static constexpr int SEASON_MONTHS = 3, WARN_DAYS = 14, DEFAULT_STEPS = 90, LEVELS_PER_RANK = 2;
    static constexpr int GROWTH_STEP = 10, GROWTH_HOUR = 10, GROWTH_FLOOR = 60;  // points; a week is compared with the child's own
    static constexpr double ANSWER_CAP = 60, DRILL_CAP = 90, READING_CAP = 600;  // the most one act can count, in seconds

    static json journeyDefaults() {
        return {{"boost", true}, {"boost_first", 15}, {"boost_step", 5}, {"boost_minutes", 10}, {"boost_per_day", 3},
                {"deduct", 20}, {"bonus_over", 10}, {"league", true}, {"week_target", 0}, {"growth_rewards", true}, {"growth_hours", 3},
                {"token_approval", false}, {"token_days", 30}, {"saved_pass_percent", 80}};
    }
    json journeySettings() const {
        json out = journeyDefaults();
        if (s.contains("journey") && s["journey"].is_object()) out.update(s["journey"]);
        return out;
    }
    int jint(const char *key) const { return journeySettings()[key].get<int>(); }
    bool jon(const char *key) const { return journeySettings()[key].get<bool>(); }

    // ---------- ranks: a name for every two levels, and it goes on after the last name ----------
    static const std::vector<std::string> &rankNames() {
        static const std::vector<std::string> names = {
            "Hatchling", "Nestling", "Fledgling", "Wingling", "Hopper", "Flutterer", "Glider", "Drifter", "Breeze Rider",
            "Treetop Scout", "Cloud Peeker", "Wind Reader", "Updraft Rider", "Sky Explorer", "Swift Wing", "Storm Chaser",
            "Cloud Walker", "Thermal Master", "Horizon Seeker", "Mountain Flyer", "Sky Scholar", "Jet Stream", "High Flyer",
            "Sun Chaser", "Moon Rider", "Star Glider", "Comet Tail", "Aurora Wing", "Nova Feather", "Galaxy Soarer", "Sky Sage",
            "Zenith Keeper", "Golden Plume", "Celestial Wing", "Legend of the Sky", "Eternal Feather"};
        return names;
    }
    static int rankOfLevel(int level) { return std::max(0, level - 1) / LEVELS_PER_RANK; }
    static std::string rankTitle(int i) {
        const int n = (int)rankNames().size();
        return i < n ? rankNames()[std::max(0, i)] : rankNames()[n - 1] + " " + std::to_string(i - n + 2);
    }

    // ---------- the season ----------
    static std::string monthsLater(const std::string &date, int months) {
        std::tm t{};
        t.tm_year = std::stoi(date.substr(0, 4)) - 1900;
        t.tm_mon = std::stoi(date.substr(5, 2)) - 1 + months;
        t.tm_mday = std::min(28, std::stoi(date.substr(8, 2)));
        t.tm_hour = 12;
        std::mktime(&t);
        char out[16];
        std::strftime(out, sizeof out, "%Y-%m-%d", &t);
        return out;
    }
    static int daysBetween(const std::string &from, const std::string &to) {
        auto at = [](const std::string &d) {
            std::tm t{};
            t.tm_year = std::stoi(d.substr(0, 4)) - 1900;
            t.tm_mon = std::stoi(d.substr(5, 2)) - 1;
            t.tm_mday = std::stoi(d.substr(8, 2));
            t.tm_hour = 12;
            return std::mktime(&t);
        };
        return (int)std::lround(std::difftime(at(to), at(from)) / 86400.0);
    }
    json &season() {
        json &sea = s["season"];
        // the first season takes over the XP and level the child already has
        if (!sea.is_object())
            sea = {{"n", 1}, {"start", todayDate()}, {"end", monthsLater(todayDate(), SEASON_MONTHS)}, {"xp", s["xp"]},
                   {"goal", {{"kind", "steps"}, {"count", DEFAULT_STEPS}, {"set", false}}}, {"history", json::array()},
                   {"warned", false}, {"recap", nullptr}};
        return sea;
    }
    int seasonLevel() { return levelOf(season()["xp"].get<int>()); }

    // every finishable step of the curriculums and built-in paths, as the learning screens list them
    static std::vector<std::string> stepKeys(const json &learn, const std::string &subject) {
        std::vector<std::string> out;
        for (auto &app : learn)
            for (auto &x : app.value("subjects", json::array())) {
                if (!subject.empty() && x["id"] != subject) continue;
                if (x.contains("builtin")) {   // a curriculum is measured in chapters
                    for (auto &c : x["chapters"]) out.push_back("m:" + c["id"].get<std::string>());
                    continue;
                }
                for (auto &c : x["chapters"])
                    for (auto &t : c["topics"]) {
                        const std::string id = t["id"];
                        if (t.contains("practice") && t["practice"].is_object()) out.push_back("p:" + id);
                        if (t.contains("video") && t["video"].is_object()) out.push_back("c:" + id);
                        if (t.contains("note") && t["note"].is_object()) out.push_back("n:" + id);
                        if (t.contains("checks"))
                            for (auto &k : t["checks"]) out.push_back("k:" + k["id"].get<std::string>());
                    }
            }
        return out;
    }
    static bool isStep(const std::string &key) { return key.size() > 2 && key[1] == ':' && std::string("pcnkm").find(key[0]) != std::string::npos; }
    // how far this season's goal is: steps done, steps needed
    std::pair<int, int> seasonProgress(const json &learn) {
        const json &sea = season();
        const std::string start = sea["start"];
        const json &goal = sea["goal"];
        const bool percent = goal.value("kind", "") == "percent";
        const std::vector<std::string> keys = stepKeys(learn, percent ? goal.value("subject", "") : "");
        const std::set<std::string> scope(keys.begin(), keys.end());
        int done = 0, before = 0, left = 0;
        for (auto &k : keys) left += !s["credit"].contains(k);
        for (auto &[key, row] : s["credit"].items()) {
            if (!isStep(key) || (percent && !scope.count(key))) continue;
            if (!percent && row.value("tut", false)) continue;   // its tutorials are counted themselves
            (row.value("day", "") >= start ? done : before)++;
        }
        int need = std::max(1, goal.value("count", DEFAULT_STEPS));
        if (percent) need = std::max(1, (int)std::ceil(keys.size() * goal.value("percent", 100) / 100.0) - before);
        // with nothing new left to finish, going over old steps until they are gold counts instead
        if (!keys.empty() && !left)
            for (auto &[key, row] : s["revised"].items())
                done += scope.count(key) && row.value("n", 0) >= GOLD && row.value("day", "") >= start;
        return {done, need};
    }
    // Next season starts at: level reached x (share of the goal done, minus the parent's deduction). Never below 1.
    static int nextStartLevel(int level, int percent, int deduct) {
        const int keep = std::max(0, std::min(100, percent) - deduct);
        return std::max(1, level * keep / 100);
    }
    void rollSeason() {
        json &sea = season();
        const std::string today = todayDate(), end = sea["end"];
        if (today.empty()) return;
        if (today < end) {   // the date only moves forward, so setting the clock back changes nothing
            if (!sea["warned"].get<bool>() && daysBetween(today, end) <= WARN_DAYS) {
                sea["warned"] = true;
                message("The season ends in " + std::to_string(daysBetween(today, end)) + " days. Finish your goal to keep your level.", "warn");
                dirty = true;
            }
            return;
        }
        const auto [done, need] = seasonProgress(studyApps());
        const int percent = done * 100 / need, level = seasonLevel(), next = nextStartLevel(level, percent, jint("deduct"));
        const bool ultimate = percent >= 100 + jint("bonus_over");
        json entry = {{"n", sea["n"]}, {"start", sea["start"]}, {"end", end}, {"level", level}, {"rank", rankTitle(rankOfLevel(level))},
                      {"percent", percent}, {"ultimate", ultimate}, {"next", next}};
        prepend(sea["history"], entry, 40);
        moment("season", "Season " + std::to_string(entry["n"].get<int>()) + " is over",
               "You reached level " + std::to_string(level) + " with " + std::to_string(percent) + "% of your goal. The new season starts at level " + std::to_string(next) + ".", 3, rankOfLevel(level));
        if (ultimate) moment("ultimate", "Ultimate season!", "You went past your goal by " + std::to_string(percent - 100) + "%. The Ultimate Crown is yours.", 3);
        if (percent >= 100) tierChest("gem", "You finished season " + std::to_string(sea["n"].get<int>()) + "'s goal");
        sea["n"] = sea["n"].get<int>() + 1;
        sea["start"] = today;
        sea["end"] = monthsLater(today, SEASON_MONTHS);
        sea["xp"] = xpAt(next);
        sea["goal"]["set"] = false;   // the parent is asked for the new season's goal; the old one holds until then
        sea["warned"] = false;
        sea["recap"] = entry;
        if (s["rank"].is_object()) s["rank"]["tier"] = 0;
        if (ultimate) message("Ultimate season! You went past your goal by " + std::to_string(percent - 100) + "%.", "reward");
        log("Season " + std::to_string(entry["n"].get<int>()) + " ended: level " + std::to_string(level) + ", " + std::to_string(percent) + "% of the goal. Level " + std::to_string(next) + " to start.");
        dirty = true;
    }

    // level-up coins and new ranks belong to the season's level
    void gained(int before, int after) override {
        json &sea = season();
        const int was = sea["xp"], now = was + (after - before);
        sea["xp"] = now;
        for (int lv = levelOf(was) + 1; lv <= levelOf(now); ++lv) s["ready"].push_back({{"why", "Level " + std::to_string(lv) + " reached"}, {"c", levelCoins(lv)}});
        if (levelOf(now) > levelOf(was)) moment("level", "Level " + std::to_string(levelOf(now)), "Your coins for it are waiting in Feather.", 2, levelOf(now));
        bestRank(rankOfLevel(levelOf(now)));
    }
    // a rank reached for the first time ever pays once, and unlocks what goes with it
    void bestRank(int rank) {
        json &best = s["best_rank"];
        if (!best.is_number()) best = rankOfLevel(levelOf(s["xp"]));
        if (rank <= best.get<int>()) return;
        best = rank;
        chest("New rank: " + rankTitle(rank), rank % 6 == 5 ? json{{"g", 2}} : json{{"s", 3}}, false);
        message("You are now a " + rankTitle(rank) + ".", "reward");
        moment("rank", "You are a " + rankTitle(rank), "A new rank. Its coins are in Feather.", 3, rank);
    }
    // cards, frames and pictures that have just opened; what was open before this was added is taken as seen
    void unlockCheck() {
        json &had = s["wear_seen"];
        const bool first = !had.is_array();
        if (first) had = json::array();
        for (auto &[what, list] : std::initializer_list<std::pair<const char *, const std::vector<Wear> *>>{{"profile card", &cards()}, {"frame", &frames()}, {"picture", &avatars()}})
            for (auto &w : *list) {
                const std::string key = std::string(what) + ":" + w.id;
                if (!wearable(w) || has(had, key)) continue;
                had.push_back(key);
                dirty = true;
                if (!first && w.how[0] && !(s.contains("gifted_wear") && has(s["gifted_wear"], w.id))) moment("unlock", std::string("New ") + what + ": " + w.name, std::string(w.how) + ". It is yours now.", 2);
            }
    }

    // ---------- the 2x boost ----------
    json &boost() {
        json &b = s["boost"];
        if (!b.is_object()) b = {{"day", todayDate()}, {"progress", 0.0}, {"given", 0}, {"left", 0.0}};
        if (todayDate() > b["day"].get<std::string>()) b = {{"day", todayDate()}, {"progress", 0.0}, {"given", 0}, {"left", 0.0}};
        return b;
    }
    bool boosting() const override { return s.contains("boost") && s["boost"].is_object() && s["boost"].value("left", 0.0) > 0; }
    int boostNeed() { return 60 * (jint("boost_first") + jint("boost_step") * boost()["given"].get<int>()); }
    void active(double seconds, const std::string &) override {
        if (!(seconds > 0) || todayDate().empty()) return;
        json &days = s["study_time"];
        if (!days.is_object()) days = json::object();
        days[todayDate()] = days.value(todayDate(), 0.0) + seconds;
        while (days.size() > 400) days.erase(days.begin());
        dirty = true;
        json &b = boost();
        if (!jon("boost") || b["left"].get<double>() > 0 || b["given"].get<int>() >= jint("boost_per_day")) return;
        b["progress"] = b["progress"].get<double>() + seconds;
        if (b["progress"].get<double>() < boostNeed()) return;
        b["progress"] = 0.0;
        b["given"] = b["given"].get<int>() + 1;
        b["left"] = 60.0 * jint("boost_minutes");
        message("2x boost: double XP and coins for " + std::to_string(jint("boost_minutes")) + " minutes of study.", "reward");
        moment("boost", "Double XP and coins!", "It counts down while you use the computer.", 1);
    }
    // the countdown runs only while the computer is in use, and never from the clock on the wall
    void boostTick(double seconds) {
        if (!boosting()) return;
        json &b = boost();
        b["left"] = std::max(0.0, b["left"].get<double>() - seconds);
        dirty = true;
    }

    // ---------- the growth curve: finished steps first, then hours, up to a daily amount ----------
    std::map<std::string, int> stepsByDay() const {
        std::map<std::string, int> out;
        for (auto &[key, row] : s["credit"].items())
            if (isStep(key) && !row.value("tut", false)) ++out[row.value("day", "")];
        return out;
    }
    double studySeconds(const std::string &day) const { return s.contains("study_time") ? s["study_time"].value(day, 0.0) : 0.0; }
    int growthOf(const std::map<std::string, int> &steps, const std::string &day) const {
        const auto it = steps.find(day);
        const double hours = std::min(studySeconds(day) / 3600.0, (double)jint("growth_hours"));
        return (it == steps.end() ? 0 : it->second) * GROWTH_STEP + (int)(hours * GROWTH_HOUR);
    }
    // a week so far, day by day, Monday first
    json weekCurve(const std::map<std::string, int> &steps, int back) const {
        json out = json::array();
        const int monday = sinceMonday() + 7 * back;
        int sum = 0;
        for (int i = 0; i < 7 && monday - i >= 0; ++i) out.push_back(sum += growthOf(steps, dayString(monday - i)));
        return out;
    }
    // what an ordinary week looks like for this child: the four before this one that had any study in them
    int growthBaseline(const std::map<std::string, int> &steps) const {
        int total = 0, n = 0;
        for (int back = 1; back <= 4; ++back) {
            const json w = weekCurve(steps, back);
            if (!w.empty() && w.back().get<int>() > 0) total += w.back().get<int>(), ++n;
        }
        return std::max(GROWTH_FLOOR, n ? total / n : 0);
    }
    struct Tier { const char *name; int percent; json coins; };
    static const std::vector<Tier> &growthTiers() {
        static const std::vector<Tier> t = {{"Rising", 100, {{"s", 3}}}, {"Soaring", 125, {{"s", 6}}}, {"Peak", 150, {{"g", 2}}}};
        return t;
    }
    void growthPay() {
        if (!jon("growth_rewards")) return;
        const auto steps = stepsByDay();
        const json week = weekCurve(steps, 0);
        const int score = week.empty() ? 0 : week.back().get<int>(), base = growthBaseline(steps);
        for (auto &t : growthTiers()) {
            const std::string key = periodKey("weekly") + "/growth-" + t.name;
            if (score < base * t.percent / 100 || paid(key)) continue;
            markPaid(key);   // paid as soon as it is reached, so a bad day later takes nothing back
            chest(std::string("Growth: ") + t.name, t.coins, false);
            message(std::string("Your growth curve reached ") + t.name + " this week.", "reward");
        }
    }

    void settle() override {
        if (settling || (testMode() && envOr("FEATHER_BOARD", "1") == "0")) return;
        Quests::settle();
        settling = true;
        unlockCheck();
        rollSeason();
        growthPay();
        settling = false;
    }

    // ---------- what the profile can wear ----------
    struct Wear { const char *id, *name, *how; int rank, league; bool ultimate; };
    static const std::vector<Wear> &cards() {
        static const std::vector<Wear> w = {
            {"dawn", "Dawn", "Yours from the start", 0, 0, false}, {"meadow", "Meadow", "Reach Nestling", 1, 0, false},
            {"river", "River", "Reach Wingling", 3, 0, false}, {"canopy", "Canopy", "Reach Flutterer", 5, 0, false},
            {"dusk", "Dusk", "Reach Glider", 6, 0, false}, {"storm", "Storm", "Reach Treetop Scout", 9, 0, false},
            {"aurora", "Aurora", "Reach Updraft Rider", 12, 0, false}, {"summit", "Summit", "Reach Storm Chaser", 15, 0, false},
            {"nebula", "Nebula", "Reach Horizon Seeker", 18, 0, false}, {"comet", "Comet", "Reach High Flyer", 22, 0, false},
            {"sunforge", "Sunforge", "Reach Star Glider", 25, 0, false}, {"wings", "League Wings", "Reach the Kingfisher league", 0, 7, false},
            {"ember", "Ember", "Reach the Falcon league", 0, 17, false}, {"crown", "Ultimate Crown", "Pass a season goal by the bonus", 0, 0, true}};
        return w;
    }
    static const std::vector<Wear> &frames() {
        static const std::vector<Wear> w = {
            {"plain", "Plain", "Yours from the start", 0, 0, false}, {"twig", "Twig", "Reach Fledgling", 2, 0, false},
            {"ring", "Sky ring", "Reach Hopper", 4, 0, false}, {"leaf", "Leaves", "Reach the Swift league", 0, 5, false},
            {"laurel", "Laurel", "Reach Breeze Rider", 8, 0, false}, {"wing", "Wings", "Reach Sky Explorer", 13, 0, false},
            {"halo", "Halo", "Reach Mountain Flyer", 19, 0, false}, {"gold", "Gold", "Reach the Kite league", 0, 13, false},
            {"crown", "Ultimate", "Pass a season goal by the bonus", 0, 0, true}};
        return w;
    }
    static const std::vector<Wear> &avatars() {
        static const std::vector<Wear> w = {
            {"robin", "Robin", "", 0, 0, false}, {"owl", "Owl", "", 0, 0, false}, {"penguin", "Penguin", "", 0, 0, false},
            {"parrot", "Parrot", "", 0, 0, false}, {"duck", "Duck", "", 0, 0, false}, {"toucan", "Toucan", "", 0, 0, false},
            {"flamingo", "Flamingo", "Reach Wingling", 3, 0, false}, {"peacock", "Peacock", "Reach Drifter", 7, 0, false},
            {"eagle", "Eagle", "Reach Cloud Walker", 16, 0, false}, {"phoenix", "Phoenix", "Reach Galaxy Soarer", 29, 0, false}};
        return w;
    }
    bool everUltimate() {
        for (auto &e : season()["history"]) if (e.value("ultimate", false)) return true;
        return false;
    }
    int bestLeague() const { return std::max(s.value("best_league", 0), s.contains("rank") && s["rank"].is_object() ? s["rank"].value("tier", 0) : 0); }
    bool wearable(const Wear &w) {
        const int rank = s["best_rank"].is_number() ? s["best_rank"].get<int>() : rankOfLevel(seasonLevel());
        if (s.contains("gifted_wear") && has(s["gifted_wear"], w.id)) return true;
        return w.ultimate ? everUltimate() : rank >= w.rank && bestLeague() >= w.league;
    }
    json wearList(const std::vector<Wear> &list) {
        json out = json::array();
        for (auto &w : list) out.push_back({{"id", w.id}, {"name", w.name}, {"how", w.how}, {"open", wearable(w)}});
        return out;
    }
    json profile() {
        json p = {{"card", "dawn"}, {"frame", "plain"}, {"avatar", "robin"}};
        if (s.contains("profile") && s["profile"].is_object()) p.update(s["profile"]);
        return p;
    }
    json profileSave(const json &a) {
        json p = profile();
        for (auto &[key, list] : std::initializer_list<std::pair<const char *, const std::vector<Wear> *>>{{"card", &cards()}, {"frame", &frames()}, {"avatar", &avatars()}}) {
            if (!a.contains(key) || !a[key].is_string()) continue;
            const Wear *found = nullptr;
            for (auto &w : *list) if (a[key] == w.id) found = &w;
            if (!found) throw Refused{"That is not one of the choices."};
            if (!wearable(*found)) throw Refused{found->how};
            p[key] = found->id;
        }
        s["profile"] = p;
        save(true);
        return p;
    }
    // Only what may be shown before anyone has logged in.
    json publicCard() {
        const json p = profile();
        const int level = seasonLevel(), tier = s["rank"].is_object() ? s["rank"].value("tier", 0) : 0;
        return {{"wall", s["wall"]}, {"level", level}, {"rank", rankTitle(rankOfLevel(level))}, {"art", rankOfLevel(level)}, {"card", p["card"]}, {"frame", p["frame"]},
                {"avatar", p["avatar"]}, {"league", jon("league") ? rankName(tier) : ""}, {"streak", s["streak"].value("count", 0)}};
    }

    // ---------- the history the child can read ----------
    void ledgerAdd(const std::string &what, int xp, const json &coins) override {
        json row = {{"at", (long)nowSec()}, {"what", what}};
        if (xp) row["xp"] = xp;
        if (coins.is_object()) row["coins"] = coins;
        if (!s["ledger"].is_array()) s["ledger"] = json::array();
        prepend(s["ledger"], row, 300);
    }

    // ---------- tokens: screen minutes and game passes, bought with coins or given by a parent ----------
    static constexpr int TOKENS_HELD = 12;
    static const json &marketDefaults() {
        static const json m = json::array({
            {{"id", "screen15"}, {"kind", "screen"}, {"minutes", 15}, {"cost", {{"g", 3}}}, {"on", true}},
            {{"id", "screen20"}, {"kind", "screen"}, {"minutes", 20}, {"cost", {{"g", 4}}}, {"on", true}},
            {{"id", "screen30"}, {"kind", "screen"}, {"minutes", 30}, {"cost", {{"g", 6}}}, {"on", true}},
            {{"id", "game15"}, {"kind", "game"}, {"minutes", 15}, {"cost", {{"s", 14}}}, {"on", true}},
            {{"id", "game30"}, {"kind", "game"}, {"minutes", 30}, {"cost", {{"s", 26}}}, {"on", true}},
            {{"id", "game60"}, {"kind", "game"}, {"minutes", 60}, {"cost", {{"g", 5}}}, {"on", true}}});
        return m;
    }
    json market() const { return s.contains("market") && s["market"].is_array() ? s["market"] : marketDefaults(); }
    static std::string tokenName(const std::string &kind, int minutes) {
        return kind == "game" ? std::to_string(minutes) + " minute game pass" : std::to_string(minutes) + " minutes of screen time";
    }
    json &tokens() {
        json &t = s["tokens"];
        if (!t.is_array()) t = json::array();
        for (size_t i = 0; i < t.size();) {   // out of date ones go; the date only moves forward
            if (t[i]["state"] != "asked" && t[i].contains("parts")) {   // saved time: each day's minutes run out on their own
                json keep = json::array();
                for (auto &p : t[i]["parts"])
                    if (p.value("until", "").empty() || todayDate() <= p["until"].get<std::string>()) keep.push_back(p);
                if (keep.size() != t[i]["parts"].size()) {
                    log("Some saved time ran out of date");
                    t[i]["parts"] = keep;
                    sumParts(t[i]);
                    dirty = true;
                    if (keep.empty()) {
                        t.erase(i);
                        continue;
                    }
                }
            }
            if (t[i]["state"] != "asked" && !t[i].value("until", "").empty() && todayDate() > t[i]["until"].get<std::string>()) {
                log("A token ran out of date: " + tokenName(t[i]["kind"], t[i]["minutes"]));
                t.erase(i);
                dirty = true;
            } else
                ++i;
        }
        return t;
    }
    // one growing pass holds the saved time of several days, the oldest first
    static void sumParts(json &t) {
        int minutes = 0;
        std::string until;
        for (auto &p : t["parts"]) {
            minutes += p.value("minutes", 0);
            const std::string u = p.value("until", "");
            if (!u.empty() && (until.empty() || u < until)) until = u;
        }
        t["minutes"] = minutes;
        t["until"] = until;
    }
    json *savedPass() {
        for (auto &t : tokens()) if (t.contains("saved")) return &t;
        return nullptr;
    }
    json newToken(const std::string &kind, int minutes, bool gift) {
        const int days = jint("token_days");
        return {{"id", randomHex(5)}, {"kind", kind}, {"minutes", minutes}, {"at", (long)nowSec()}, {"gift", gift}, {"state", "held"},
                {"until", days ? dayString(-days) : std::string()}};
    }
    json *token(const std::string &id) {
        for (auto &t : tokens()) if (t["id"] == id) return &t;
        return nullptr;
    }
    json tokenBuy(const std::string &item) {
        const json list = market();
        const json *it = find(list, item);
        if (!it || !it->value("on", true)) throw Refused{"That is not for sale now."};
        if ((*it)["kind"] == "game" && !gameCap()) throw Refused{"Your parent has turned this off for now."};
        int held = 0;   // passes made from saved time are not bought, so they take no place
        for (auto &t : tokens()) held += !t.contains("saved");
        if (held >= TOKENS_HELD) throw Refused{"Use some of your tokens first."};
        const json &cost = (*it)["cost"];
        for (auto &[k, v] : cost.items())
            if (s["wallet"][k].get<int>() < v.get<int>()) throw Refused{"Not enough coins yet."};
        for (auto &[k, v] : cost.items()) s["wallet"][k] = s["wallet"][k].get<int>() - v.get<int>();
        const std::string name = tokenName((*it)["kind"], (*it)["minutes"]);
        tokens().push_back(newToken((*it)["kind"], (*it)["minutes"], false));
        json spent = json::object();
        for (auto &[k, v] : cost.items()) spent[k] = -v.get<int>();
        ledgerAdd("Bought: " + name, 0, spent);
        log("Bought a token: " + name);
        save(true);   // the coins and the token are written together, in one file
        return true;
    }
    // Every pass can be used a part at a time, and only the parent's maximums limit it. Game passes are not sold
    // or given while games are set to no time at all.
    int gameCap() { return s["settings"].value("game_day_max", 60); }
    // how many minutes of this kind have been redeemed today
    int redeemed(const std::string &kind) { return today().value("token_" + kind, 0); }
    virtual std::string noScreen() { return ""; }
    virtual std::string noGame(int &fits) { fits = 24 * 60; return ""; }
    void tokenAllowed(const json &t) {
        int fits = 0;
        if (const std::string why = t["kind"] == "screen" ? noScreen() : noGame(fits); !why.empty()) throw Refused{why};
    }
    // Screen minutes are for today only; what is not used goes back on the pass when the day ends. Game minutes
    // stay until they are played. A part of a pass can be used (want), and the rest stays on it.
    void tokenApply(const std::string &id, int want = 0) {
        json *t = token(id);
        if (!t) throw Refused{"That token is gone."};
        const std::string kind = (*t)["kind"];
        const int minutes = (*t)["minutes"];
        want = want > 0 ? std::min(want, minutes) : minutes;
        tokenAllowed(*t);
        int used = want;
        if (kind == "game") {
            int fits = 0;
            noGame(fits);
            used = std::min(want, fits);
            s["game_left"] = s["game_left"].get<double>() + used * 60;
        }
        else if (!(used = screenReward(want)))
            throw Refused{"You've reached today's maximum."};
        today()["token_" + kind] = redeemed(kind) + used;
        for (size_t i = 0; i < s["tokens"].size(); ++i) {
            if (s["tokens"][i]["id"] != id) continue;
            json &pass = s["tokens"][i], from = pass, taken = json::array();
            if (pass.contains("parts")) {   // oldest days first
                int need = used;
                while (need > 0 && !pass["parts"].empty()) {
                    json &p = pass["parts"][0];
                    const int n = std::min(need, p.value("minutes", 0));
                    json part = p;
                    part["minutes"] = n;
                    taken.push_back(part);
                    p["minutes"] = p.value("minutes", 0) - n;
                    need -= n;
                    if (p["minutes"].get<int>() <= 0) pass["parts"].erase(0);
                }
            }
            if (kind == "screen") {
                from.erase("parts");
                if (!today()["passes_used"].is_array()) today()["passes_used"] = json::array();
                today()["passes_used"].push_back({{"pass", from}, {"minutes", used}, {"parts", taken}});
            }
            if (used < minutes) {
                pass["minutes"] = minutes - used, pass["state"] = "held";   // the rest is kept
                if (pass.contains("parts")) sumParts(pass);
            } else
                s["tokens"].erase(i);
            break;
        }
        ledgerAdd("Used: " + tokenName(kind, used), 0, json());
        log("Used a token: " + tokenName(kind, used));
        save(true);
    }
    // back onto the pass they came from, in full, as that pass's own minutes
    void passBack(const json &used, int minutes) {
        const std::string today_ = todayDate();
        auto still = [&](const std::string &until) { return until.empty() || until >= today_ ? until : today_; };
        const json &from = used["pass"];
        if (from.contains("saved")) {
            json *t = savedPass();
            if (!t) {
                json fresh = from;
                fresh["parts"] = json::array();
                fresh["state"] = "held";
                tokens().push_back(fresh);
                t = savedPass();
                if (!t) return;
            }
            for (size_t i = used["parts"].size(); i-- > 0 && minutes > 0;) {   // the newest taken go back first
                json part = used["parts"][i];
                const int n = std::min(minutes, part.value("minutes", 0));
                minutes -= n;
                part["minutes"] = n;
                part["until"] = still(part.value("until", ""));
                json &parts = (*t)["parts"];
                size_t at = 0;
                while (at < parts.size() && parts[at].value("day", "") < part.value("day", "")) ++at;
                if (at < parts.size() && parts[at].value("day", "") == part.value("day", "")) parts[at]["minutes"] = parts[at].value("minutes", 0) + n;
                else parts.insert(parts.begin() + at, part);
            }
            sumParts(*t);
        } else if (json *t = token(from.value("id", ""))) {
            (*t)["minutes"] = (*t)["minutes"].get<int>() + minutes;
        } else {
            json back = from;
            back["minutes"] = minutes;
            back["state"] = "held";
            back["until"] = still(back.value("until", ""));
            tokens().push_back(back);
        }
    }
    // the child asks to use one; bedtime, study mode and a parent's lock are checked by the caller
    json tokenUse(const std::string &id, int want = 0) {
        json *t = token(id);
        if (!t) throw Refused{"That token is gone."};
        if ((*t)["state"] == "asked") throw Refused{"Waiting for your parent."};
        const int minutes = (*t)["minutes"];
        want = want > 0 ? std::min(want, minutes) : minutes;
        tokenAllowed(*t);
        if (jon("token_approval")) {
            (*t)["state"] = "asked";
            const std::string name = tokenName((*t)["kind"], want);
            prepend(s["requests"], {{"id", randomHex(4)}, {"item", id}, {"title", name}, {"cost", json::object()}, {"kind", "token"}, {"minutes", want},
                                    {"status", "waiting"}, {"at", (long)nowSec()}}, 60);
            log("Asked to use a token: " + name);
            save(true);
            return {{"asked", true}};
        }
        tokenApply(id, want);
        return {{"asked", false}};
    }

    // ---------- gifts from the parent ----------
    void gift(const json &a) {
        const std::string kind = a.value("kind", ""), note = cut(a.value("note", ""), 120);
        std::string what;
        if (kind == "screen" || kind == "game") {
            const int minutes = std::clamp(a.value("minutes", 15), 5, 120);
            if (kind == "game" && !gameCap()) throw Refused{"Games are set to no time a day. Raise Games most in a day first."};
            tokens().push_back(newToken(kind, minutes, true));
            what = tokenName(kind, minutes);
        } else if (kind == "coins") {
            const std::string coin = a.value("coin", "s");
            if (coin != "g" && coin != "s" && coin != "b") throw Refused{"Pick gold, silver or bronze."};
            const int n = std::clamp(a.value("amount", 1), 1, 500);
            s["wallet"][coin] = s["wallet"][coin].get<int>() + n;
            what = std::to_string(n) + (coin == "g" ? " gold" : coin == "s" ? " silver" : " bronze") + (n == 1 ? " coin" : " coins");
            ledgerAdd("Gift: " + what, 0, json{{coin, n}});
        } else if (kind == "card") {
            const std::string id = a.value("card", "");
            const Wear *found = nullptr;
            for (auto &w : cards()) if (id == w.id) found = &w;
            if (!found) throw Refused{"That card is not there."};
            if (!s["gifted_wear"].is_array()) s["gifted_wear"] = json::array();
            s["gifted_wear"].push_back(id);
            what = std::string(found->name) + " profile card";
        } else if (kind == "own") {
            what = cut(a.value("title", ""), 60);
            if (what.empty()) throw Refused{"Say what the gift is."};
        } else
            throw Refused{"Pick what to give."};
        if (kind != "coins") ledgerAdd("Gift: " + what, 0, json());
        if (!s["gifts"].is_array()) s["gifts"] = json::array();
        prepend(s["gifts"], {{"id", randomHex(4)}, {"what", what}, {"kind", kind}, {"note", note}, {"at", (long)nowSec()}, {"seen", false}}, 40);
        moment("gift", "A gift from your parent", note.empty() ? what : what + ". \u201c" + note + "\u201d", 2);
        log("Parent sent a gift: " + what);
    }

    // ---------- the parent's side ----------
    bool journeyOp(const std::string &op, const json &a) {
        if (op == "journey_save") {
            json next = journeySettings();
            const json base = journeyDefaults();
            static const std::map<std::string, std::pair<int, int>> range = {{"boost_first", {5, 60}}, {"boost_step", {0, 30}}, {"boost_minutes", {1, 30}},
                {"boost_per_day", {0, 6}}, {"deduct", {0, 100}}, {"bonus_over", {1, 100}}, {"week_target", {0, 20000}}, {"growth_hours", {1, 8}},
                {"token_days", {0, 365}}, {"saved_pass_percent", {0, 100}}};
            for (auto &[key, value] : base.items()) {
                if (!a.contains(key)) continue;
                if (value.is_boolean()) next[key] = a[key].is_boolean() && a[key].get<bool>();
                else if (a[key].is_number()) next[key] = std::clamp((int)a[key].get<double>(), range.at(key).first, range.at(key).second);
            }
            s["journey"] = next;
            log("Parent changed the ranks and seasons rules");
            return true;
        }
        if (op == "gift") {
            gift(a);
            return true;
        }
        if (op == "market_save") {   // which tokens are for sale, and what they cost
            json next = market();
            for (auto &row : next) {
                if (row["id"] != a.value("id", "")) continue;
                if (a.contains("on") && a["on"].is_boolean()) row["on"] = a["on"];
                json cost = json::object();
                for (const char *k : {"g", "s", "b"})
                    if (a.contains(k) && a[k].is_number() && a[k].get<int>() > 0) cost[k] = std::min(999, a[k].get<int>());
                if (!cost.empty()) row["cost"] = cost;
            }
            s["market"] = next;
            log("Parent changed the token market");
            return true;
        }
        if (op == "chests_save") {   // what is inside each kind of chest
            const std::string tier = a.value("tier", "");
            json all = chestInside();
            if (!all.contains(tier)) return false;
            static const std::map<std::string, int> most = {{"g", 500}, {"s", 999}, {"b", 999}, {"xp", 5000}, {"pass", 60}};
            for (auto &[k, v] : all[tier].items())
                if (a.contains(k) && a[k].is_number()) v = std::clamp((int)a[k].get<double>(), 0, most.at(k));
            s["chest_inside"] = all;
            log("Parent changed what is in the " + tier + " chest");
            return true;
        }
        if (op == "season_save") {
            json &goal = season()["goal"];
            const std::string kind = a.value("kind", "steps");
            if (kind == "percent") {
                const std::string subject = a.value("subject", "");
                goal = {{"kind", "percent"}, {"subject", subject.substr(0, 40)}, {"percent", std::clamp(a.value("percent", 80), 1, 100)}, {"set", true}};
            } else
                goal = {{"kind", "steps"}, {"count", std::clamp(a.value("count", DEFAULT_STEPS), 1, 2000)}, {"set", true}};
            log("Parent set the goal for this season");
            return true;
        }
        return false;
    }

    // ---------- what the screens show ----------
    void journeyView(json &v, bool parent) {
        json &sea = season();
        const int xp = sea["xp"], level = levelOf(xp), rank = rankOfLevel(level);
        bestRank(rank);
        unlockCheck();
        const int tier = s["rank"].is_object() ? s["rank"].value("tier", 0) : 0;
        if (tier > s.value("best_league", 0)) s["best_league"] = tier;
        // the level on screen is the season's; what was earned over all time is kept beside it
        v["xp_total"] = s["xp"];
        v["best_level"] = levelOf(s["xp"]);
        v["xp"] = xp;
        v["level"] = level;
        v["rank"] = rankTitle(rank);
        v["rank_i"] = rank;
        v["xp_from"] = xpAt(level);
        v["xp_to"] = xpAt(std::min(MAXLV, level + 1));
        const auto [done, need] = seasonProgress(v["learn"]);
        json ladder = json::array();
        for (int i = 0; i < std::max((int)rankNames().size(), rank + 3); ++i) ladder.push_back({{"name", rankTitle(i)}, {"level", i * LEVELS_PER_RANK + 1}});
        const json &b = boost();
        const auto steps = stepsByDay();
        const json week = weekCurve(steps, 0);
        const int base = growthBaseline(steps);
        json tiers = json::array();
        for (auto &t : growthTiers())
            tiers.push_back({{"name", t.name}, {"need", base * t.percent / 100}, {"coins", t.coins}, {"got", paid(periodKey("weekly") + "/growth-" + t.name)}});
        json days = json::array();
        for (int ago = 90; ago >= 0; --ago) {
            const std::string day = dayString(ago);
            const auto it = steps.find(day);
            days.push_back({it == steps.end() ? 0 : it->second, (int)(studySeconds(day) / 60)});
        }
        const json settings = journeySettings();
        v["journey"] = {
            {"season", {{"n", sea["n"]}, {"start", sea["start"]}, {"end", sea["end"]}, {"days_left", std::max(0, daysBetween(todayDate(), sea["end"]))},
                        {"done", done}, {"need", need}, {"percent", done * 100 / need}, {"goal", sea["goal"]}, {"history", sea["history"]},
                        {"recap", sea["recap"]}, {"warn", daysBetween(todayDate(), sea["end"]) <= WARN_DAYS},
                        {"next_level", nextStartLevel(level, done * 100 / need, settings["deduct"])}, {"deduct", settings["deduct"]}, {"bonus_over", settings["bonus_over"]}}},
            {"boost", {{"on", settings["boost"]}, {"left", (int)b["left"].get<double>()}, {"progress", (int)b["progress"].get<double>()},
                       {"need", boostNeed()}, {"given", b["given"]}, {"per_day", settings["boost_per_day"]}}},
            {"growth", {{"week", week}, {"last", weekCurve(steps, 1)}, {"base", base}, {"tiers", tiers}, {"days", days},
                        {"rewards", settings["growth_rewards"]}, {"first", studyDays() < 3}}},
            {"ladder", ladder}, {"league_on", settings["league"]}, 
            {"profile", profile()}, {"cards", wearList(cards())}, {"frames", wearList(frames())}, {"avatars", wearList(avatars())},
            {"market", market()}, {"tokens", tokens()}, {"caps", {{"game", gameCap()},
                        {"screen_used", redeemed("screen")}, {"game_used", redeemed("game")}, {"approval", settings["token_approval"]}}},
            {"gifts", s.value("gifts", json::array())}};
        json history = json::array();
        if (s.contains("ledger"))
            for (size_t i = 0; i < s["ledger"].size() && i < 100; ++i) history.push_back(s["ledger"][i]);
        v["journey"]["history"] = history;
        if (parent) v["journey"]["rules"] = settings;
    }
    int studyDays() const { return s.contains("study_time") && s["study_time"].is_object() ? (int)s["study_time"].size() : 0; }
};
