"""Quests, weekly rank, goals with rewards, locks, the curriculum levels, the app packages and typing drills.
Run as root:  python3 tests/board.py /path/to/featherd"""
import datetime, hashlib, json, os, pwd, socket, subprocess, sys, tempfile, time

EXE = sys.argv[1]
ROOT = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
KID = pwd.getpwnam(os.environ.get("KID", "kid")).pw_uid
home = tempfile.mkdtemp(prefix="feather-board-")
os.chmod(home, 0o755)
for d in ("etc", "var", "run"): os.mkdir(home + "/" + d)
json.dump({"child": pwd.getpwuid(KID).pw_name, "web_user": "nobody"}, open(home + "/etc/config.json", "w"))
salt = os.urandom(16)
json.dump({"salt": salt.hex(), "key": hashlib.scrypt(b"a-long-password", salt=salt, n=2**14, r=8, p=1, dklen=32).hex()},
          open(home + "/etc/parent.json", "w"))
env = dict(os.environ, FEATHER_TEST="1", FEATHER_ETC=home + "/etc", FEATHER_VAR=home + "/var", FEATHER_RUN=home + "/run",
           FEATHER_MEDIA=home + "/classes", FEATHER_MONITOR="0", FEATHER_SHARE=ROOT,
           FEATHER_SHELL=os.readlink("/proc/self/exe"))   # this script stands in for the desktop
proc, token, bad = None, None, 0
STATE = home + "/var/state.json"

def start():
    global proc, token
    proc = subprocess.Popen([EXE], env=env)
    for _ in range(50):
        if os.path.exists(home + "/run/featherd.sock"): break
        time.sleep(0.1)
    token = ask("web", "login", {"password": "a-long-password"})["data"]["token"]

def stop():
    proc.terminate(); proc.wait()
    if os.path.exists(home + "/run/featherd.sock"): os.remove(home + "/run/featherd.sock")

def ask(who, op, args=None):
    req = {"op": op, "args": args or {}}
    if who == "web" and token: req["token"] = token
    c = socket.socket(socket.AF_UNIX)
    if who == "kid": os.seteuid(KID)
    try: c.connect(home + "/run/featherd.sock")
    finally: os.seteuid(0)
    c.sendall(json.dumps(req).encode() + b"\n")
    out = json.loads(c.makefile("rb").readline()); c.close()
    return out

def kid(op, args=None): return ask("kid", op, args)
def web(op, args=None): return ask("web", op, args)
def state(): return kid("state")["data"]

def check(name, ok, detail=""):
    global bad
    bad += not ok
    print("ok " if ok else "BAD", name, "" if ok else detail)

LESSONS = {}
for app in ("english", "arabic", "typing"):
    for l in json.load(open("%s/apps/%s/lessons.json" % (ROOT, app), encoding="utf-8")): LESSONS[l["id"]] = l

def play(ident, mistake=False):
    """Answers a lesson correctly and returns the last answer."""
    opened = kid("lesson", {"id": ident})
    if not opened["ok"]: return opened
    cards = LESSONS[ident]["cards"]
    out = None
    for i in range(opened["data"]["step"], len(cards)):
        c = cards[i]
        value = "" if c["type"] == "learn" else json.dumps({"typed": c["text"], "ms": len(c["text"]) * 250, "errors": 0}) if c["type"] == "drill" else c["answer"]
        if c["type"] == "drill": time.sleep(0.2)
        out = kid("answer", {"id": ident, "step": i, "value": value})
        if not out["ok"]: break
    return out

start()
s = state()
check("the three packaged apps are there", set(s["learn"]) >= {"english", "arabic", "typing"} and len([l for l in s["lessons"] if l.get("app") == "english"]) == 10,
      sorted(s["learn"]))
check("quests: three daily, three weekly, two monthly", [len(s["board"][p]["quests"]) for p in ("daily", "weekly", "monthly")] == [3, 3, 2],
      {p: [q["title"] for q in s["board"][p]["quests"]] for p in s["board"]})
check("the weekly beat quest is always there", any(q["metric"] == "beat" for q in s["board"]["weekly"]["quests"]))
check("no quest asks for what does not exist", not any(q["metric"] in ("notes", "classes", "checks", "exams") or q["app"] == "academic"
      for p in s["board"] for q in s["board"][p]["quests"]))
check("the rank starts at Wren", s["league"]["name"] == "Wren" and s["league"]["target"] == 120, s["league"])

# a parent's own daily quest, always on
r = web("quest_plan", {"period": "daily", "title": "Say hello in English", "metric": "lessons", "app": "english", "target": 1, "xp": 20, "b": 7})
check("a parent adds a quest", r["ok"] and any(q["title"] == "Say hello in English" for q in r["data"]["board"]["daily"]["quests"]), r.get("error"))
r = play("en1")
check("an English lesson is finished", r["ok"] and r["data"].get("finished"), r)
s = state()
mine = [q for q in s["board"]["daily"]["quests"] if q["title"] == "Say hello in English"]
check("the quest is done and paid once", mine and mine[0]["done"] and sum("Say hello in English" in c["why"] for c in s["ready"]) == 1, s["ready"])
check("English has its own streak, and the global one counts it", s["streaks"]["english"] == 1 and s["streaks"]["arabic"] == 0 and s["streak"] == 1, s["streaks"])
check("progress shows per app and per curriculum", s["by_app"]["english"]["week_xp"] >= 15 and
      s["learn"]["english"]["subjects"][0]["chapters"][0]["done"] == 1 and s["learn"]["english"]["subjects"][0]["chapters"][0]["module_title"] == "Level 1",
      s["by_app"]["english"])
paid = len(s["ready"])
play("en1")
check("playing it again pays no quest twice", sum("Say hello" in c["why"] for c in state()["ready"]) == 1)

r = play("ar1")
check("an Arabic lesson is finished", r["ok"] and r["data"].get("finished"), r)

# typing: judged on accuracy and speed
kid("lesson", {"id": "ty1"}); kid("answer", {"id": "ty1", "step": 0, "value": ""})
text = LESSONS["ty1"]["cards"][1]["text"]
r = kid("answer", {"id": "ty1", "step": 1, "value": json.dumps({"typed": text[:-1], "ms": 9000, "errors": 0})})
check("a half typed line fails", r["ok"] and not r["data"]["correct"], r)
r = kid("answer", {"id": "ty1", "step": 1, "value": json.dumps({"typed": text, "ms": 9000, "errors": 8})})
check("too many wrong keys fail", r["ok"] and not r["data"]["correct"] and r["data"]["drill"]["acc"] < 90, r)
time.sleep(1.2)
r = kid("answer", {"id": "ty1", "step": 1, "value": json.dumps({"typed": text, "ms": 1, "errors": 0})})
check("an impossible speed is held to what a hand can do", r["ok"] and r["data"]["drill"]["wpm"] <= 270, r)

# the curriculum: curriculum > module > chapter > topic
sub = web("subject_save", {"title": "Science", "kind": "academic"})["data"]["made"]
mod = web("module_save", {"subject": sub, "title": "Living things"})["data"]["made"]
ch1 = web("chapter_save", {"module": mod, "title": "Plants"})["data"]["made"]
ch2 = web("chapter_save", {"module": mod, "title": "Animals"})["data"]["made"]
own = web("chapter_direct", {"chapter": ch1})["data"]["made"]
check("a chapter without topics takes a note itself", web("note_save", {"topic": own, "text": "Plants drink through roots."})["ok"])
t2 = web("topic_save", {"chapter": ch2, "title": "Birds", "cards": []})["data"]["made"]
web("note_save", {"topic": t2, "text": "Birds have feathers."})
tree = web("overview")["data"]["curriculum"]
sci = [x for x in tree if x["id"] == sub][0]
check("the levels show in order", sci["modules"][0]["title"] == "Living things" and [c["title"] for c in sci["modules"][0]["chapters"]] == ["Plants", "Animals"], sci)

# goals
today = datetime.date.today()
due = (today + datetime.timedelta(days=3)).isoformat()
r = web("goal_save", {"title": "Past", "kind": "module", "scope": mod, "due": (today - datetime.timedelta(1)).isoformat(), "reward": {"type": "xp", "xp": 10}})
check("a goal cannot end in the past", not r["ok"], r)
r = web("goal_save", {"title": "Science half", "kind": "percent", "scope": sub, "percent": 50, "due": due, "reward": {"type": "coins", "g": 2}})
check("a percentage goal is set", r["ok"], r.get("error"))
r = web("goal_save", {"title": "All of it", "kind": "module", "scope": mod, "due": due, "reward": {"type": "screen", "minutes": 15}})
check("a module goal is set", r["ok"], r.get("error"))
r = web("goal_save", {"title": "These two", "kind": "lessons", "topics": [own, t2], "due": due, "reward": {"type": "text", "text": "Pick dinner"}})
check("a chosen lessons goal is set", r["ok"], r.get("error"))

# locks
r = web("content_lock", {"ids": [ch2], "on": True})
check("a parent locks a chapter", r["ok"], r.get("error"))
r = kid("note_read", {"id": t2})
check("the daemon refuses locked work", not r["ok"] and "locked" in r["error"], r)
goals = {g["title"]: g for g in state()["goals"]}
check("a goal that needs locked work says so", goals["All of it"]["blocked"] and goals["These two"]["blocked"], goals)

limit = state()["limit"]
def read(tid):   # marking a note read is a click: it counts once the parent agrees
    kid("note_read", {"id": tid})
    web("claim_review", {"id": "n:" + tid, "approve": True})
read(own)
s = state()
goals = {g["title"]: g for g in s["goals"]}
check("half of Science pays 2 gold once", goals["Science half"]["status"] == "done" and sum(c["why"] == "Goal: Science half" for c in s["ready"]) == 1, goals["Science half"])
check("the module goal is not done yet", goals["All of it"]["status"] == "open" and goals["All of it"]["have"] == 50, goals["All of it"])
web("content_lock", {"ids": [ch2], "on": False})
read(t2)
s = state()
goals = {g["title"]: g for g in s["goals"]}
check("finishing the module adds screen time", goals["All of it"]["status"] == "done" and (s["limit"] - limit == 900 or s["screen_owed"] == 15),
      (s["limit"] - limit, s["screen_owed"]))
check("a custom reward waits to be handed over", goals["These two"]["status"] == "done" and goals["These two"]["owed"], goals["These two"])
gid = goals["These two"]["id"]
check("the parent marks it given", web("goal_given", {"id": gid})["ok"] and not {g["title"]: g for g in state()["goals"]}["These two"]["owed"])
r = web("goal_save", {"title": "Again", "kind": "module", "scope": mod, "due": due, "reward": {"type": "xp", "xp": 10}})
check("a goal already met is refused", not r["ok"], r)

r = web("content_lock_ahead", {"curriculum": "path-English"})
closed = [l["id"] for l in state()["lessons"] if l.get("app") == "english" and l.get("closed")]
check("lock what comes next: later chapters only", r["ok"] and closed and "en1" not in closed and "en10" in closed, closed)
check("a locked lesson does not open", not kid("lesson", {"id": "en10"})["ok"])
web("content_lock", {"ids": ["path-English-2", "path-English-3", "path-English-4"], "on": False})

# puzzles count once a day and need game time
r = kid("puzzle_solved", {"puzzle": "nests", "seconds": 40})
has = os.path.exists(ROOT + "/apps/games/puzzles/app.json")
check("no game time, no puzzle pay" if has else "without the package no puzzle pays", not r["ok"], r)
if has:
    web("game_time", {"minutes": 30})
    first, second = kid("puzzle_solved", {"puzzle": "nests", "seconds": 40}), kid("puzzle_solved", {"puzzle": "nests", "seconds": 40})
    check("a puzzle pays once a day", first["ok"] and first["data"]["gained"] == 5 and second["data"]["gained"] == 0, (first, second))
    # the best time without hints, days in a row, and half done boards
    log = state()["puzzle_log"]["nests"]
    check("the first time is the best time", log["best"] == 40 and log["run"] == 1 and log["count"] == 1 and len(log["days"]) == 1 and first["data"]["run"] == 1 and first["data"]["coins"] == {"b": 3}, log)
    check("a board is kept", kid("puzzle_keep", {"puzzle": "flight", "board": "flight.12.1.000102"})["ok"] and state()["puzzle_boards"] == {"flight": "flight.12.1.000102"}, state()["puzzle_boards"])
    check("nothing else can be kept there", not any(kid("puzzle_keep", {"puzzle": p, "board": b})["ok"] for p, b in (("flight", "x" * 401), ("flight", "<b>"), ("../x", "a"), ("FLIGHT", "a"))))
    check("a solved one keeps no board", kid("puzzle_keep", {"puzzle": "nests", "board": "nests.1.0.0"})["ok"] and "nests" not in state()["puzzle_boards"])
    kid("puzzle_solved", {"puzzle": "flight", "seconds": 90, "hints": 2})
    v = state()
    check("with hints it counts, but is no best time", v["puzzle_log"]["flight"]["best"] == 0 and v["puzzle_log"]["flight"]["count"] == 1 and v["puzzle_boards"] == {}, v["puzzle_log"]["flight"])
    def dayShift(back):   # as if the last one was solved `back` days ago
        stop(); d = json.load(open(STATE)); l = d["puzzle_log"]["nests"]
        l["last"] = (datetime.date.fromisoformat(d["today"]["date"]) - datetime.timedelta(days=back)).isoformat(); l["run"] = 4; l["days"] = [l["last"]]
        d["today"]["puzzles"].pop("nests", None); json.dump(d, open(STATE, "w")); start()
    dayShift(1); kid("puzzle_solved", {"puzzle": "nests", "seconds": 30}); log = state()["puzzle_log"]["nests"]
    check("the next day makes five in a row, and a faster one is the new best", log["run"] == 5 and log["longest"] == 5 and log["best"] == 30 and len(log["days"]) == 2, log)
    dayShift(2); shown = state()["puzzle_log"]["nests"]["run"]; kid("puzzle_solved", {"puzzle": "nests", "seconds": 50}); log = state()["puzzle_log"]["nests"]
    check("a missed day starts again at one", shown == 0 and log["run"] == 1 and log["longest"] == 5 and log["best"] == 30, (shown, log))

# the parent raises and lowers time and coins, live
before = state()
web("adjust", {"what": "screen", "amount": 30}); up = state()
web("adjust", {"what": "screen", "amount": -20}); down = state()
check("screen time goes up and down", up["limit"] - before["limit"] >= 1800 and up["limit"] - down["limit"] == 1200, (before["limit"], up["limit"], down["limit"]))
web("adjust", {"what": "screen", "amount": -999}); check("screen time never goes below nothing", state()["limit"] == 0, state()["limit"])
web("adjust", {"what": "screen", "amount": 240})
web("adjust", {"what": "game", "amount": 30}); up = state()["game_left"]
web("adjust", {"what": "game", "amount": -10}); down = state()["game_left"]
check("game time goes up and down", up >= 1800 and up - down == 600, (up, down))
web("adjust", {"what": "game", "amount": -999}); check("game time never goes below nothing", state()["game_left"] == 0)
have = state()["wallet"]["g"]
web("adjust", {"what": "g", "amount": 5}); web("adjust", {"what": "g", "amount": -999})
check("coins go down to nothing, not below", state()["wallet"]["g"] == 0, (have, state()["wallet"]))
check("every change is written down", sum("took away" in e["text"] for e in state()["events"]) >= 4)
check("the child cannot do it", not kid("adjust", {"what": "g", "amount": 5})["ok"])

# two freezes at most
web("give", {"coin": "s", "n": 90})
got = [kid("buy", {"item": "shield"})["ok"] for _ in range(3)]
check("two streak freezes at most", got == [True, True, False], got)

# a new week: more than last week's mark moves the child up, never down
stop()
saved = json.load(open(STATE))
def back(text, days): return (datetime.date.fromisoformat(text) - datetime.timedelta(days)).isoformat()
saved["tally"] = {back(k, 7): v for k, v in saved["tally"].items()}
saved["tally"][back(saved["today"]["date"], 7)]["english"]["xp"] = 400
saved["rank"]["week"] = "W:" + back(saved["rank"]["week"][2:], 7)
for x in saved["subjects"]:                       # as version 2.3.0 saved it: no modules
    x.pop("modules", None)
    for c in x["chapters"]: c.pop("module", None)
json.dump(saved, open(STATE, "w"))
start()
s = state()
check("a strong week moves up one rank", s["league"]["name"] == "Finch" and s["league"]["last"]["up"], s["league"])
check("this week must beat last week", s["league"]["target"] > 120, s["league"])
tree = web("overview")["data"]["curriculum"]
sci = [x for x in tree if x["id"] == sub][0]
check("material from the earlier version gets a module and keeps its progress", sci["modules"][0]["title"] == "Module 1" and sci["done"] == 2 and sci["total"] == 2, sci)
eng = [t for t in s["trophies"] if t["id"] == "t-english"][0]
check("each app has a badge with levels", len(s["trophies"]) >= 14 and eng["level"] == 0 and eng["value"] >= 15 and eng["next"] == 50, eng)
stop()
print("board:", "all as expected" if not bad else "%d wrong" % bad)
sys.exit(1 if bad else 0)
