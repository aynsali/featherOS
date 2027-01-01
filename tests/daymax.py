""""Most in a day": the normal screen time is what the child gets, passes and rewards can add to it, and the
day stops at the most the parent set. Run as root:  python3 tests/daymax.py /path/to/featherd"""
import datetime, json, os, sys, time
exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("start()\ntry:")[0])
env["TZ"] = "Etc/GMT"

def today(back=0): return (datetime.datetime.now(datetime.timezone.utc).date() - datetime.timedelta(back)).isoformat()
def left_today():
    n = datetime.datetime.now(datetime.timezone.utc)
    return 86400 - (n.hour * 3600 + n.minute * 60 + n.second)
def passes(): return [t for t in state()["journey"]["tokens"] if t["kind"] == "screen"]
def hours(): s = state(); return s["limit"] / 3600, s["day_max"] / 3600

def edit(change):
    stop()
    s = json.load(open(STATE))
    change(s)
    json.dump(s, open(STATE, "w"))
    start()

def fresh(s, normal=120, most=240, used=0, held=()):
    s["settings"]["daily_minutes"] = s["settings"]["weekend_minutes"] = normal
    s["settings"]["day_max"] = most
    s["settings"]["bed_enabled"] = False
    s["tokens"] = [{"id": "pass%d" % i, "kind": "screen", "minutes": m, "at": 1, "gift": False, "state": "held", "until": ""} for i, m in enumerate(held)]
    s["screen_owed"], s["lock"], s["requests"], s["override_until"] = 0, {"manual": False, "note": ""}, [], 0
    s["today"].update(date=today(), used=used, bonus=0, added=0, taken=0)
    s["today"].pop("over_max", None)
    s["today"].pop("passes_used", None)
    s.pop("saved_through", None)
    for k in [k for k in s["today"] if k.startswith("token_")]: del s["today"][k]

start()
try:
    if left_today() < 7 * 3600:
        print("daymax: too close to midnight (UTC) to test adding time; run it earlier"); sys.exit(2)
    check("a new computer has four hours as the most", state()["settings"]["day_max"] == 240)

    # ---- an earlier version's settings ----
    def old(normal):
        def change(s):
            s["settings"].pop("day_max", None)
            s["settings"]["daily_minutes"], s["settings"]["weekend_minutes"] = 60, normal
        return change
    edit(old(120))
    check("upgrading gives four hours", state()["settings"]["day_max"] == 240, state()["settings"]["day_max"])
    edit(old(300))
    check("or the longest normal day, so nobody loses time", state()["settings"]["day_max"] == 300, state()["settings"]["day_max"])

    def added(s):
        old(300)(s)
        s["settings"]["daily_minutes"] = 300
        s["today"]["bonus"] = 900
    edit(added)
    check("time already added on the day of the upgrade stays", state()["limit"] == 300 * 60 + 900, state()["limit"])

    # ---- the parent's rules ----
    edit(fresh)
    web("settings", {"day_max": 180})
    check("the parent sets it", state()["settings"]["day_max"] == 180 and state()["day_max"] == 180 * 60)
    check("and it is logged", any("most in a day to 3 h" in e["text"] for e in state()["events"]), state()["events"][:3])
    r = web("settings", {"day_max": 60})
    check("it cannot be lower than the normal time", state()["settings"]["day_max"] == 120 and "to match" in r["data"].get("said", ""), (state()["settings"]["day_max"], r["data"].get("said")))
    web("settings", {"daily_minutes": 300, "weekend_minutes": 300})
    check("a longer normal day takes it up with it", state()["settings"]["day_max"] == 300)
    web("settings", {"day_max": 5000})
    check("and it is never more than 24 hours", state()["settings"]["day_max"] == 1440)

    # ---- passes and rewards stop there ----
    edit(lambda s: fresh(s, most=150, held=[60]))
    r = kid("token_use", {"id": "pass0"})
    check("a pass that partly fits is used in part", r["ok"] and state()["limit"] == 150 * 60 and [t["minutes"] for t in passes()] == [30], (r, passes()))
    r = kid("token_use", {"id": "pass0"})
    check("when nothing fits it is kept, and the child is told", not r["ok"] and "reached today's maximum" in r.get("error", "") and [t["minutes"] for t in passes()] == [30], r)
    web("settings", {"day_max": 240})
    check("raising the most lets it be used", kid("token_use", {"id": "pass0"})["ok"] and state()["limit"] == 180 * 60 and passes() == [], state()["limit"])

    edit(lambda s: (fresh(s, most=150), s.update(screen_owed=100), s["today"].update(date=today(1))))
    time.sleep(2)
    stop(); kept = json.load(open(STATE)); start()
    check("a goal's reward stops at the most, and the rest stays owed", state()["limit"] == 150 * 60 and kept["screen_owed"] == 70, (state()["limit"], kept["screen_owed"]))

    edit(lambda s: (fresh(s, normal=240, most=240, held=[10])))
    r = kid("token_use", {"id": "pass0"})
    check("when the normal time is the most, a pass waits", not r["ok"] and len(passes()) == 1, r)

    # ---- the parent adds by hand ----
    edit(lambda s: fresh(s, most=150))
    r = web("add_time", {"minutes": 60})
    check("adding by hand stops at the most unless asked", state()["limit"] == 150 * 60 and "maximum is 2 h 30 min" in r["data"]["said"], (state()["limit"], r["data"].get("said")))
    r = web("add_time", {"minutes": 60, "over": True})
    check("and goes past it when the parent says so", state()["limit"] == 210 * 60 and state()["day_max"] == 210 * 60, (hours(), r["data"].get("said")))
    check("which is logged", any("past today's maximum" in e["text"] for e in state()["events"]))
    check("the usual most stays as it was", state()["settings"]["day_max"] == 150)
    web("adjust", {"what": "screen", "amount": -30})
    check("taking time back takes it at once", state()["limit"] == 180 * 60, state()["limit"])
    edit(lambda s: s.update(tokens=[{"id": "fill0", "kind": "screen", "minutes": 30, "at": 1, "gift": False, "state": "held", "until": ""}]))
    check("and a pass cannot fill it up again", not kid("token_use", {"id": "fill0"})["ok"] and state()["limit"] == 180 * 60, state()["limit"])
    web("adjust", {"what": "screen", "amount": 15, "over": True})
    check("the parent's own buttons ask the same way", state()["limit"] == 195 * 60, state()["limit"])
    edit(lambda s: s["today"].update(date=today(1)))
    time.sleep(2)
    check("going past it is for that day only", state()["day_max"] == 150 * 60 and state()["limit"] == 120 * 60, hours())

    # ---- the parent at the laptop ----
    edit(lambda s: fresh(s, most=150, used=150 * 60))
    edit(lambda s: s["today"].update(bonus=1800))
    r = kid("parent_here", {"password": "a-long-password", "minutes": 30})
    check("at the lock screen the parent is asked first", r["ok"] and r["data"].get("over") is True and r["data"]["max"] == 150 and state()["limit"] == 150 * 60, r)
    r = kid("parent_here", {"password": "a-long-password", "minutes": 30, "over": True})
    check("and can add it anyway", r["ok"] and state()["limit"] == 180 * 60 and state()["lock"] == "", (r, state()["limit"], state()["lock"]))

    # ---- time bought with coins, waiting for a yes ----
    def asking(room):
        def change(s):
            fresh(s, most=120 + room)
            s["requests"] = [{"id": "req1", "item": "x", "title": "15 more minutes", "cost": {"b": 5}, "kind": "time", "status": "waiting", "at": 1}]
        return change
    edit(asking(0))
    r = web("request", {"id": "req1", "approve": True})
    check("with the day full a request stays open", not r["ok"] and "maximum" in r.get("error", "") and state()["requests"][0]["status"] == "waiting", r)
    check("and can be given past the most", web("request", {"id": "req1", "approve": True, "over": True})["ok"] and state()["limit"] == 135 * 60, state()["limit"])
    edit(asking(5))
    web("request", {"id": "req1", "approve": True})
    check("what does not fit is kept as a pass", state()["limit"] == 125 * 60 and [t["minutes"] for t in passes()] == [10], (state()["limit"], passes()))

    # ---- lowering it during the day ----
    edit(lambda s: fresh(s, most=400, held=[120]))
    kid("token_use", {"id": "pass0"})
    web("settings", {"day_max": 180})
    check("lowering it counts at once", state()["limit"] == 180 * 60, state()["limit"])
    web("settings", {"day_max": 400})
    check("and raising it again gives the time back", state()["limit"] == 240 * 60, state()["limit"])

    edit(lambda s: (fresh(s, most=400, used=200 * 60), s["today"].update(bonus=7200)))
    kid("heartbeat", {})
    web("settings", {"day_max": 180})
    s = state()
    check("if that would end the day at once, there are five minutes' warning", 0 < s["limit"] - s["used"] <= 300 and s["lock"] == "", (s["limit"], s["used"], s["lock"]))

    # ---- what does not change ----
    edit(lambda s: fresh(s, normal=120, most=1440))
    edit(lambda s: s["today"].update(date=today(1)))
    time.sleep(2)
    check("saved time is still worked out from the normal time", [t["minutes"] for t in passes()] == [96], passes())
    edit(lambda s: fresh(s, held=[30]))
    now = datetime.datetime.now(datetime.timezone.utc)
    web("settings", {"bed_enabled": True, "bed_on": (now - datetime.timedelta(minutes=5)).strftime("%H:%M"), "bed_off": (now + datetime.timedelta(hours=1)).strftime("%H:%M")})
    r = kid("token_use", {"id": "pass0"})
    check("bedtime still comes first", state()["lock"] == "bedtime" and not r["ok"] and "bedtime" in r.get("error", ""), r)

    # ---- the old limit on passes is gone ----
    edit(fresh)
    web("journey_save", {"screen_cap": 10})
    check("the old limit on passes is gone", "screen_cap" not in web("overview")["data"]["journey"]["rules"] or web("overview")["data"]["journey"]["rules"]["screen_cap"] != 10)
    edit(lambda s: (fresh(s, held=[60]), s.setdefault("journey", {}).setdefault("rules", {}).update(screen_cap=0)))
    check("and an old saved one is ignored", kid("token_use", {"id": "pass0"})["ok"] and state()["limit"] == 180 * 60, state()["limit"])
finally:
    stop()
print("daymax: all as expected" if not bad else "daymax: %d wrong" % bad)
sys.exit(1 if bad else 0)
