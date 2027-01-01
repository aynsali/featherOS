"""The power button and the other screen lock: antiX's rules are taken over for the child only and given back,
xlock brings up Feather's lock, and an update waits for the parent.  Run as root:  python3 tests/button.py /path/to/featherd"""
import json, os, pwd, shutil, stat, subprocess, sys, time
exec(open(os.path.join(os.path.dirname(os.path.realpath(__file__)), "control.py")).read().split("start()\ntry:")[0])

child = pwd.getpwuid(KID)
events, etc, sbin, bindir, proc_, share = [home + "/" + d for d in ("events", "etc", "sbin", "bin", "proc", "share")]
for d in (events, sbin, bindir, proc_, share + "/tools"): os.makedirs(d, exist_ok=True)
open(etc + "/child", "w").write(child.pw_name + "\n")
open(share + "/tools/feather-button", "w").write("")
LOG = home + "/log"
open(bindir + "/feather-ctl", "w").write('#!/bin/sh\necho "ctl $* $XDG_RUNTIME_DIR" >> %s\n[ -e %s/deaf ] && exit 1\nexit 0\n' % (LOG, home))
os.chmod(bindir + "/feather-ctl", 0o755)
open(home + "/vt", "w").write("tty7\n")

# as antiX and acpi-support write them
POWER = "# power button\nevent=button[ /]power\naction=echo antix %%e >> %s\n" % LOG
LID = "event=button/lid.*\naction=/etc/acpi/lid.sh\n"
def rule(name, text): open(events + "/" + name, "w").write(text)
def read(name): return open(events + "/" + name).read()
rule("powerbtn", POWER); rule("lidbtn", LID); rule("powerbtn.dpkg-dist", POWER)

benv = dict(os.environ, FEATHER_TEST="1", FEATHER_ACPI=events, FEATHER_ETC=etc, FEATHER_SBINDIR=sbin, FEATHER_BINDIR=bindir,
            FEATHER_PROC=proc_, FEATHER_VT=home + "/vt", FEATHER_SHARE=share)
TOOL = [sys.executable, "-I", ROOT + "/tools/feather-button"]
def button(*what): return subprocess.run(TOOL + list(what), env=benv, capture_output=True, text=True, timeout=60)
def said():
    try: lines = open(LOG).read().split("\n")[:-1]
    except OSError: return []
    os.remove(LOG)
    return lines
def running(pid, name, uid, environ=(), args=()):
    d = proc_ + "/%d" % pid
    os.makedirs(d)
    open(d + "/comm", "w").write(name + "\n")
    open(d + "/environ", "w").write("\0".join(environ))
    open(d + "/cmdline", "w").write("\0".join(args))
    os.chown(d, uid, -1)

button("wire")
check("the power rule now asks Feather", "feather-button press powerbtn" in read("powerbtn"), read("powerbtn"))
check("the lid and a package's leftover are left alone", read("lidbtn") == LID and read("powerbtn.dpkg-dist") == POWER)
check("no second rule is added", not os.path.exists(events + "/feather-power"))
once = read("powerbtn")
button("wire")
check("wiring twice changes nothing", read("powerbtn") == once)

EVENT = "button/power PBTN 00000080 00000000"
button("press", "powerbtn", EVENT)
check("with nobody logged in, antiX's handler runs as before", said() == ["antix " + EVENT])

running(100, "Xorg", 0, args=["/usr/lib/xorg/Xorg", ":0", "vt7"])
running(200, "feather-session", KID, ["DISPLAY=:0", "XDG_RUNTIME_DIR=/run/kid"])
running(201, "feather-shell", KID, ["DISPLAY=:0", "XDG_RUNTIME_DIR=/run/kid"])
button("press", "powerbtn", EVENT)
check("on the child's desktop Feather answers, and antiX does not", said() == ["ctl power /run/kid"])
open(home + "/vt", "w").write("tty2\n")
button("press", "powerbtn", EVENT)
check("on the parent's own console, antiX's handler", said() == ["antix " + EVENT])
open(home + "/vt", "w").write("tty7\n")
open(home + "/deaf", "w").close()
button("press", "powerbtn", EVENT)
check("a desktop that does not answer leaves the button working", said()[-1] == "antix " + EVENT)
os.remove(home + "/deaf")
os.remove(share + "/tools/feather-button")
button("press", "powerbtn", EVENT)
check("so does going back to a version without the menu", said() == ["antix " + EVENT])
open(share + "/tools/feather-button", "w").write("")
shutil.rmtree(proc_ + "/201")
button("press", "powerbtn", EVENT)
lines = said()
check("in a game, the game is closed first", lines[:1] == ["ctl --end-game /run/kid"] and "ctl power /run/kid" in lines, lines)

button("unwire")
check("unwire gives the rule back word for word", read("powerbtn") == POWER and read("lidbtn") == LID and not os.listdir(etc + "/acpi"))
os.remove(events + "/powerbtn")
button("wire")
check("with no rule of antiX's, Feather brings its own", "event=button[ /]power" in read("feather-power"))
button("unwire")
check("and takes it away again", not os.path.exists(events + "/feather-power"))

# ---- the service: xlock, and an update that waits ----
fake = home + "/xlock"
shutil.copy("/bin/sleep", fake); os.chmod(fake, 0o755)
os.makedirs(home + "/var/update", exist_ok=True)
json.dump({"repo": "someone/open", "branch": "", "signed": False}, open(etc + "/update.json", "w"))
def waiting():
    json.dump({"state": "ready", "ready": True, "available": "9.9.0", "sha": "abc", "notes": "- Something new.", "checked_at": int(time.time())},
              open(home + "/var/update/status.json", "w"))
start()
try:
    before = state()["lock_asked"]
    p = subprocess.Popen([fake, "60"], user=KID, group=child.pw_gid, extra_groups=[])
    try: p.wait(timeout=20)
    except subprocess.TimeoutExpired: p.kill()
    v = state()
    check("xlock is closed and Feather's lock is asked for", p.returncode == -9 and v["lock_asked"] == before + 1, (p.returncode, v["lock_asked"]))
    log = json.dumps(web("overview")["data"])
    check("the parent's log says who started it", "xlock was started by" in log, "not in the log")

    waiting()
    u = web("overview")["data"]["update"]
    check("updates start off both ways", u["auto"] is False and u["child_may"] is False, u)
    check("the child cannot install one", not kid("update_now")["ok"])
    check("but can ask", kid("update_ask")["ok"] and web("overview")["data"]["update"]["asked"] is True)
    check("the child cannot say no to one", not kid("update_skip")["ok"])
    check("the parent can", web("update_skip")["ok"] and web("overview")["data"]["update"]["skipped"] is True)
    check("asking again brings it back", kid("update_ask")["ok"] and web("overview")["data"]["update"]["skipped"] is False)
    web("update_options", {"auto": True, "child": False})
    stop(); s = json.load(open(STATE)); s.pop("update_ask"); json.dump(s, open(STATE, "w")); start()
    u = web("overview")["data"]["update"]
    check("progress from before has both switches turned off once", u["auto"] is False and u["child_may"] is False, u)
    web("update_options", {"auto": True, "child": True})
    stop(); start()
    u = web("overview")["data"]["update"]
    check("and what the parent chooses afterwards stays", u["auto"] is True and u["child_may"] is True, u)
finally:
    stop()
print("button: all as expected" if not bad else "button: %d wrong" % bad)
sys.exit(1 if bad else 0)
