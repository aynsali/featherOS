"""The app API, version 1, and the blocks it is built around (docs/api.md).
Run as root:  python3 tests/api.py /path/to/featherd"""
import json, os, sys, time

exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("\nstart()\n")[0])

def raw(req):
    c = socket.socket(socket.AF_UNIX)
    os.seteuid(KID)
    try: c.connect(home + "/run/featherd.sock")
    finally: os.seteuid(0)
    c.sendall(json.dumps(req).encode() + b"\n")
    out = json.loads(c.makefile("rb").readline())
    c.close()
    return out

start()
try:
    r = kid("api")
    check("an app can ask what this Feather offers", r["ok"] and r["data"]["api"] == 1 and r["data"]["core"], r)
    apps = {a["id"]: a for a in r["data"]["apps"]}
    check("every app has a group", apps["academic"]["group"] == "study" and apps["build"]["group"] == "build"
          and apps["games"]["group"] == "play" and apps["puzzles"]["group"] == "play" and apps["notes"]["group"] == "tool", apps)
    check("asking for a newer version is refused in words", "newer Feather" in raw({"op": "state", "v": 2})["error"])
    check("asking for this version works", raw({"op": "state", "v": 1})["ok"])

    # ---------- an app reports what was finished ----------
    before = state()["xp"]
    r = kid("app_done", {"app": "puzzles", "item": "level-1"})
    check("finishing something pays a little", r["ok"] and r["data"]["gained"] > 0 and state()["xp"] > before, r)
    check("once a day for each thing", kid("app_done", {"app": "puzzles", "item": "level-1"})["data"]["gained"] == 0)
    got = [kid("app_done", {"app": "puzzles", "item": "more-%d" % n})["data"]["gained"] for n in range(8)]
    check("and no more than five a day from one app", sum(1 for g in got if g) == 4, got)
    check("an app that is not installed earns nothing", not kid("app_done", {"app": "ghost", "item": "x"})["ok"])
    check("an odd item name is refused", not kid("app_done", {"app": "typing", "item": "a b/../c"})["ok"])

    # ---------- blocks ----------
    r = web("block", {"what": "group:play", "reason": "Homework first"})
    check("a parent can block a whole group", r["ok"], r)
    v = state()
    check("its apps are no longer open", "games" not in v["apps_on"] and "puzzles" not in v["apps_on"] and "build" in v["apps_on"], v["apps_on"])
    row = v["blocks"][0]
    check("the child is told what is blocked, why and since when", row["reason"] == "Homework first" and row["since"] > 0
          and row["until"] == 0 and row["by"] == "parent" and "puzzles" in row["apps"], row)
    r = kid("app_done", {"app": "puzzles", "item": "while-blocked"})
    check("a blocked app earns nothing and says why", not r["ok"] and "Homework first" in r["error"], r)
    check("the child cannot lift it", not kid("unblock", {"id": row["id"]})["ok"] and state()["blocks"])
    check("the parent can", web("unblock", {"id": row["id"]})["ok"] and not state()["blocks"] and "puzzles" in state()["apps_on"])
    r = web("block", {"what": "app:build", "minutes": 30})
    row = state()["blocks"][0]
    check("one app can be blocked for a while", r["ok"] and 1700 < row["until"] - row["since"] <= 1800 and "build" not in state()["apps_on"], row)
    web("block", {"what": "app:build", "reason": "again"})
    check("a second block of the same thing replaces the first", len(state()["blocks"]) == 1 and state()["blocks"][0]["reason"] == "again")
    check("Settings can never be blocked", not web("block", {"what": "app:settings"})["ok"])
    web("block", {"what": "group:tool"})
    check("and stays open when its group is blocked", "settings" in state()["apps_on"] and "notes" not in state()["apps_on"], state()["apps_on"])
    stop()
    data = json.load(open(STATE))
    for b in data["blocks"]: b["until"] = time.time() - 5
    json.dump(data, open(STATE, "w"))
    start()
    check("a block ends at its time", not state()["blocks"] and "build" in state()["apps_on"], state()["blocks"])
finally:
    stop()
print("api: all as expected" if not bad else "%d FAILED" % bad)
sys.exit(1 if bad else 0)
