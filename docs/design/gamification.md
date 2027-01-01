# Gamification design system

One source: `design/tokens.json`. Run `python3 -I tools/make_tokens.py` after a change. It checks every colour pair
for contrast and writes `qml/Reward.qml` (shell and apps) and `web/tokens.css` (dashboard). Do not edit those two.

Pictures: `system-dark.png`, `system-light.png` (colours, badges, parts, rules), `bases-dark.png`, `bases-light.png`
(the three choices of surface). Redraw them with `feather-shell --render-sheet` in test mode (see `design/*.qml`).

Status (1 January 2027): learning apps, Feather and games use the learning theme picked in Settings (it starts on
"ink"). Chests, raised buttons and the streak flame are described in [../gamification.md](../gamification.md).

## What each colour means

| Name | Means |
|---|---|
| coin (gold) | coins, chests and rewards, nothing else |
| streak (orange) | days in a row |
| xp (blue) | XP and level |
| done (green) | done, and a goal reached |
| quest (pink red) | quests, and time running out |
| league (silver blue) | the weekly league |
| boost (cyan) | the 2x boost |
| season (lime) | the three month season |
| token (teal) | screen time and game passes |
| ultimate (gold on navy) | finishing a season past its goal |

Each has: `fill` and `onFill` (buttons), `bar` (progress and icons on a surface), `tint` and `onTint` (cards),
`line` (edges) and `glow`, in dark and in light.

## Surfaces

Learning apps, Feather, games, puzzles and their home widgets have their own surfaces, the same on every
wallpaper (`bases` in the tokens; `base` names the one in use). Settings, Files and the rest of the system keep
the wallpaper's colours.

## Badge materials

bronze, silver, gold, sapphire, emerald, diamond, ultimate. Each has its own silhouette and gains ornament:
milled edge, rivets, laurel, set stones, wings, rays, crown. A small form is used up to 40 px, and a locked form
shows the shape without colour. Drawn in `src/badge_art.hpp`. Ranks change material every six ranks.

## Rules

- One strong colour leads a view; a second may support it.
- Colour never says a state alone: a word, a tick or a shape says it too.
- Motion: press 90 ms, bar fill 500 ms, earn 420 ms, celebrate 1.2 s. Calm motion (reduced motion, slow laptops):
  no glow or sweep, bars set at once, short fades.
