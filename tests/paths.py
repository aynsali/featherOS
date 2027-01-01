"""The Python and Linux paths: lessons load from their files, answers stay on the service, code is judged.
Run as root:  python3 tests/paths.py /path/to/featherd"""
import json, os, sys

exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("\nstart()\n")[0])

data = {}
for track in ("python", "linux"):
    for l in json.load(open("%s/data/paths/%s/lessons.json" % (ROOT, track))):
        data[l["id"]] = l

def edit(change):
    stop()
    d = json.load(open(STATE))
    change(d)
    json.dump(d, open(STATE, "w"))
    start()

def reach(lid):
    """Mark every lesson before this one on its path as done."""
    def f(d):
        for i, l in data.items():
            if l["track"] != data[lid]["track"]: continue
            if i == lid: break
            d["done"][i] = "2026-01-01"
    edit(f)

def right(card, opened):
    t = card["type"]
    if t == "learn": return ""
    if t in ("choice", "type", "order"): return card["answer"]

def walk(lid, until):
    """Answer the cards before the first one of this type. Gives its step and what the screen was shown."""
    reach(lid)
    got = kid("lesson", {"id": lid})
    assert got["ok"], got
    cards = data[lid]["cards"]
    for n, c in enumerate(cards):
        if c["type"] == until: return n, got["data"]["cards"][n]
        r = kid("answer", {"id": lid, "step": n, "value": right(c, got)})
        assert r["ok"] and r["data"]["correct"], (lid, n, r)

def first(track, type, want=lambda c: True):
    for i, l in data.items():
        if l["track"] != track: continue
        seen = []
        for c in l["cards"]:
            if c["type"] == type and want(c) and not any(x in ("code", "term") for x in seen): return i
            seen.append(c["type"])

start()
try:
    rows = state()["lessons"]
    py, lx = [r for r in rows if r["track"] == "Python"], [r for r in rows if r["track"] == "Linux"]
    check("all the lessons of both paths are listed", len(py) == 87 and len(lx) == 77, (len(py), len(lx)))
    check("each row names its module and chapter", py[0]["module"] == "First steps" and py[0]["chapter"] == "Your first program", py[0])
    check("the old lesson ids are still there", {"py%d" % n for n in range(1, 9)} | {"lx%d" % n for n in range(1, 5)} <= {r["id"] for r in rows})

    # ---------- what the screen is given ----------
    secret, n = [], 0
    for lid in (first("Python", "code", lambda c: c["check"] == "value"), first("Linux", "term")):
        reach(lid)
        shown = kid("lesson", {"id": lid})["data"]["cards"]
        for c, real in zip(shown, data[lid]["cards"]):
            secret += [k for k in ("answer", "why", "accept", "solution", "after", "setup") if k in c]
            if c["type"] == "code": secret += [] if len(c["tests"]) == 1 else ["more tests"]
            if c["type"] == "term": secret += ["check"] if "check" in c else []
    check("no card carries its answer, solution or check", not secret, secret)

    # ---------- a program, value tests ----------
    lid = first("Python", "code", lambda c: c["check"] == "value" and c.get("need"))
    step, card = walk(lid, "code")
    real = data[lid]["cards"][step]
    r = kid("code_start", {"id": lid, "step": step, "source": "x = 1"})
    check("a program without what it must use is told so, and loses nothing", r["ok"] and r["data"].get("blocked", "").startswith("Use "), r)
    r = kid("code_start", {"id": lid, "step": step, "source": real["solution"]})
    job, key = r["data"]["job"], r["data"]["key"]
    check("the runner gets the calls but not the right answers", all("want" not in t for t in job["tests"]) and job["tests"], job)
    r = kid("answer", {"id": lid, "step": step, "value": json.dumps({"key": "wrong", "results": []})})
    check("results with another run's key are refused", not r["ok"], r)
    r = kid("answer", {"id": lid, "step": step, "value": json.dumps({"key": key, "results": [{"out": "None", "code": 0} for _ in real["tests"]]})})
    check("wrong results cost a heart and show the first test that failed", r["ok"] and not r["data"]["correct"] and r["data"]["hearts"] == 2
          and r["data"]["fail"]["n"] == 1 and "why" not in r["data"], r)
    r = kid("answer", {"id": lid, "step": step, "value": json.dumps({"key": key, "results": []})})
    check("one run is judged once", not r["ok"], r)
    key = kid("code_start", {"id": lid, "step": step, "source": real["solution"]})["data"]["key"]
    r = kid("answer", {"id": lid, "step": step, "value": json.dumps({"key": key, "results": [{"out": t["want"], "code": 0} for t in real["tests"]]})})
    check("right results pass", r["ok"] and r["data"]["correct"], r)

    # ---------- a terminal task ----------
    lid = first("Linux", "term")
    step, card = walk(lid, "term")
    r = kid("term_start", {"id": lid, "step": step})
    check("the terminal is told the world and the check", r["ok"] and r["data"]["check"] and r["data"]["world"], r)
    r = kid("answer", {"id": lid, "step": step, "value": json.dumps({"key": r["data"]["key"], "ok": False})})
    check("an unsolved Check costs a heart", r["ok"] and not r["data"]["correct"] and r["data"]["hearts"] == 2, r)
    r = kid("term_start", {"id": lid, "step": step})
    r = kid("answer", {"id": lid, "step": step, "value": json.dumps({"key": r["data"]["key"], "ok": True})})
    check("a solved one passes", r["ok"] and r["data"]["correct"], r)
    r = kid("answer", {"id": lid, "step": step + 1, "value": json.dumps({"ok": True})})
    check("a terminal card cannot be passed without a started run", data[lid]["cards"][step + 1]["type"] != "term" or not r["ok"], r)

    # ---------- typed answers ----------
    lid = first("Python", "type", lambda c: c.get("accept"))
    if lid:
        step, card = walk(lid, "type")
        c = data[lid]["cards"][step]
        if c.get("accept"):
            r = kid("answer", {"id": lid, "step": step, "value": c["accept"][0]})
            check("another right answer is accepted", r["ok"] and r["data"]["correct"], (c, r))
    lid = first("Python", "type", lambda c: c["answer"] != c["answer"].swapcase())
    step, card = walk(lid, "type")
    r = kid("answer", {"id": lid, "step": step, "value": data[lid]["cards"][step]["answer"].swapcase()})
    check("capital letters count in code", r["ok"] and not r["data"]["correct"], (data[lid]["cards"][step], r))
finally:
    stop()
print("paths: all as expected" if not bad else "%d FAILED" % bad)
sys.exit(1 if bad else 0)
