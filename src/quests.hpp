// Daily, weekly and monthly quests, the weekly rank, monthly medals and badges with levels that never run out.
// Quest progress is never stored. It is added up from the tally of what was done each day, so a parent can change
// a quest at any time and nothing already earned is lost or paid twice.
// Nothing is random in what a child gets, nothing is taken away, and no text blames them.
#pragma once
#include "apps.hpp"
#include "academic.hpp"

struct Quests : Academic {
    static constexpr int MONTH_GOAL = 40, FREEZES = 2;
    bool settling = false;

    // ---------- the quests a parent can change ----------
    static const json &defaultPlan() {
        static const json plan = [] {
            auto q = [](const char *id, const char *title, const char *metric, const char *app, int target, int xp, int g, int s_, int b, int tier) {
                return json{{"id", id}, {"title", title}, {"metric", metric}, {"app", app}, {"target", target}, {"xp", xp},
                            {"coins", {{"g", g}, {"s", s_}, {"b", b}}}, {"tier", tier}, {"on", true}, {"pin", false}};
            };
            json daily = json::array({
                q("d-warm", "Finish a lesson", "lessons", "any", 1, 5, 0, 0, 2, 1), q("d-note", "Read a note", "notes", "any", 1, 5, 0, 0, 2, 1),
                q("d-class", "Watch a whole class", "classes", "any", 1, 5, 0, 0, 3, 1), q("d-eng", "One English lesson", "lessons", "english", 1, 5, 0, 0, 3, 1),
                q("d-ara", "One Arabic lesson", "lessons", "arabic", 1, 5, 0, 0, 3, 1), q("d-typ", "One typing lesson", "lessons", "typing", 1, 5, 0, 0, 3, 1),
                q("d-read", "Today's reading", "reading", "ilm", 1, 5, 0, 0, 3, 1), q("d-code", "Run a program that works", "programs", "build", 1, 5, 0, 0, 3, 1),
                q("d-xp", "Earn 40 XP", "xp", "any", 40, 5, 0, 0, 3, 2), q("d-two", "Finish two lessons", "lessons", "any", 2, 10, 0, 0, 4, 2),
                q("d-right", "Get 20 answers right", "correct", "any", 20, 10, 0, 0, 4, 2), q("d-apps", "Study in two apps", "apps", "any", 2, 10, 0, 0, 4, 2),
                q("d-check", "Get an offline task approved", "checks", "any", 1, 10, 0, 0, 5, 2),
                q("d-star", "Three stars in a lesson", "stars3", "any", 1, 15, 0, 0, 6, 3), q("d-four", "Finish four lessons", "lessons", "any", 4, 15, 0, 0, 7, 3),
                q("d-three", "Study in three apps", "apps", "any", 3, 20, 0, 0, 8, 3), q("d-stars", "Three stars twice", "stars3", "any", 2, 20, 0, 0, 8, 3),
                q("d-sixty", "Get 60 answers right", "correct", "any", 60, 20, 0, 0, 8, 3)});
            json weekly = json::array({
                q("w-beat", "Beat last week's XP", "beat", "any", 1, 60, 0, 3, 0, 1), q("w-days", "Study on 5 days", "days", "any", 5, 30, 0, 1, 0, 1),
                q("w-stack", "Finish 12 lessons", "lessons", "any", 12, 40, 0, 2, 0, 1), q("w-star", "Three stars 5 times", "stars3", "any", 5, 50, 0, 2, 0, 1),
                q("w-right", "Get 120 answers right", "correct", "any", 120, 40, 0, 2, 0, 1),
                q("w-three", "2 days each in Academic, Ilm and Build", "balanced", "any", 2, 50, 0, 2, 0, 1),
                q("w-check", "3 offline tasks approved", "checks", "any", 3, 50, 0, 2, 0, 1), q("w-class", "Watch 3 classes", "classes", "any", 3, 40, 0, 2, 0, 1),
                q("w-exam", "Pass an exam", "exams", "any", 1, 50, 0, 3, 0, 1), q("w-type", "4 typing lessons", "lessons", "typing", 4, 40, 0, 2, 0, 1),
                q("w-eng", "English on 3 days", "days", "english", 3, 40, 0, 2, 0, 1), q("w-ara", "Arabic on 3 days", "days", "arabic", 3, 40, 0, 2, 0, 1)});
            weekly[0]["pin"] = true;
            json monthly = json::array({
                q("m-days", "Study on 20 days", "days", "any", 20, 150, 1, 0, 0, 1), q("m-star", "Three stars 20 times", "stars3", "any", 20, 200, 1, 5, 0, 1),
                q("m-exam", "Pass 3 exams", "exams", "any", 3, 200, 1, 5, 0, 1), q("m-three", "8 days each in Academic, Ilm and Build", "balanced", "any", 8, 200, 1, 5, 0, 1),
                q("m-xp", "Earn 1500 XP", "xp", "any", 1500, 250, 2, 0, 0, 1), q("m-stack", "Finish 50 lessons", "lessons", "any", 50, 200, 1, 5, 0, 1),
                q("m-ara", "Arabic on 10 days", "days", "arabic", 10, 150, 1, 0, 0, 1)});
            return json{{"daily", daily}, {"weekly", weekly}, {"monthly", monthly}};
        }();
        return plan;
    }
    json plan() const { return s.contains("plan") && s["plan"].is_object() ? s["plan"] : defaultPlan(); }
    static bool isPeriod(const std::string &p) { return p == "daily" || p == "weekly" || p == "monthly"; }
    static bool isMetric(const std::string &m) {
        for (const char *k : {"lessons", "stars3", "correct", "xp", "days", "balanced", "apps", "notes", "classes", "checks", "exams", "trials", "programs", "reading", "beat"})
            if (m == k) return true;
        return false;
    }
    static bool isApp(const std::string &a) {
        for (auto &k : appIds())
            if (a == k) return true;
        return a == "any";
    }

    // ---------- periods ----------
    static int sinceMonday() { return (localNow(0).tm_wday + 6) % 7; }
    // the dates of this period (or one some periods back), up to today
    static std::vector<std::string> datesOf(const std::string &period, int back = 0) {
        std::vector<std::string> out;
        if (period == "daily") out.push_back(dayString(back));
        else if (period == "weekly") {
            const int monday = sinceMonday() + 7 * back;
            for (int i = 0; i < 7 && monday - i >= 0; ++i) out.push_back(dayString(monday - i));
        } else
            for (int i = localNow(0).tm_mday - 1; i >= 0; --i) out.push_back(dayString(i));
        return out;
    }
    static std::string periodKey(const std::string &period) {
        if (period == "daily") return "D:" + dayString();
        if (period == "weekly") return "W:" + dayString(sinceMonday());
        return "M:" + dayString().substr(0, 7);
    }

    // ---------- measuring ----------
    bool active(const std::string &date, const std::string &app) const {
        return s.contains("tally") && s["tally"].contains(date) && s["tally"][date].contains(app);
    }
    int sum(const std::string &metric, const std::string &app, const std::vector<std::string> &dates) const {
        int n = 0;
        for (auto &d : dates)
            for (auto &a : appIds())
                if ((app == "any" || app == a) && active(d, a)) n += s["tally"][d][a].value(metric, 0);
        return n;
    }
    int daysDone(const std::string &app, const std::vector<std::string> &dates) const {
        int n = 0;
        for (auto &d : dates) {
            bool hit = false;
            for (auto &a : appIds()) hit |= (app == "any" || app == a) && active(d, a);
            n += hit;
        }
        return n;
    }
    int measure(const std::string &metric, const std::string &app, const std::vector<std::string> &dates) const {
        if (metric == "days") return daysDone(app, dates);
        if (metric == "balanced") return std::min({daysDone("academic", dates), daysDone("ilm", dates), daysDone("build", dates)});
        if (metric == "apps") {
            int n = 0;
            for (auto &a : appIds()) n += daysDone(a, dates) > 0;
            return n;
        }
        if (metric == "beat") return sum("xp", app, dates);
        return sum(metric, app, dates);
    }
    int weekXp(int back) const { return sum("xp", "any", datesOf("weekly", back)); }
    // what it takes to move up in a week: a little more than the average of the four weeks before it
    int weekTarget(int back) const {
        if (s.contains("journey") && s["journey"].is_object()) {   // the parent may fix it
            const int set = s["journey"].value("week_target", 0);
            if (set > 0) return set;
        }
        int total = 0, n = 0;
        for (int i = back + 1; i <= back + 4; ++i)
            if (int xp = weekXp(i)) total += xp, ++n;
        return std::max(120, n ? (total * 105 + n * 100 - 1) / (n * 100) : 0);
    }
    int targetOf(const json &q) const {
        if (q["metric"] == "beat") return std::max(100, (weekXp(1) * 110 + 99) / 100);
        return q["target"];
    }

    // ---------- only quests that can be done are offered ----------
    int left(const std::string &metric, const std::string &app, const std::string &period) {
        const int days = period == "daily" ? 1 : period == "weekly" ? 7 : 30, many = 1 << 20;
        auto wants = [&](const std::string &a) { return app == "any" || app == a; };
        int lessonCount = 0, videos = 0, notes = 0, checks = 0, papers = 0;
        std::map<std::string, int> inApp;
        for (auto &les : all)
            if (!les["cards"].empty() && !closed(les["id"])) ++inApp[appOfTopic(les["id"])];
        for (auto &[a, n] : inApp)
            if (wants(a)) lessonCount += n;
        for (auto &x : s["subjects"]) {
            if (!wants(appOf(x["kind"]))) continue;
            for (auto &c : x["chapters"])
                for (auto &t : c["topics"]) {
                    if (closedChapter(c)) continue;
                    const std::string id = t["id"];
                    if (t["video"].is_object() || pendingLink(t)) videos += !(s["watch"].contains(id) && !s["watch"][id]["done"].get<std::string>().empty());
                    notes += !noteOf(t).empty() && !s["notes_read"].contains(id);
                    if (t.contains("checks"))
                        for (auto &k : t["checks"]) {
                            const std::string kid = k["id"];
                            checks += !(s["checks"].contains(kid) && s["checks"][kid]["state"] == "approved");
                        }
                }
        }
        for (auto &e : s["exams"]) {
            json *x = subject(e["subject"]);
            if (x && wants(appOf((*x)["kind"]))) papers += taken(e["id"]) == 0;
        }
        if (metric == "lessons" || metric == "stars3") return lessonCount * days;
        if (metric == "classes") return videos;
        if (metric == "notes") return notes;
        if (metric == "checks") return checks;
        if (metric == "exams") return papers;
        if (metric == "trials") return (int)(trialList().size() - s["trials"].size());
        if (metric == "correct") return lessonCount ? many : 0;
        auto open = [&](const std::string &a) { return inApp.count(a) || a == "ilm" || a == "build"; };  // reading and coding are always there
        if (metric == "days") return app == "any" || open(app) ? many : 0;
        if (metric == "balanced") return open("academic") ? many : 0;
        if (metric == "apps") {
            int n = 0;
            for (auto &a : appIds()) n += open(a);
            return n;
        }
        return many;
    }

    // ---------- which quests run now ----------
    // Chosen once for each day, week and month. A quest the parent marks "always" is in every one.
    std::vector<json> picked(const std::string &period) {
        const json p = plan();
        std::map<std::string, const json *> byId;
        if (p.contains(period))
            for (auto &q : p[period])
                if (q.value("on", true)) byId[q["id"]] = &q;
        json &slot = s["picks"][period];
        const std::string key = periodKey(period);
        const int rev = s.value("plan_rev", 0);
        const bool same = slot.is_object() && slot.value("key", "") == key;
        if (!same || slot.value("rev", -1) != rev) {
            std::vector<std::string> ids, before = slot.is_object() && slot.contains("ids") ? slot["ids"].get<std::vector<std::string>>() : std::vector<std::string>();
            std::set<std::string> kinds;
            std::set<int> tiers;
            auto take = [&](const std::string &id) {
                const json &q = *byId[id];
                if (std::find(ids.begin(), ids.end(), id) != ids.end()) return;
                ids.push_back(id);
                kinds.insert(q["metric"].get<std::string>() + "/" + q["app"].get<std::string>());
                tiers.insert(q.value("tier", 1));
            };
            const size_t want = period == "monthly" ? 2 : 3;
            for (auto &[id, q] : byId)
                if (q->value("pin", false) && ids.size() < 6) take(id);
            if (same)   // the parent changed something in the middle: what was already there stays
                for (auto &id : before)
                    if (byId.count(id) && ids.size() < std::max(want, ids.size()) + 1 && ids.size() < want) take(id);
            std::vector<std::string> pool;
            for (auto &[id, q] : byId)
                if (left((*q)["metric"], (*q)["app"], period) >= std::max(1, (*q)["target"].get<int>())) pool.push_back(id);
            std::seed_seq seq(key.begin(), key.end());
            std::mt19937 gen(seq);
            for (size_t i = 0; i + 1 < pool.size(); ++i) std::swap(pool[i], pool[i + gen() % (pool.size() - i)]);
            // first pass: new ones of a kind not yet there, one from each level of effort; then anything
            for (int pass = 0; pass < 3; ++pass)
                for (auto &id : pool) {
                    const json &q = *byId[id];
                    if (ids.size() >= want) break;
                    const bool fresh = same || std::find(before.begin(), before.end(), id) == before.end();
                    const bool newKind = !kinds.count(q["metric"].get<std::string>() + "/" + q["app"].get<std::string>());
                    if (pass == 0 && (!fresh || !newKind || (period == "daily" && tiers.count(q.value("tier", 1))))) continue;
                    if (pass == 1 && (!fresh || !newKind)) continue;
                    take(id);
                }
            slot = {{"key", key}, {"rev", rev}, {"ids", ids}};
            dirty = true;
        }
        std::vector<json> out;
        for (auto &id : slot["ids"])
            if (byId.count(id)) out.push_back(*byId[id]);
        std::stable_sort(out.begin(), out.end(), [](const json &a, const json &b) { return a.value("tier", 1) < b.value("tier", 1); });
        return out;
    }

    // ---------- paying ----------
    bool paid(const std::string &key) const {
        return s.contains("paid") && std::find(s["paid"].begin(), s["paid"].end(), key) != s["paid"].end();
    }
    void markPaid(const std::string &key) {
        json &list = s["paid"];
        if (!list.is_array()) list = json::array();
        list.push_back(key);
        while (list.size() > 400) list.erase(0);
        dirty = true;
    }
    static json onlyCoins(const json &coins) {
        json out = json::object();
        for (const char *k : {"g", "s", "b"})
            if (coins.value(k, 0) > 0) out[k] = coins.value(k, 0);
        return out;
    }
    std::string thisMonth() const { return dayString().substr(0, 7); }
    void monthPoints(int n) {
        json &m = s["months"][thisMonth()];
        if (!m.is_object()) m = {{"points", 0}, {"got", false}};
        m["points"] = m["points"].get<int>() + n;
        if (!m["got"].get<bool>() && m["points"].get<int>() >= MONTH_GOAL) {
            m["got"] = true;
            chest("Medal of the month", {{"g", 1}}, false);
            moment("badge", "Medal of the month", "It stays on your shelf in Feather.", 2, 7);
            message("You earned this month's medal.", "reward");
        }
    }
    void payQuest(const std::string &period, const json &q) {
        const std::string key = periodKey(period) + "/" + q["id"].get<std::string>(), title = q["title"];
        markPaid(key);
        const std::string label = period == "daily" ? "Daily quest" : period == "weekly" ? "Weekly quest" : "Monthly quest";
        json coins = onlyCoins(q["coins"]);
        if (!coins.empty()) chest(label + ": " + title, coins);
        s["life"]["any"]["quests"] = s["life"]["any"].value("quests", 0) + 1;
        log(label + " done: " + title);
        message(label + " done: " + title, "reward");
        if (period != "monthly") monthPoints(period == "daily" ? 1 : 4);
        if (int xp = q.value("xp", 0)) award(xp, "Quest: " + title);
    }

    // ---------- the weekly league: only ever against the child's own past weeks ----------
    // Thirty leagues named after birds, and it goes on after the last. A strong week moves up one, a very quiet
    // one (under two fifths of the target) moves down one, anything between stays.
    static constexpr int DROP_UNDER = 40;   // percent of the target
    static std::string rankName(int tier) {
        static const char *NAMES[] = {"Wren", "Finch", "Robin", "Bluebird", "Swallow", "Swift", "Magpie", "Kingfisher", "Oriole", "Heron",
                                      "Crane", "Swan", "Kestrel", "Kite", "Osprey", "Goshawk", "Harrier", "Falcon", "Peregrine", "Owl",
                                      "Snowy Owl", "Hawk", "Condor", "Albatross", "Golden Eagle", "Eagle", "Firebird", "Phoenix",
                                      "Dawn Phoenix", "Star Phoenix"};
        constexpr int n = sizeof NAMES / sizeof *NAMES;
        return tier < n ? NAMES[std::max(0, tier)] : "Star Phoenix " + std::to_string(tier - n + 2);
    }
    bool leagueOn() const { return !s.contains("journey") || !s["journey"].is_object() || s["journey"].value("league", true); }
    void rankRoll() {
        json &rank = s["rank"];
        const std::string key = periodKey("weekly");
        if (!rank.is_object()) rank = {{"week", key}, {"tier", 0}, {"last", nullptr}};
        if (rank["week"] == key || !leagueOn()) return;
        for (int back = 1; back <= 16; ++back) {
            if (rank["week"] != "W:" + dayString(sinceMonday() + 7 * back)) continue;
            const int xp = weekXp(back), need = weekTarget(back);
            const bool up = xp >= need, down = !up && xp * 100 < need * DROP_UNDER && rank["tier"].get<int>() > 0;
            if (up) {
                rank["tier"] = rank["tier"].get<int>() + 1;
                tierChest("gold", "Moved up to the " + rankName(rank["tier"]) + " league");
                moment("league", rankName(rank["tier"]) + " league!", "You moved up. A gold chest is waiting for you in Feather.", 3, rank["tier"]);
                message("You moved up to the " + rankName(rank["tier"]) + " league.", "reward");
            } else if (down) {
                rank["tier"] = rank["tier"].get<int>() - 1;
                message("A quiet week. You are in the " + rankName(rank["tier"]) + " league now.", "reward");
            }
            rank["last"] = {{"xp", xp}, {"target", need}, {"up", up}, {"down", down}};
        }
        rank["week"] = key;
        dirty = true;
    }

    // ---------- badges with levels ----------
    struct Trophy { std::string id, title, unit, metric, app; std::vector<int> steps; int then; };
    static std::vector<Trophy> trophies() {
        std::vector<Trophy> list = {
            {"t-days", "Day by day", "days", "days", "any", {3, 7, 14, 30, 60, 100}, 50},
            {"t-streak", "Longest streak", "days", "streak", "any", {3, 7, 14, 30, 60, 100, 180, 365}, 100},
            {"t-lessons", "Lesson maker", "lessons", "lessons", "any", {5, 15, 30, 60, 100}, 100},
            {"t-stars", "Star collector", "three-star lessons", "stars3", "any", {3, 10, 25, 50, 100}, 50},
            {"t-right", "Sharp mind", "right answers", "correct", "any", {25, 100, 250, 500, 1000}, 500},
            {"t-quests", "Quest keeper", "quests", "quests", "any", {5, 25, 60, 120, 250}, 150},
            {"t-academic", "Academic", "XP", "xp", "academic", {100, 300, 700, 1500, 3000}, 2000},
            {"t-ilm", "Ilm", "XP", "xp", "ilm", {100, 300, 700, 1500, 3000}, 2000},
            {"t-build", "Builder", "XP", "xp", "build", {100, 300, 700, 1500, 3000}, 2000},
            {"t-classes", "Front row", "classes", "classes", "any", {3, 10, 25, 50}, 25},
            {"t-notes", "Reader", "notes", "notes", "any", {3, 10, 25, 50}, 25}};
        for (auto &p : catalog().packages)
            if (p.type == "learning") list.push_back({"t-" + p.id, p.name, "XP", "xp", p.id, {50, 150, 350, 700, 1500}, 1000});
        return list;
    }
    int lifetime(const std::string &metric, const std::string &app) const {
        if (metric == "streak") return s.value("best_streak", 0);
        if (!s.contains("life")) return 0;
        const json &life = s["life"];
        if (app != "any") return life.contains(app) ? life[app].value(metric, 0) : 0;
        if (metric == "days" || metric == "quests") return life.contains("any") ? life["any"].value(metric, 0) : 0;
        int n = 0;
        for (auto &a : appIds()) n += life.contains(a) ? life[a].value(metric, 0) : 0;
        return n;
    }
    static void levelFor(const Trophy &t, int value, int &level, int &from, int &next) {
        level = 0;
        from = 0;
        for (int step : t.steps) {
            next = step;
            if (value < step) return;
            from = step;
            ++level;
        }
        next = from + t.then;
        while (value >= next) from = next, next += t.then, ++level;
    }
    void trophyCheck() {
        for (auto &t : trophies()) {
            int level, from, next;
            levelFor(t, lifetime(t.metric, t.app), level, from, next);
            const int had = s["tiers"].is_object() ? s["tiers"].value(t.id, 0) : 0;
            for (int l = had + 1; l <= level; ++l) {
                json coins = l % 5 == 0 ? json{{"g", 1}} : json{{"s", 2}};
                chest(t.title + " badge, level " + std::to_string(l), coins, false);
            }
            if (level > had) moment("badge", t.title + " badge", "Now level " + std::to_string(level) + ".", 2, level);
            if (level > had) {
                s["tiers"][t.id] = level;
                message(t.title + " badge is now level " + std::to_string(level) + ".", "reward");
                dirty = true;
            }
        }
    }

    // ---------- goals the parent sets on the curriculum ----------
    // "Reach 80% of Maths by Friday", "finish these lessons", "finish this module", each with a reward the parent
    // picks. The daemon grants it, once. A goal that runs out just ends: nothing is taken away.

    // every curriculum with its chapters and topics, and how much of each is done; counted from the same rows the apps show
    json curriculum(const json &learn) {
        json out = json::array();
        auto add = [](json &to, const json &part) {
            for (const char *k : {"done", "total", "waiting"}) to[k] = to.value(k, 0) + part.value(k, 0);
        };
        for (auto &app : appIds()) {
            if (!learn.contains(app)) continue;
            for (auto &x : learn[app]["subjects"]) {
                json curriculum = {{"app", app}, {"id", x["id"]}, {"title", x["title"]}, {"done", 0}, {"total", 0}, {"waiting", 0}, {"modules", json::array()}};
                for (auto &c : x["chapters"]) {
                    json chapter = {{"id", c["id"]}, {"title", c["title"]}, {"locked", c.value("closed", false)}, {"done", 0}, {"total", 0}, {"waiting", 0}, {"topics", json::array()}};
                    for (auto &t : c["topics"]) {
                        json row = {{"id", t["id"]}, {"title", t["title"]}, {"direct", t.value("direct", false)}, {"done", 0}, {"total", 0}, {"waiting", 0}};
                        auto item = [&](bool done, bool waiting = false) { add(row, {{"total", 1}, {"done", (int)done}, {"waiting", (int)waiting}}); };
                        if (t.contains("practice") && t["practice"].is_object()) item(t["practice"].value("done", false));
                        if (t.contains("video") && t["video"].is_object()) item(t["video"].value("done", false));
                        if (t.contains("note") && t["note"].is_object()) item(t["note"].value("read", false));
                        if (t.contains("checks"))
                            for (auto &k : t["checks"]) item(k.value("state", "") == "approved", k.value("state", "") == "waiting");
                        add(chapter, row);
                        chapter["topics"].push_back(row);
                    }
                    json &modules = curriculum["modules"];
                    if (modules.empty() || modules.back()["id"] != c["module"])
                        modules.push_back({{"id", c["module"]}, {"title", c["module_title"]}, {"locked", lockedId(c.value("module", ""))}, {"done", 0}, {"total", 0}, {"waiting", 0}, {"chapters", json::array()}});
                    add(modules.back(), chapter);
                    add(curriculum, chapter);
                    modules.back()["chapters"].push_back(chapter);
                }
                out.push_back(curriculum);
            }
        }
        return out;
    }
    // how far a goal is: {done, total}. With `handedIn`, work waiting for the parent to approve counts too.
    static std::pair<int, int> goalCount(const json &g, const json &tree, bool handedIn = false) {
        int done = 0, total = 0;
        const std::string scope = g.value("scope", ""), kind = g.value("kind", "");
        auto add = [&](const json &n) { done += n.value("done", 0) + (handedIn ? n.value("waiting", 0) : 0); total += n.value("total", 0); };
        for (auto &x : tree) {
            if (kind != "lessons" && (scope == "app:" + x["app"].get<std::string>() || scope == x["id"])) { add(x); continue; }
            for (auto &m : x["modules"]) {
                if (kind != "lessons" && scope == m["id"]) add(m);
                for (auto &c : m["chapters"]) {
                    if (kind != "lessons" && scope == c["id"]) add(c);
                    if (kind == "lessons")
                        for (auto &t : c["topics"])
                            if (std::find(g["topics"].begin(), g["topics"].end(), t["id"]) != g["topics"].end())
                                done += t["total"].get<int>() > 0 && t["done"].get<int>() + (handedIn ? t["waiting"].get<int>() : 0) >= t["total"].get<int>();
                }
            }
        }
        if (kind == "lessons") total = (int)g["topics"].size();
        return {done, total};
    }
    // is something the goal still needs locked away?
    static bool goalBlocked(const json &g, const json &tree) {
        const std::string scope = g.value("scope", ""), kind = g.value("kind", "");
        for (auto &x : tree)
            for (auto &m : x["modules"])
                for (auto &c : m["chapters"]) {
                    if (!c.value("locked", false)) continue;
                    if (kind == "lessons") {
                        for (auto &t : c["topics"])
                            if (t["done"] < t["total"] && std::find(g["topics"].begin(), g["topics"].end(), t["id"]) != g["topics"].end()) return true;
                    } else if (c["done"] < c["total"] && (scope == c["id"] || scope == m["id"] || scope == x["id"] || scope == "app:" + x["app"].get<std::string>()))
                        return true;
                }
        return false;
    }
    static bool goalMet(const json &g, const json &tree, bool handedIn = false) {
        const auto [done, total] = goalCount(g, tree, handedIn);
        if (!total) return false;
        return g.value("kind", "") == "lessons" ? done >= total : done * 100 >= total * g.value("percent", 100);
    }
    static std::string rewardWords(const json &r) {
        const std::string type = r.value("type", "");
        if (type == "xp") return std::to_string(r.value("xp", 0)) + " XP";
        if (type == "screen") return std::to_string(r.value("minutes", 0)) + " minutes of screen time";
        if (type == "game") return std::to_string(r.value("minutes", 0)) + " minutes of game time";
        if (type == "text") return r.value("text", "");
        std::string out;
        for (auto &[k, name] : {std::pair<const char *, const char *>{"g", "gold"}, {"s", "silver"}, {"b", "bronze"}})
            if (int n = r.value(k, 0)) out += (out.empty() ? "" : ", ") + std::to_string(n) + " " + name;
        const int all = r.value("g", 0) + r.value("s", 0) + r.value("b", 0);
        return out + (all == 1 ? " coin" : " coins");
    }
    void grantGoal(json &g) {
        g["status"] = "done";
        g["done_on"] = todayDate();
        const json r = g["reward"];
        const std::string type = r.value("type", ""), title = g["title"];
        log("Goal reached: " + title + ", reward " + rewardWords(r));
        message("Goal reached: " + title + ". You get " + rewardWords(r) + ".", "reward");
        dirty = true;
        if (type == "coins") chest("Goal: " + title, onlyCoins(r), false);
        else if (type == "game") s["game_left"] = s["game_left"].get<double>() + r.value("minutes", 0) * 60;
        else if (type == "screen") s["screen_owed"] = s.value("screen_owed", 0) + r.value("minutes", 0);
        else if (type == "text") g["owed"] = true;
        else if (type == "xp") award(r.value("xp", 0), "Goal: " + title);
    }
    bool openGoals() const {
        if (s.contains("goals"))
            for (auto &g : s["goals"])
                if (g["status"] == "open") return true;
        return false;
    }
    void settleGoals() {
        if (openGoals()) {
            const json tree = curriculum(studyApps());
            for (size_t i = 0; i < s["goals"].size(); ++i) {
                if (s["goals"][i]["status"] != "open") continue;
                const bool late = todayDate() > s["goals"][i]["due"].get<std::string>();
                if (!late && goalMet(s["goals"][i], tree)) grantGoal(s["goals"][i]);
                // handed in on time and only waiting for the parent: it stays open until they have looked
                else if (late && !goalMet(s["goals"][i], tree, true)) {
                    s["goals"][i]["status"] = "ended";
                    log("A goal ran out: " + s["goals"][i]["title"].get<std::string>());
                    dirty = true;
                } else if (late && goalMet(s["goals"][i], tree))
                    grantGoal(s["goals"][i]);
            }
        }
        // screen time from a goal waits for an hour when it can be used: not bedtime, not while the parent has it locked
        if (int owed = s.value("screen_owed", 0))
            if (const int got = screenReward(owed)) s["screen_owed"] = owed - got, dirty = true;
    }
    static int daysBetween(const std::string &from, const std::string &to) {
        auto at = [](const std::string &d) {
            std::tm tm{};
            tm.tm_year = std::stoi(d.substr(0, 4)) - 1900, tm.tm_mon = std::stoi(d.substr(5, 2)) - 1, tm.tm_mday = std::stoi(d.substr(8, 2)), tm.tm_hour = 12;
            return timegm(&tm);
        };
        return (int)((at(to) - at(from)) / 86400);
    }
    void goalView(json &v, bool parent) {
        if (!v.contains("learn")) return;
        const json tree = curriculum(v["learn"]);
        auto nameOf = [&](const json &g) -> std::string {
            const std::string scope = g.value("scope", "");
            for (auto &x : tree) {
                if (scope == x["id"]) return x["title"];
                for (auto &m : x["modules"]) {
                    if (scope == m["id"]) return x["title"].get<std::string>() + ", " + m["title"].get<std::string>();
                    for (auto &c : m["chapters"])
                        if (scope == c["id"]) return x["title"].get<std::string>() + ", " + c["title"].get<std::string>();
                }
            }
            if (scope.rfind("app:", 0) == 0) {
                std::string a = scope.substr(4);
                for (auto &p : catalog().packages)
                    if (p.id == a) return p.name;
                if (!a.empty()) a[0] = std::toupper((unsigned char)a[0]);
                return a;
            }
            return "";
        };
        json out = json::array();
        if (s.contains("goals"))
            for (auto it = s["goals"].rbegin(); it != s["goals"].rend(); ++it) {
                const json &g = *it;
                const std::string kind = g["kind"], status = g["status"];
                const auto [done, total] = goalCount(g, tree);
                const std::string what = kind == "lessons" ? "Finish " + std::to_string(g["topics"].size()) + " chosen lessons"
                                         : kind == "module" ? "Finish " + nameOf(g) : "Reach " + std::to_string(g["percent"].get<int>()) + "% of " + nameOf(g);
                json row = {{"id", g["id"]}, {"title", g["title"]}, {"what", what}, {"kind", kind}, {"due", g["due"]}, {"status", status},
                            {"days_left", status == "open" ? daysBetween(todayDate(), g["due"]) : 0}, {"reward", rewardWords(g["reward"])},
                            {"owed", g.value("owed", false)}, {"have", kind == "lessons" ? done : total ? done * 100 / total : 0},
                            {"need", kind == "lessons" ? total : g.value("percent", 100)}, {"counts_lessons", kind == "lessons"},
                            {"blocked", status == "open" && goalBlocked(g, tree)}};
                if (status == "done") row["have"] = row["need"];
                out.push_back(row);
            }
        v["goals"] = out;
        v["screen_owed"] = s.value("screen_owed", 0);
        if (parent) v["curriculum"] = tree;
    }
    bool goalOp(const std::string &op, const json &a) {
        if (op != "goal_save" && op != "goal_delete" && op != "goal_given") return false;
        json &goals = s["goals"];
        if (!goals.is_array()) goals = json::array();
        auto find = [&]() -> size_t {
            const std::string id = a.contains("id") && a["id"].is_string() ? a["id"].get<std::string>() : "";
            for (size_t i = 0; i < goals.size(); ++i)
                if (goals[i]["id"] == id) return i;
            throw Refused{"That goal is gone."};
        };
        if (op == "goal_delete") {
            const size_t i = find();
            log("Parent removed a goal: " + goals[i]["title"].get<std::string>());
            goals.erase(i);
        } else if (op == "goal_given") {
            const size_t i = find();
            goals[i]["owed"] = false;
            log("Parent gave the reward for: " + goals[i]["title"].get<std::string>());
        } else {
            auto text = [](const json &o, const char *k) { return o.is_object() && o.contains(k) && o[k].is_string() ? o[k].get<std::string>() : std::string(); };
            auto number = [](const json &o, const char *k, int low, int high) {
                return o.is_object() && o.contains(k) && o[k].is_number() ? (int)std::max((double)low, std::min((double)high, o[k].get<double>())) : low;
            };
            const std::string title = cut(trim(text(a, "title")), 80), kind = text(a, "kind"), due = text(a, "due"), scope = text(a, "scope");
            if (title.empty()) throw Refused{"Give the goal a name."};
            if (kind != "percent" && kind != "lessons" && kind != "module") throw Refused{"Pick what the goal asks for."};
            if (!std::regex_match(due, std::regex("20\\d\\d-(0[1-9]|1[0-2])-(0[1-9]|[12]\\d|3[01])")) || due < todayDate()) throw Refused{"Pick a last day, today or later."};
            const json r = a.contains("reward") ? a["reward"] : json::object();
            const std::string type = text(r, "type");
            json reward = {{"type", type}};
            if (type == "coins") {
                reward["g"] = number(r, "g", 0, 20), reward["s"] = number(r, "s", 0, 50), reward["b"] = number(r, "b", 0, 200);
                if (onlyCoins(reward).empty()) throw Refused{"Say how many coins."};
            } else if (type == "xp") reward["xp"] = number(r, "xp", 5, 1000);
            else if (type == "screen" || type == "game") reward["minutes"] = number(r, "minutes", 5, 240);
            else if (type == "text") {
                reward["text"] = cut(trim(text(r, "text")), 120);
                if (reward["text"] == "") throw Refused{"Write what the reward is."};
            } else
                throw Refused{"Pick a reward."};
            json g = {{"id", "g-" + randomHex(4)}, {"title", title}, {"kind", kind}, {"scope", scope}, {"due", due}, {"reward", reward}, {"status", "open"},
                      {"percent", kind == "percent" ? number(a, "percent", 1, 100) : 100}, {"topics", json::array()}};
            if (kind == "lessons" && a.contains("topics") && a["topics"].is_array())
                for (auto &t : a["topics"])
                    if (t.is_string() && g["topics"].size() < 60) g["topics"].push_back(t);
            const json tree = curriculum(studyApps());
            const auto [done, total] = goalCount(g, tree);
            if (kind == "lessons") {
                int known = 0;
                for (auto &x : tree)
                    for (auto &m : x["modules"])
                        for (auto &c : m["chapters"])
                            for (auto &t : c["topics"]) known += t["total"].get<int>() > 0 && std::find(g["topics"].begin(), g["topics"].end(), t["id"]) != g["topics"].end();
                if (!known || known != (int)g["topics"].size()) throw Refused{"Pick the lessons."};
            } else if (!total)
                throw Refused{"There is nothing to study in that part yet."};
            if (goalMet(g, tree)) throw Refused{"That is already done. Ask for something more."};
            int open = 0;
            for (auto &old : goals) open += old["status"] == "open";
            if (open >= 20) throw Refused{"Twenty goals are open. Remove one first."};
            goals.push_back(g);
            for (size_t i = 0; goals.size() > 60 && i < goals.size();)
                if (goals[i]["status"] != "open" && !goals[i].value("owed", false)) goals.erase(i);
                else ++i;
            log("Parent set a goal: " + title);
            message("A new goal from your parent: " + title + ".", "notice");
        }
        dirty = true;
        save(true);
        return true;
    }

    // ---------- the parent locks and unlocks ----------
    bool lockOp(const std::string &op, const json &a) {
        if (op != "content_lock" && op != "content_lock_ahead") return false;
        const json tree = curriculum(studyApps());
        if (!s["locks"].is_object()) s["locks"] = json::object();
        if (op == "content_lock") {
            const bool on = a.contains("on") && a["on"].is_boolean() && a["on"].get<bool>();
            if (!a.contains("ids") || !a["ids"].is_array() || a["ids"].size() > 200) throw Refused{"Pick what to lock."};
            std::map<std::string, std::string> names;   // every module and chapter there is
            for (auto &x : tree)
                for (auto &m : x["modules"]) {
                    names[m["id"]] = x["title"].get<std::string>() + ", " + m["title"].get<std::string>();
                    for (auto &c : m["chapters"]) names[c["id"]] = x["title"].get<std::string>() + ", " + c["title"].get<std::string>();
                }
            for (auto &v : a["ids"]) {
                const std::string id = v.is_string() ? v.get<std::string>() : "";
                if (!names.count(id)) throw Refused{"That part of the curriculum is gone."};
                if (on) s["locks"][id] = true;
                else s["locks"].erase(id);
                log(std::string("Parent ") + (on ? "locked " : "unlocked ") + names[id]);
            }
        } else {   // everything after the chapter the child is on
            const std::string which = a.contains("curriculum") && a["curriculum"].is_string() ? a["curriculum"].get<std::string>() : "";
            bool found = false;
            for (auto &x : tree) {
                if (x["id"] != which) continue;
                found = true;
                bool past = false;
                for (auto &m : x["modules"])
                    for (auto &c : m["chapters"]) {
                        if (past) s["locks"][c["id"].get<std::string>()] = true;
                        past |= c["done"] < c["total"];
                    }
                log("Parent locked what comes next in " + x["title"].get<std::string>());
            }
            if (!found) throw Refused{"That curriculum is gone."};
        }
        rebuild();
        dirty = true;
        settle();
        save(true);
        return true;
    }

    // ---------- the one place where everything is brought up to date ----------
    void settle() override {
        // the comparison with the earlier version switches quest pay off, to check every other rule against it
        if (settling || (testMode() && envOr("FEATHER_BOARD", "1") == "0")) return;
        settling = true;
        rankRoll();
        if (s["streak"].value("count", 0) > s.value("best_streak", 0)) s["best_streak"] = s["streak"]["count"];
        for (const char *period : {"daily", "weekly", "monthly"}) {
            const auto dates = datesOf(period);
            const std::string key = periodKey(period);
            int done = 0, total = 0;
            for (const json &q : picked(period)) {
                ++total;
                const bool hit = paid(key + "/" + q["id"].get<std::string>());
                if (!hit && measure(q["metric"], q["app"], dates) >= targetOf(q)) payQuest(period, q), ++done;
                else done += hit;
            }
            if (std::string(period) != "monthly" && total >= 3 && done == total && !paid(key + "/all")) {
                markPaid(key + "/all");
                const bool day = std::string(period) == "daily";
                tierChest(day ? "wood" : "silver", day ? "All of today's quests" : "All of this week's quests");
            }
        }
        const std::string week = periodKey("weekly");
        if (daysDone("any", datesOf("weekly")) >= 7 && !paid(week + "/perfect")) {
            markPaid(week + "/perfect");
            if (num(s["owned"], "shield") < FREEZES) {
                s["owned"]["shield"] = num(s["owned"], "shield") + 1;
                message("A full week. You earned a streak freeze.", "reward");
            } else
                chest("A full week", {{"s", 5}}, false);
        }
        settleGoals();
        trophyCheck();
        settling = false;
    }

    // ---------- what the screens show ----------
    static std::string monthName(int month) {
        static const char *M[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
        return M[std::max(0, std::min(11, month))];
    }
    void boardView(json &v, bool parent) {
        settle();
        const std::tm now = localNow(0);
        std::tm end = now;   // the last day of this month
        end.tm_mon += 1;
        end.tm_mday = 0;
        end.tm_hour = 12;
        std::mktime(&end);
        json board = json::object();
        for (const char *period : {"daily", "weekly", "monthly"}) {
            const auto dates = datesOf(period);
            const std::string key = periodKey(period);
            json rows = json::array();
            for (const json &q : picked(period)) {
                const int need = targetOf(q), have = measure(q["metric"], q["app"], dates);
                const bool done = paid(key + "/" + q["id"].get<std::string>());
                std::string title = q["title"];
                if (q["metric"] == "beat") title += " (" + std::to_string(need) + ")";
                rows.push_back({{"id", q["id"]}, {"title", title}, {"metric", q["metric"]}, {"app", q["app"]}, {"need", need},
                                {"have", done ? need : std::min(have, need)}, {"done", done}, {"xp", q.value("xp", 0)}, {"coins", onlyCoins(q["coins"])}});
            }
            const std::string ends = std::string(period) == "daily" ? "New ones tomorrow" : std::string(period) == "weekly" ? "New ones on Monday"
                                     : "Until " + std::to_string(end.tm_mday) + " " + monthName(end.tm_mon);
            board[period] = {{"ends", ends}, {"quests", rows}};
        }
        v["board"] = board;
        v["daily_quests"] = board["daily"]["quests"];
        v["big_chest"] = paid(periodKey("daily") + "/all");

        const json rank = s["rank"].is_object() ? s["rank"] : json{{"tier", 0}, {"last", nullptr}};
        const int tier = rank["tier"];
        v["league"] = {{"tier", tier}, {"name", rankName(tier)}, {"next", rankName(tier + 1)}, {"xp", weekXp(0)}, {"target", weekTarget(0)}, {"last", rank["last"]}};

        const json m = s["months"].is_object() && s["months"].contains(thisMonth()) ? s["months"][thisMonth()] : json{{"points", 0}, {"got", false}};
        json medals = json::array();
        if (s["months"].is_object())
            for (auto &[key, row] : s["months"].items())
                if (row["got"].get<bool>()) medals.push_back(monthName(std::stoi(key.substr(5)) - 1) + " " + key.substr(0, 4));
        v["month"] = {{"name", monthName(now.tm_mon)}, {"points", m["points"]}, {"goal", MONTH_GOAL}, {"got", m["got"]}, {"medals", medals}};

        json shelf = json::array();
        for (auto &t : trophies()) {
            const int value = lifetime(t.metric, t.app);
            int level, from, next;
            levelFor(t, value, level, from, next);
            shelf.push_back({{"id", t.id}, {"title", t.title}, {"unit", t.unit}, {"app", t.app}, {"value", value}, {"level", level}, {"from", from}, {"next", next}});
        }
        v["trophies"] = shelf;

        // five weeks, Monday first
        json calendar = json::array();
        const int first = sinceMonday() + 28;
        for (int i = 0; i < 35; ++i) {
            const int ago = first - i;
            int apps = 0;
            if (ago >= 0)
                for (auto &a : appIds()) apps += active(dayString(ago), a);
            calendar.push_back({{"d", localNow(ago).tm_mday}, {"apps", apps}, {"today", ago == 0}, {"ahead", ago < 0}});
        }
        v["calendar"] = calendar;

        json by = json::object();
        for (auto &a : appIds()) {
            json row = {{"streak", streakOf(a)}, {"week_xp", sum("xp", a, datesOf("weekly"))}, {"week_days", daysDone(a, datesOf("weekly"))}, {"xp", 0}, {"level", 1}, {"into", 0}, {"need", LEVEL_XP}};
            if (v.contains("learn") && v["learn"].contains(a))
                for (const char *k : {"xp", "level", "into", "need"}) row[k] = v["learn"][a][k];
            by[a] = row;
        }
        v["by_app"] = by;
        v["freezes"] = num(s["owned"], "shield");
        if (parent) v["plan"] = plan();
        goalView(v, parent);
    }

    // ---------- the parent changes the quests ----------
    bool planOp(const std::string &op, const json &a) {
        if (op != "quest_plan" && op != "quest_plan_delete" && op != "quest_plan_reset") return false;
        if (op == "quest_plan_reset") {
            s.erase("plan");
            log("Parent put the default quests back");
        } else {
            const std::string period = a.value("period", "");
            if (!isPeriod(period)) throw Refused{"Pick daily, weekly or monthly."};
            json next = plan();
            json &list = next[period];
            const std::string id = a.contains("id") && a["id"].is_string() ? a["id"].get<std::string>() : "";
            size_t at = 0;
            while (at < list.size() && list[at]["id"] != id) ++at;
            if (op == "quest_plan_delete") {
                if (at == list.size()) throw Refused{"That quest is gone."};
                log("Parent removed a quest: " + list[at]["title"].get<std::string>());
                list.erase(at);
            } else {
                if (!id.empty() && at == list.size()) throw Refused{"That quest is gone."};
                auto text = [&](const char *k) { return a.contains(k) && a[k].is_string() ? a[k].get<std::string>() : std::string(); };
                auto number = [&](const char *k, int low, int high, int fallback) {
                    return a.contains(k) && a[k].is_number() ? (int)std::max((double)low, std::min((double)high, a[k].get<double>())) : fallback;
                };
                auto yes = [&](const char *k, bool fallback) { return a.contains(k) && a[k].is_boolean() ? a[k].get<bool>() : fallback; };
                const json old = at < list.size() ? list[at] : json{{"title", ""}, {"metric", "lessons"}, {"app", "any"}, {"target", 1}, {"xp", 10},
                                                                  {"coins", {{"g", 0}, {"s", 0}, {"b", 3}}}, {"tier", 2}, {"on", true}, {"pin", true}};
                std::string title = a.contains("title") ? cut(trim(text("title")), 80) : old["title"].get<std::string>();
                const std::string metric = a.contains("metric") ? text("metric") : old["metric"].get<std::string>();
                const std::string app = a.contains("app") ? text("app") : old["app"].get<std::string>();
                if (title.empty()) throw Refused{"Give the quest a name."};
                if (!isMetric(metric) || !isApp(app)) throw Refused{"Pick what the quest counts and in which app."};
                const json coins = {{"g", number("g", 0, 5, old["coins"].value("g", 0))}, {"s", number("s", 0, 20, old["coins"].value("s", 0))}, {"b", number("b", 0, 50, old["coins"].value("b", 0))}};
                json row = {{"id", id.empty() ? "p-" + randomHex(4) : id}, {"title", title}, {"metric", metric}, {"app", app},
                            {"target", number("target", 1, 5000, old["target"])}, {"xp", number("xp", 0, 500, old["xp"])}, {"coins", coins},
                            {"tier", number("tier", 1, 3, old["tier"])}, {"on", yes("on", old["on"])}, {"pin", yes("pin", old["pin"])}};
                if (at < list.size()) list[at] = row;
                else {
                    if (list.size() >= 40) throw Refused{"That is enough quests. Remove one first."};
                    list.push_back(row);
                }
                log(std::string(id.empty() ? "Parent added a quest: " : "Parent changed a quest: ") + title);
            }
            s["plan"] = next;
        }
        s["plan_rev"] = s.value("plan_rev", 0) + 1;
        dirty = true;
        settle();
        save(true);
        return true;
    }
};
