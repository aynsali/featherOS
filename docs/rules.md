# The rules and how they are decided

All of them are applied by `featherd`, about every two seconds.

## Screen time

- Time is counted while someone is logged in, the screen is not locked and no break is running. Sleep is not counted.
- The day's limit is the school day or weekend limit plus anything added today.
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

## Study mode

Started by the parent or on a weekly plan. Only the study apps open: by default the six learning apps, Qur'an and
Notes. Games and tokens wait.

## Games

Puzzle games run inside the desktop. Action games close the desktop to free memory; a small watcher counts the game
time, warns two minutes before the end, closes the game and brings the desktop back. Game time comes from the
parent's free minutes and tokens.

## Limits of these rules

- They rely on the child not having the root or parent password, and not being able to start the laptop from a USB
  stick. Set a BIOS password and disable USB boot.
- A parent screenshot is taken only on a press, and the child is told each time. Nothing watches the screen or keys.
