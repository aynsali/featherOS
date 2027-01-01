# The rules and how they are decided

All of them are applied by `featherd`, about every two seconds.

## Screen time

- Time is counted while someone is logged in, the screen is not locked and no break is running. Sleep is not counted.
- The day's limit is the school day or weekend limit plus anything added today.
- **Most in a day** (dashboard, Screen time; four hours to start, at most 24) is where a day stops. Screen time
  passes, goal rewards and added time fill up to it. A pass that only partly fits is used in part and the rest is
  kept; a goal's minutes that do not fit are paid on a later day. It is never less than a normal day. A parent can
  add time past it, after being asked, for that day only. Lowering it counts at once, with five minutes' warning if
  it would otherwise end the day straight away.
- **Four maximums** (dashboard, Screen time, "Never more than"): screen time in a day (the one above) and in a
  week, games in a day (an hour to start) and in a week. The two weekly ones are off until set. The lowest one
  wins, and game time also counts as screen time, so a game ends when screen time does. The games maximum covers
  all game time: free play, passes, saved game time and rewards, in puzzles and action games alike. No pass, saved
  time, prize or gift goes past a maximum; what does not fit stays on the pass, and the pass says how much fits
  today or this week. A parent can add time past a maximum only after being asked, for that day or that week.
- **A week starts on Monday.** What was used since then is kept in the saved progress, so a restart, a restored
  backup or a clock set back gives none of it back. When the week is used up, the lock or the game's end says so.
  Saved time counts only what the week still had room for.
- At the end of each day, 80 percent of the normal time left unused goes onto one "Saved time" pass (under five
  minutes gives none; a day the parent locked gives none). Each day's minutes keep their own 30 days, and the oldest
  are used first. The percent is a token setting; 0 switches it off.
- A pass can be used a part at a time. Minutes taken from a pass and not used by the end of the day go back onto it,
  in full; the day's own time and added time count as used first.
- The computer locks when the limit is reached, during bedtime, or when a parent locks it. Warnings come at five
  minutes and one minute. While locked or on a break, programs are paused and text consoles are closed.
- The order that decides a lock: parent's lock, then a parent's temporary unlock, then bedtime, then the limit.

## Which programs may run

A running program is matched to an app. It is closed if that app is switched off, blocked, or not a study app during
study mode. A program that belongs to no allowed app is closed if it has a window or is a console app. The desktop's
own parts are never closed, nor are the class player, the audio player, the document reader and the screen recorder
when the desktop itself started them. The child is told which program was closed and why, and the parent's activity
log records it.

## Blocks

A parent can block one app or a group (study, build, play, tool), for some minutes or until lifted, with a reason.
The child sees what is blocked, since when and why, on the Parent app.

## Downloads

Anything that arrives in Downloads, from a USB drive or through a downloader is closed to the child until the parent
says yes. The yes is remembered against the file's contents, so changing or replacing it asks again. A parent may
allow a whole file type. What the child makes (notes, programs, screenshots, recordings) is not held.

## The power button and other screen locks

A short press opens Feather's menu: Lock, Sleep, Restart, Shut down. On the lock screen there is no Lock. It is
caught both as a key and from acpid, whose rules for the power button are taken over by `feather-button` only
while the child's desktop is in front; for your own account, the login screen and a text console, antiX's own
handler runs as before. In a game, the press closes the game first. Holding the button still forces the
computer off. `uninstall.sh` gives antiX's rules back.

If a program starts `xlock` in the child's session, it is closed, Feather's lock screen comes up without a
pop-up, and your log says what started it.

## Study mode

Started by the parent or on a weekly plan, with a warning first. Only the study apps on your list and My day open:
by default the six learning apps, Qur'an and Notes. The home screen becomes the next lesson and those apps.

- **Waits:** Settings, the home screen widgets, the Feather app and its Market, games and tokens, capture, Calendar,
  and every notice that is not from you, about prayer, about study mode or a reward. Waiting notices show, unread,
  when study mode ends.
- **Stays:** volume and brightness, Lock and Shut down, prayer pop-ups, the study mode line, and every reward for a
  lesson: XP, coins, streak, quests, chests, levels and badges.

## Games

Puzzle games run inside the desktop. Action games close the desktop to free memory; a small watcher counts the game
time, warns two minutes before the end, closes the game and brings the desktop back. Game time comes from the
parent's free minutes and tokens.

## Limits of these rules

- They rely on the child not having the root or parent password, and not being able to start the laptop from a USB
  stick. Set a BIOS password and disable USB boot.
- A parent screenshot is taken only on a press, and the child is told each time. Nothing watches the screen or keys.
