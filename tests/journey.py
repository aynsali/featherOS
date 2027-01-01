"""Ranks, the 2x boost, seasons, tokens, gifts and the growth curve.
Run as root:  python3 tests/journey.py /path/to/featherd"""
import datetime, hashlib, json, os, pwd, socket, subprocess, sys, tempfile, time

exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("\nstart()\n")[0])

def ago(n): return (datetime.date.today() - datetime.timedelta(days=n)).isoformat()
def edit(change):
    stop()
    data = json.load(open(STATE))
    change(data)
    json.dump(data, open(STATE, "w"))
    start()
def j(): return state()["journey"]
def xp_at(n): return 100 * (n - 1) + 15 * (n - 1) * (n - 2)

# the login screen's two pictures, as the installer leaves them
import subprocess
theme = home + "/theme"; os.mkdir(theme)
subprocess.run([ROOT + "/bin/feather-shell", "--render-login", theme, "1366x768", "kid"], env=env, check=True, capture_output=True)
env["FEATHER_LOGIN"] = theme
installed = open(theme + "/panel.png", "rb").read()

start()
try:
    st = state()
    check("the first season starts with what the child has", j()["season"]["n"] == 1 and st["xp"] == st["xp_total"] and st["level"] == 1 and st["rank"] == "Hatchling", (st["level"], st["rank"]))
    subject = web("subject_save", {"title": "Maths", "kind": "academic"})["data"]["made"]
    chap = web("chapter_save", {"subject": subject, "title": "One"})["data"]["made"]
    card = {"type": "type", "q": "Type a", "answer": "a"}
    topics = [web("topic_save", {"chapter": chap, "title": "T%d" % i, "cards": [card]})["data"]["made"] for i in range(4)]
    def lesson(t, wait=0):
        kid("lesson", {"id": t}); time.sleep(wait)
        return kid("answer", {"id": t, "step": 0, "value": "a"})["data"]

    # ---------- the boost ----------
    plain = lesson(topics[0], 1.1)
    check("study time is counted while answering", j()["boost"]["progress"] >= 1 and not j()["boost"]["left"], j()["boost"])
    edit(lambda d: d["boost"].update({"progress": 15 * 60 - 1}))
    before = state()["xp"]
    doubled = lesson(topics[1], 1.2)
    check("15 minutes of study brings the first 2x", j()["boost"]["left"] > 590 and j()["boost"]["given"] == 1, j()["boost"])
    check("and what is earned during it is doubled", doubled["gained"] == 2 * plain["gained"] and state()["xp"] - before >= 2 * plain["gained"], (plain, doubled))
    check("the next one needs a little more", j()["boost"]["need"] == 20 * 60, j()["boost"])
    web("journey_save", {"boost": False})
    edit(lambda d: d["boost"].update({"progress": 3600, "left": 0}))
    lesson(topics[2], 1.1)
    check("a parent can switch it off", not j()["boost"]["left"], j()["boost"])

    # ---------- tokens ----------
    check("no coins, no token", not kid("token_buy", {"item": "screen30"})["ok"])
    web("give", {"coin": "g", "n": 40}); web("give", {"coin": "s", "n": 40})
    gold = state()["wallet"]["g"]
    check("a token costs coins", kid("token_buy", {"item": "screen15"})["ok"] and state()["wallet"]["g"] == gold - 3 and len(j()["tokens"]) == 1, j()["tokens"])
    first = j()["tokens"][0]["id"]
    edit(lambda d: None)
    check("and is still there after a restart", [t["id"] for t in j()["tokens"]] == [first])
    web("settings", {"bed_enabled": False})
    limit = state()["limit"]
    web("settings", {"daily_minutes": limit // 60, "weekend_minutes": limit // 60, "day_max": limit // 60 + 30})   # room for half an hour more today
    check("using it adds the minutes to today", kid("token_use", {"id": first})["ok"] and state()["limit"] == limit + 900 and not j()["tokens"], (limit, state()["limit"]))
    check("it cannot be used twice", not kid("token_use", {"id": first})["ok"] and state()["limit"] == limit + 900)
    kid("token_buy", {"item": "screen20"})
    second = j()["tokens"][0]["id"]
    check("no more than the daily cap: only what still fits is used", kid("token_use", {"id": second})["ok"] and state()["limit"] == limit + 1800, state()["limit"])
    check("and the rest of the token is kept", [t["minutes"] for t in j()["tokens"]] == [5], j()["tokens"])
    check("with the day full it is refused", not kid("token_use", {"id": second})["ok"] and state()["limit"] == limit + 1800)
    web("settings", {"day_max": 300}); web("journey_save", {"token_approval": True})
    kid("token_use", {"id": second})
    asked = [r for r in state()["requests"] if r["kind"] == "token" and r["status"] == "waiting"]
    check("a parent can ask to approve first", j()["tokens"][0]["state"] == "asked" and len(asked) == 1 and state()["limit"] == limit + 1800, asked)
    check("approving it adds the time", web("request", {"id": asked[0]["id"], "approve": True})["ok"] and state()["limit"] == limit + 2100 and not j()["tokens"], state()["limit"])
    web("journey_save", {"token_approval": False})
    kid("token_buy", {"item": "game15"}); game = state()["game_left"]
    third = j()["tokens"][0]["id"]
    check("a game pass adds game time", kid("token_use", {"id": third})["ok"] and state()["game_left"] == game + 900, state()["game_left"])
    kid("token_buy", {"item": "screen15"}); fourth = j()["tokens"][0]["id"]
    web("lock", {"on": True})
    check("a parent's lock stops tokens", not kid("token_use", {"id": fourth})["ok"])
    web("lock", {"on": False})
    now = datetime.datetime.now()
    web("settings", {"bed_enabled": True, "bed_on": (now - datetime.timedelta(minutes=5)).strftime("%H:%M"), "bed_off": (now + datetime.timedelta(hours=1)).strftime("%H:%M")})
    check("so does bedtime", not kid("token_use", {"id": fourth})["ok"] and len(j()["tokens"]) == 1)
    web("settings", {"bed_enabled": False})

    # ---------- gifts ----------
    coins = state()["wallet"]["s"]
    web("gift", {"kind": "coins", "coin": "s", "amount": 7, "note": "Well done"})
    web("gift", {"kind": "game", "minutes": 30})
    web("gift", {"kind": "card", "card": "nebula"})
    web("gift", {"kind": "own", "title": "Ice cream on Friday"})
    check("gifts arrive", state()["wallet"]["s"] == coins + 7 and len(j()["gifts"]) == 4 and any(t["gift"] for t in j()["tokens"]), j()["gifts"])
    check("a gifted card can be worn", kid("profile_save", {"card": "nebula"})["ok"] and j()["profile"]["card"] == "nebula")
    check("a locked one cannot", not kid("profile_save", {"card": "crown"})["ok"])
    check("the child cannot send gifts", not kid("gift", {"kind": "coins", "amount": 500})["ok"])
    kid("gift_open", {"id": j()["gifts"][0]["id"]})
    check("an opened gift is marked", j()["gifts"][0]["seen"])

    web("settings", {"game_day_max": 0})
    check("no game pass is sold while games are set to no time", not kid("token_buy", {"item": "game60"})["ok"])
    check("nor given", not web("gift", {"kind": "game", "minutes": 60})["ok"])
    web("settings", {"game_day_max": 30, "game_minutes": 0})
    check("a pass longer than a day's games is fine, as it is used in parts", web("gift", {"kind": "game", "minutes": 60})["ok"])
    long_one = [t["id"] for t in j()["tokens"] if t["minutes"] == 60][0]
    web("adjust", {"what": "game", "amount": -240})
    used = kid("token_use", {"id": long_one})
    left = [t["minutes"] for t in j()["tokens"] if t["id"] == long_one]
    check("only what fits today is taken from it", used["ok"] and left == [30] and state()["game_left"] == 30 * 60, (used, left, state()["game_left"]))

    # ---------- the season ----------
    web("season_save", {"kind": "steps", "count": 10})
    def ending(done, level):
        def change(d):
            d["season"].update({"start": ago(90), "end": ago(0), "xp": xp_at(level)})
            d["credit"] = {"p:x%d" % i: {"app": "academic", "xp": 1, "day": ago(10)} for i in range(done)}
            d["done"], d["notes_read"], d["watch"] = {}, {}, {}
        return change
    edit(ending(8, 40))
    s1 = j()["season"]
    check("level 40, 80% of the goal, 20% taken off: start at 24", s1["n"] == 2 and state()["level"] == 24 and s1["recap"]["level"] == 40 and s1["recap"]["percent"] == 80, (state()["level"], s1["recap"]))
    check("coins and cards stay", state()["wallet"]["g"] > 0 and j()["profile"]["card"] == "nebula" and state()["level"] < state()["best_level"] + 100)
    kid("recap_seen")
    check("the recap is shown once", j()["season"]["recap"] is None)
    edit(ending(11, 24))
    s2 = j()["season"]
    check("110% of the goal is the ultimate finish", s2["n"] == 3 and s2["recap"]["ultimate"] and any(c["id"] == "crown" and c["open"] for c in j()["cards"]), s2["recap"])
    check("finishing it all still takes the 20% off", state()["level"] == 19, state()["level"])
    edit(ending(0, 3))
    check("never below level 1", state()["level"] == 1)

    # ---------- the growth curve ----------
    def studied(d):
        d["study_time"] = {ago(0): 10 * 3600}
        d["done"], d["notes_read"], d["watch"] = {}, {}, {}
        d["credit"] = {"p:y%d" % i: {"app": "academic", "xp": 1, "day": ago(0)} for i in range(7)}
        d["paid"] = []
    before = None
    edit(studied)
    g = j()["growth"]
    check("steps count more than hours, and hours stop at three", g["week"][-1] == 7 * 10 + 3 * 10, g["week"])
    wallet = state()["wallet"]
    check("reaching a tier pays once", g["tiers"][0]["got"] and state()["ready"] and j()["growth"]["tiers"][0]["got"], g["tiers"])
    n = len(state()["ready"]); state(); edit(lambda d: None)
    check("and only once", len(state()["ready"]) == n, (n, len(state()["ready"])))
    for _ in range(60):
        if open(theme + "/panel.png", "rb").read() != installed and not os.path.exists(theme + "/.new/panel.png"): break
        time.sleep(1)
    check("the login screen is drawn again with the profile card", open(theme + "/panel.png", "rb").read() != installed)
    check("the history lists what happened", any("Bought" in h["what"] for h in j()["history"]) and any("Gift" in h["what"] for h in j()["history"]))
finally:
    stop()
print("all as expected" if not bad else "%d BAD" % bad)
sys.exit(1 if bad else 0)
