"""Prayers: what the child may answer, what it earns and costs, what a missed one closes, and the parent's word.
The laptop's place and time zone are chosen so that it is about 13:00 there now: Fajr is over, Dhuhr is running.
Run as root:  python3 tests/salah.py /path/to/featherd"""
import datetime, json, os, sys, time

exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("\nstart()\n")[0])

offset = (13 - datetime.datetime.now(datetime.timezone.utc).hour) % 24
if offset > 12: offset -= 24
env["TZ"] = "<LOC>%d" % -offset if offset else "UTC0"
local = datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(hours=offset)
TODAY = local.date().isoformat()
def ago(n): return (local.date() - datetime.timedelta(n)).isoformat()

def edit(change):
    stop()
    d = json.load(open(STATE))
    change(d)
    json.dump(d, open(STATE, "w"))
    start()

def sal(): return state()["salah"]
def psal(): return web("overview")["data"]["salah"]
def money(): w = state()["wallet"]; return w["g"] * 100 + w["s"] * 10 + w["b"]
def answer(key, what, date=TODAY): return kid("salah_answer", {"date": date, "key": key, "answer": what})
def setp(key, what, date=TODAY): return web("salah_set", {"date": date, "key": key, "state": what})
def blocked(): return {b["what"]: b for b in state()["blocks"]}
def asked(): return [(a["date"], a["key"]) for a in sal()["ask"]]

def fresh(**settings):
    """A new day: nothing answered, nothing blocked, some coins and XP to lose."""
    def change(d):
        d["salah_days"], d["salah_full"], d["blocks"] = {}, [], []
        d["wallet"] = {"g": 5, "s": 0, "b": 0}
        d["xp"] = 5000
    edit(change)
    web("salah_save", dict({"on": True, "mode": "self", "lat": 23.81, "lng": offset * 15}, **settings))
    # switched on before this morning's Fajr
    def earlier(d): d["salah"]["since"] = time.time() - 9 * 3600
    edit(earlier)

start()
try:
    check("off until a parent switches it on", sal()["on"] is False and sal()["ask"] == [] and len(sal()["today"]) == 5, sal())
    check("the child cannot change the settings", not kid("salah_save", {"on": True})["ok"] and sal()["on"] is False)
    web("salah_save", {"on": True, "lat": 23.81, "lng": offset * 15})
    check("counting starts with the next prayer: no backlog", sal()["ask"] == [], sal()["ask"])
    check("and the child cannot answer an uncounted one", not answer("fajr", "ontime")["ok"])

    fresh()
    names = [t["key"] for t in sal()["today"]]
    running = [t["key"] for t in sal()["today"] if t["running"]]
    check("the day's five prayers, Dhuhr running", names == ["fajr", "dhuhr", "asr", "maghrib", "isha"] and running == ["dhuhr"], sal()["today"])
    check("it asks for the ended one and the running one", asked() == [(TODAY, "fajr"), (TODAY, "dhuhr")], asked())
    check("a running prayer cannot be marked missed", not answer("dhuhr", "missed")["ok"])
    check("a prayer that has not begun cannot be ticked", not answer("isha", "ontime")["ok"])

    coins, xp = money(), state()["xp"]
    check("the running one ticked on time", answer("dhuhr", "ontime")["ok"] and asked() == [(TODAY, "fajr")])
    check("pays XP and coins at once", state()["xp"] >= xp + 50 and any("Dhuhr" in str(r) for r in state()["ready"]), (xp, state()["xp"], state()["ready"]))
    check("the answer is final for the child", not answer("dhuhr", "missed")["ok"] and not answer("dhuhr", "qadha")["ok"])

    coins = money()
    check("Qadha for the ended one", answer("fajr", "qadha")["ok"] and asked() == [])
    check("costs a few coins", money() == coins - 10, (coins, money()))
    check("and closes nothing", not blocked(), blocked())

    fresh()
    coins, xp = money(), state()["xp"]
    check("Missed", answer("fajr", "missed")["ok"])
    check("takes 30 at once", money() == coins - 30 and state()["xp"] == xp - 30, (money(), state()["xp"]))
    b = blocked()
    check("closes build and games, saying why", set(b) == {"group:build", "group:play"} and "Fajr" in b["group:play"]["reason"] and b["group:play"]["by"] == "prayer"
          and "games" not in state()["apps_on"] and "build" not in state()["apps_on"], b)
    check("study stays open", "academic" in state()["apps_on"] and "quran" in state()["apps_on"])
    check("Qadha waits before it opens", not kid("salah_qadha", {"date": TODAY, "key": "fajr"})["ok"])
    coins = money()
    for _ in range(3):
        kid("heartbeat", {"break": False}); time.sleep(2.2)
    check("coins go down while the desktop is in use", money() <= coins - 3, (coins, money()))
    coins = money()
    for _ in range(3):
        kid("heartbeat", {"break": True}); time.sleep(2.2)
    check("not on a break", money() >= coins - 3, (coins, money()))
    coins = money()
    for _ in range(2):
        kid("heartbeat", {"break": True}); time.sleep(2.2)
    check("and stays there", money() == coins, (coins, money()))
    kid("heartbeat", {"break": False})
    check("Qadha then lifts the block", kid("salah_qadha", {"date": TODAY, "key": "fajr"})["ok"] and not blocked() and "games" in state()["apps_on"], blocked())
    coins = money(); time.sleep(3)
    check("and stops the loss", money() == coins)

    fresh()
    answer("fajr", "missed")
    row = blocked()["group:play"]
    check("a parent can lift it", web("unblock", {"id": row["id"]})["ok"] and "group:play" not in blocked())
    time.sleep(2.5)
    check("and it stays lifted", "group:play" not in blocked() and "group:build" in blocked(), blocked())

    # ---------- left over from yesterday ----------
    fresh()
    def yesterday(d):
        d["salah"]["since"] = time.time() - 40 * 3600
        d["salah_days"] = {ago(1): {"fajr": {"state": "missed", "by": "child", "at": 1, "missed_at": time.time() - 30 * 3600}}}
    edit(yesterday)
    time.sleep(2.5)
    left = [b for b in state()["blocks"] if b["id"].startswith("salah-left")]
    check("a prayer left from yesterday closes build and games for a day", {b["what"] for b in left} == {"group:build", "group:play"}
          and all(86000 < b["until"] - b["since"] <= 86400 for b in left), left)
    check("Qadha stops the loss but not the day", kid("salah_qadha", {"date": ago(1), "key": "fajr"})["ok"]
          and [b["id"] for b in state()["blocks"] if b["id"].startswith("salah-left")] and not [b for b in state()["blocks"] if b["id"].startswith("salah-missed")], state()["blocks"])
    for b in [b for b in state()["blocks"]]: web("unblock", {"id": b["id"]})
    time.sleep(2.5)
    check("only the parent lifts it, and it stays lifted", not state()["blocks"], state()["blocks"])

    # ---------- a late On time goes to the parent ----------
    fresh()
    coins = money()
    answer("fajr", "ontime")
    r = psal()["review"]
    check("On time chosen after its time waits for the parent", [x["key"] for x in r] == ["fajr"] and r[0]["late"], r)
    check("and is not paid yet", money() == coins)
    check("the parent agrees and it is paid", web("salah_ok", {"date": TODAY, "key": "fajr"})["ok"] and psal()["review"] == [] and any("Fajr" in str(x) for x in state()["ready"]))
    answer("dhuhr", "ontime")
    coins = money()
    check("a parent's harsher word on the child's answer costs 100 coins", setp("dhuhr", "missed")["ok"] and money() == coins - 100 - 30, (coins, money()))
    check("and starts the block", "group:play" in blocked())
    coins = money()
    check("changing it again costs no second fine", setp("dhuhr", "qadha")["ok"] and setp("dhuhr", "missed")["ok"] and money() == coins - 30, (coins, money()))
    check("a parent's kinder word costs nothing and lifts the block", setp("dhuhr", "excused")["ok"] and not blocked(), blocked())
    check("the child cannot use the parent's word", not kid("salah_set", {"date": TODAY, "key": "dhuhr", "state": "ontime"})["ok"])
    check("an odd date is refused", not setp("fajr", "ontime", "abcdefghij")["ok"] and not setp("fajr", "ontime", "2099-01-01")["ok"])

    # ---------- partial and full supervision ----------
    fresh(mode="partial")
    coins = money()
    answer("dhuhr", "ontime")
    check("partial: every answer waits for the parent", money() == coins and [x["key"] for x in psal()["review"]] == ["dhuhr"])
    answer("fajr", "missed")
    check("partial: a miss closes things at once", "group:play" in blocked())
    kid("salah_qadha", {"date": TODAY, "key": "fajr"}) or time.sleep(0)
    time.sleep(2.2)
    kid("salah_qadha", {"date": TODAY, "key": "fajr"})
    check("partial: and Qadha lifts at once, still to be reviewed", not blocked() and {x["key"] for x in psal()["review"]} == {"fajr", "dhuhr"}, (blocked(), psal()["review"]))

    fresh(mode="full")
    check("full: the child cannot tick", not answer("dhuhr", "ontime")["ok"] and sal()["ask"] == [] and sal()["waiting"] == 2, sal())
    time.sleep(2.2)
    check("full: nothing closes while the parent has not answered", not blocked())
    check("full: the parent sees what waits", len(psal()["review"]) == 2, psal()["review"])
    setp("fajr", "ontime")
    m = state()["moments"]
    check("full: the child is told", any("MashaAllah, you have prayed Fajr." == x["title"] for x in m), m)
    setp("dhuhr", "missed")
    check("full: Missed closes things", "group:play" in blocked())
    check("full: the child cannot choose Qadha", not kid("salah_qadha", {"date": TODAY, "key": "dhuhr"})["ok"])

    # ---------- settings ----------
    web("salah_save", {"on": False})
    check("switching it off opens everything", not [b for b in state()["blocks"] if b["by"] == "prayer"] and sal()["ask"] == [], state()["blocks"])
    before = sal()["today"][4]["start"]
    web("salah_save", {"on": True, "shift": [0, 0, 0, 0, 7]})
    check("a parent can move a prayer by minutes", sal()["today"][4]["start"] == before + 420)
    h = sal()["hijri"]
    web("salah_save", {"hijri_month": "%d-%d" % (h["year"], h["month"]), "hijri_shift": 1})
    h2 = sal()["hijri"]
    check("and the Hijri month by a day for the moon sighting", h2["day"] == h["day"] - 1 or (h["day"] == 1 and h2["month"] != h["month"]), (h, h2))
finally:
    stop()
print("salah: all as expected" if not bad else "salah: %d wrong" % bad)
sys.exit(1 if bad else 0)
