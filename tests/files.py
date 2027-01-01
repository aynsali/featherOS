"""Tutorials and tests written as text files, and the answer files of handed-in tests.
Run as root:  python3 tests/files.py /path/to/featherd"""
import datetime, hashlib, json, os, pwd, socket, stat, subprocess, sys, tempfile, time

exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("\nstart()\n")[0])
env["FEATHER_CURRICULUM"] = ROOT + "/data/curriculum/class-9-10-science.json"

def physics(): return next(s for s in state()["learn"]["academic"]["subjects"] if s["title"] == "Physics")
def force(): return next(c for c in physics()["chapters"] if c["id"] == "physics.force")
def lines(out): return [p["line"] for p in out["problems"]]

GOOD = """---
feather: tutorials
subject: physics
chapter: physics.force
---

## text: গতি ও বল {id: intro}
বল মানে ধাক্কা বা টান।
Newton's second law: $F = ma$, water is $H_2O$, area $x^2$, $2H_2 + O_2 -> 2H_2O$.
Price is $5 and code a_1 stays.

# topic: Practice
## youtube: Watch this
https://youtu.be/dQw4w9WgXcQ

## todo: Roll a ball
- Mark one metre
- Time it
approve: no

## quiz: Quick check
pass: 50

Q: What is the unit of force?
- joule
* newton
why: It is named after Newton.

Q: Acceleration is measured in
= m/s^2

# chapter: 2
## video: Motion demo
motion.mp4
"""

BAD = """---
feather: tutorials
subject: physics
---
## text: No chapter
words
# chapter: physics.force
## quiz: Broken
Q: Two right ones?
* a
* b
## song: Nope
la
"""

TEST = """---
feather: test
title: Force test
subject: physics
chapter: physics.force
minutes: 10
---

Q: Unit of force? (marks: 2)
- joule
* newton
why: SI unit.

Q: Symbol for mass
= m

W: Explain inertia in your own words. (marks: 5)
model: A body keeps its state
unless a force acts on it.
"""

start()
try:
    check("the child cannot read or add files", not kid("file_check", {"text": GOOD})["ok"] and not kid("file_apply", {"text": GOOD})["ok"] and not kid("answers_list")["ok"])
    out = web("file_check", {"text": BAD})["data"]
    check("mistakes are listed with their line", not out["applied"] and 5 in lines(out) and 9 in lines(out) and 12 in lines(out), out["problems"])
    out = web("file_apply", {"text": BAD})["data"]
    check("a file with mistakes changes nothing", not out["applied"] and not force()["topics"], force()["topics"])

    out = web("file_check", {"text": GOOD})["data"]
    check("a preview names what will be added and where", not out["problems"] and len(out["rows"]) == 5 and all(r["change"] == "new" for r in out["rows"]) and out["rows"][4]["chapter"] == "Motion", out)
    check("a preview keeps nothing", not force()["topics"] and not out["applied"])
    out = web("file_apply", {"text": GOOD})["data"]
    check("applying adds them", out["applied"] and [t["tut"] for t in force()["topics"]] == ["text", "youtube", "todo", "quiz"], force()["topics"])
    check("a video asks for its file", out["media"] == [{"topic": out["media"][0]["topic"], "file": "motion.mp4", "type": "video"}], out["media"])
    note = force()["topics"][0]["note"]["text"]
    check("Bangla stays, maths inside $ gets small figures", "বল মানে" in note and "H₂O" in note and "x²" in note and "→" in note and "$5" in note and "a_1" in note, note)
    check("topics group what follows them", force()["topics"][3]["head"] and force()["heads"][0]["title"] == "Practice" and not force()["topics"][0]["head"], force()["heads"])

    quiz = force()["topics"][3]["id"]
    opened = kid("lesson", {"id": quiz})["data"]
    check("neither answers nor explanations reach the child first", '"answer"' not in json.dumps(opened) and "why" not in json.dumps(opened), opened)
    first = kid("answer", {"id": quiz, "step": 0, "value": "newton"})["data"]
    check("the explanation comes after answering", first["why"] == "It is named after Newton.", first)
    last = kid("answer", {"id": quiz, "step": 1, "value": "m/s^2"})["data"]
    check("the quiz is passed", last["passed"] and force()["topics"][3]["practice"]["done"], last)

    again = web("file_apply", {"text": GOOD.replace("গতি ও বল {id: intro}", "বল কী {id: intro}")})["data"]
    check("uploading again updates and never doubles", again["applied"] and all(r["change"] == "update" for r in again["rows"]) and len(force()["topics"]) == 4 and force()["topics"][0]["title"] == "বল কী", again)
    check("and keeps what the child has done", force()["topics"][3]["practice"]["done"])

    out = web("file_export", {"chapter": "physics.force"})["data"]
    back = web("file_apply", {"text": out["text"]})["data"]
    check("an export uploads again as it is", back["applied"] and len(force()["topics"]) == 4 and all(r["change"] == "update" for r in back["rows"]), (out["text"], back))
    for kind in ("tutorials", "test"):
        t = web("file_template", {"kind": kind, "chapter": "physics.force"})["data"]["text"]
        t = t.replace("https://youtu.be/XXXXXXXXXXX", "https://youtu.be/dQw4w9WgXcQ")
        r = web("file_check", {"text": t})["data"]
        check("the %s template is a good file" % kind, not r["problems"] and r["rows"], (r["problems"], t))

    for example in ("tutorials", "test"):
        r = web("file_check", {"text": open(ROOT + "/docs/examples/%s.md" % example).read()})["data"]
        check("the %s example in the guide is a good file" % example, not r["problems"] and r["rows"], r["problems"])

    # ---------- a test, marked by the parent ----------
    out = web("file_apply", {"text": TEST})["data"]
    check("a test is added", out["applied"] and out["rows"][0]["change"] == "new" and out["rows"][0]["questions"] == 3, out)
    exam = next(e for e in state()["exams"] if e["title"] == "Force test")
    xp = state()["xp_total"]
    q = kid("exam_start", {"id": exam["id"]})["data"]
    seen = json.dumps(q)
    q = kid("exam_answer", {"id": exam["id"], "step": 0, "value": "newton"})["data"]; seen += json.dumps(q)
    q = kid("exam_answer", {"id": exam["id"], "step": 1, "value": "g"})["data"]; seen += json.dumps(q)
    end = kid("exam_answer", {"id": exam["id"], "step": 2, "value": "জড়তা: a thing keeps going.\nUntil pushed."})["data"]
    check("no model answer or explanation is shown", "keeps its state" not in seen and "SI unit" not in seen and '"answer"' not in seen, seen)
    check("marks are counted and the written one waits", end["finished"] and end["score"] == 2 and end["total"] == 8 and end["pending"] == 1 and not end["gained"] and state()["xp_total"] == xp, end)
    rows = web("answers_list")["data"]
    check("handing in makes an answer file", len(rows) == 1 and rows[0]["pending"] == 1, rows)
    folder = home + "/var/answers"
    check("which only the rules service can read", stat.S_IMODE(os.stat(folder).st_mode) == 0o700 and stat.S_IMODE(os.stat(folder + "/" + rows[0]["file"]).st_mode) == 0o600)
    full = web("answers_file", {"files": [rows[0]["file"]], "full": True})["data"]["text"]
    short = web("answers_file", {"files": [rows[0]["file"]], "full": False})["data"]["text"]
    check("questions and answers together", "Unit of force?" in full and "answered: newton" in full and "why: SI unit." in full and "  Until pushed." in full and "score: 2 of 8" in full, full)
    check("or the answers alone", "Unit of force?" not in short and "Q1: newton  [correct, 2 of 2]" in short and "Q2: g  [wrong, 0 of 1]" in short, short)
    check("a file name of one's own choosing reads nothing", not web("answers_file", {"files": ["../../etc/passwd"], "full": True})["ok"])
    web("exam_mark", {"result": rows[0]["id"], "n": 2, "marks": 4})
    rows = web("answers_list")["data"]
    check("the parent's marks finish the score and pay the XP", rows[0]["score"] == 6 and rows[0]["pending"] == 0 and state()["xp_total"] > xp, rows)
    check("and cannot be given twice", not web("exam_mark", {"result": rows[0]["id"], "n": 2, "marks": 5})["ok"])
    check("the answer file shows them", "result: marked, 4 of 5" in web("answers_file", {"files": [rows[0]["file"]], "full": True})["data"]["text"])
    exported = web("file_export", {"exam": exam["id"]})["data"]["text"]
    r = web("file_apply", {"text": exported})["data"]
    check("a test exports and uploads again", r["applied"] and r["rows"][0]["change"] == "update" and len([e for e in state()["exams"] if e["title"] == "Force test"]) == 1, (exported, r))
finally:
    stop()
print("files: all as expected" if not bad else "files: %d wrong" % bad)
sys.exit(1 if bad else 0)
