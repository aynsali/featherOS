"""My day (habits, routines, to-dos) and the Calendar.
Run as root:  python3 tests/yawmi.py /path/to/featherd"""
import datetime, json, os, sys, time
exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("start()\ntry:")[0])

def day(): return state()["yawmi"]
def titled(t): return next(x for x in day()["items"] if x["title"] == t)
def coins():
    s = state()   # what is earned waits in chests until claimed
    return sum(r["c"].get("s", 0) * 10 + r["c"].get("b", 0) + r["c"].get("g", 0) * 100 for r in s["ready"])
def save(who, **a): return (kid if who == "kid" else web)("day_save", a)
def approve(t, yes=True): return web("day_review", {"date": day()["day"], "id": titled(t)["id"], "approve": yes})
def bonus(): return any("Everything in My day" in m.get("what", m.get("why", "")) for m in state()["ready"])

start()
try:
    web("quest_add", {"title": "Tidy your desk", "xp": 20})
    quest = state()["quests"][0]["id"]
    check("a new day is empty", day()["items"] == [] and len(day()["blocks"]) == 5, day()["items"])
    check("its five stretches follow the prayers", [b["key"] for b in day()["blocks"]] == ["fajr", "dhuhr", "asr", "maghrib", "isha"] and
          all(b["start"] < b["end"] for b in day()["blocks"]))
    check("a habit is added", save("kid", kind="habit", title="Read a book", block="asr", icon="book")["ok"])
    check("a routine with steps", save("kid", kind="routine", title="Morning", block="fajr", steps=["Make the bed", "Brush teeth"])["ok"])
    check("a to-do for today", save("kid", kind="task", title="Pack the bag", priority=1)["ok"])
    check("a name is needed", not save("kid", kind="task", title="  ")["ok"])
    check("a date must be one", not save("kid", kind="task", title="x", due="tomorrow")["ok"])
    check("all three are on today", sorted(x["title"] for x in day()["items"]) == ["Morning", "Pack the bag", "Read a book"])

    before = coins(), state()["xp"]
    got = kid("day_tick", {"id": titled("Read a book")["id"], "on": True})["data"]
    check("a tick is only a click: it waits and pays nothing", got["waiting"] and got["xp"] == 0 and state()["xp"] == before[1] and coins() == before[0], got)
    check("it shows as waiting, with no streak yet", titled("Read a book")["done"] and titled("Read a book")["waiting"] and titled("Read a book")["streak"] == 0)
    check("the child cannot approve it", not kid("day_review", {"date": day()["day"], "id": titled("Read a book")["id"], "approve": True})["ok"])
    r = approve("Read a book")
    check("the parent's yes pays it", r["ok"] and state()["xp"] >= before[1] + 10 and coins() > before[0], (state()["xp"], before[1]))
    check("and starts its streak", titled("Read a book")["streak"] == 1 and not titled("Read a book")["waiting"])
    paid_xp = state()["xp"]
    kid("day_tick", {"id": titled("Read a book")["id"], "on": False})
    got = kid("day_tick", {"id": titled("Read a book")["id"], "on": True})["data"]
    check("only once a day", not got["waiting"] and state()["xp"] == paid_xp and not approve("Read a book")["ok"], got)

    r = titled("Morning")["id"]
    kid("day_tick", {"id": r, "on": True, "step": 0})
    check("one step is not the routine", titled("Morning")["ticks"] == [True, False] and not titled("Morning")["done"])
    got = kid("day_tick", {"id": r, "on": True, "step": 1})["data"]
    check("the last step finishes it", got["done"] and got["waiting"], got)
    approve("Morning", False)
    check("sent back, it is open again and says so", not titled("Morning")["done"] and titled("Morning")["back"] and titled("Morning")["ticks"] == [False, False])
    kid("day_tick", {"id": r, "on": True})
    kid("day_tick", {"id": titled("Pack the bag")["id"], "on": True})
    check("everything ticked", all(x["done"] for x in day()["items"]) and day()["waiting"] == 2, day()["waiting"])
    approve("Morning")
    check("no bonus while one still waits", not bonus())
    approve("Pack the bag")
    check("and the day's bonus comes with the last yes", bonus(), state()["ready"][-3:])

    check("a parent adds one", save("web", kind="task", title="Water the plants", block="maghrib")["ok"])
    theirs = titled("Water the plants")
    check("it says so", theirs["by"] == "parent")
    check("the child cannot change it", not save("kid", id=theirs["id"], title="Nothing")["ok"])
    check("nor remove it", not kid("day_delete", {"id": theirs["id"]})["ok"])
    kid("day_tick", {"id": theirs["id"], "on": True})
    xp, had = state()["xp"], coins()
    approve("Water the plants")
    check("a parent's pays more", state()["xp"] - xp >= 20 and coins() - had >= 15, (state()["xp"] - xp, coins() - had))

    check("a parent adds one that needs no yes", save("web", kind="task", title="Drink water", approve=False)["ok"])
    xp, had = state()["xp"], coins()
    got = kid("day_tick", {"id": titled("Drink water")["id"], "on": True})["data"]
    check("it is simply done, and pays nothing", got["done"] and not got["waiting"] and state()["xp"] == xp and coins() == had, got)
    check("the child cannot add one like that", save("kid", kind="task", title="free", approve=False)["ok"] and kid("day_tick", {"id": titled("free")["id"], "on": True})["data"]["waiting"])
    kid("day_tick", {"id": titled("free")["id"], "on": False})
    check("unticked, it no longer waits", day()["waiting"] == 0, day()["waiting"])

    for i in range(8):
        save("kid", kind="task", title="easy %d" % i)
        kid("day_tick", {"id": titled("easy %d" % i)["id"], "on": True})
    kid("quest_done", {"id": quest})
    xp = state()["xp"]
    r = web("approve_all", {})
    # three of the child's five paid ticks were used above, so two more pay 10 XP each; the chore pays 20
    check("approve all answers everything at once", r["ok"] and day()["waiting"] == 0 and next(q for q in state()["quests"] if q["id"] == quest)["status"] == "done", r)
    check("easy ones of the child's own stop paying", state()["xp"] - xp == 40, state()["xp"] - xp)
    check("and says when nothing is left", not web("approve_all", {})["ok"])

    tomorrow = (datetime.date.fromisoformat(day()["day"]) + datetime.timedelta(1)).isoformat()
    save("kid", kind="task", title="Later", due=tomorrow)
    check("a to-do for tomorrow is not today's", "Later" not in [x["title"] for x in day()["items"]] and "Later" in [x["title"] for x in day()["tasks"]])
    later = next(x for x in day()["tasks"] if x["title"] == "Later")
    check("and cannot be ticked today", not kid("day_tick", {"id": later["id"], "on": True})["ok"])
    check("the child can remove their own", kid("day_delete", {"id": later["id"]})["ok"])

    month = day()["day"][:7]
    cal = kid("calendar", {"month": month, "date": day()["day"]})["data"]
    first = datetime.date.fromisoformat(month + "-01")
    check("the calendar has the month's days", len(cal["days"]) in (28, 29, 30, 31) and cal["first_weekday"] == first.weekday(), (len(cal["days"]), cal["first_weekday"]))
    check("each with its Hijri date", all(1 <= d["hijri"] <= 30 and d["hijri_name"] for d in cal["days"]))
    check("the chosen day has prayer times", len(cal["day"]["prayers"]) == 5)
    check("and its to-dos", any(e["title"] == "Pack the bag" for e in cal["day"]["events"]), cal["day"]["events"])
    check("a month must be one", not kid("calendar", {"month": "2027-13"})["ok"])

    now = next((b for b in day()["blocks"] if b["here"]), None)
    if now:
        save("web", kind="task", title="Reminder check", block=now["key"])
        stop()
        kept = json.load(open(STATE)); kept["yawmi"].pop("told", None); json.dump(kept, open(STATE, "w"))
        start()
        kid("heartbeat", {}); time.sleep(5); kid("heartbeat", {}); time.sleep(2)
        told = [m["text"] for m in state()["messages"] if "in My day" in m["text"]]
        check("a new stretch of the day says what waits in it, once", len(told) == 1 and now["name"] in told[0], told)
    web("study", {"on": True})
    time.sleep(61)
    on = set(state()["apps_on"])
    check("study mode never shuts My day; the Calendar waits unless it is a study app", state()["study"]["on"] and "yawmi" in on and not on & {"calendar", "code"}, sorted(on))
    web("study", {"on": False})
    parent = web("overview")["data"]["yawmi"]
    check("the parent sees the week", len(parent["week"]) == 7 and parent["week"][-1]["done"] >= 4, parent["week"][-1])
    stop(); start()
    check("it is all still there after a restart", titled("Read a book")["done"])

    # about 09:00 where the laptop is: Fajr's time ended at sunrise and Dhuhr has not begun
    offset = (9 - datetime.datetime.now(datetime.timezone.utc).hour) % 24
    if offset > 12: offset -= 24
    stop()
    env["TZ"] = "<LOC>%d" % -offset if offset else "UTC0"
    kept = json.load(open(STATE)); kept["yawmi"]["told"] = ""; kept["messages"] = []; json.dump(kept, open(STATE, "w"))
    start()
    web("salah_save", {"lat": 23.81, "lng": offset * 15})
    save("web", kind="task", title="Water the plants early", block="fajr")
    at, blocks, sunrise = time.time(), day()["blocks"], state()["salah"]["sunrise"]
    fajr, dhuhr = blocks[0], blocks[1]
    check("after sunrise Fajr's time has ended", fajr["end"] == sunrise and fajr["start"] < sunrise < at < dhuhr["start"], (fajr, sunrise, at))
    check("and no prayer is running until Dhuhr", not [b["key"] for b in blocks if b["now"]] and not [r["key"] for r in state()["salah"]["today"] if r["running"]], blocks)
    check("while the day is still in the stretch after Fajr", [b["key"] for b in blocks if b["here"]] == ["fajr"], blocks)
    check("with its things still under Fajr", titled("Water the plants early")["block"] == "fajr")
    cal = kid("calendar", {"month": day()["day"][:7], "date": day()["day"]})["data"]
    check("the calendar says the same end", cal["day"]["prayers"][0]["end"] == sunrise, cal["day"]["prayers"][0])
    kid("heartbeat", {}); time.sleep(5); kid("heartbeat", {}); time.sleep(2)
    told = [m["text"] for m in state()["messages"] if "in My day" in m["text"]]
    check("and it still says what waits after Fajr", len(told) == 1 and told[0].startswith("After Fajr in My day:"), told)
finally:
    stop()
print("yawmi: all as expected" if not bad else "yawmi: %d wrong" % bad)
sys.exit(1 if bad else 0)
