# Audit of Feather OS 3.1.0

Started 2027-01-01. Paused the same day: first for Yawmi, then to ship 3.1.1 with the faults found on the laptop. Severity: high means a child can get round a
rule or work is lost or a feature does not work; medium is a fault seen in ordinary use; low is rare or small.

## Fixed

| # | Severity | Fault | Fix | Check |
| - | -------- | ----- | --- | ----- |
| 1 | High | Any program run by the child (a Python script in Code, or the terminal) could ask the rules service for XP and coins, claim rewards and answer tests. | Only the Feather desktop may ask for anything beyond reading the state. A desktop with a debugger attached or extra libraries loaded is not believed. | tests/limits.py |
| 2 | Medium | Copying a large file from a USB stick stopped time limits and the dashboard until it finished. | The copy runs outside the shared lock. One copy at a time. | tests/limits.py |
| 3 | High | Files could not open a USB stick or copy from it ("Unknown request."), and a game package could not report a finished item. | The desktop now passes these requests on. | tests/wiring.py |
| 13 | High | Dashboard: "New goal" opened the season goal sheet, so a parent could not make a timed goal. | The two sheets have different names, and a check stops a name being used twice. | tests/wiring.py |
| 14 | High | Feather app stayed black once a learning app had been opened: two screen files were both called Ring.qml. | Own names for every screen file, and a check for it. | tests/wiring.py, installer self-test in both orders |
| 15 | Medium | Only the arrow was Feather's pointer on the laptop: its newer Qt reads the theme from elsewhere. | The theme is named in the screen's settings too, and more shape names are covered. | read on Qt 6.8 |
| 16 | Medium | The notification panel kept its height after clearing. | Its height follows what is in it. | measured with 0, 1, 3 and 30 |
| 17 | Medium | "Carry on": the button covered the last line. | Button under the words; the card grows. | overlap check |
| 18 | Medium | History showed coins without numbers on the laptop's Qt. | Renamed the clashing part. | drawn on Qt 6.8 |
| 19 | Medium | A screen that failed to load left an empty window. | A message with "Try again", and a line for the parent. | broken on purpose |

## Found, not yet fixed

| # | Severity | Fault |
| - | -------- | ----- |
| 4 | Medium | A damaged state file starts a new, empty one instead of the newest backup. |
| 5 | Medium | After the clock has been far ahead and is corrected, the day does not start again until that date. |
| 6 | Low | A parent's upload close to 100 KB can fail without saying why. |
| 7 | Medium | Code: running a program that uses input() with the box empty shows a raw EOFError. |
| 8 | Low | "Run with:" does not put quotes round values that hold spaces. |
| 9 | Medium | Badges page leaves the right quarter of the window empty. |
| 10 | Medium | Reward cards (chest opening, gifts, tokens) use a bright outline and a line icon in a flat circle, which the parent does not like. |
| 11 | Low | Notes is a very strong purple with a large empty area. |
| 12 | Low | Build: check the progress bar colour and that a code result does not push the question off the screen. |

## Still to look at

The rest of the desktop program, the study and quest operations, the dashboard pages, the installer and
updater again after Yawmi, and every screen in dark and light at 1366x768 and 1920x1080.
