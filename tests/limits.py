"""Ways a child might get round Feather, or lose work. Each was found by the 3.1.1 audit.
Run as root:  python3 tests/limits.py /path/to/featherd"""
import os, select, shutil, subprocess, sys, json
here = os.path.dirname(os.path.realpath(__file__))
exec(open(here + "/control.py").read().split("start()\ntry:")[0])

# a child's own script: a program that is not the Feather desktop, run as the child
script = home + "/childs-script"
shutil.copy(os.readlink("/proc/self/exe"), script); os.chmod(script, 0o755)
SEND = """import json, socket, sys
c = socket.socket(socket.AF_UNIX); c.connect(sys.argv[1])
c.sendall(json.dumps({"op": sys.argv[2], "args": json.loads(sys.argv[3])}).encode() + b"\\n")
print(c.makefile("rb").readline().decode())
"""
def from_script(op, args=None):
    r = subprocess.run([script, "-I", "-c", SEND, home + "/run/featherd.sock", op, json.dumps(args or {})],
                       capture_output=True, text=True, timeout=20, user=KID, group=pwd.getpwuid(KID).pw_gid, extra_groups=[])
    if not r.stdout.strip(): raise RuntimeError(r.stderr)
    return json.loads(r.stdout)

os.chmod(home + "/run", 0o755)
stick = home + "/stick"
os.mkdir(stick); os.chmod(stick, 0o755)
with open(stick + "/film.bin", "wb") as f: f.truncate(1900 << 20)   # a large film on a stick
env["FEATHER_USB"] = stick
start()
try:
    check("the script can ask what the state is", from_script("state")["ok"])
    before = state()
    for op, args in [("code_ok", {}), ("reading_start", {}), ("claim", {}), ("buy", {"item": "x"}), ("exchange", {"coin": "g"}),
                     ("quest_done", {"id": "x"}), ("mode", {"mode": "light"}), ("wall", {"wall": "dunes"}), ("play_theme", {"theme": "teal"}), ("widgets", {"style": "glass"}),
                     ("clear_messages", {}), ("read_messages", {}), ("lesson", {"id": "x"}), ("answer", {"id": "x", "step": 0, "value": "1"}),
                     ("exam_start", {"id": "x"}), ("exam_answer", {"id": "x", "step": 0, "value": "1"}), ("exam_finish", {"id": "x"}),
                     ("battle_start", {"id": "x"}), ("battle_answer", {"value": "1"}), ("battle_quit", {}), ("trial_start", {"id": "x"}),
                     ("trial_check", {"id": "x", "key": "y", "outputs": []}), ("puzzle_solved", {"puzzle": "nests", "seconds": 9}), ("puzzle_keep", {"puzzle": "nests", "board": "nests.1.0.0"}),
                     ("class_download", {"id": "x"}), ("child_unlock", {"password": ""}), ("parent_here", {"password": "x"})]:
        r = from_script(op, args)
        check("a script cannot use " + op, not r["ok"] and "desktop" in r.get("error", ""), r)
    after = state()
    check("and it earned nothing", (before["xp"], before["wallet"]) == (after["xp"], after["wallet"]), (after["xp"], after["wallet"]))
    check("the desktop still can", kid("code_ok")["ok"] and state()["xp"] > before["xp"])

    # copying a large file from a stick must not stop the rest of Feather
    downloads = pwd.getpwuid(KID).pw_dir + "/Downloads"
    os.makedirs(downloads, exist_ok=True); os.chown(downloads, KID, pwd.getpwuid(KID).pw_gid)
    check("the stick is listed", [r["name"] for r in kid("usb_list", {"path": ""})["data"]["rows"]] == ["stick"])
    c = socket.socket(socket.AF_UNIX); os.seteuid(KID)
    try: c.connect(home + "/run/featherd.sock")
    finally: os.seteuid(0)
    started = time.monotonic()
    c.sendall(json.dumps({"op": "usb_take", "args": {"path": "stick/film.bin"}}).encode() + b"\n")
    time.sleep(0.15)
    slowest = 0
    while not select.select([c], [], [], 0)[0]:
        at = time.monotonic(); state(); slowest = max(slowest, time.monotonic() - at)
        time.sleep(0.05)
    took = time.monotonic() - started
    answer = json.loads(c.makefile("rb").readline()); c.close()
    check("a large file is copied in", answer["ok"] and os.path.getsize(downloads + "/film.bin") == 1900 << 20, str(answer)[:200])
    check("and Feather answers while it copies", took > 0.4 and slowest < took / 3, "copy %.2fs, slowest answer %.2fs" % (took, slowest))
    os.unlink(downloads + "/film.bin")
finally:
    stop()
print("limits: all as expected" if not bad else "limits: %d wrong" % bad)
sys.exit(1 if bad else 0)
