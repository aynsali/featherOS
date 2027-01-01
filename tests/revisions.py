"""Gold on the path: a finished step counts as revised only when it is really done again on a later day.
Run as root:  python3 tests/revisions.py /path/to/featherd"""
import datetime, hashlib, json, os, pwd, socket, subprocess, sys, tempfile, time

exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("\nstart()\n")[0])

def ago(n): return (datetime.date.today() - datetime.timedelta(days=n)).isoformat()
def edit(change):
    """Stop the daemon, move its records about, start it again."""
    stop()
    data = json.load(open(STATE))
    change(data)
    json.dump(data, open(STATE, "w"))
    start()
def next_day(data):
    for row in data.get("revised", {}).values(): row["day"] = ago(1)
def first_day(data):
    for k in data["done"]: data["done"][k] = ago(5)
    for k in data["notes_read"]: data["notes_read"][k] = ago(5)
    for k in data["checks"]: data["checks"][k]["day"] = ago(5)
    for k in data["watch"]:
        if data["watch"][k]["done"]: data["watch"][k]["done"] = ago(5)

start()
try:
    subject = web("subject_save", {"title": "Maths", "kind": "academic"})["data"]["made"]
    chap = web("chapter_save", {"subject": subject, "title": "One"})["data"]["made"]
    card = {"type": "type", "q": "Type a", "answer": "a"}
    topic = web("topic_save", {"chapter": chap, "title": "First", "cards": [card]})["data"]["made"]
    web("note_save", {"topic": topic, "text": "Read this note."})

    def practise():
        kid("lesson", {"id": topic})
        return kid("answer", {"id": topic, "step": 0, "value": "a"})["data"]
    def read(open_first=True, agree=True):
        if open_first: kid("note_open", {"id": topic}); time.sleep(1.1)
        got = kid("note_read", {"id": topic})["data"]
        if got.get("waiting") and agree:   # a click: it counts once the parent says so
            for c in web("overview")["data"]["claims"]: web("claim_review", {"id": c["id"], "approve": True})
        return got
    def row():
        for app in state()["learn"].values():
            for s in app.get("subjects", []):
                for c in s["chapters"]:
                    for t in c["topics"]:
                        if t["id"] == topic: return t
    def money():
        d = state(); return d["xp"], json.dumps(d["wallet"], sort_keys=True)

    practise(); read()
    check("a finished step starts with no revisions", row()["practice"]["done"] and not row()["practice"].get("revised") and not row()["note"].get("revised"), row())
    check("doing it again the same day does not count", "revised" not in practise() and not read().get("waiting"))
    edit(first_day)
    before = money()
    check("done again on a later day, it counts once", practise().get("revised") == 1 and row()["practice"]["revised"] == 1, row()["practice"])
    check("and only once that day", "revised" not in practise() and row()["practice"]["revised"] == 1)
    check("a note needs to be open long enough to be read again", not read(open_first=False).get("waiting"))
    asked = read(agree=False)
    check("revising a note waits for the parent", asked.get("waiting") and not row()["note"].get("revised") and row()["note"]["revise_waiting"], (asked, row()["note"]))
    web("claim_review", {"id": "rn:" + topic, "approve": True})
    check("and counts once they approve", row()["note"]["revised"] == 1 and not read().get("waiting"), row()["note"])
    check("revising pays nothing by itself", money() == before, (before, money()))
    def chapter():
        for app in state()["learn"].values():
            for s in app.get("subjects", []):
                for c in s["chapters"]:
                    if c["id"] == chap: return c
    check("one revision each is not gold yet", chapter()["complete"] and not chapter()["gold"], chapter())
    edit(next_day); practise(); read()
    check("the second revision", row()["practice"]["revised"] == 2 and row()["note"]["revised"] == 2, row())
    check("two revisions of every step turn the chapter gold", chapter()["gold"], chapter())
    edit(next_day)
    check("two is the most", "revised" not in practise() and not read().get("waiting") and row()["practice"]["revised"] == 2)
    # offline study: done once the parent agrees, and revised only with their yes
    web("check_save", {"topic": topic, "title": "Copy it out", "steps": ["Write"], "xp": 10})
    k = row()["checks"][0]["id"]
    check("a new step takes the gold off and reopens the chapter", not chapter()["complete"] and not chapter()["gold"], chapter())
    kid("check_tick", {"id": k, "step": 0, "on": True}); kid("check_send", {"id": k})
    web("check_review", {"id": k, "approve": True})
    check("done, not gold, and not to be revised the same day", chapter()["complete"] and not chapter()["gold"] and not row()["checks"][0]["may_revise"] and not kid("check_revise", {"id": k})["ok"], row()["checks"])
    for n in (1, 2):
        def back(data):
            data["checks"][k]["day"] = ago(3)
            if "k:" + k in data["revised"]: data["revised"]["k:" + k]["day"] = ago(1)
        edit(back)
        before = money()
        got = kid("check_revise", {"id": k})
        check("offline revision %d waits" % n, got["ok"] and got["data"]["waiting"] and row()["checks"][0]["revised"] == n - 1, (got, row()["checks"]))
        web("claim_review", {"id": "rk:" + k, "approve": True})
        check("and counts when approved, paying nothing", row()["checks"][0]["revised"] == n and money() == before, row()["checks"])
    check("gold again", chapter()["gold"], chapter())
    web("check_delete", {"id": k})
    # a class: watched through, then watched through again on a later day
    media = home + "/classes/academic/videos"
    os.makedirs(media, exist_ok=True)
    open(media + "/lesson.mp4", "wb").write(b"not really a film")
    def add_video(data):
        for s in data["subjects"]:
            for c in s["chapters"]:
                for t in c["topics"]: t["video"] = {"file": "lesson.mp4", "name": "lesson.mp4", "size": 17}
    edit(add_video)
    def watch():
        opened = kid("class_open", {"id": topic})
        if not opened["ok"]: return opened
        out = {}
        for n in range(4):
            time.sleep(1.05)
            r = kid("class_report", {"id": topic, "from": n, "to": n + 1, "duration": 4})["data"]
            out = {**out, **r, "revised": r.get("revised") or out.get("revised")}
        return out
    seen = watch()
    check("a class watched through is done", seen.get("done"), seen)
    check("watching it again the same day does not count", not watch().get("revised") and not row()["video"].get("revised"))
    edit(first_day)
    before = money()
    opened = kid("class_open", {"id": topic})
    time.sleep(1.05)
    kid("class_report", {"id": topic, "from": 0, "to": 1, "duration": 4})
    check("a glance at it does not count", not row()["video"].get("revised"))
    check("watching it through on a later day does", watch().get("revised") == 1 and row()["video"]["revised"] == 1, row()["video"])
    check("and pays nothing again", money() == before, (before, money()))
    web("note_save", {"topic": topic, "text": "A new note."})
    check("a rewritten note starts again", not row()["note"]["read"] and "revised" not in row()["note"])
finally:
    stop()
print("all as expected" if not bad else "%d BAD" % bad)
sys.exit(1 if bad else 0)
