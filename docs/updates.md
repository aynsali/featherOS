# Updates: how they work and how you manage them

## In short

You push code to a GitHub repository and raise a version number. The child's laptop looks once a day and downloads
the code. Then it **waits for your yes**: tap Install on the dashboard. It compiles what changed, tests it and
switches over. With a **public** repository there is nothing to set up on the laptop: no account, no key, no
`sudo`. The old version keeps working until the new one is ready.

## One time only

### 1. Put the repository's address in the code

Open `config/update.json` and write the address between the quotes after `"repo"`, as `owner/name`:

```
{"repo": "your-name/feather-os", "branch": "", "signed": false}
```

- `repo` is the part of the repository's address after `github.com/`.
- `branch` is the branch to follow. Empty means the main one.
- `signed`: with `true`, the laptop takes only commits that GitHub marks Verified. Leave `false` unless you sign yours.

The installer copies this address to the laptop. An address already set on the laptop is never replaced.

### 2. Make the repository and send the code

On github.com, create a new repository. Choose **Public**, and do not add a README or any other file to it.
Then on your own computer, in the `feather-os-cpp` folder:

```
git init -b main
git add -A
git commit -m "Feather OS"
git remote add origin https://github.com/your-name/feather-os.git
git push -u origin main
```

- `git init -b main` makes this folder a repository. `-b main` names its branch `main`.
- `git add -A` marks every file to be saved. `-A` means all: new, changed and removed.
- `git commit -m "Feather OS"` saves them. `-m` gives the message, in quotes.
- `git remote add origin ...` tells git where the repository is, and calls that place `origin`.
- `git push -u origin main` sends the branch `main` to `origin`. `-u` remembers this, so later `git push` is enough.

A public repository can be read by anyone. Never add a password, a key, a token or anything about your family.

### 3. Install on the laptop

From your own account on the laptop, with the archive in `~/Downloads`:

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

After that the laptop checks and installs updates by itself. If you installed before writing the address, add it
on the dashboard: **Home > Software Update > Repository**. It asks for your parent password.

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
git commit -m "3.3.0: what changed"
git push
```

- `git add -A` marks every change to be saved.
- `git commit -m "..."` saves them with the message after `-m`.
- `git push` sends them to GitHub.

## A private repository instead

The laptop then needs a key that can only read that one repository. On github.com: Settings > Developer settings
> Fine-grained tokens > Generate new token. Choose **only that repository**, and under Repository permissions set
**Contents: Read-only**. Nothing else. Then on the laptop:

```
sudo feather-update setup
```

- `sudo` runs it as administrator, which it needs to store the key.
- `setup` asks for the repository as `owner/name`, the branch (press Enter for the main one) and the token,
  which is not shown while you paste it. For a public repository, press Enter at the token.

The token is stored in `/etc/feather/update-token`, readable by the administrator only. Tokens expire. When the
dashboard says GitHub did not accept the token, make a new one and run `setup` again.

## Compiling on your Arch computer (optional)

The laptop can compile for itself, but its i3 and hard disk make a full build slow. You can compile on your
Arch computer instead, and the laptop installs your programs.

Arch's own compiler and libraries are newer than antiX's, so a program built directly on Arch will not start on
the laptop. `tools/build-debian.sh` builds inside a Debian 13 container, the system antiX 26 is made from.

```
sudo pacman -S podman
bash tools/build-debian.sh
git add -A
git commit -m "3.3.0 with programs"
git push
```

- `sudo pacman -S podman` installs podman, which runs containers. `-S` means install from the repositories.
- `bash tools/build-debian.sh` downloads a Debian 13 image, compiles inside it, puts the five programs in
  `bin/` and writes `bin/SOURCES.sha256`, a fingerprint of the source they came from. The first run downloads a
  few hundred megabytes.
- The three `git` lines save and send everything, with the programs, as above.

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

GitHub limits how often a computer without a key may ask (60 times an hour for one internet address). Feather
asks far less than that. If the limit is used up anyway, by this or another computer in the house, the dashboard
says "GitHub is busy, trying again later", which is not a fault.

## When a check fails

| The dashboard says | What to do |
| --- | --- |
| No address for updates yet | Add it under Software Update > Repository |
| Could not reach GitHub. Is the computer online? | Connect the laptop to the internet |
| GitHub shows no public repository at that address | Check the spelling. A private repository needs a token (above). GitHub answers the same for both |
| No such repository, or the token cannot see it | Check the spelling, and that the token is for this repository |
| GitHub did not accept the token | Make a new token and run `setup` again |
| That branch is not in the repository | Leave the branch empty, or correct it |
| The repository is empty | Push the code (step 2) |
| GitHub is busy, trying again later | Nothing |

## Managing updates

On the dashboard: **Home > Software Update**.

- **Check for an update** looks now.
- A new version shows on **Home** and under **Approvals** with what is new. **Install** installs it (it still
  waits for a quiet moment before switching over). **Not this one** leaves that version out; **Update now** here
  still installs it, and the next version asks again.
- The child's Update page says that it waits for you, with an **Ask my parent** button.
- **Install by itself** is off. Turn it on to let updates install without asking you.
- **Child can update** is off. Turned on, it shows the button in the child's Settings. The child can only start the version that
  the repository holds, never choose or change it.
- **Repository** shows where updates come from, and changes it after your parent password. Each change is logged.
- **Go back to version ...** returns to the one before. The one you left is not installed again by itself.

On the laptop, from your own account:

```
sudo feather-update status
sudo feather-update check
sudo feather-update install
sudo feather-update rollback
```

- `sudo` runs each as administrator.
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

The laptop runs whatever is in the repository, as administrator. So turn on two-step sign-in on your GitHub
account, give nobody else the right to push, and read anything another person offers before you merge it. A
laptop with a token needs only read access.
