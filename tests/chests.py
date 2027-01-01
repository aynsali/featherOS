"""Game chests: which goal earns which chest, opening pays once, and a parent sets what is inside.
Run as root:  python3 tests/chests.py /path/to/featherd"""
import datetime, json, os, sys

exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("\nstart()\n")[0])

def ago(n): return (datetime.date.today() - datetime.timedelta(days=n)).isoformat()
def edit(change):
    stop()
    data = json.load(open(STATE))
    change(data)
    json.dump(data, open(STATE, "w"))
    start()
def chests(tier=None): return [c for c in state()["chests"] if not tier or c["tier"] == tier]
def xp_at(n): return 100 * (n - 1) + 15 * (n - 1) * (n - 2)

start()
try:
    check("a new child has no chests", state()["chests"] == [], state().get("chests"))
    inside = state()["chest_inside"]
    check("there are four kinds, each richer than the one before", sorted(inside) == ["gem", "gold", "silver", "wood"]
          and inside["wood"]["g"] < inside["silver"]["g"] < inside["gold"]["g"] < inside["gem"]["g"]
          and inside["wood"]["xp"] < inside["silver"]["xp"] < inside["gold"]["xp"] < inside["gem"]["xp"], inside)
    check("none holds game time until a parent puts it there", not any(v["pass"] for v in inside.values()), inside)

    subject = web("subject_save", {"title": "Maths", "kind": "academic"})["data"]["made"]
    chap = web("chapter_save", {"subject": subject, "title": "One"})["data"]["made"]
    card = {"type": "type", "q": "Type a", "answer": "a"}
    topics = [web("topic_save", {"chapter": chap, "title": "T%d" % i, "cards": [card]})["data"]["made"] for i in range(4)]
    def lesson(t):
        kid("lesson", {"id": t})
        return kid("answer", {"id": t, "step": 0, "value": "a"})["data"]

    # ---------- today's and the week's quests ----------
    metrics = ["lessons", "xp", "stars", "flawless", "videos", "notes", "checks", "papers", "reviews", "words", "minutes", "reading", "exams", "tutorials", "drills", "perfect", "right", "stars3", "correct", "classes", "programs", "trials"]
    apps = ["academic", "ilm", "build", "english", "arabic", "typing"]
    def busy(d):
        for back in range(8):
            d.setdefault("tally", {})[ago(back)] = {a: {m: 500 if back else 100000 for m in metrics} for a in apps}
    lesson(topics[0])
    edit(busy)
    lesson(topics[1])
    check("all of today's quests give one wooden chest", len(chests("wood")) == 1 and "today" in chests("wood")[0]["why"], state()["chests"])
    check("all of the week's quests give one silver chest", len(chests("silver")) == 1 and "week" in chests("silver")[0]["why"], state()["chests"])
    lesson(topics[2])
    check("and only one of each", len(chests("wood")) == 1 and len(chests("silver")) == 1, state()["chests"])

    # ---------- opening ----------
    one = chests("wood")[0]
    before = state()
    opened = kid("chest_open", {"id": one["id"]})
    after = state()
    check("opening pays what is inside", opened["ok"] and all(after["wallet"][k] - before["wallet"][k] >= one["c"][k] for k in one["c"])
          and after["xp_total"] - before["xp_total"] >= one["xp"] and not chests("wood"), (one, opened, before["wallet"], after["wallet"]))
    again = kid("chest_open", {"id": one["id"]})
    check("a chest opens once", not again["ok"] and state()["wallet"] == after["wallet"], again)
    check("a made-up chest does not open", not kid("chest_open", {"id": "nope"})["ok"])

    # ---------- the parent sets what is inside ----------
    kept = chests("silver")[0]
    check("the parent can change a chest's contents", web("chests_save", {"tier": "gem", "g": 7, "s": 0, "b": 0, "xp": 10, "pass": 15})["ok"]
          and state()["chest_inside"]["gem"] == {"g": 7, "s": 0, "b": 0, "xp": 10, "pass": 15}, state()["chest_inside"])
    web("chests_save", {"tier": "silver", "g": 100000, "xp": -5})
    check("within sensible numbers", state()["chest_inside"]["silver"]["g"] == 500 and state()["chest_inside"]["silver"]["xp"] == 0, state()["chest_inside"]["silver"])
    check("a chest already earned keeps what it had", chests("silver")[0]["c"] == kept["c"], chests("silver"))
    check("the child cannot change them", not kid("chests_save", {"tier": "wood", "g": 500})["ok"] and state()["chest_inside"]["wood"]["g"] < 500)

    # ---------- the season ----------
    web("season_save", {"kind": "steps", "count": 1})
    lesson(topics[3])
    edit(lambda d: d["season"].update({"start": ago(90), "end": ago(0), "xp": xp_at(3)}))
    state()
    check("finishing the season's goal gives the gem chest", len(chests("gem")) == 1 and chests("gem")[0]["pass"] == 15, state()["chests"])
    held = len(state()["journey"]["tokens"])
    kid("chest_open", {"id": chests("gem")[0]["id"]})
    tokens = state()["journey"]["tokens"]
    check("a pass the parent put in comes out as a token", len(tokens) == held + 1 and tokens[-1]["kind"] == "game" and tokens[-1]["minutes"] == 15, tokens)

    # ---------- the league ----------
    def strong(d):
        d["rank"] = {"week": "W:" + (datetime.date.today() - datetime.timedelta(days=datetime.date.today().weekday() + 7)).isoformat(), "tier": 0, "last": None}
        for back in range(7, 14):
            d["tally"][ago(back)] = {"academic": {"xp": 500}}
    edit(strong)
    state()
    lesson(topics[0])
    check("moving up a league gives the gold chest", len(chests("gold")) == 1 and "league" in chests("gold")[0]["why"], (state()["chests"], state().get("league")))
finally:
    stop()
print("all as expected" if not bad else "%d BAD" % bad)
sys.exit(1 if bad else 0)
