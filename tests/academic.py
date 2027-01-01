"""The school curriculum, tutorials on a chapter, and when a chapter counts as done.
Run as root:  python3 tests/academic.py /path/to/featherd"""
import datetime, hashlib, json, os, pwd, socket, subprocess, sys, tempfile, time

exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("\nstart()\n")[0])
FILE = ROOT + "/data/curriculum/class-9-10-science.json"
env["FEATHER_CURRICULUM"] = FILE

def academic(): return state()["learn"]["academic"]
def subjects(): return {s["title"]: s for s in academic()["subjects"]}
def physics(): return subjects()["Physics"]
def chap(i): return physics()["chapters"][i]
def things(i): return chap(i)["topics"]
def add(chapter, **more): return web("tutorial_save", dict(chapter=chapter, **more))
Q = [{"type": "choice", "q": "2 + 2 = ?", "options": ["3", "4"], "answer": "4"},
     {"type": "choice", "q": "বল = ভর × ?", "options": ["ত্বরণ", "বেগ"], "answer": "ত্বরণ"}]

start()
try:
    all_ = [s for s in academic()["subjects"] if s.get("builtin")]
    check("the curriculum loads: 14 subjects and 256 chapters", len(all_) == 14 and sum(len(s["chapters"]) for s in all_) == 256, (len(all_), sum(len(s["chapters"]) for s in all_)))
    first = chap(0)
    check("chapters carry the Bangla title and their number", first["title"] and first["title_bn"] and first["number"] == 1 and len(physics()["chapters"]) == 13, first)
    ids = [c["id"] for c in physics()["chapters"]]

    # ---------- a parent adds tutorials ----------
    text = add(ids[0], tut="text", title="Read this", text="Physics measures things.")
    check("a written description", text["ok"], text)
    todo = add(ids[0], tut="todo", title="Measure", steps=["Find a ruler", "Measure your book"])
    check("a to-do list", todo["ok"], todo)
    quiz = add(ids[0], tut="quiz", title="Check yourself", cards=Q, **{"pass": 100})
    check("a quiz", quiz["ok"], quiz)
    check("a bad YouTube address is refused", not add(ids[1], tut="youtube", url="https://example.com/x")["ok"])
    check("an empty quiz is refused", not add(ids[1], tut="quiz", cards=[])["ok"])
    check("the child cannot add one", not kid("tutorial_save", {"chapter": ids[1], "tut": "text", "text": "x"})["ok"] and not things(1))
    many = web("tutorial_many", {"chapter": ids[1], "items": [{"tut": "text", "text": "a"}, {"tut": "text", "text": ""}]})
    check("several at once are all or none", not many["ok"] and "Number 2" in many.get("error", "") and not things(1), (many, things(1)))
    check("chapter shows the tutorials", [t["tut"] for t in things(0)] == ["text", "todo", "quiz"] and chap(0)["total"] == 3 and not chap(0)["complete"], things(0))
    check("the child is not told the answers", '"answer"' not in json.dumps(state()["learn"]))

    # ---------- the child does them ----------
    tid = things(0)[0]["id"]; qid = things(0)[2]["id"]
    opened = kid("lesson", {"id": qid})
    check("a tutorial opens in any order", opened["ok"] and all("answer" not in c for c in opened["data"]["cards"]), opened)
    one = kid("answer", {"id": qid, "step": 0, "value": "3"})["data"]
    two = kid("answer", {"id": qid, "step": 1, "value": "ত্বরণ"})["data"]
    check("a quiz is judged at the end by its score", one.get("next") and two["finished"] and two["passed"] is False and two["score"] == 50 and two["need"] == 100 and not things(0)[2]["practice"]["done"], (one, two))
    kid("lesson", {"id": qid}); kid("answer", {"id": qid, "step": 0, "value": "4"})
    right = kid("answer", {"id": qid, "step": 1, "value": "ত্বরণ"})["data"]
    check("passing it counts", right["passed"] is True and things(0)[2]["practice"]["done"] and chap(0)["done"] == 1, right)
    note = kid("note_open", {"id": tid})["data"]
    time.sleep(note["need"] + 0.5)
    kid("note_read", {"id": tid})
    check("reading to the end counts", chap(0)["done"] == 2, chap(0))
    k = things(0)[1]["checks"][0]["id"]
    for step in (0, 1): kid("check_tick", {"id": k, "step": step, "on": True})
    kid("check_send", {"id": k})
    check("a to-do waits for the parent", not chap(0)["complete"], chap(0))
    web("check_review", {"id": k, "approve": True})
    check("and the chapter is done when they approve", chap(0)["complete"] and physics()["complete"] == 1, (chap(0), physics()["complete"]))
    free = add(ids[2], tut="todo", title="No checking", steps=["Look"], approve=False)
    k2 = things(2)[0]["checks"][0]["id"]
    kid("check_tick", {"id": k2, "step": 0, "on": True}); kid("check_send", {"id": k2})
    check("a parent can skip the checking", chap(2)["complete"], chap(2))

    add(ids[1], tut="quiz", title="First", cards=Q); add(ids[1], tut="quiz", title="Second", cards=Q)
    check("the second quiz need not wait for the first", kid("lesson", {"id": things(1)[1]["id"]})["ok"] and not things(1)[1]["practice"]["locked"], things(1)[1])

    # ---------- studying from the book ----------
    check("a chapter with tutorials cannot just be marked", not kid("chapter_studied", {"chapter": ids[0]})["ok"])
    xp = state()["xp_total"]
    got = kid("chapter_studied", {"chapter": ids[3]})
    check("an empty one can", got["ok"] and chap(3)["complete"] and chap(3)["studied"] == "done", got)
    check("and earns no XP", state()["xp_total"] == xp)
    kid("chapter_studied", {"chapter": ids[4]}); kid("chapter_studied", {"chapter": ids[5]})
    check("only three in a day", not kid("chapter_studied", {"chapter": ids[6]})["ok"] and not chap(6)["complete"])
    web("academic_save", {"approval": True, "per_day": 10})
    got = kid("chapter_studied", {"chapter": ids[6]})
    check("a parent can ask to approve", got["ok"] and chap(6)["studied"] == "waiting" and not chap(6)["complete"], got)
    check("the child cannot approve it", not kid("studied_review", {"chapter": ids[6], "approve": True})["ok"] and not chap(6)["complete"])
    web("studied_review", {"chapter": ids[6], "approve": False})
    check("sent back", chap(6)["studied"] == "back" and not chap(6)["complete"])
    kid("chapter_studied", {"chapter": ids[6]}); web("studied_review", {"chapter": ids[6], "approve": True})
    check("approved", chap(6)["complete"] and physics()["complete"] == 6, physics()["complete"])

    # ---------- the file is replaced or loaded again ----------
    stop(); start()
    check("tutorials and progress survive a restart", [t["tut"] for t in things(0)] == ["text", "todo", "quiz"] and physics()["complete"] == 6, physics()["complete"])
    changed = json.load(open(FILE))
    phys = next(s for s in changed["subjects"] if s["name_en"] == "Physics")
    phys["modules"][0]["title_en"] = "A better title"
    dropped = phys["modules"].pop(12)["id"]; kept = phys["modules"].pop(0)["id"]
    other = home + "/newer.json"; json.dump(changed, open(other, "w")); env["FEATHER_CURRICULUM"] = other
    stop(); start()
    now = [c["id"] for c in physics()["chapters"]]
    check("a corrected file is taken up", dropped not in now, now)
    check("a chapter that holds tutorials is kept even if the file drops it", kept in now and len(things(now.index(kept))) == 3, now)
    env["FEATHER_CURRICULUM"] = FILE
    stop(); start()
    check("and the first file brings everything back without loss", [c["id"] for c in physics()["chapters"]] == ids and chap(0)["title"] == first["title"] and chap(0)["complete"] and physics()["complete"] == 6, physics()["complete"])
    gone = subjects()["Career Education"]["id"]
    web("subject_delete", {"id": gone})
    stop(); start()
    check("a removed subject stays removed", "Career Education" not in subjects())
    web("curriculum_add", {})
    check("until the parent loads the curriculum again", "Career Education" in subjects())
finally:
    stop()
print("academic: all as expected" if not bad else "academic: %d wrong" % bad)
sys.exit(1 if bad else 0)
