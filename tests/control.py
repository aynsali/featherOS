"""App switches, game switching and study mode.
Run as root:  python3 tests/control.py /path/to/featherd"""
import datetime, hashlib, json, os, pwd, socket, subprocess, sys, tempfile, time

EXE = sys.argv[1]
ROOT = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
KID = pwd.getpwnam(os.environ.get("KID", "kid")).pw_uid
home = tempfile.mkdtemp(prefix="feather-control-")
os.chmod(home, 0o755)
for d in ("etc", "var", "run"): os.mkdir(home + "/" + d)
json.dump({"child": pwd.getpwuid(KID).pw_name, "web_user": "nobody"}, open(home + "/etc/config.json", "w"))
salt = os.urandom(16)
json.dump({"salt": salt.hex(), "key": hashlib.scrypt(b"a-long-password", salt=salt, n=2**14, r=8, p=1, dklen=32).hex()},
          open(home + "/etc/parent.json", "w"))
env = dict(os.environ, FEATHER_TEST="1", FEATHER_ETC=home + "/etc", FEATHER_VAR=home + "/var", FEATHER_RUN=home + "/run",
           FEATHER_MEDIA=home + "/classes", FEATHER_MONITOR="0", FEATHER_SHARE=ROOT,
           FEATHER_SHELL=os.readlink("/proc/self/exe"))   # this script stands in for the desktop
proc, token, bad = None, None, 0
STATE = home + "/var/state.json"

def start():
    global proc, token
    proc = subprocess.Popen([EXE], env=env)
    for _ in range(50):
        if os.path.exists(home + "/run/featherd.sock"): break
        time.sleep(0.1)
    token = ask("web", "login", {"password": "a-long-password"})["data"]["token"]

def stop():
    proc.terminate(); proc.wait()
    if os.path.exists(home + "/run/featherd.sock"): os.remove(home + "/run/featherd.sock")

def ask(who, op, args=None):
    req = {"op": op, "args": args or {}}
    if who == "web" and token: req["token"] = token
    c = socket.socket(socket.AF_UNIX)
    if who == "kid": os.seteuid(KID)
    try: c.connect(home + "/run/featherd.sock")
    finally: os.seteuid(0)
    c.sendall(json.dumps(req).encode() + b"\n")
    out = json.loads(c.makefile("rb").readline()); c.close()
    return out

def kid(op, args=None): return ask("kid", op, args)
def web(op, args=None): return ask("web", op, args)
def state(): return kid("state")["data"]

def check(name, ok, detail=""):
    global bad
    bad += not ok
    print("ok " if ok else "BAD", name, "" if ok else detail)

start()
try:
    on = state()["apps_on"]
    check("Feather's apps start on, the fixed ones too", {"notes", "code", "settings", "parent"} <= set(on), on)
    check("an app can be switched off", web("app_switch", {"id": "code", "on": False})["ok"] and "code" not in state()["apps_on"])
    check("a fixed app cannot", not web("app_switch", {"id": "settings", "on": False})["ok"])
    check("the child cannot switch it back", not kid("app_switch", {"id": "code", "on": True})["ok"] and "code" not in state()["apps_on"])
    web("app_switch", {"id": "code", "on": True})
    web("study", {"on": True})
    s = state()["study"]
    check("study mode waits a minute, so work can be saved", s["on"] is False and 45 <= s["starts"] <= 60, s)
    check("nothing closes before it starts", "files" in state()["apps_on"])
    time.sleep(62)
    v = state()
    check("then only study apps are allowed", v["study"]["on"] is True and "files" not in v["apps_on"] and "academic" in v["apps_on"] and "quran" in v["apps_on"], (v["study"], v["apps_on"]))
    on = set(v["apps_on"])
    check("Settings, the parent's page, the Feather app and the calendar wait too", not on & {"settings", "screentime", "parent", "rewards", "calendar", "games", "terminal"}, sorted(on))
    check("My day stays", "yawmi" in on, sorted(on))
    check("a study-mode notice is shown", any(m["kind"] == "study" for m in v["messages"]), v["messages"])
    web("message", {"text": "Dinner at seven"})
    web("give", {"coin": "g", "n": 1})
    kid_sees = [m["text"] for m in state()["messages"]]
    check("the parent's word arrives in study mode", "Dinner at seven" in kid_sees, kid_sees)
    web("journey_save", {"boost": False})
    stop(); k = json.load(open(STATE))
    k["messages"].insert(0, {"id": "hold1", "at": 2000000000, "text": "A class has downloaded", "kind": "info", "read": False})
    json.dump(k, open(STATE, "w")); start()
    check("other news waits", "A class has downloaded" not in [m["text"] for m in state()["messages"]], state()["messages"])
    kid("read_messages"); kid("clear_messages")
    web("study", {"on": False})
    time.sleep(2)
    after = {m["text"]: m["read"] for m in state()["messages"]}
    check("and shows, still unread, when study mode ends, even after the child cleared the list", after == {"A class has downloaded": False, "Study mode is over.": False} or after == {"A class has downloaded": False}, after)
    check("stopping it brings the others back", "files" in state()["apps_on"] and state()["study"]["on"] is False)
finally:
    stop()
print("control: all as expected" if not bad else "control: %d wrong" % bad)
sys.exit(1 if bad else 0)
