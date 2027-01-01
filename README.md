# Feather OS 3.4.0, for antiX 26

A child's desktop with a game built in, and a parent dashboard you open over Tailscale. It is written in C++; the screens are drawn with Qt (QML). The look follows ChromeOS and Android, with its own icons and pictures. How it all works is in [docs/](docs/README.md).

To move from 3.3.0 or an older 3.x to 3.4.0, run `install.sh` as below once. Progress and settings stay. What changed is in [CHANGES.md](CHANGES.md).

From 3.0.x it also installs ffmpeg for screen recording and puts the compiler on the laptop, so later updates need no `sudo` (see [docs/updates.md](docs/updates.md)). It was built and checked on a test computer, not on antiX.

## New in 3.4

- **Academic rules:** a finished step is Done, and turns gold after two revisions. Anything your child only clicks (a note, the reading, a chapter from the book, offline study) waits for your yes. See [docs/progress.md](docs/progress.md).
- **Study mode** shows only your study apps and My day.
- **Prayer times** start from Dhaka. A laptop whose prayer settings were saved keeps its own town.

## New in 3.3

- **Updates wait for your yes.** Your child can only ask.
- **Power button:** Feather's own menu, and no more xlock pop-up.
- **Maximums** for screen time and games, per day and per week.
- **Public repository** updates with no setup, a new home screen and redesigned puzzles.
- **Your own terminal:** to set up SSH to the laptop, apart from Feather, follow [docs/ssh-from-your-terminal.md](docs/ssh-from-your-terminal.md).

## New in 3.2

- **Prayers:** times for Dhaka (change the town on the dashboard), worked out offline, the popup and the rules. Off until you switch them on under **Prayers** on the dashboard ([docs/yawmi.md](docs/yawmi.md)).
- **My day and Calendar:** habits, routines and to-dos around the prayers, with the Hijri date. A tick pays only after your yes.
- **Screen time:** a day stops at **Most in a day** (4 hours to start), and part of the unused time becomes a pass.
- Two home widget styles, a Claim widget, and a safer check behind the "not allowed" pop-up.

## New in 3.1.0

- **Updates** come from the code in your repository and are compiled on the laptop. Apps update on their own.
- **Game chests, full screen celebrations**, coins that fly to their counters, new badges and colours.
- **Class 9-10 science curriculum**, tutorials and test files; full **Python and Linux** paths with practice.
- **Levels, leagues, seasons, boosts, tokens** and a growth graph for the child and for you.
- **Notes, Code, Arena** and the parent page redone; title bars on every window; right click menu on the shelf.
- **Screenshot and screen recording** with drawing and cutting. You can switch it off under Screen time.
- A new **mouse pointer** and **login screen**.
- **Fixed in 3.0.1:** the plain green screen after a game or at login.

## New in 3.0.0

- **A ChromeOS-style desktop:** a shelf along the bottom, a launcher, quick settings, desktop widgets, window buttons at the top right, a login screen and a screenshot tool.
- **Every app redrawn**, with round app icons.
- **English, Arabic and Typing**, each a separate package, and **Puzzles**, three logic puzzles a day.
- **Curriculum** in place of subjects: curriculum, module, chapter, then topic (optional). You can lock modules and chapters.
- **Rewards** with daily, weekly and monthly quests you can edit, weekly ranks, badges and streaks.
- **Timed goals** with a reward you choose.
- **YouTube classes:** you add a link, your child presses Download.
- **A new parent dashboard**, laid out for a phone and for a computer.
- **Your progress stays:** XP, coins, medals, rules, subjects and the parent password carry over.

The screens are drawn by the processor, not the graphics chip, which is steadier on an older laptop.

## Install

Log in with **your own** account, not the child's. Copy `feather-os-cpp.tar.gz` to your Downloads folder, then:

```
cd ~/Downloads
mkdir -p ~/feather-3.4.0
tar -xzf feather-os-cpp.tar.gz -C ~/feather-3.4.0
cd ~/feather-3.4.0/feather-os-cpp
sudo bash install.sh --check
sudo bash install.sh
sudo reboot
```

- `cd ~/Downloads` moves into your Downloads folder. `~` means your home folder.
- `mkdir` makes a new folder, and `-p` means no complaint if it is already there. A fresh folder keeps files of older versions out.
- `tar` unpacks archives. `-x` extracts, `-z` says it is gzip-compressed, `-f` names the file that follows, and `-C` names the folder to unpack into.
- `cd ~/feather-3.4.0/feather-os-cpp` moves into the Feather folder.
- `sudo` runs a command as administrator. `bash` runs the script that follows.
- `--check` only looks: it refreshes apt's package list, then says whether this computer can take Feather. It installs nothing.
- Without `--check` it installs, including the four app packages.
- `reboot` restarts the computer.

If the check prints **Error** or **WARNING**, stop there and keep the text.

If you already have an earlier version, use the same child name. The installer puts this version in its place. **Use the installer, not Settings > Update, when coming from 3.0.x:** the updater in older versions does not set up the new updater or the screen recorder.

The installer may ask:

1. A name for the child's account.
2. **Allow one library?** antiX blocks every package with "systemd" in its name, and Feather needs `libsystemd0`. It is only a library: your computer still starts with runit. Answer `y`, or nothing is installed.
3. A password for a new child account, and a parent password of 10 characters or more.
4. **Turn automatic login off?** Answer `y`, so the login screen asks for a password.
5. **Turn ConnMan on?** Only if no network service is running. Answer `y` to use Wi-Fi from Feather.

Before it touches any account, the installer checks that the programs run and the screens load on your system. It also installs Tailscale from tailscale.com if it is missing, and, for YouTube classes, `python3-venv`, `quickjs`, `ffmpeg` and yt-dlp (from PyPI, Python's package site).

## Apps and packages

Learning apps and games live in `apps/`, one folder each: `apps/english`, `apps/arabic`, `apps/typing` and `apps/games/puzzles`. Each becomes its own Debian package, installed in `/usr/share/feather-apps`. `install.sh` does this for you, and so does the updater from 3.0.0 on. To build and install them by hand:

```
cd ~/feather-os-cpp
bash apps/build.sh
sudo dpkg -i apps/dist/*.deb
```

- `bash apps/build.sh` builds one `.deb` file for each app into `apps/dist`. It needs no administrator rights. To put them somewhere else, add the folder after it.
- `sudo dpkg -i` installs package files as administrator. `-i` means install, and `apps/dist/*.deb` means every `.deb` in that folder.

To see them, or to remove one:

```
dpkg -l 'feather-app-*'
sudo dpkg -r feather-app-puzzles
```

`-l` lists packages whose name matches, and `-r` removes one. Feather notices within half a minute; the child sees the change after logging in again.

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

## Learning apps

Six apps keep their own level, XP and streak: **Academic** (school curriculum), **Ilm** (deeni curriculum), **Build** (skills, projects, and the built-in Python and Linux paths), **English**, **Arabic** (from the alphabet, right to left) and **Typing** (with speed and accuracy). The English, Arabic and Typing lessons are starter lessons: read them through before your child relies on them.

A day counts for the overall streak when your child studies in any one app. Chores alone do not keep a streak. The streak of each app starts fresh from this version.

## Curriculum, classes and exams

On the dashboard under **Curriculum**, pick the app. A curriculum holds modules, a module holds chapters, and a chapter can hold topics. A class, note, question cards or checklist can sit on a topic or straight on the chapter (**Chapter lessons**). What you made before is kept, inside a module named "Module 1".

- **Locks:** lock a module or chapter, or press **Lock what is next** to lock everything after where your child is. Everything starts unlocked. Progress is kept, and a goal that needs something locked shows a warning.
- **Cards:** something to read, a question with choices, or a question to type the answer to. A finished topic gives 15 XP.
- **Notes and checklists:** a note gives 10 XP once, and a checklist of study away from the computer 5 to 50 XP, both only after you approve it. A checklist that needs no approval pays nothing.
- **Video classes:** upload a video (up to 4 GB), or copy it with `sudo cp class.mp4 /featherOS/academic/videos/` and pick it in the topic. `sudo` runs the command as administrator and `cp` copies the file into that folder. Use `ilm` or `build` for those apps.
- **What counts as watched:** only the parts that really played. A few seconds lost at the ends are allowed.
- **Exams:** set the questions, a time limit and how many tries. You see the score, time and each answer.

## YouTube classes

In a topic, choose **Add a YouTube link**. Your child sees a **Download** button on that class and can fetch only that video; they never type an address. Feather's own service downloads it with yt-dlp, as an account that can do nothing else. **Past class links** keeps the list.

YouTube changes often, so before a download Feather renews yt-dlp if it is more than three days old. YouTube's terms allow downloading only where YouTube or the video's owner permits it. No real YouTube download has been tried yet.

## Rewards, quests and goals

- **Quests:** three daily, three weekly and two monthly ones run at a time, picked from a list you can edit under **Rewards**. Finishing them gives coins and XP.
- **Rank, badges and streaks:** the weekly rank only goes up, badges have endless levels, and a full week earns a streak freeze.
- **Goals:** under **Goals**, choose a percentage, a module or some lessons, a last day, and a reward: coins, XP, screen time, game time or your own words. Feather gives it once. A missed day just ends the goal; nothing is taken away.
- **Time and coins:** **Home** has buttons to add or take away screen time, game time and coins.

## The desktop

There is one home screen. The shelf holds the launcher, the apps and the status area. Press the status area for quick settings: Wi-Fi, Bluetooth, sound, brightness, full screen and power. Press the date for the calendar. Windows have minimize, maximize and close at the top right. **Settings** has the rest. Screen time, bedtime, stopped apps and the other rules stay on your dashboard.

**Screenshots and recording:** press Print Screen or `Super+Shift+S`. Choose photo or video, and the screen, a window or an area. Pictures are saved in Pictures, Screenshots and videos in Videos, Screen recordings; Files shows both. The microphone is off unless switched on, and a recording stops after ten minutes.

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

Under **Home > Monitor** on the dashboard:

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

- **Progress, coins, curriculum, exams and rules:** on the old computer press **Back up now** (Home > Backups), then copy the newest file in `/var/lib/featherOS/backups/` into the same folder on the new one and restore it on the dashboard.
- **Class videos:** copy the `/featherOS` folder.

A backup does **not** hold class videos, the child's own files, the monitor history, the update key and token (run `sudo feather-update setup` again), Tailscale (run `sudo tailscale up`), or passwords and accounts. Feather finds the screen size, battery, backlight, sound and network at each start, so nothing is tied to one model.

## Plan

**Settings > Advanced > Plan** lists what may come later. Edit `/usr/share/feather/data/plan.json` to change it.

## The parent dashboard

Six pages: **Home** (screen time, game time, coins, streaks, what waits for you, lock, message, monitor, games, updates, backups), **Curriculum**, **Goals**, **Rewards**, **Progress** and **Rules**. On a computer they are in a sidebar; on a phone, along the bottom. It follows the light or dark setting of your device; the button at the top of Home changes that and your password.

## Screen time and how it is counted

The root service counts, not the desktop. It watches every process of the child's account, so a program started from the terminal, a file or a script is counted the same as one started from the shelf. Sleep is not counted.

- A lock or break freezes every other program of the child until it ends.
- A program the child copied, downloaded or built is stopped (**Rules > Only installed programs**, on by default).
- A game opens only from **Games**, so its time is counted.
- If the Feather bars are gone or frozen for a minute, the session ends.
- Warnings appear above any window 5 minutes and 1 minute before the lock.
- **Screen time > Most in a day** on the dashboard (4 hours to start) is the most a day can hold with passes and rewards. Adding time past it by hand asks first and lasts that day.
- 80% of the normal time left unused becomes a screen time pass. Change the percent under **Feather > Rules > Tokens**.
- **Home > Everything opened today** lists each app and when it was opened.

## Games

Install and allow games under **Home > Games**, or install them yourself with `sudo apt-get install NAME` (`sudo` runs it as administrator, `apt-get install` installs the package `NAME`). Mark each one Puzzle or Action; an unmarked game does not run.

- A **puzzle** game opens in a window.
- An **action** game closes Feather to free memory, warns two minutes before the time ends, then closes the game and brings Feather back. `Super+Esc` ends a game early.
- Game time is bought with coins, given by you, or a free amount a day (**Rules > Free game time**). It only runs down while a game is open.

## Updates from your GitHub repository

You push code to your repository and raise a version number. The laptop looks once a day, downloads the code and waits for your yes on the dashboard. Then it compiles what changed in the background and switches over when nothing is open. A public repository needs no setup on the laptop. If the new version does not build, fails its test or does not start, the old one stays. Setting it up, compiling on your Arch computer and every command are in [docs/updates.md](docs/updates.md).

## Backups

Progress, coins, curriculum, exams and rules are saved every day and before each update (14 daily ones are kept). Restore one under **Home > Backups**. Class videos, the child's own files and the monitor history are not in them.

## Keys

`Super+Space` launcher, `Super+L` lock, `Super+F` full screen, `Super+Enter` terminal, Print Screen or `Super+Shift+S` screenshot, `Super+Shift+E` log out. `Super` is the Windows key.

To remove Feather: `sudo bash uninstall.sh`. It also removes the app packages and the YouTube downloader. Add `--purge` to also delete XP, coins, the monitor history and the parent password. Lesson files in `/featherOS` stay.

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

- **Rules:** the old and new rules services played the same long game and gave the same answer at all 237 steps. Separate tests cover streaks, quests, goals, locks and 120 days of puzzles.
- **Screens:** the desktop, apps and dashboard at computer and phone sizes.
- **YouTube:** the whole path from link to downloaded class, with a stand-in downloader.
- **Installer:** run on a copy of the antiX 26 image, where it installed Feather and the four app packages, then removed them. The web engine there was a stand-in, so the Browser was left out of that check, and the YouTube downloader could not be set up there.

**Not tested:** your computer and its graphics chip, the new login screen there, a real YouTube download, real package downloads on antiX, the Browser on antiX, real volume and brightness keys, Wi-Fi, Bluetooth, sleep, and updating from a real GitHub release.
