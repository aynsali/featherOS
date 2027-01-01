"""Plays the same long game against the Python rules service and the C++ one and compares every answer.
Run as root:  python3 tests/compare.py /path/to/python/feather-os /path/to/featherd"""
import json, os, pwd, re, shutil, socket, subprocess, sys, tempfile, time
sys.path.insert(0, os.path.dirname(os.path.realpath(__file__)))
from solver import solve

OLD, NEW = sys.argv[1], sys.argv[2]
KID = pwd.getpwnam(os.environ.get("KID", "kid")).pw_uid
LESSON_ANSWERS = {}
sys.path.insert(0, OLD + "/feather")
import content, game

class Side:
    def __init__(self, cmd, tag):
        self.dir = tempfile.mkdtemp(prefix="feather-" + tag)
        os.chmod(self.dir, 0o755)
        for d in ("etc", "var", "run"): os.mkdir(self.dir + "/" + d)
        json.dump({"child": pwd.getpwuid(KID).pw_name, "web_user": "nobody"}, open(self.dir + "/etc/config.json", "w"))
        import hashlib
        salt = os.urandom(16)
        json.dump({"salt": salt.hex(), "key": hashlib.scrypt(b"a-long-password", salt=salt, n=2**14, r=8, p=1, dklen=32).hex()},
                  open(self.dir + "/etc/parent.json", "w"))
        self.env = dict(os.environ, FEATHER_TEST="1", FEATHER_ETC=self.dir + "/etc", FEATHER_VAR=self.dir + "/var", FEATHER_RUN=self.dir + "/run",
                        FEATHER_MEDIA=self.dir + "/classes", FEATHER_MONITOR="0", FEATHER_BOARD="0")
        self.proc = subprocess.Popen(cmd, env=self.env)
        self.sock = self.dir + "/run/featherd.sock"
        for _ in range(50):
            if os.path.exists(self.sock): break
            time.sleep(0.1)
        self.token = None

    def ask(self, who, op, args):
        req = {"op": op, "args": args}
        if who == "web": req["token"] = self.token
        c = socket.socket(socket.AF_UNIX)
        if who == "kid": os.seteuid(KID)
        try: c.connect(self.sock)
        finally: os.seteuid(0)
        c.sendall(json.dumps(req).encode() + b"\n")
        out = json.loads(c.makefile("rb").readline()); c.close()
        return out

PYOLD = [sys.executable, "-I", os.path.dirname(os.path.realpath(__file__)) + "/pyold.py", OLD]
# The C++ quests are a board of their own now, so the Python side gets two fixed daily picks and what quests pay
# (coins in the chest, their XP and the log lines) is left out of the comparison.
os.environ["PICKS"] = "lesson,code"
sides = [Side(PYOLD, "py"), Side([NEW], "cpp")]
VOLATILE = {"item_id", "at", "used", "parent_online", "online", "key", "args", "py", "deadline", "game_left"}
def clean(v):
    if isinstance(v, str) and re.fullmatch(r"c?[0-9a-f]{8}", v): return "<random>"
    # wording that changed on purpose now that parents add their own subjects
    if isinstance(v, str): return v.replace("two Python or Linux lessons", "two lessons")
    if isinstance(v, dict):
        # parent subjects and exams are new: with none made they must be empty, and a lesson row now says how many cards it has
        v = {k: x for k, x in v.items() if not (k in ("exams", "exam_papers", "subjects", "class_files", "results", "watch", "scores") and not x)}
        # Screen Time and the white theme: hours of the day, the theme, and each past day's apps
        v = {k: x for k, x in v.items() if not (k == "hours" or (k == "mode" and x == "dark"))}
        # newer than the Python version: the study apps, updates, backups, game mode and the diary of openings
        v = {k: x for k, x in v.items() if k not in ("learn", "update", "backups", "health", "launches", "games", "game_running", "install",
                                                      "only_installed", "game_minutes", "game_used", "free_used", "monitor", "content", "net_service",
                                                      "streaks", "streak_today", "links",
                                                      "board", "league", "month", "trophies", "calendar", "by_app", "freezes", "goals", "screen_owed", "daily_quests", "big_chest", "ready", "events", "messages",
                                                      "plan", "curriculum", "day", "puzzles", "puzzle_log", "puzzle_boards")}   # streaks, class links, the quest board, goals
        if set(v) == {"used", "xp", "apps"}: v.pop("apps")
        if "track" in v and "stars" in v: v = {k: x for k, x in v.items() if k != "cards"}
        return {k: clean(x) for k, x in v.items() if k not in VOLATILE}
    if isinstance(v, list): return [clean(x) for x in v]
    return v

steps = failures = 0
def both(who, op, args=None, show=True, per=None):
    global steps, failures
    steps += 1
    outs = [s.ask(who, op, per(i) if per else (args or {})) for i, s in enumerate(sides)]
    a, b = (clean(o) for o in outs)
    if show and a != b:
        failures += 1
        if failures <= 8:
            def diff(x, y, path=""):
                if isinstance(x, dict) and isinstance(y, dict):
                    for k in set(x) | set(y): diff(x.get(k), y.get(k), path + "." + k)
                elif x != y: print("DIFF", op, args, path, "py=", str(x)[:160], "cpp=", str(y)[:160])
            diff(a, b)
    return outs

def answer_of(card, lesson):
    if card.get("challenge"): return solve(card["q"], card["code"])
    return LESSON_ANSWERS[lesson].get((card.get("q"), card.get("code", "")), "")
for les in content.LESSONS:
    LESSON_ANSWERS[les["id"]] = {(c["q"], c.get("code", "")): c["answer"] for c in les["cards"] if "answer" in c}

def lesson(i, mistakes=0):
    opened = [s.ask("kid", "lesson", {"id": i}) for s in sides]
    if not all(o["ok"] for o in opened):
        both("kid", "lesson", {"id": i}); return
    decks = [o["data"]["cards"] for o in opened]
    if len(decks[0]) != len(decks[1]):  # one side drew the same challenge question twice and kept one: play each to its own end
        for s, deck in zip(sides, decks):
            left = mistakes
            for n, card in enumerate(deck):
                while left > 0 and card["type"] != "learn":
                    s.ask("kid", "answer", {"id": i, "step": n, "value": "nope"}); left -= 1
                s.ask("kid", "answer", {"id": i, "step": n, "value": answer_of(card, i)})
        return
    n, left = 0, mistakes
    while n < max(map(len, decks)):
        wrong = left > 0 and decks[0][n]["type"] != "learn"
        out = both("kid", "answer", per=lambda k: {"id": i, "step": n, "value": "nope" if wrong else answer_of(decks[k][min(n, len(decks[k]) - 1)], i)})
        if wrong:
            left -= 1
            if out[0]["data"].get("failed"): return
            continue
        if not out[0]["ok"] or out[0]["data"].get("finished"): return
        n += 1

def battle(i, mistakes=0):
    start = both("kid", "battle_start", {"id": i}, show=False)
    if not start[0]["ok"] or not start[1]["ok"]:
        both("kid", "battle_start", {"id": i}); return
    cur = [o["data"] for o in start]
    while True:
        wrong = mistakes > 0
        mistakes -= 1
        out = [s.ask("kid", "battle_answer", {"value": "nope" if wrong else solve(cur[k]["q"], cur[k]["code"])}) for k, s in enumerate(sides)]
        global steps, failures
        steps += 1
        strip = lambda o: {k: v for k, v in o["data"].items() if k not in ("next", "answer")} if o["ok"] else o
        if strip(out[0]) != strip(out[1]):
            failures += 1
            print("DIFF battle", i, strip(out[0]), strip(out[1]))
        if not out[0]["ok"] or "result" in out[0]["data"]: return
        cur = [o["data"]["next"] for o in out]

def trial(i, good=True):
    start = [s.ask("kid", "trial_start", {"id": i}) for s in sides]
    if not start[0]["ok"] or not start[1]["ok"]:
        both("kid", "trial_start", {"id": i}); return
    solver = game.TRIAL[i]["solve"]
    out = [s.ask("kid", "trial_check", {"id": i, "key": start[k]["data"]["key"],
                 "outputs": [repr(solver(a)) if good else "x" for a in start[k]["data"]["args"]]}) for k, s in enumerate(sides)]
    global steps, failures
    steps += 1
    strip = lambda o: {k: v for k, v in o["data"].items() if k != "fail"} if o["ok"] else o
    if strip(out[0]) != strip(out[1]):
        failures += 1
        print("DIFF trial", i, out[0], out[1])

def settle():
    both("kid", "claim"); both("kid", "state")

# ---------- the script ----------
both("kid", "state")
both("kid", "lesson", {"id": "py2"}); both("kid", "battle_start", {"id": "daily"}); both("kid", "battle_start", {"id": "sprite"})
both("kid", "trial_start", {"id": "double"}); both("kid", "nothing"); both("web", "overview")
lesson("py1", 3); lesson("py1", 1); lesson("py1"); settle()
for l in content.LESSONS: lesson(l["id"], 1 if l["id"] in ("py3", "lx2") else 0)
settle()
battle("daily", 3); battle("daily"); battle("daily")
battle("golem"); battle("sprite", 3); battle("sprite", 1); battle("sprite")
battle("golem"); battle("sentinel"); battle("wyrm", 3); battle("wyrm", 3); battle("wyrm", 3); battle("wyrm")
trial("evens"); trial("double", False)
for t in game.TRIALS: trial(t["id"])
trial("double"); settle()
for coin in ("b", "s", "g", "x"): both("kid", "exchange", {"coin": coin})
for item in ("fSapphire", "fSapphire", "fSapphire", "tAurora", "fRose", "fObsidian", "heart", "clock", "shield", "game", "time", "time", "dinner", "movie", "nothing", "tRoyal"):
    both("kid", "buy", {"item": item})
both("kid", "wall", {"wall": "dunes"}); both("kid", "wall", {"wall": "moon"}); both("kid", "read_messages")
both("kid", "code_ok"); both("kid", "code_ok"); both("kid", "reading_done"); both("kid", "reading_start")
time.sleep(1.2); both("kid", "reading_done"); both("kid", "reading_done"); settle()
both("kid", "heartbeat", {"app": "x"}); both("kid", "site_blocked", {"host": "bad.example"}); both("kid", "quest_done", {"id": "none"})
for p in ("wrong-password-1",) * 6: both("web", "login", {"password": p})
both("kid", "parent_here", {"password": "a-long-password", "minutes": 30})
for k, s in enumerate(sides):
    s.proc.terminate(); s.proc.wait()
    s.proc = subprocess.Popen((PYOLD, [NEW])[k], env=s.env)
    time.sleep(0.8)
for s in sides: s.token = s.ask("web", "login", {"password": "a-long-password"})["data"]["token"]
both("web", "overview")
both("web", "message", {"text": "  hello  "}); both("web", "message", {"text": ""}); both("web", "give", {"coin": "g", "n": 40}); both("web", "give", {"coin": "z", "n": 1})
both("web", "give", {"coin": "g", "n": 40}); both("kid", "buy", {"item": "time"}); both("kid", "buy", {"item": "dinner"})
both("web", "quest_add", {"title": "Tidy desk", "detail": "today", "xp": 500}); both("web", "quest_add", {"title": ""})
ids = [s.ask("web", "overview", {})["data"] for s in sides]
both("kid", "quest_done", per=lambda k: {"id": ids[k]["quests"][0]["id"]})
both("web", "quest_review", per=lambda k: {"id": ids[k]["quests"][0]["id"], "approve": True})
for n in range(min(2, len(ids[0]["requests"]))):
    both("web", "request", per=lambda k: {"id": ids[k]["requests"][n]["id"], "approve": n == 0})
both("web", "item_add", {"title": "Ice cream", "coin": "s", "n": 4})
ids = [s.ask("web", "overview", {})["data"] for s in sides]
both("kid", "buy", per=lambda k: {"item": ids[k]["items"][-1]["id"]})
both("web", "item_delete", per=lambda k: {"id": ids[k]["items"][-1]["id"]})
both("web", "settings", {"daily_minutes": 9999, "weekend_minutes": "60", "bed_on": "22:00", "bed_enabled": False, "weekend": "fri-sat",
                         "allowed_sites": ["https://www.Example.org/a/b", "bad site", "quran.com"], "blocked": ["Firefox", ""]})
both("web", "settings", {"bed_on": "25:00"})
both("web", "lock", {"on": True, "note": "dinner"}); both("kid", "state"); both("kid", "parent_here", {"password": "nope"})
both("kid", "parent_here", {"password": "a-long-password", "minutes": 30}); both("web", "add_time", {"minutes": 9999})
both("web", "password", {"old": "a-long-password", "new": "short"}); both("web", "power", {"action": "melt"})
both("web", "delete_everything"); both("web", "logout"); both("web", "overview")
for s in sides: s.proc.terminate(); s.proc.wait()
print(steps, "steps compared,", failures, "differ")
final = [json.load(open(s.dir + "/var/state.json")) for s in sides]
for k in ("xp", "wallet", "done", "stars", "bosses", "trials", "badges", "owned", "stats", "settings", "skin", "accent", "wall", "streak"):
    a, b = final[0][k], final[1][k]
    if k == "settings": b = {x: v for x, v in b.items() if x not in ("only_installed", "game_minutes")}
    if a != b: print("FINAL differs:", k, a, b)
print("final: xp", final[1]["xp"], "wallet", final[1]["wallet"], "bosses", len(final[1]["bosses"]), "trials", len(final[1]["trials"]), "medals", len(final[1]["badges"]))
sys.exit(1 if failures else 0)
