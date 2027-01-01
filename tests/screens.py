"""The parent's screenshot: taken only when asked, only the parent sees it.
Run as root:  python3 -I tests/screens.py /path/to/built/tree    (needs Xvfb and ImageMagick)"""
import base64, ctypes, hashlib, json, os, pwd, shutil, socket, subprocess, sys, tempfile, time

TREE = os.path.realpath(sys.argv[1])
if len(sys.argv) < 3:
    # a display of our own, then start again with it in the environment the service reads
    x = subprocess.Popen(["Xvfb", ":47", "-screen", "0", "640x480x24", "-ac"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        time.sleep(1.5)
        # paint the whole display one colour; the connection stays open so the colour stays
        X = ctypes.CDLL("libX11.so.6")
        X.XOpenDisplay.restype = ctypes.c_void_p
        X.XDefaultRootWindow.argtypes = [ctypes.c_void_p]; X.XDefaultRootWindow.restype = ctypes.c_ulong
        X.XSetWindowBackground.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong]
        X.XClearWindow.argtypes = [ctypes.c_void_p, ctypes.c_ulong]; X.XSync.argtypes = [ctypes.c_void_p, ctypes.c_int]
        d = X.XOpenDisplay(b":47"); root = X.XDefaultRootWindow(d)
        X.XSetWindowBackground(d, root, 0xc02040); X.XClearWindow(d, root); X.XSync(d, 0)
        sys.exit(subprocess.run([sys.executable, "-I", __file__, TREE, "inner"], env=dict(os.environ, DISPLAY=":47", XAUTHORITY="")).returncode)
    finally:
        x.terminate(); x.wait()

KID = pwd.getpwnam(os.environ.get("KID", "kid")).pw_uid
home = tempfile.mkdtemp(prefix="feather-screens-")
os.chmod(home, 0o755)
for d in ("etc", "var", "run"): os.mkdir(home + "/" + d)
share = home + "/share"
for d in ("bin", "data", "apps", "ui"): shutil.copytree(TREE + "/" + d, share + "/" + d)
shutil.copy(TREE + "/VERSION", share)
subprocess.run(["chmod", "-R", "a+rX", share], check=True)
json.dump({"child": pwd.getpwuid(KID).pw_name, "web_user": "nobody"}, open(home + "/etc/config.json", "w"))
salt = os.urandom(16)
json.dump({"salt": salt.hex(), "key": hashlib.scrypt(b"a-long-password", salt=salt, n=2**14, r=8, p=1, dklen=32).hex()},
          open(home + "/etc/parent.json", "w"))
env = dict(os.environ, FEATHER_TEST="1", FEATHER_ETC=home + "/etc", FEATHER_VAR=home + "/var", FEATHER_RUN=home + "/run",
           FEATHER_MEDIA=home + "/classes", FEATHER_MONITOR="0", FEATHER_SHARE=share,
           FEATHER_SHELL=os.readlink("/proc/self/exe"))   # this script stands in for the desktop
proc = subprocess.Popen([share + "/bin/featherd"], env=env)
token, bad = None, 0

def ask(who, op, args=None, signed=True):
    req = {"op": op, "args": args or {}}
    if who == "web" and token and signed: req["token"] = token
    c = socket.socket(socket.AF_UNIX)
    if who == "kid": os.seteuid(KID)
    try: c.connect(home + "/run/featherd.sock")
    finally: os.seteuid(0)
    c.sendall(json.dumps(req).encode() + b"\n")
    out = json.loads(c.makefile("rb").readline()); c.close()
    return out

def check(name, ok, detail=""):
    global bad
    bad += not ok
    print("ok " if ok else "BAD", name, "" if ok else detail)

try:
    for _ in range(50):
        if os.path.exists(home + "/run/featherd.sock"): break
        time.sleep(0.1)
    token = ask("web", "login", {"password": "a-long-password"})["data"]["token"]
    r = ask("web", "screenshot")
    check("nobody logged in: says so, no picture", not r["ok"] and "no one is logged in" in r.get("error", ""), r)
    ask("kid", "heartbeat", {"secret": True})
    r = ask("web", "screenshot")
    check("a password is being typed: refused", not r["ok"] and "password" in r.get("error", ""), r)
    ask("kid", "heartbeat", {"secret": False})
    check("nothing was taken by itself", ask("web", "overview")["data"]["screens"] == [])
    check("the child cannot ask for one", not ask("kid", "screenshot")["ok"])
    check("a stranger cannot ask for one", not ask("web", "screenshot", signed=False)["ok"])
    r = ask("web", "screenshot")
    check("the parent gets a picture", r["ok"], r)
    rows = ask("web", "overview")["data"]["screens"]
    check("one screenshot is listed", len(rows) == 1 and rows[0]["keep"] is False, rows)
    ident = rows[0]["id"]
    data = base64.b64decode(ask("web", "screen_view", {"id": ident})["data"]["data"])
    check("it is a JPEG", data[:3] == b"\xff\xd8\xff", data[:8])
    path = home + "/var/screens/%s.jpg" % ident
    mode = os.stat(path)
    check("kept where only the service reads", mode.st_uid == 0 and mode.st_mode & 0o077 == 0 and os.stat(home + "/var/screens").st_mode & 0o077 == 0)
    check("the child cannot view it", not ask("kid", "screen_view", {"id": ident})["ok"])
    check("the child's view does not list it", "screens" not in ask("kid", "state")["data"])
    open(home + "/shot.jpg", "wb").write(data)
    seen = subprocess.run(["convert", home + "/shot.jpg", "-resize", "1x1!", "-format", "%w %[fx:int(255*r)] %[fx:int(255*g)] %[fx:int(255*b)]", "info:"],
                          capture_output=True, text=True).stdout.split()
    check("it shows what was on the screen", len(seen) == 4 and abs(int(seen[1]) - 192) < 8 and abs(int(seen[2]) - 32) < 8, seen)
    log = ask("web", "parent_log")["data"]["rows"]
    check("written in the parent log", any("screenshot" in json.dumps(x) for x in log), log[:3])
    check("kept", ask("web", "screen_keep", {"id": ident, "on": True})["data"]["screens"][0]["keep"] is True)
    check("deleted", ask("web", "screen_delete", {"id": ident})["data"]["screens"] == [] and not os.path.exists(path))
    check("gone means gone", not ask("web", "screen_view", {"id": ident})["ok"])
finally:
    proc.terminate(); proc.wait()
sys.exit(1 if bad else 0)
