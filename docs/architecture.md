# Parts

| Program | Runs as | Does |
|---|---|---|
| `featherd` | root | holds every number and rule: time, XP, coins, locks, blocks. Started by the init system |
| `feather-shell` | the child | the desktop: shelf, app menu, panels, windows, lock screen. Qt Quick, drawn by the processor |
| `feather-web` | nobody | the parent dashboard on port 8787, reached over Tailscale |
| `feather-ctl` | the child | keyboard shortcuts and volume keys, said to the shell |
| `feather-browser` | the child | the small browser that opens only allowed sites |
| `feather-update` | root | fetches, builds and installs updates (see updates.md) |
| openbox, picom | the child | window frames; rounded corners and see-through parts |

## Who may do what

The shell and apps only ask. `featherd` answers over a local socket (`/run/feather/featherd.sock`), checks who is
asking from the socket itself, and refuses what that caller may not do. Parent operations come only through the
dashboard, after the parent's password. Numbers cannot be changed by editing files in the child's folder, because
none are kept there.

If the desktop stops answering while someone is logged in, the session is ended, so closing or freezing the bars
does not remove a lock.

## Where things are

| Place | Holds | Who can read it |
|---|---|---|
| `/usr/share/feather` | programs and screens | everyone; only root writes |
| `/var/lib/featherOS` | records, screenshots the parent took | root |
| `/featherOS` | lesson files and class videos, one folder per learning app (a partition may be mounted here) | as set by root |
| `/etc/feather` | which child, parent password (scrambled), update settings and token | written by root; password and token readable by root only |
| `~/FeatherCode`, `~/Documents/Notes`, `~/Pictures/Screenshots`, `~/Videos/Screen recordings` | the child's own work | the child |

## Keeping it light

One process draws the whole desktop without OpenGL. Screens are loaded when opened and dropped when closed.
Nothing is polled where the system can tell us instead (window changes, file changes). The service looks at
running programs every two seconds.
