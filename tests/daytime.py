"""A day's screen time never passes 24 hours, and part of what was left unused becomes a pass.
Run as root:  python3 tests/daytime.py /path/to/featherd"""
import datetime, json, os, sys, time
exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("start()\ntry:")[0])
env["TZ"] = "Etc/GMT"   # the day of this test and of the service is the same one, wherever it is run

def today(back=0): return (datetime.datetime.now(datetime.timezone.utc).date() - datetime.timedelta(back)).isoformat()
def left_today():
    n = datetime.datetime.now(datetime.timezone.utc)
    return 86400 - (n.hour * 3600 + n.minute * 60 + n.second)
def passes(): return [t for t in state()["journey"]["tokens"] if t["kind"] == "screen"]

def edit(change):   # stop, change what is kept, start again
    stop()
    s = json.load(open(STATE))
    change(s)
    json.dump(s, open(STATE, "w"))
    start()

def fresh(s, minutes=120, most=1440):
    s["settings"]["daily_minutes"] = s["settings"]["weekend_minutes"] = minutes
    s["settings"]["day_max"] = most
    s["settings"]["bed_enabled"] = False
    s["tokens"], s["screen_owed"], s["lock"] = [], 0, {"manual": False, "note": ""}
    s["today"].update(date=today(), used=0, bonus=0, added=0, taken=0)
    s.pop("saved_through", None)
    s["today"].pop("passes_used", None)
    for k in [k for k in s["today"] if k.startswith("token_")]: del s["today"][k]

start()
try:
    if left_today() < 7 * 3600:
        print("daytime: too close to midnight (UTC) to test adding time; run it earlier"); sys.exit(2)
    edit(fresh)
    # ---- the cap ----
    said = ""
    for i in range(8):
        said = web("add_time", {"minutes": 240})["data"].get("said", "")
    s = state()
    check("the parent cannot pass the end of the day", s["limit"] <= 86400 and s["limit"] - s["used"] <= left_today() + 60, (s["limit"], left_today()))
    check("and is told how much was really added", "Nothing added" in said or " of " in said, said)
    before = state()["limit"]
    web("adjust", {"what": "screen", "amount": -15})
    check("taking 15 minutes away shows at once", state()["limit"] == before - 900, (before, state()["limit"]))

    edit(lambda s: (fresh(s), s["today"].update(bonus=400000)))
    check("a bonus kept from before is cut to a day", state()["limit"] == 86400, state()["limit"])

    edit(lambda s: (fresh(s), s.update(screen_owed=3000), s["today"].update(date=today(1), used=120 * 60)))
    time.sleep(2)
    stop(); kept = json.load(open(STATE)); start()
    added = kept["today"]["bonus"] // 60
    check("a goal's minutes over the cap are still owed", added > 0 and kept["screen_owed"] == 3000 - added and kept["screen_owed"] > 0, (added, kept["screen_owed"]))

    def full(s):
        fresh(s)
        s["today"]["bonus"] = 86400 - 7200
        s["tokens"] = [{"id": "aaaaa", "kind": "screen", "minutes": 20, "at": 1, "gift": False, "state": "held", "until": ""}]
    edit(full)
    r = kid("token_use", {"id": "aaaaa"})
    check("a pass that would add nothing is kept, and says why", not r["ok"] and "maximum" in r.get("error", "") and len(passes()) == 1, r)

    def big(s):
        fresh(s, most=150)
        s["tokens"] = [{"id": "bbbbb", "kind": "screen", "minutes": 40, "at": 1, "gift": False, "state": "held", "until": ""}]
    edit(big)
    r = kid("token_use", {"id": "bbbbb"})
    check("a pass longer than what still fits is used in part", r["ok"] and state()["limit"] == 150 * 60 and [t["minutes"] for t in passes()] == [10], (r, passes()))
    r = kid("token_use", {"id": "bbbbb"})
    check("and the rest waits for another day", not r["ok"] and [t["minutes"] for t in passes()] == [10], r)

    # ---- saved time ----
    def three_days(s):
        fresh(s)
        s["today"].update(date=today(3), used=70 * 60)
    edit(three_days)
    time.sleep(2)
    def parts(): return [(p["day"], p["minutes"]) for t in passes() for p in t["parts"]]
    check("each ended day gives 80 percent of what was left", parts() == [(today(3), 40), (today(2), 96), (today(1), 96)], parts())
    check("all on one Saved time pass", [t["minutes"] for t in passes()] == [232], passes())
    later = lambda d: (datetime.date.fromisoformat(d) + datetime.timedelta(30)).isoformat()
    check("each day's minutes keep their own 30 days", all(p["until"] == later(p["day"]) for p in passes()[0]["parts"]) and passes()[0]["until"] == later(today(3)), passes())
    check("the child is told", any("3 days" in m["text"] for m in state()["messages"]), state()["messages"][:2])
    check("and it is in the log", any("Saved 50 minutes, added 40 to your Saved time pass" in e["text"] for e in state()["events"]))
    edit(lambda s: None)
    time.sleep(2)
    check("a restart gives nothing twice", len(parts()) == 3, passes())
    edit(lambda s: s["today"].update(date=today(1), used=0))
    time.sleep(2)
    check("setting the day back gives nothing twice", len(parts()) == 3, passes())

    edit(fresh)
    web("add_time", {"minutes": 30})
    edit(lambda s: s["today"].update(date=today(1)))
    time.sleep(2)
    check("added time is not saved again", [t["minutes"] for t in passes()] == [96], passes())

    edit(fresh)
    web("adjust", {"what": "screen", "amount": -60})
    edit(lambda s: s["today"].update(date=today(1), used=20 * 60))
    time.sleep(2)
    check("time the parent took away is not saved", [t["minutes"] for t in passes()] == [32], passes())

    def nearly(s):
        fresh(s)
        s["today"].update(date=today(1), used=115 * 60)
    edit(nearly)
    time.sleep(2)
    check("under five minutes gives nothing", passes() == [], passes())

    def locked(s):
        fresh(s)
        s["today"].update(date=today(2))
        s["lock"] = {"manual": True, "note": ""}
    edit(locked)
    time.sleep(2)
    check("a day the parent had it locked gives nothing", passes() == [], passes())

    # ---- using a part of a pass, and what is not used ----
    def held(*tokens, **day):
        def change(s):
            fresh(s)
            s["tokens"] = list(tokens)
            s["today"].pop("passes_used", None)
        return change
    one = {"id": "ccccc", "kind": "screen", "minutes": 40, "at": 1, "gift": True, "state": "held", "until": ""}
    edit(held(one))
    r = kid("token_use", {"id": "ccccc", "minutes": 15})
    check("a part of a pass can be used", r["ok"] and state()["limit"] == 135 * 60 and [t["minutes"] for t in passes()] == [25], (r, passes()))
    edit(lambda s: s["today"].update(date=today(1), used=125 * 60))
    time.sleep(2)
    back = [t for t in passes() if t["id"] == "ccccc"]
    check("minutes taken and not used go back onto the pass", back and back[0]["minutes"] == 35, passes())
    check("the day's own time counts as used first, and nothing of it is saved", [t["id"] for t in passes()] == ["ccccc"], passes())

    edit(held(dict(one)))
    kid("token_use", {"id": "ccccc"})
    edit(lambda s: s["today"].update(date=today(1), used=100 * 60))
    time.sleep(2)
    got = {("saved" if t.get("saved") else t["id"]): t["minutes"] for t in passes()}
    check("a pass used up comes back whole, and the day's own time is saved at 80 percent", got == {"ccccc": 40, "saved": 16}, passes())

    edit(held({"id": "ddddd", "kind": "screen", "minutes": 30, "at": 1, "gift": False, "state": "held", "until": "", "saved": True,
               "parts": [{"day": today(3), "minutes": 10, "until": today(-5)}, {"day": today(2), "minutes": 20, "until": today(-6)}]}))
    kid("token_use", {"id": "ddddd", "minutes": 15})
    left = [(p["day"], p["minutes"]) for p in passes()[0]["parts"]]
    check("saved time is used oldest day first", left == [(today(2), 15)], left)
    edit(lambda s: s["today"].update(date=today(1), used=120 * 60))
    time.sleep(2)
    left = [(p["day"], p["minutes"]) for p in passes()[0]["parts"]]
    check("and goes back to the days it came from", left == [(today(3), 10), (today(2), 20)], left)

    edit(held({"id": "eeeee", "kind": "screen", "minutes": 30, "at": 1, "gift": False, "state": "held", "until": today(-1), "saved": True,
               "parts": [{"day": today(29), "minutes": 10, "until": today(1)}, {"day": today(2), "minutes": 20, "until": today(-1)}]}))
    check("a day's saved minutes run out on their own", [t["minutes"] for t in passes()] == [20], passes())

    edit(held(dict(one, minutes=25)))
    web("journey_save", {"token_approval": True})
    kid("token_use", {"id": "ccccc", "minutes": 10})
    asked = [r for r in state()["requests"] if r["kind"] == "token" and r["status"] == "waiting"]
    web("request", {"id": asked[0]["id"], "approve": True})
    check("with asking first, the part asked for is what is used", asked[0]["title"] == "10 minutes of screen time" and state()["limit"] == 130 * 60 and passes()[0]["minutes"] == 15, (asked, passes()))
    web("journey_save", {"token_approval": False})

    edit(fresh)
    check("the parent can set the percent", web("journey_save", {"saved_pass_percent": 0})["ok"])
    edit(lambda s: s["today"].update(date=today(2)))
    time.sleep(2)
    check("and switch it off", passes() == [], passes())
    web("journey_save", {"saved_pass_percent": 500})
    check("a percent past 100 is 100", web("overview")["data"]["journey"]["rules"]["saved_pass_percent"] == 100)
finally:
    stop()
print("daytime: all as expected" if not bad else "daytime: %d wrong" % bad)
sys.exit(1 if bad else 0)
