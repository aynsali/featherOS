"""Moments worth a full-screen cheer: queued, kept over a restart, shown once.
Run as root:  python3 tests/moments.py /path/to/featherd"""
import datetime, json, os, sys

exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("\nstart()\n")[0])

def ago(n): return (datetime.date.today() - datetime.timedelta(days=n)).isoformat()
def edit(change):
    stop()
    data = json.load(open(STATE))
    change(data)
    json.dump(data, open(STATE, "w"))
    start()
def moments(kind=None): return [m for m in state()["moments"] if not kind or m["kind"] == kind]
def xp_at(n): return 100 * (n - 1) + 15 * (n - 1) * (n - 2)

start()
try:
    check("a new child starts with nothing to cheer", moments() == [], state().get("moments"))
    subject = web("subject_save", {"title": "Maths", "kind": "academic"})["data"]["made"]
    chap = web("chapter_save", {"subject": subject, "title": "One"})["data"]["made"]
    card = {"type": "type", "q": "Type a", "answer": "a"}
    topics = [web("topic_save", {"chapter": chap, "title": "T%d" % i, "cards": [card]})["data"]["made"] for i in range(4)]
    def lesson(t):
        kid("lesson", {"id": t})
        return kid("answer", {"id": t, "step": 0, "value": "a"})["data"]

    # ---------- level and rank ----------
    edit(lambda d: d["season"].update({"xp": xp_at(3) - 1}))
    state()
    edit(lambda d: d.update({"moments": []}))
    lesson(topics[0])
    up = moments("level")
    check("a new level is queued", len(up) == 1 and "3" in up[0]["title"] and up[0]["strength"] == 2, state()["moments"])
    check("and a new rank, bigger", len(moments("rank")) == 1 and moments("rank")[0]["strength"] == 3, state()["moments"])
    edit(lambda d: None)
    check("still waiting after a restart", len(moments("level")) == 1 and len(moments("rank")) == 1)
    one = moments("level")[0]["id"]
    check("seen once it is gone", kid("moment_seen", {"id": one})["ok"] and not moments("level") and moments("rank"), state()["moments"])
    edit(lambda d: None)
    check("and does not come back", not moments("level"))
    kid("moment_seen", {"all": True})
    check("skip all clears the rest", moments() == [], state()["moments"])
    before = state()["level"]
    edit(lambda d: d["season"].update({"xp": xp_at(9)}))
    state()
    lesson(topics[1])
    edit(lambda d: None)

    # ---------- gifts ----------
    kid("moment_seen", {"all": True})
    web("gift", {"kind": "coins", "coin": "g", "amount": 3, "note": "Well done today"})
    gift = moments("gift")
    check("a parent's gift waits to be cheered", len(gift) == 1 and "3 gold" in gift[0]["line"] and "Well done today" in gift[0]["line"], state()["moments"])

    # ---------- profile unlocks ----------
    kid("moment_seen", {"all": True})
    edit(lambda d: d.update({"best_rank": 7}))
    state()
    check("newly unlocked profile things are cheered", any("Drifter" in m["line"] or "Cloud" in m["line"] or m["kind"] == "unlock" for m in moments("unlock")), state()["moments"])
    kid("moment_seen", {"all": True})
    edit(lambda d: None)
    check("only the first time", moments("unlock") == [], state()["moments"])

    # ---------- the season ----------
    kid("moment_seen", {"all": True})
    web("season_save", {"kind": "steps", "count": 1})
    lesson(topics[2]); lesson(topics[3])
    kid("moment_seen", {"all": True})
    edit(lambda d: d["season"].update({"start": ago(90), "end": ago(0), "xp": xp_at(3)}))
    state()
    end = moments("season")
    check("a season's end is the biggest kind", len(end) == 1 and end[0]["strength"] == 3, state()["moments"])
    check("an ultimate finish has its own", len(moments("ultimate")) == 1, state()["moments"])

    # ---------- calm effects ----------
    check("effects are full to begin with", state()["calm"] is False, state().get("calm"))
    check("the child can calm them", kid("calm", {"on": True})["ok"] and state()["calm"] is True)
    check("the queue stays short", len(state()["moments"]) <= 30)
finally:
    stop()
print("all as expected" if not bad else "%d BAD" % bad)
sys.exit(1 if bad else 0)
