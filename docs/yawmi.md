# Prayers, My day and the Calendar

## Prayer times and the Hijri date

Worked out on the laptop, with no network (`src/prayer.hpp`). To start: Savar, Dhaka, Karachi angles (18 degrees
for Fajr and Isha) and Hanafi Asr. A parent can change the place, the angles, the Asr method and move each prayer
by up to 30 minutes. Fajr ends at sunrise; Isha ends at the next Fajr; on Fridays Dhuhr is shown as Jumu'ah. The
times are worked in universal time, so the laptop's time zone does not move them.

The Hijri date is the Umm al-Qura calendar. A parent can move each month by a day or two for the local moon
sighting, and choose whether the date changes at midnight or at Maghrib.

## Prayer rules

**Off until a parent switches them on** (dashboard, Prayers). Nothing from before that moment is asked about.

| State | How it is reached | Effect |
|---|---|---|
| On time | ticked in its time, or chosen afterwards in the popup | 50 XP and 20 coins |
| Qadha | chosen in the popup, or after Missed | 10 coins off |
| Missed | chosen in the popup | Build and games close; coins and XP go down |
| Excused | a parent only | nothing either way |

- The popup asks about every ended prayer with no answer before the desktop can be used, and about the one running
  now. The current one can be left as "Not yet". A child cannot change an answer.
- **Missed:** 30 points at once, then 3 a minute while the desktop is on screen (not while locked, on a break or
  off), down to zero and never below the current level. Qadha opens 5 minutes after Missed and stops it.
- A prayer still missed when the next day's Fajr begins closes Build and games for 24 hours. Only a parent lifts
  it sooner.
- All five on time: 100 XP and 100 coins more. Seven such days in a row: 300 coins.
- **Three modes.** *Self:* the child answers and the parent can check. *Partial:* the child answers, and the
  reward waits for the parent's yes. *Full:* only the parent marks; the child is told.
- A parent can change any answer. If the child's own answer was better than the truth, 100 coins come off.
- All the numbers above are the parent's to change. Ten coins are one silver, ten silver one gold.

## My day (Yawmi)

The day is laid out in five blocks, from each prayer to the next. Habits, routines (with steps) and to-dos sit in
a block and move with the prayer times. Lessons, tests, goals and offline checklists appear by themselves. When a
new block begins, one notification says what waits in it. The strip under the home widgets shows how much of the
day is done and opens My day.

- **A tick is only a click, so it pays nothing until a parent agrees.** It shows "Waiting for your parent". The
  dashboard lists what waits, with Approve, Send back and Approve all. Streaks and the bonus for a whole day count
  only what was agreed.
- A parent may add something that needs no yes: it can be ticked, and pays nothing.
- The child's own additions pay for at most five a day; a parent's pay two to three times as much.
- A child cannot change or remove what a parent added.

| Done and agreed | Child added | Parent added |
|---|---|---|
| To-do (important: twice) | 10 XP, 5 coins | 20 XP, 15 coins |
| Habit | 10 XP, 4 coins | 20 XP, 12 coins |
| Routine | 15 XP, 8 coins | 30 XP, 24 coins |

A whole day of three or more, all agreed: 50 XP and 3 silver. My day and the Calendar stay open in study mode and
while a missed prayer has closed other things.

## Calendar

A month with each day's Hijri date and marks for to-dos, goals, tests and season dates. Pick a day to see its
events, habits and prayer times. The panel under the date on the shelf shows today's Hijri date and opens it.
