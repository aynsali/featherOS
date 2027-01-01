"""Each learning app counts its own streak; the one global streak counts a day when any of them does.
Run as root:  python3 tests/streaks.py /path/to/featherd"""
import datetime, glob, hashlib, json, os, pwd, socket, subprocess, sys, tempfile, time

EXE = sys.argv[1]
KID = pwd.getpwnam(os.environ.get("KID", "kid")).pw_uid
home = tempfile.mkdtemp(prefix="feather-streaks-")
os.chmod(home, 0o755)
for d in ("etc", "var", "run"): os.mkdir(home + "/" + d)
json.dump({"child": pwd.getpwuid(KID).pw_name, "web_user": "nobody"}, open(home + "/etc/config.json", "w"))
env = dict(os.environ, FEATHER_TEST="1", FEATHER_ETC=home + "/etc", FEATHER_VAR=home + "/var", FEATHER_RUN=home + "/run",
           FEATHER_MEDIA=home + "/classes", FEATHER_MONITOR="0")
proc = None

def start():
    global proc
    proc = subprocess.Popen([EXE], env=env)
    for _ in range(50):
        if os.path.exists(home + "/run/featherd.sock"): return
        time.sleep(0.1)

def stop():
    proc.terminate(); proc.wait()
    if os.path.exists(home + "/run/featherd.sock"): os.remove(home + "/run/featherd.sock")

def ask(op, args=None):
    c = socket.socket(socket.AF_UNIX)
    os.seteuid(KID)
    try: c.connect(home + "/run/featherd.sock")
    finally: os.seteuid(0)
    c.sendall(json.dumps({"op": op, "args": args or {}}).encode() + b"\n")
    out = json.loads(c.makefile("rb").readline()); c.close()
    return out

def back(days, shields=0):
    """Pretend the last session was this many days ago."""
    path = home + "/var/state.json"
    s = json.load(open(path))
    def earlier(text): return (datetime.date.fromisoformat(text) - datetime.timedelta(days)).isoformat()
    s["today"]["date"] = earlier(s["today"]["date"])
    if s["streak"]["last"]: s["streak"]["last"] = earlier(s["streak"]["last"])
    for own in s["streaks"].values(): own["last"] = earlier(own["last"])
    if shields: s["owned"]["shield"] = shields
    json.dump(s, open(path, "w"))

bad = 0
def check(name, want_global, academic, ilm, build):
    global bad
    s = ask("state")["data"]
    got = (s["streak"], s["streaks"]["academic"], s["streaks"]["ilm"], s["streaks"]["build"])
    want = (want_global, academic, ilm, build)
    bad += got != want
    print("ok " if got == want else "BAD", name, "global/academic/ilm/build", got)

start()
check("new computer", 0, 0, 0, 0)
ask("code_ok")
check("a program in Build", 1, 0, 0, 1)
ask("reading_start"); time.sleep(1.2); ask("reading_done")
check("reading in Ilm the same day", 1, 0, 1, 1)
stop(); back(1); start()
check("next morning, both still alive", 1, 0, 1, 1)
ask("code_ok")
check("Build only on day two", 2, 0, 1, 2)
stop(); back(1); start()
check("day three: Ilm missed a day, Build did not", 2, 0, 0, 2)
ask("reading_start"); time.sleep(1.2); ask("reading_done")
check("Ilm alone keeps the global streak", 3, 0, 1, 2)
stop(); back(3); start()
check("three days away", 0, 0, 0, 0)
ask("code_ok")
stop(); back(2, shields=1); start()
check("one day missed with a shield", 1, 0, 0, 1)

def shields(name, want):
    global bad
    got = ask("state")["data"]["freezes"]
    bad += got != want
    print("ok " if got == want else "BAD", name, "shields", got)
shields("one missed day uses one shield", 0)
ask("code_ok")
stop(); back(3, shields=2); start()
check("two days missed, two shields", 2, 0, 0, 2)
shields("and both are used", 0)
ask("code_ok")
stop(); back(4, shields=2); start()
check("three days missed, two shields: the streak ends", 0, 0, 0, 0)
shields("and the shields are kept", 2)
ask("code_ok")
stop(); back(10, shields=1); start()
check("nine days missed, one shield", 0, 0, 0, 0)
shields("which is not used", 1)
stop()
print("streaks:", "all as expected" if not bad else "%d wrong" % bad)
sys.exit(1 if bad else 0)
