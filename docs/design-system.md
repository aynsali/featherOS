# Design system of the shell

Feather follows ChromeOS and Material 3 habits with its own drawings, icons and pictures. The reward colours used
by learning apps and games are in design/gamification.md.

## Colour

Each wallpaper has one hue. Surfaces and text are that hue at set lightness steps, computed in OKLCH
(`qml/Theme.qml`), so contrast is the same for every wallpaper, in dark and light.

| Role | Used for |
|---|---|
| frame | the shelf and the screen's edge |
| s1 | window body, title bar and side list |
| s2 | the panel content sits on |
| s3 | cards, fields and rows |
| widget | home screen cards |
| accent / accentText | the one main action |
| tonal / tonalText | quiet buttons |
| sel | the chosen row |
| text, text2, text3 | words, from strongest to quietest |
| line, line2 | edges |

| Wallpaper | Hue |
|---|---|
| Dusk | 289 |
| Forest | 165 |
| Alpine | 255 |
| Meadow | 100 |
| Dunes | 48 |

Learning apps, Feather and games use their own surfaces (deep ink, blue-green or graphite, picked in Settings), so
reward colours mean the same on every wallpaper.

## Type

Roboto for everything, Noto Sans Bengali for Bangla, Geist Mono for code, Amiri Quran for the Qur'an. Body 15 px,
quiet text 14 px, card titles 16 to 17 px, page titles 24 px. Sentences, not capitals.

## Shape and space

| Part | Size |
|---|---|
| Shelf | 52 px high |
| Window corners | 16 px |
| Panels (menu, quick settings) | 24 px corners, 8 px from the edges |
| Cards | 18 to 26 px corners |
| Buttons | 44 px high (small 34), softly square, pill under the pointer |
| Icon buttons | 40 px |
| Touch target | at least 32 px, usually 40 |

## Motion

Things arrive quickly and settle: press 60 to 90 ms, changes 140 to 260 ms, celebrations 1.2 s. "Calmer effects"
turns off confetti, turning light and flying coins and shortens the rest, which also helps a slow computer.

## Parts

- **Icons**: one line set on a 24 unit square (`tools/make_icons.py`); app icons are drawn in `src/apps_art.hpp`.
- **Back** is always the arrow icon, never a word.
- **Pointer**: dark with a white edge and soft shadow, in three sizes (`src/pointer.hpp`).
- **Menus**: one shape, an icon and a verb on each row; a destructive row is pink red.
- **Notices**: a short sentence above the shelf; it leaves by itself.
- **Empty screens** say what will appear there.

## Words

Short plain sentences. Say what happened and what to do. Nothing shames a broken streak or a wrong answer.
