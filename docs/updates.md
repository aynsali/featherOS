# Updates: how they work and how you manage them

## In short

You push code to your private GitHub repository and raise a version number. The child's laptop does the rest:
it looks once a day, downloads the code, compiles what changed, tests it and switches over. You never need
`sudo` on the laptop for an update, and the old version keeps working until the new one is ready.

## One time only

### 1. Move the laptop to 3.1.0

3.0.1 cannot compile by itself, so run the installer once, from your own account on the laptop:

```
cd ~/Downloads
tar -xzf feather-os-cpp.tar.gz
cd feather-os-cpp
sudo bash install.sh
```

- `cd ~/Downloads` goes to the folder the archive is in.
- `tar -xzf feather-os-cpp.tar.gz` unpacks it: `-x` extracts, `-z` undoes the gzip compression, `-f` names the file.
- `cd feather-os-cpp` goes into the unpacked folder.
- `sudo bash install.sh` runs the installer as administrator. `sudo` asks for your own password.

It installs the ready-made programs, then the compiler and Qt's development files. The child's account is not
allowed to run the compiler, and neither is your own account without `sudo`.

### 2. Put the code in a repository

Create a **private** repository on github.com and push the contents of the `feather-os-cpp` folder to it.
`VERSION`, `src/` and `apps/` have to be at the top of the repository, or inside a folder called `feather-os-cpp`.

### 3. Give the laptop a read-only key to it

On github.com: Settings > Developer settings > Fine-grained tokens > Generate new token. Choose **only that
repository**, and under Repository permissions set **Contents: Read-only**. Nothing else. Then on the laptop:

```
sudo feather-update setup
```

It asks for the repository as `owner/name`, the branch (press Enter for the main one) and the token, which is
not shown while you paste it. The token is stored in `/etc/feather/update-token`, readable by the administrator
only. The last question, "Accept only Verified commits?", is for people who sign their commits. Answer `n`
unless you do.

Tokens expire. When updates start failing with "GitHub refused", make a new one and run `setup` again.

## Sending a new version

| What you changed | What to raise | What the laptop does |
| --- | --- | --- |
| Feather itself (`src/`, `qml/`, `web/`, `ui/`, `data/`, `tools/`) | the number in `VERSION` | compiles if `src/` changed, then restarts the desktop when nothing is open |
| One app (`apps/<name>/`) | `"version"` in that `app.json` | installs that app only, no compiling and no restart |

No higher number means no update, so you can push half-finished work safely. Put what is new at the top of
`CHANGES.md`, under a `## ` heading: the dashboard and Settings show that first section.

If an app uses something only a newer Feather has, set `"needs"` in its `app.json` to that Feather version.
The laptop then waits until Feather is new enough.

On your computer:

```
git add -A
git commit -m "3.1.1: what changed"
git push
```

- `git add -A` marks every change to be saved, including new and deleted files.
- `git commit -m "..."` saves them with the message after `-m`.
- `git push` sends them to GitHub.

## Compiling on your Arch computer (optional)

The laptop can compile for itself, but its i3 and hard disk make a full build slow. You can compile on your
Arch computer instead, and the laptop installs your programs.

Arch's own compiler and libraries are newer than antiX's, so a program built directly on Arch will not start on
the laptop. `tools/build-debian.sh` builds inside a Debian 13 container, the system antiX 26 is made from.

```
sudo pacman -S podman
bash tools/build-debian.sh
git add -A && git commit -m "3.1.1 with programs" && git push
```

- `sudo pacman -S podman` installs podman, which runs containers. `-S` means install from the repositories.
- `bash tools/build-debian.sh` downloads a Debian 13 image, compiles inside it, puts the five programs in
  `bin/` and writes `bin/SOURCES.sha256`, a fingerprint of the source they came from. The first run downloads a
  few hundred megabytes.
- The last line saves and sends everything, with the programs. `&&` runs the next command only if the one
  before it worked.

The laptop uses your programs only when the fingerprint matches the source in the same push and they can run
there. Change a file in `src/` without building again and it simply compiles for itself. Committed programs make
the repository grow by their size every time.

The i3 is a 64-bit x86 processor, the same kind a normal Arch computer has, so no special compiler options are
needed. Do not add `-march=native`: it builds for **your** processor, and the program could crash on the laptop.

## What happens on the laptop

1. Once a day it asks GitHub for the newest commit. After a failure it tries again in an hour.
2. It downloads the code of that commit and compares the version numbers.
3. It compiles only the files that changed, one at a time, at the lowest priority, as the account
   `feather-build`, which can do nothing else. It stops while a lesson, test or game is on, or on battery.
4. It tests the result: every program must find its libraries and every screen must load.
5. It waits until nothing is open, backs up progress, and swaps the folders in one step.
6. If the service, the dashboard or the desktop does not come back, it swaps the old version back.

A power cut or lost Wi-Fi at any point leaves the working version in place. The next try carries on from what
was already compiled.

## Managing updates

On the dashboard: **Home > Software Update**.

- **Check for an update** looks now.
- **Update now** installs what is waiting. It still waits for a quiet moment before switching over.
- **Install by itself** is on. Turn it off to decide each time.
- **Child can update** shows the button in the child's Settings. The child can only start the version that
  your repository holds, never choose or change it.
- **Go back to version ...** returns to the one before. The one you left is not installed again by itself.

On the laptop, from your own account:

```
sudo feather-update status
sudo feather-update check
sudo feather-update install
sudo feather-update rollback
```

- `status` shows the installed version and what the updater is doing.
- `check` looks for a new version now.
- `install` compiles and installs what was found.
- `rollback` goes back to the version before.

The full compiler messages of the last build are in `/var/lib/featherOS/update/build.log`:

```
sudo tail -n 40 /var/lib/featherOS/update/build.log
```

- `tail` prints the end of a file, and `-n 40` means the last 40 lines.

## What an update cannot do

It changes Feather and its apps only. A version that needs a new system package or a new background service
needs `sudo bash install.sh` again, run from the new code.

The laptop runs whatever is in your repository, as administrator. Keep the repository private, turn on two-step
sign-in on your GitHub account, and never give the laptop's token more than read access.
