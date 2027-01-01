"""The four maximums: screen time and games, each a day and a week. The lowest always wins, nothing goes past one
unless the parent is asked, and the week's used time is kept.  Run as root:  python3 tests/maxima.py /path/to/featherd"""
import datetime, json, os, shutil, sys, tempfile, time
exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("start()\ntry:")[0])
env["TZ"] = "Etc/GMT"
apps = tempfile.mkdtemp(prefix="feather-apps-")
os.chmod(apps, 0o755)
open(apps + "/sleeper.desktop", "w").write("[Desktop Entry]\nType=Application\nName=Sleeper\nExec=/bin/sleep 300\nCategories=Game;\n")
os.chmod(apps + "/sleeper.desktop", 0o644)
env["FEATHER_APPDIRS"] = apps

def date(back=0): return (datetime.datetime.now(datetime.timezone.utc).date() - datetime.timedelta(back)).isoformat()
def monday(d): d = datetime.date.fromisoformat(d); return (d - datetime.timedelta(d.weekday())).isoformat()
def after(d, n): return (datetime.date.fromisoformat(d) + datetime.timedelta(n)).isoformat()
def passes(kind="screen"): return [t for t in state()["journey"]["tokens"] if t["kind"] == kind]
def maxima(): return state()["maxima"]
def saved_file(): stop(); s = json.load(open(STATE)); start(); return s

def edit(change):
    stop()
    s = json.load(open(STATE))
    change(s)
    json.dump(s, open(STATE, "w"))
    start()

def fresh(s, normal=120, most=240, week=0, before=0, used=0, game_day=60, game_week=0, game_before=0, game_used=0,
          free=0, saved=0, held=()):
    """before and game_before: seconds used earlier this week; used and game_used: seconds used today."""
    st = s["settings"]
    st["daily_minutes"] = st["weekend_minutes"] = normal
    st.update(day_max=most, week_max=week, game_day_max=game_day, game_week_max=game_week, game_minutes=free, bed_enabled=False)
    s["tokens"] = [{"id": "pass%d" % i, "kind": k, "minutes": m, "at": 1, "gift": False, "state": "held", "until": ""} for i, (k, m) in enumerate(held)]
    s["screen_owed"], s["lock"], s["requests"], s["override_until"], s["game_left"] = 0, {"manual": False, "note": ""}, [], 0, saved
    s["today"].update(date=date(), used=used, bonus=0, added=0, taken=0, game_used=game_used, free_used=0)
    for k in ["over_max", "over_game", "passes_used"] + [k for k in s["today"] if k.startswith("token_")]: s["today"].pop(k, None)
    s["week"] = {"start": monday(date()), "screen": before + used, "game": game_before + game_used, "over": 0, "over_game": 0}
    s.pop("saved_through", None)
    s.pop("saved_week", None)
    s["days"] = {}

H, M = 3600, 60
desk = None
start()
try:
    now = datetime.datetime.now(datetime.timezone.utc)
    if now.hour >= 19:
        print("maxima: too close to midnight (UTC) to test adding time; run it earlier"); sys.exit(2)
    st = state()["settings"]
    check("weeks start with no maximum, games at an hour a day", (st["week_max"], st["game_day_max"], st["game_week_max"]) == (0, 60, 0), st)

    def old(s):
        s["settings"].pop("game_day_max")
        s["settings"]["game_minutes"] = 90
        s.pop("week", None)
        s["days"] = {monday(date()): {"used": 600, "xp": 0, "apps": {}}, after(monday(date()), -1): {"used": 5000, "xp": 0, "apps": {}}}
        s["today"].update(date=date(), used=60, game_used=30)
    edit(old)
    check("upgrading keeps more free game time than the hour", state()["settings"]["game_day_max"] == 90, state()["settings"]["game_day_max"])
    week = 60 if date() == monday(date()) else 660
    check("and counts this week's days, not last week's", abs(maxima()["screen_week_used"] - week) <= 3 and abs(maxima()["game_week_used"] - 30) <= 3, maxima())

    # ---- the screen's week ----
    edit(lambda s: fresh(s, week=600, before=9 * H + 50 * M))
    check("the week cuts the day short", state()["limit"] == 10 * M and state()["day_max"] == 10 * M and maxima()["screen_week_left"] == 10 * M, (state()["limit"], maxima()))
    edit(lambda s: fresh(s, most=150, week=6000))
    check("the day still wins when it is lower", state()["limit"] == 120 * M and state()["day_max"] == 150 * M, (state()["limit"], state()["day_max"]))
    edit(lambda s: fresh(s, week=600, before=10 * H))
    check("a used up week locks the computer and says so", state()["lock"] == "time" and maxima()["screen_week_spent"], (state()["lock"], maxima()))
    edit(lambda s: fresh(s, week=600, before=9 * H + 50 * M, used=5 * M))
    check("what was used today counts once", state()["limit"] == 10 * M and maxima()["screen_week_left"] == 5 * M, (state()["limit"], maxima()))

    before = maxima()["screen_week_used"]
    for _ in range(4): kid("heartbeat", {}); time.sleep(1)
    check("the week grows with use", maxima()["screen_week_used"] >= before + 2, (before, maxima()))

    edit(lambda s: fresh(s, week=600, before=7 * H + 50 * M, held=[("screen", 30)]))
    r = kid("token_use", {"id": "pass0"})
    check("a pass is used only as far as the week goes", r["ok"] and state()["limit"] == 130 * M and [t["minutes"] for t in passes()] == [20], (r, state()["limit"], passes()))
    r = kid("token_use", {"id": "pass0"})
    check("and then it is kept, saying it is the week", not r["ok"] and "week" in r.get("error", "") and [t["minutes"] for t in passes()] == [20], r)
    web("add_time", {"minutes": 30})
    check("adding time unasked stops at the week", state()["limit"] == 130 * M, state()["limit"])
    web("add_time", {"minutes": 30, "over": True})
    check("asked, the parent can go past it for this week", state()["limit"] == 160 * M and maxima()["screen_week_left"] == 160 * M, (state()["limit"], maxima()))
    web("settings", {"week_max": 900})
    check("a new week maximum drops the extra", maxima()["screen_week_left"] == 900 * M - 7 * H - 50 * M, maxima())

    edit(lambda s: (fresh(s, week=600, before=8 * H), s.update(screen_owed=50)))
    time.sleep(2)
    s = saved_file()
    check("a reward waits rather than going past the week", state()["limit"] == 120 * M and s["screen_owed"] == 50, (state()["limit"], s["screen_owed"]))

    # ---- the week is kept ----
    def yesterday(s, back):
        fresh(s, week=600)
        s["today"].update(date=date(back), used=H)
        s["week"] = {"start": monday(date(back)), "screen": 5 * H, "game": H, "over": H, "over_game": H}
    last_sunday = date(datetime.date.today().weekday() + 1)
    back = (datetime.date.fromisoformat(date()) - datetime.date.fromisoformat(last_sunday)).days
    edit(lambda s: yesterday(s, back))
    check("Monday starts a new week", maxima()["screen_week_used"] < 10 and maxima()["game_week_used"] < 10 and maxima()["screen_week_left"] > 599 * M, maxima())
    if date() != monday(date()):
        edit(lambda s: yesterday(s, 1))
        check("midnight inside a week keeps it", abs(maxima()["screen_week_used"] - 5 * H) < 10 and abs(maxima()["game_week_used"] - H) < 10, maxima())
    for ahead in (1, 7):
        def later(s, n=ahead):
            fresh(s, week=600, before=5 * H)
            s["today"].update(date=date(-n))
            s["week"]["start"] = monday(date(-n))
        edit(later)
        check("the clock set back %d day(s) does not empty the week" % ahead, abs(maxima()["screen_week_used"] - 5 * H) < 10, maxima())

    edit(lambda s: fresh(s, week=600, before=H))
    web("backup_now")
    name = sorted(b["name"] for b in web("overview")["data"]["backups"] if b["name"].startswith("manual-"))[-1]
    edit(lambda s: s["week"].update(screen=4 * H))
    r = web("backup_restore", {"name": name})
    check("restoring a backup does not give the week back", r["ok"] and abs(maxima()["screen_week_used"] - 4 * H) < 10, (r.get("error"), maxima()))

    # ---- saved time counts only what could have been used ----
    def cut_day(s):
        fresh(s, week=600)
        s["today"].update(date=date(1), used=0)
        s["week"] = {"start": monday(date(1)), "screen": 9 * H + 30 * M, "game": 0, "over": 0, "over_game": 0}
        s["saved_week"] = {"start": monday(date(1)), "seconds": 9 * H + 30 * M}
    edit(cut_day)
    got = [t["minutes"] for t in passes()]
    check("a day cut short by the week saves 80% of what was left of it", got == [24], got)

    # ---- games ----
    edit(lambda s: fresh(s, game_day=10, free=30))
    check("the day's game maximum covers free play", state()["game_left"] == 10 * M, state()["game_left"])
    edit(lambda s: fresh(s, game_day=60, saved=5 * H, game_used=50 * M))
    check("and saved game time", state()["game_left"] == 10 * M, state()["game_left"])
    edit(lambda s: fresh(s, game_day=60, game_week=100, free=60, game_before=95 * M))
    check("the week wins when it is lower", state()["game_left"] == 5 * M and maxima()["game_week_left"] == 5 * M, (state()["game_left"], maxima()))
    edit(lambda s: fresh(s, game_day=20, held=[("game", 30)]))
    r = kid("token_use", {"id": "pass0"})
    check("a game pass is used only as far as today goes", r["ok"] and state()["game_left"] == 20 * M and [t["minutes"] for t in passes("game")] == [10], (r, state()["game_left"], passes("game")))
    r = kid("token_use", {"id": "pass0"})
    check("and then it is kept", not r["ok"] and "today" in r.get("error", "") and [t["minutes"] for t in passes("game")] == [10], r)
    edit(lambda s: fresh(s, game_week=100, game_before=100 * M, held=[("game", 30)]))
    r = kid("token_use", {"id": "pass0"})
    check("a used up game week says so", not r["ok"] and "week" in r.get("error", "") and state()["game_left"] == 0, r)

    edit(lambda s: fresh(s, game_day=30, saved=H, game_used=30 * M))
    r = web("game_time", {"minutes": 15})
    check("the parent is asked before game time past a maximum", r["ok"] and r["data"].get("over") and state()["game_left"] == 0, (r, state()["game_left"]))
    web("game_time", {"minutes": 15, "over": True})
    check("and can then allow it for the day", state()["game_left"] == 15 * M, state()["game_left"])
    edit(lambda s: fresh(s, game_week=30, game_before=30 * M))
    r = web("adjust", {"what": "game", "amount": 15})
    check("the same from the quick buttons", r["ok"] and r["data"].get("over") and r["data"].get("week") and state()["game_left"] == 0, r)
    web("adjust", {"what": "game", "amount": 15, "over": True})
    check("and for the week", state()["game_left"] == 15 * M, state()["game_left"])

    # a puzzle open as the week runs out
    puzzles = json.load(open(os.path.join(ROOT, "apps/games/puzzles/app.json")))["name"]
    edit(lambda s: fresh(s, game_week=100, free=60, game_before=100 * M - 3))
    for _ in range(6): kid("heartbeat", {"app": puzzles, "open": True}); time.sleep(1)
    check("a puzzle stops counting at the week's maximum", state()["game_left"] == 0 and maxima()["game_week_used"] <= 100 * M + 2, (state()["game_left"], maxima()))

    # an action game open as the day runs out
    web("game_tag", {"id": "sleeper", "tag": "action"})
    # a game takes its screen from the desktop: a copy of sleep stands in for the window manager
    shutil.copy("/bin/sleep", apps + "/openbox")
    os.chmod(apps + "/openbox", 0o755)
    desk = subprocess.Popen([apps + "/openbox", "600"], env=dict(os.environ, DISPLAY=":99"), preexec_fn=lambda: os.setuid(KID))
    edit(lambda s: fresh(s, game_day=60, free=60, game_used=60 * M - 5))
    r = kid("game_start", {"id": "sleeper"})
    check("a game starts with time left", r["ok"], r)
    for _ in range(14):
        kid("heartbeat", {}); time.sleep(1)
        if not state()["game_running"]: break
    told = [m["text"] for m in state()["messages"] if "game time" in m["text"]]
    check("and is closed at the day's maximum, saying why", not state()["game_running"] and any("most game time" in t for t in told), (state()["game_running"], told[:3]))
    r = kid("game_start", {"id": "sleeper"})
    check("and cannot be started again", not r["ok"] and "today" in r.get("error", ""), r)

    # ---- the rules ----
    edit(fresh)
    web("settings", {"week_max": 20000, "game_day_max": -5, "game_week_max": 300})
    st = state()["settings"]
    check("the maximums stay inside a week and a day", (st["week_max"], st["game_day_max"], st["game_week_max"]) == (10080, 0, 300), st)
    check("and changes are logged", any("most game time in a week to 5 h" in e["text"] for e in state()["events"]), state()["events"][:4])
finally:
    stop()
    if desk: desk.kill(), desk.wait()
print("maxima: all as expected" if not bad else "maxima: %d wrong" % bad)
sys.exit(1 if bad else 0)
