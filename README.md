# Feather OS, C++ version, for antiX 26

The same desktop, game and parent dashboard as the first version, rewritten in C++. The screens are drawn with Qt (QML), so no browser engine runs for the desktop. Your first version is not changed.

## What is different

- **Memory:** about 185 MB for the child's desktop in testing (270 MB for the first version on an earlier test computer), plus about 6 MB for the rules service and the activity recorder together. Your computer will show other numbers.
- **The Browser app** is the one part that still uses a web engine (WebKit), because it shows web pages. It takes memory only while it is open.
- **Ready-made programs** are in `bin/`, so your computer does not have to compile anything.
- **Your progress stays:** XP, coins, medals, rules and the parent password carry over from the first version.
- **New since:** a white theme, a Screen Time app, Settings, red, yellow and green window buttons, three learn apps, games, updates and backups, a Files app, and on your dashboard the network, performance and file monitors.
- **Python** is still installed, because the child writes Python in the lessons and code studio.

## Install

Log in with **your own** account, not the child's. Copy `feather-os-cpp.tar.gz` to your Downloads folder, then:

```
cd ~/Downloads
tar -xzf feather-os-cpp.tar.gz -C ~
cd ~/feather-os-cpp
sudo bash install.sh --check
sudo bash install.sh
```

- `cd ~/Downloads` moves into your Downloads folder. `~` means your home folder.
- `tar` unpacks archives. `-x` extracts, `-z` says it is gzip-compressed, `-f` names the file that follows, and `-C ~` unpacks into your home folder.
- `cd ~/feather-os-cpp` moves into the Feather folder.
- `sudo` runs a command as administrator. `bash` runs the script that follows.
- `--check` only looks: it refreshes apt's package list, then says whether this computer can take Feather. It installs nothing.
- Without `--check` it installs.

If the check prints **Error** or **WARNING**, stop there and keep the text.

If you already installed the first version, or an earlier C++ version, use the same child name. The installer puts this version in its place. Progress and class videos move to their new folders by themselves (see **Where things are kept**).

The installer may ask:

1. A name for the child's account.
2. **Allow one library?** antiX blocks every package with "systemd" in its name, and Feather needs `libsystemd0`. It is only a library: your computer still starts with runit. Answer `y`, or nothing is installed.
3. A password for a new child account, and a parent password of 10 characters or more.
4. **Turn automatic login off?** and **Leave the name box empty?** Answer `y` to both.

Before it touches any account, the installer checks that every program runs and every screen loads on your system.

## Connect Tailscale (skip if you did it for the first version)

```
sudo tailscale up
tailscale ip -4
sudo reboot
```

- `tailscale up` connects this computer to your tailnet. It prints a web link. Open it and sign in.
- `tailscale ip -4` prints this computer's Tailscale address. `-4` asks for the short IPv4 one.
- `reboot` restarts the computer.

In the Tailscale admin console, open **Machines**, open the menu beside this computer and choose **Disable key expiry**. On your phone, with Tailscale on, open `http://100.x.y.z:8787` with the address you wrote down.

If you already had Tailscale, only `sudo reboot` is needed.

## Putting it on GitHub (optional)

The same way as the first version, as a second **private** repository. On your normal computer, in the folder that holds `feather-os-cpp.tar.gz`:

```
tar -xzf feather-os-cpp.tar.gz
cd feather-os-cpp
git init -b main
git add .
git commit -m "Feather OS in C++"
gh repo create feather-os-cpp --private --source=. --push
```

- `tar -xzf` unpacks the archive: `-x` extracts, `-z` un-gzips, `-f` names the file.
- `cd feather-os-cpp` moves into the folder.
- `git init -b main` makes it a Git repository, with a branch named `main` (`-b`).
- `git add .` stages every file in this folder (`.`).
- `git commit -m` saves them as one snapshot with that message.
- `gh repo create` makes the repository: `--private` hides it from others, `--source=.` uses this folder and `--push` uploads it.

## Going back to the first version

```
cd ~/feather-os
sudo bash install.sh
sudo reboot
```

`cd ~/feather-os` moves into the first version's folder, and `bash install.sh` puts it back. XP, coins and the password stay.

## Compiling it yourself (optional)

```
sudo bash install.sh --build
```

`--build` installs a compiler and the Qt development files, then compiles on your computer instead of using `bin/`. On a hard disk this takes several minutes and several hundred megabytes of downloads. Use it only if the installer says a ready-made program cannot run.

## Academic, Ilm and Build

Learning is three apps: **Academic** (school subjects), **Ilm** (deeni subjects) and **Build** (skills, projects, and the built-in Python and Linux paths). Each has its own look, level and XP. You fill them on the parent dashboard under **Study**: pick the app, then Subjects, Practice, Exams or Progress.

- **Notes and checklists:** a topic can hold a note to read (10 XP once) and checklists of study done away from the computer (5 to 50 XP). A checklist pays only after you approve it; your child cannot approve it.

## Subjects, classes and exams

- **Subjects:** name one inside the app it belongs to. Add chapters to it, then topics to a chapter. A topic holds cards: something to read, a question with choices, or a question to type the answer to. A finished topic gives 15 XP, like the built-in lessons.
- **Classes:** a topic can have a video. Upload it from the dashboard (up to 4 GB), or copy it to the computer with `sudo cp class.mp4 /featherOS/academic/videos/` and pick it in the topic. `sudo` runs the command as administrator and `cp` copies the file into that folder. Use `ilm` or `build` in place of `academic` for those apps.
- **What counts as watched:** only the parts that really played. Skipping ahead, pausing or leaving the window open does not count. A few seconds lost at the ends are allowed (5% of a long video). The dashboard shows how much was watched and how long the player was open.
- **Exams:** write the questions, then set a time limit and how many tries. The child sees no right or wrong until the end. You see the score, the time taken and each answer. A first try gives up to 30 XP, and 2 silver coins at 80% or more.

## The home screen and Settings

The home screen scrolls. The first view has the lesson path as a constellation, today's rings, screen time, now playing and the week. Below are quests, all the apps, today's screen time with the apps used and the last 7 days, and the progress in each subject. The **Settings** app holds Wi-Fi, Bluetooth, sound, display, wallpaper, full screen and power. Screen time, bedtime, stopped apps and the other rules stay on your dashboard, behind your password.

## Wi-Fi

Feather uses the network service your computer already runs: ConnMan (antiX's own) or NetworkManager. If neither
is running, the Wi-Fi panel and your dashboard say so. Just after the computer starts, Feather asks ConnMan to
start once more if antiX gave up on it.

If Wi-Fi is missing, look at it from your own account:

```
sudo sv status /etc/service/connman      # runit: "run:" means it is running, "down:" means it is not
sudo sv up /etc/service/connman          # start it
connmanctl technologies                  # lists wifi when ConnMan is running
sudo tail -n 20 /var/log/runit/connman/current    # why it stopped
```

- `sudo` runs the command as administrator.
- `sv` is runit's tool for services: `status` shows one, `up` starts it and keeps it running.
- `connmanctl technologies` asks ConnMan which kinds of network it can use.
- `tail -n 20` shows the last 20 lines of a file.

If you started the computer with SysVinit instead, use `sudo /etc/init.d/connman status` and
`sudo /etc/init.d/connman start`.

## Files

**Files** is the child's file manager: Documents, Pictures, Music, Videos, Downloads, all their files, USB drives and a Bin. Deleting puts a file in the Bin, and **Put it back** restores it. Pictures and text open inside Files; video, sound and PDF open in players that cannot browse elsewhere. Files shows nothing outside the child's own folders and plugged-in drives. Other programs (a terminal, LibreOffice) can still read whatever Linux permissions allow, for example another account's home folder. To close yours:

```
sudo chmod 750 /home/NAME
```

- `sudo` runs it as administrator. `chmod` changes permissions. `750` means you can do everything, your group can look, and everyone else gets nothing. Put your own account name in place of `NAME`.

## Volume and brightness keys

The keyboard's volume up, down and mute keys and brightness up and down keys work, also in full screen, on the lock screen and during a game. A level bar shows for a moment (not during an action game). Brightness never goes below a tenth. A desktop computer with a separate monitor has no software brightness, so those keys do nothing there. If one press moves brightness two steps, add the kernel option `video.brightness_switch_enabled=0` in GRUB. A game that grabs the whole keyboard may stop the keys.

## Seeing what your child does

Under **Now > Monitor** on the dashboard:

- **Network activity:** which program or game contacted which site, when, and how much data, including through VPNs. Alerts for VPNs, proxies, Tor, encrypted name lookups, another DNS server, network tunnels and programs the child copied. You can save the log as a spreadsheet.
- **Performance and programs:** processor, memory, disk and running programs now, and every program that ran, for how long, by day and time.
- **Files:** every file the child created, opened, renamed, moved, copied or deleted, also on USB drives, and you can look at their files.

It records from the system itself, so it does not matter which launcher or program was used. History is kept **30 days**, at most 150 MB. The child cannot read or stop it; if it stops it is started again and the dashboard says so.

**What it cannot see:** what is inside encrypted pages and messages (only the site's name); what a website does for the child on its own servers (a web proxy shows only as that website); other phones and computers; anything done after starting this computer from another disk; someone with your administrator password. Hidden tunnels inside name lookups are only caught when there are hundreds of them. A connection that closes at once may show as "Not known". In Files, hidden settings folders, programs' temporary files and reading inside an already open file are not logged.

## Where things are kept

- `/featherOS` holds lesson files: `academic`, `ilm` and `build`, each with `videos` and `audio` (audio is only a folder for later; Feather plays no audio lessons). Only the administrator can change them.
- `/var/lib/featherOS` holds progress, rules, backups and the monitor history, readable by the administrator only.
- Older versions used `/var/lib/feather` and `/var/lib/feather-classes`. The first start moves both. A link is left at `/var/lib/feather`, and going back a version gives the older one your classes again.

To use another lesson folder, write its path in `/etc/feather/content-dir` and restart the computer.

### Putting another disk or partition on /featherOS (optional)

The installer never formats or mounts anything. You can put a separate partition there, for the whole folder or for one app (`/featherOS/ilm`).

**Formatting erases everything on that partition.** Check the name three times.

1. Find the partition:

```
lsblk -f
```

`lsblk` lists disks and partitions; `-f` adds the filesystem, label and where each is mounted. Say it is `/dev/sda6`.

2. Format it (skip if it is already `ext4` and you want to keep what is on it):

```
sudo mkfs.ext4 -L featherOS /dev/sda6
```

`sudo` runs it as administrator, `mkfs.ext4` makes an empty ext4 filesystem (erasing the partition) and `-L featherOS` gives it that label. Do not use NTFS or FAT here: they cannot protect the files from the child.

3. Copy the lessons already on the computer onto it:

```
sudo mount /dev/sda6 /mnt
sudo cp -a /featherOS/. /mnt/
sudo umount /mnt
```

`mount` attaches the partition to the folder `/mnt`. `cp -a` copies everything (`/.` means the folder's contents, hidden ones too) and keeps owners, permissions and dates. `umount` detaches it.

4. Mount it at every start. Find its ID:

```
sudo blkid /dev/sda6
```

`blkid` prints the partition's UUID, a name that does not change. Then open the mount list with `sudo nano /etc/fstab` (`nano` is a text editor) and add one line with your UUID:

```
UUID=1234-your-uuid  /featherOS  ext4  defaults,nofail  0  2
```

The six parts are: which partition, where it goes, the filesystem, the options (`defaults` is the usual set; `nofail` lets the computer start even if the disk is missing), `0` for no old-style backup, and `2` to check it after the main disk. Save with Ctrl+O, Enter, then Ctrl+X.

5. Try it without restarting:

```
sudo mount -a
findmnt /featherOS
```

`mount -a` mounts everything listed in `fstab`, and `findmnt` shows what is on `/featherOS`.

If a listed disk is missing at a later start, Feather writes nothing in its place: the dashboard says **Lesson disk not connected**, uploads are refused and lessons come back when the disk does.

## Moving to a new computer

Install Feather there the same way. Then copy from the old computer:

- **Progress, coins, subjects, exams and rules:** on the old computer press **Back up now** (Now > Backups), then copy the newest file in `/var/lib/featherOS/backups/` into the same folder on the new one and restore it on the dashboard.
- **Class videos:** copy the `/featherOS` folder.

A backup does **not** hold class videos, the child's own files, the monitor history, the update key and token (run `sudo feather-update setup` again), Tailscale (run `sudo tailscale up`), or passwords and accounts. Feather finds the screen size, battery, backlight, sound and network at each start, so nothing is tied to one model.

## Plan

**Settings > Advanced > Plan** lists what may come later (WhatsApp, Viber, separate packages, an own app list, separate-monitor brightness, a locked Firefox). Edit `/usr/share/feather/data/plan.json` to change it.

## The parent dashboard

It is laid out like a phone app, with five tabs: **Now** (screen time, what is waiting for you, lock, message, monitor, games, updates, backups), **Rules**, **Study**, **Rewards** and **Progress**. It follows your phone's light or dark setting; the button at the top of Now changes that and your password.

## Screen time and how it is counted

The root service counts, not the desktop. It watches every process of the child's account, so a program started from the terminal, a file or a script is counted the same as one started from the dock. Sleep is not counted.

- A lock or break freezes every other program of the child until it ends.
- A program the child copied, downloaded or built is stopped (**Rules > Only installed programs**, on by default).
- A game opens only from **Games**, so its time is counted.
- If the Feather bars are gone or frozen for a minute, the session ends.
- Warnings appear above any window 5 minutes and 1 minute before the lock.
- **Now > Everything opened today** lists each app and when it was opened.

## Games

Install and allow games under **Now > Games**, or install them yourself with `sudo apt-get install NAME` (`sudo` runs it as administrator, `apt-get install` installs the package `NAME`). Mark each one Puzzle or Action; an unmarked game does not run.

- A **puzzle** game opens in a window.
- An **action** game closes Feather to free memory, warns two minutes before the time ends, then closes the game and brings Feather back. `Super+Esc` ends a game early.
- Game time is bought with coins, given by you, or a free amount a day (**Rules > Free game time**). It only runs down while a game is open.

## Updates from your private GitHub repository

The computer looks once a day, downloads a newer release and waits. Your child installs it with **Settings > Update**; you can do it, stop the child from doing it, turn on installing by itself, or go back a version, under **Now > Software Update**. A release is installed only if it is signed with your key, and if the new version does not start, the old one comes back.

**Once, on your own computer:**

```
ssh-keygen -t ed25519 -f ~/.ssh/feather_release -C feather-release
cat ~/.ssh/feather_release.pub
```

- `ssh-keygen` makes a key pair. `-t ed25519` picks the key type, `-f` names the file, `-C` adds a label. Give it a passphrase when asked.
- `cat` prints the public half: one line starting `ssh-ed25519`. The other file is the private half; keep it to yourself.

Then on github.com make a **fine-grained token** (Settings > Developer settings): only this repository, permission **Contents: Read-only**.

**Once, on the child's computer:**

```
sudo feather-update setup
```

It asks for the repository as `owner/name`, the token (hidden while you paste) and the public key line. They stay in `/etc/feather`, readable by the administrator only for the token.

**For each new version, on your own computer**, inside your copy of the repository (needs `gh`, signed in with `gh auth login`):

```
bash tools/publish.sh 2.3.0 "What changed"
```

It builds the programs (this needs Linux with the same Qt development files as `--build`), packs the folder, signs it and makes the GitHub release `v2.3.0`. If you changed nothing under `src/`, or are on a Mac or Windows, put `AS_IS=1` in front to publish the programs already in `bin/`. Without `gh`, it prints which two files to attach on github.com.

Other commands on the child's computer: `sudo feather-update check`, `install`, `rollback` or `status`. An update changes Feather only. One that needs new system packages or services is refused, and you run `sudo bash install.sh` for it.

## Backups

Progress, coins, subjects, exams and rules are saved every day and before each update (14 daily ones are kept). Restore one under **Now > Backups**. Class videos, the child's own files and the monitor history are not in them.

## The frame

A thin border runs along the top, left and bottom, with the bar on the right, all in one piece. The dock rises out of the bottom edge and the island hangs from the top one. Pop-ups and search grow out of the border, joined by curves. The bar shows a struck-through Wi-Fi mark when no Wi-Fi is joined. Rest the pointer on the left edge and the volume and brightness sliders come out of the border.

**The island** has four tabs: Today, Notifications, Music (songs in the Music folder) and Laptop (processor, memory, storage and battery).

**Windows.** Feather's own apps and the Browser have their own title bar with round red, yellow and green buttons. The green button, a double press on the title bar, or `Super+Up` fills the screen: the window goes under the island, the dock and the three borders go away, the island shows the app's name, and the dock comes back while the pointer is at the bottom edge. Terminal, video classes and games still use the window manager's title bar, whose buttons can only be drawn with hard edges.

**Full screen** is a switch in the display pop-up and in Settings (or `Super+F`): the border goes, the four corners stay round, the bar and the island stay, and the dock waits at the bottom edge until the pointer touches it.

## What moves

Pop-ups grow out of the right bar and glide from one icon to the next. The dock grows into the search panel. App windows fade in and out, the workspace marker stretches to the next one, the island grows out of the top edge, and the home cards rise in after a break or lock. Lessons, arena and reward pages slide in.

If it feels slow on your computer, the window fade is the first thing to turn off: set `fading = false;` in `/usr/share/feather/config/picom.conf`, then log out and in.

## Using it

The shortcuts work as in the first version: `Super+Space` search, `Super+L` take a break, `Super+F` full screen, `Super+Enter` terminal, `Super+1` to `Super+4` workspaces, `Super+Shift+E` log out. Lesson rules and prices are the same.

To remove Feather: `sudo bash uninstall.sh`. Add `--purge` to also delete XP, coins, the monitor history and the parent password. Lesson files in `/featherOS` stay.

## If something is wrong

The child gets the normal antiX desktop or a blank screen: log in with your own account, then run

```
cd ~/feather-os-cpp
sudo bash install.sh --check
sudo cat /home/NAME/.cache/feather.log
```

`NAME` is the child's account name. `cat` prints the file.

## Limits you should know

- The same as before: set a BIOS password, turn off starting from USB and set a GRUB password. A determined teenager with physical access may still get past Feather.
- Videos take room on the disk. Removing a topic or its class deletes its video.

**Ways round that are still open:**

- Scripts and pages run by an installed program are not stopped: a game written in Python or Java, or a web page. It counts as screen time but not as game time.
- A game whose real program is started directly, skipping its launcher, may not be recognised as a game. It still counts as screen time.
- Programs the child writes, or terminal commands, can still reach the internet. Add `roxterm`, `urxvt` and `xterm` to the stopped apps to close the terminal.
- Setting the clock forward in the BIOS gives a new day. Setting it back does not. Use a BIOS password.
- Pulling the plug can lose a few seconds of counting.
- Time per app follows the window in front and is checked every two seconds. The total does not depend on it.

## What was tested

All on a test computer in the cloud, not on yours.

- **Code check:** the whole code was read for bugs and built with extra warnings and memory checkers. Fixed, among others: deeply nested requests or a flood of connections could stop the rules service or the dashboard; the effects program was never detected, which cost processor time all day; a clock set back paused saving; spare log files could grow without limit.
- **Game rules:** the old and new rules services played the same long game and gave the same answer at all 237 steps.
- **Upgrade:** progress and classes from the old folders were moved, also from another disk; uploads, a missing lesson disk and the child's permissions behaved as described above.
- **Monitor:** stand-in websites, proxy, VPN, custom DNS and tunnel were all flagged; the child's account could neither stop nor read it. Cost measured: about 0.02% of a processor core when quiet, 0.4 seconds of processor time for 280 MB of small packets, 2 to 3 MB of memory.
- **Load while idle:** the desktop used about 0.3% of a processor core, with or without the effects program. Files open added about 5 MB, the Plan page about 2 MB.
- **Screens:** every screen in dark and white, at 1024x600, 1366x768 and 1920x1080, and the dashboard at phone and computer widths.
- **Keys:** with a stand-in sound server and backlight, not real keys.
- **antiX 26:** this version installed on a copy of the official full image and started its services there, moved old progress, made `/featherOS`, and the recorder ran. The fonts, the effects program, the window manager, the web engine and Qt's screen files were stand-ins, so the Browser was not tried.
- **Updates and games:** tested earlier against a stand-in GitHub and two stand-in games, never against github.com or a real game.

**Not tested:** your computer and its graphics chip (so how smooth motion feels is unknown), real volume and brightness keys, real package downloads on antiX (including `mpv`, `mupdf` and `fonts-beng`), playing a video, the Browser on antiX, `--build` on antiX, installing over the first version, removing this version, a real Tailscale connection, Wi-Fi, Bluetooth, sleep, a real second disk on `/featherOS`, and installing a game with apt from the dashboard.
