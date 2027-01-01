# The app API, version 1

Feather's apps are separate packages. They never keep scores, coins or limits themselves. The Feather service
(`featherd`, which runs as root) holds every number and every rule. An app shows things and reports what was
done, and Feather decides what that is worth. That way a new app cannot mint coins or get around a limit.

## An app is a folder

```
apps/<id>/            a learning app, a game or a set of screens
  app.json            what it is
  lessons.json        for a learning app
  <Name>.qml          for a game or a set of screens
```

**Every `.qml` file needs a name of its own**, different from all of Feather's screens and all other packages'.\nTwo files called the same can be mixed up by Qt, and one of the two screens then stays black. `apps/build.sh`\nand the installer's self-test refuse such a package.\n\n`apps/build.sh` makes each folder a Debian package that installs to `/usr/share/feather-apps/<id>`, owned by
root. The child cannot change it.

### app.json

| Field | Needed | Meaning |
| --- | --- | --- |
| `id` | yes | small letters and numbers, at most 20, starting with a letter. Never change it: progress is kept under it. |
| `name` | yes | at most 30 characters |
| `note` | no | one line, at most 60 characters |
| `type` | yes | `learning` (lessons, shown by Feather's lesson screens), `game` (brings its own screen), `screens` (screens other apps use) or `tool` (an everyday app with its own screen, like My day) |
| `group` | no | `study`, `build`, `play` or `tool`. Locks and study rules take a whole group at once. Default: `study` for learning, `play` for a game, `tool` otherwise. |
| `api` | no | the API version it was written for (default 1). A Feather with an older API does not load it. |
| `version` | yes | raise it to send an update ([updates.md](updates.md)) |
| `needs` | no | the oldest Feather version it works with |
| `qml` | game | the screen to open, such as `Puzzles.qml` |

### The groups of the built-in apps

| Group | Apps |
| --- | --- |
| `study` | Academic, Ilm, Qur'an, English, Arabic, Typing |
| `build` | Build, Code |
| `play` | Games, Arena, Puzzles, games a parent has added |
| `tool` | Notes, Files, Audio, Browser, Terminal, Feather, Settings and other programs |

Settings, Screen Time and the parent page are never blocked.

## A learning app: lessons.json

A list of lessons in the order they are taken. Each has `id`, `track`, `title`, `xp`, `mins`, `level` and
`cards`. Lesson ids must be unique across all apps.

| Card `type` | Fields |
| --- | --- |
| `learn` | `text` |
| `choice` | `q`, `options`, `answer` |
| `type` | `q`, `answer` |
| `order` | `q`, `answer`, `tiles`, `sep` |
| `drill` | `q`, `text`, `wpm`, `acc` (typing) |

A lesson with a missing field or an unknown card type is left out. Feather removes `answer` before a card
reaches the screen, judges the answer itself and pays XP and coins by its own rules. A learning app needs no
code at all.

## A game: its screen

The screen is given an object called `host`:

| In `host` | Meaning |
| --- | --- |
| `api`, `app` | the API version (1) and this app's id |
| `text`, `muted`, `surface`, `surface2`, `accent` | the colours of the current theme |
| `day` | today's date |
| `gameLeft` | seconds of game time left |
| `finished(item)` | "the child finished this". `item` is a short name (letters, numbers, dots, dashes) such as `level-3`. |
| `done(puzzle, seconds, hints, then)`, `solved` | used by the built-in Puzzles. `then` is called with `{gained, coins, run}`, or `null` when it did not count |
| `reports` | true when `done` answers through `then` (3.2.0 and later) |
| `log` | for each puzzle: `best` (seconds, without hints), `run` (days in a row), `longest`, `last`, `count`, `days` (the last 14 it was solved on) |
| `keep(puzzle, board)`, `boards` | one half done board for each puzzle, a short text of small letters, digits and dots (400 at most), kept until the end of the day |

`finished` pays 5 XP (more while a boost runs), once a day for each item and at most five items a day from one
app. It pays nothing while the app is blocked or switched off.

## Talking to the service

Feather's own desktop and dashboard talk to `featherd` over a local socket, `/run/feather/featherd.sock`: one
JSON object on a line in, one back.

```
{"op": "api", "v": 1}
{"ok": true, "data": {"api": 1, "core": "3.1.0", "apps": [{"id": "puzzles", "group": "play", "allowed": true}]}}
```

- `v` is the API version the caller was written for. A request for a newer one is refused.
- The service knows who is calling from the socket itself. The child's programs can only ask what the child is
  allowed to; parent operations need the dashboard and the parent password.

| Operation | Who | Does |
| --- | --- | --- |
| `api` | child | the versions, and each app's group and whether it is open |
| `app_done` `{app, item}` | Feather desktop | what `host.finished` sends |
| `state` | child | everything the desktop draws, including `apps_on` and `blocks` |
| `block` `{what, reason, minutes}` | parent | `what` is `app:<id>` or `group:<group>`; `minutes` 0 means until lifted |
| `unblock` `{id}` | parent | lifts one block |

### Blocks

Each block in `state.blocks` has `id`, `what`, `name`, `apps`, `reason`, `since`, `until` (0: until a parent
lifts it) and `by` (who set it). A block closes the apps it covers, and they stay closed until `until` or
until a parent lifts it. The dashboard does not have buttons for blocks yet.

## How the API changes

New operations and new optional fields are added without a new version number. The number goes up only when
something an app already uses changes or goes away.

## Adding an app

1. Make `apps/<id>/` with `app.json` and, for a learning app, `lessons.json`.
2. Run `bash apps/build.sh` to check that it packs.
3. Commit and push. The laptop installs it at its next check, without compiling.
