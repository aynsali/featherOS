# Chests, buttons and the streak flame

Pictures are taken from the build on a test computer. Colours, badges and rules: [design/gamification.md](design/gamification.md).

## The four chests

A bigger goal gives a better chest. Chests are earned and never sold, for coins, tokens or money.

| Chest | Earned by | Inside at first |
|---|---|---|
| Wooden | All of today's quests (once a day) | 2 gold, 6 silver, 20 bronze, 30 XP |
| Silver | All of this week's quests (once a week) | 6 gold, 15 silver, 40 bronze, 120 XP |
| Gold | Moving up a league | 12 gold, 30 silver, 60 bronze, 250 XP |
| Gem | Reaching the season's goal | 40 gold, 80 silver, 100 bronze, 800 XP |

A parent changes what is inside on the dashboard, under Feather, Game chests. A game pass (in minutes)
can be added to any chest; none holds one until a parent does. A chest keeps what it held when it was
earned. Study boosts and streak bonuses do not change a chest.

![Every chest and state, dark](design/chests-buttons-flame-dark.png)
![The same on the light theme](design/chests-buttons-flame-light.png)

## Opening one

Feather, Chests. The chest shakes, the lid opens with light, coins fly out into their cards and the
totals count up. With "calm" effects the cards simply appear. Recording: [chest-opening.mp4](design/chest-opening.mp4).

![The chest room](design/chest-room.png)
![An opened chest](design/chest-opened.png)

## Raised buttons

Learning apps, games and Feather use a raised button that goes down when pressed: green for done,
gold for claiming, blue for start and continue. Settings and Files keep the flat buttons.

## Streak flame

Grey until the first lesson of the day, then lit. It grows at 7, 30 and 100 days and pops when the day
is counted. Nothing shames a broken streak.

## For developers

State: `chests` is a list of `{id, tier, why, c:{g,s,b}, xp, pass}`; `chest_inside` holds the four
contents. Operations: `chest_open {id}` (the Feather desktop only) and
`chests_save {tier, g, s, b, xp, pass}` (parent only). Test: `tests/chests.py`.

## Badges

A badge's metal shows how far it has come: level 1 bronze, 2 silver, 3 gold, 4 sapphire, 5 emerald,
6 diamond, 7 and up ultimate. A badge not yet earned is a grey shape.

![Feather, Badges](design/feather-badges.png)

| Badge | Counts | Levels at |
|---|---|---|
| Day by day | days studied | 3, 7, 14, 30, 60, 100, then every 50 |
| Longest streak | days in a row | 3, 7, 14, 30, 60, 100, 180, 365, then every 100 |
| Lesson maker | lessons | 5, 15, 30, 60, 100, then every 100 |
| Star collector | three-star lessons | 3, 10, 25, 50, 100, then every 50 |
| Sharp mind | right answers | 25, 100, 250, 500, 1,000, then every 500 |
| Quest keeper | quests | 5, 25, 60, 120, 250, then every 150 |
| Academic, Ilm, Builder | XP in that app | 100, 300, 700, 1,500, 3,000, then every 2,000 |
| Front row | video classes | 3, 10, 25, 50, then every 25 |
| Reader | notes read | 3, 10, 25, 50, then every 25 |
| Each learning app (Arabic, English, Typing) | XP in that app | 50, 150, 350, 700, 1,500, then every 1,000 |

Each new level pays 2 silver (every fifth level 1 gold).

| Medal | How to earn it | Metal |
|---|---|---|
| First lesson | Finish one lesson | gold |
| Python path | Finish every Python lesson | emerald |
| Linux path | Finish every Linux lesson | silver |
| Sharp eye | Three stars five times | bronze |
| All stars | Three stars in every lesson | gold |
| Sprite beaten | Beat the Syntax Sprite | emerald |
| Golem beaten | Beat the Loop Golem | silver |
| Sentinel beaten | Beat the Shell Sentinel | bronze |
| Wyrm beaten | Beat the Function Wyrm | gold |
| Code master | Pass all eight code trials | silver |
| 100 right | 100 right answers | silver |
| Seven days | A seven day streak | bronze |
| Thirty days | A thirty day streak | gold |
| Level 5 | Reach level 5 | silver |
| Level 10 | Reach level 10 | gold |
| Level 25 | Reach level 25 | gold |

## Leagues and seasons

Each week's league has its own cup in one of ten metals and colours, with a laurel from the eleventh league
and stars from the twenty-first. Nobody else is in the league: the child races their own past weeks.

A season lasts three months. The next one starts at: this level x (goal done, counted up to 100%, minus
the parent's deduction, 20% at first). So even a finished goal starts a little lower.

![Profile and season](design/feather-profile.png)
![League](design/feather-league.png)

## Tokens and the market

![My tokens](design/feather-tokens.png)
![Market](design/feather-market.png)

## Cheers for big moments

When something is earned, featherd queues a "moment" and the desktop shows it over the screen: once, even
after a restart. Click, press a key, or "Skip all". It waits while a lesson, test, battle, game, class video,
screenshot or panel is open. There is no sound.

| Strength | Shown as | Used for |
|---|---|---|
| Banner, about 2 s | a strip at the top | 2x boost |
| Card, about 3 s | dimmed screen, confetti | level, badge, chapter, parent's gift, newly opened profile card, frame or picture |
| Whole screen, about 4 s | turning light, more confetti | new rank, league, end of season, Ultimate |

The end of a season stays until pressed. Settings, Wallpaper & style, "Calmer effects" removes confetti,
turning light and flying coins.

![The cheers](design/celebrations.png)

Recording: [celebrations.mp4](design/celebrations.mp4).

For developers: state `moments` is a list of `{id, kind, title, line, strength, art}`; operations
`moment_seen {id}` or `{all: true}`, and `calm {on}` (Feather desktop only). A screen that must not be covered
calls `sh.hold("name", true)`. Test: `tests/moments.py`.
