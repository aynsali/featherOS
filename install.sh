#!/bin/bash
# Feather OS (C++ version) installer for antiX 26 (Debian 13, without systemd).
# It adds the Feather desktop for ONE child account. It never partitions or formats anything,
# and your own account and desktop stay as they are.
#
#   sudo bash install.sh --check       only look: would this computer accept Feather? Installs nothing
#   sudo bash install.sh               install, asking for the child account name
#   sudo bash install.sh --child NAME  install for NAME (created if it does not exist)
#   add --no-tailscale to skip Tailscale (the dashboard will not start without it)
#   add --build to compile the programs on this computer instead of using the ready-made ones in bin/
set -euo pipefail
SRC=$(cd "$(dirname "$0")" && pwd)
say() { printf '\n== %s\n' "$*"; }
# ask "Question?" y|n   asks yes or no; the letter is the answer when you just press Enter
ask() {
    local reply="" hint="[y/N]"
    [ "$2" = y ] && hint="[Y/n]"
    read -rp "$1 $hint " reply || true
    [[ ${reply:-$2} =~ ^[Yy] ]]
}
die() { printf '\nError: %s\n' "$*" >&2; exit 1; }

CHILD="" TAILSCALE=1 CHECK=0 BUILD=0
while [ $# -gt 0 ]; do
    case $1 in
        --child) [ $# -ge 2 ] || die "--child needs a name"; CHILD=$2; shift 2 ;;
        --no-tailscale) TAILSCALE=0; shift ;;
        --check) CHECK=1; shift ;;
        --build) BUILD=1; shift ;;
        *) die "unknown option $1" ;;
    esac
done
[ "$(id -u)" = 0 ] || die "run it with sudo"
command -v apt-get >/dev/null || die "this needs a Debian-based system such as antiX"
case $(cut -d. -f1 /etc/debian_version 2>/dev/null) in
    13) CODENAME=trixie ;;
    *) die "this was built for antiX 26 (Debian 13). This system says: $(cat /etc/debian_version 2>/dev/null)" ;;
esac
[ "$(dpkg --print-architecture)" = amd64 ] || [ "$BUILD" = 1 ] || die "the ready-made programs are for 64-bit computers. Add --build to compile them here."
PROGRAMS="featherd feather-web feather-shell feather-ctl feather-browser"
if [ "$BUILD" = 0 ]; then
    for p in $PROGRAMS; do [ -f "$SRC/bin/$p" ] || die "bin/$p is missing. Unpack the archive again, or add --build."; done
fi
INIT=$(cat /proc/1/comm)
case $INIT in
    runit|init) ;;
    *) die "this installer supports runit and SysVinit, and this boot uses '$INIT'. Restart, pick runit at the boot menu, then run it again." ;;
esac

if [ "$CHECK" = 0 ]; then
    [ -n "$CHILD" ] || read -rp "Name for the child's account (small letters): " CHILD
    [[ $CHILD =~ ^[a-z][a-z0-9_-]{0,30}$ ]] || die "use small letters, numbers, - or _"
    [ "$CHILD" != root ] && [ "$CHILD" != "${SUDO_USER:-}" ] || die "that is your own account. The child needs a separate one."
    if id "$CHILD" >/dev/null 2>&1 && id -nG "$CHILD" | tr ' ' '\n' | grep -qxE 'sudo|wheel|adm'; then
        die "'$CHILD' can administer this computer (sudo or adm group), so it could undo every rule. Use a new name, and Feather will make the account."
    fi
fi

# Recommended extras are left out: some of them pull in parts of systemd, which antiX does without.
PACKAGES=(python3 libqt6core6t64 libqt6gui6 libqt6qml6 libqt6quick6 libqt6svg6 libqt6network6 libqt6dbus6
          qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtquick-layouts qml6-module-qtquick-shapes
          qml6-module-qtqml-workerscript libssl3t64 libxcb1 libgtk-3-0t64 libwebkit2gtk-4.1-0 libgl1-mesa-dri libegl1
          adwaita-icon-theme mpv mupdf fonts-beng openbox picom wmctrl xdotool x11-utils x11-xserver-utils dbus-x11 xterm curl
          ca-certificates adduser procps e2fsprogs openssh-client dbus-bin
          bubblewrap git bc)
# the compiler and Qt's headers: later updates are compiled on this computer. The child's account cannot run them.
BUILD_PACKAGES=(g++ cmake make pkg-config qt6-base-dev qt6-declarative-dev qt6-svg-dev nlohmann-json3-dev libssl-dev
                libxcb1-dev libgtk-3-dev libwebkit2gtk-4.1-dev)
[ "$BUILD" = 0 ] || PACKAGES+=("${BUILD_PACKAGES[@]}")

say "Checking what would be installed"
# antiX tells apt never to install anything with "systemd" in its name. The web engine that draws Feather needs
# one such library, libsystemd0. It is only a library: the computer still starts with runit, as before.
PIN=/etc/apt/preferences.d/00feather-libsystemd0
KEEP_PIN=0
[ -e "$PIN" ] && KEEP_PIN=1
trap '[ "$KEEP_PIN" = 1 ] || rm -f "$PIN"' EXIT
simulate() { LC_ALL=C apt-get install -s --no-install-recommends "${PACKAGES[@]}" 2>&1; }
apt-get update
NEED_LIB=0
if ! PLAN=$(simulate); then
    FIRST=$PLAN
    mkdir -p /etc/apt/preferences.d
    for n in "$CODENAME" "$CODENAME-security" "$CODENAME-updates"; do
        printf 'Explanation: added by Feather OS with your permission, for one library only\nPackage: libsystemd0\nPin: release n=%s\nPin-Priority: 500\n\n' "$n"
    done > "$PIN"
    if PLAN=$(simulate) && grep -qE '^Inst libsystemd0 ' <<<"$PLAN"; then
        NEED_LIB=1
    else
        printf '%s\n' "$FIRST"
        die "apt cannot install what Feather needs on this system. Nothing was installed. Keep the lines above."
    fi
fi
if REMOVED=$(grep -E '^Remv ' <<<"$PLAN"); then
    printf '%s\n' "$REMOVED"
    die "installing Feather would remove the packages above, so it stopped. Nothing was installed."
fi
if BAD=$(grep -E '^Inst (systemd|systemd-sysv|libpam-systemd|systemd-shim|elogind|libpam-elogind|dbus-user-session) ' <<<"$PLAN"); then
    printf '%s\n' "$BAD"
    die "installing Feather would add parts of systemd or elogind, so it stopped. Nothing was installed."
fi
echo "New packages: $(grep -c '^Inst ' <<<"$PLAN" || true)"
if [ "$NEED_LIB" = 1 ]; then
    cat <<'EOF'

antiX blocks every package with "systemd" in its name. Feather's screen engine needs one of them,
the library libsystemd0. It is not systemd: nothing about how your computer starts changes.
The installer would lift antiX's block for that one library only.
EOF
fi

# ---------- the login screen ----------
# antiX's login screen (slimski) does not read the child's startup files, so it has to be told about Feather.
DM=$(basename "$(cat /etc/X11/default-display-manager 2>/dev/null || echo none)")
LOGIN_CONF="" KEY="" AUTO="" AUTO_USER=""
case $DM in
    slimski) LOGIN_CONF=/etc/slimski.local.conf; [ -e "$LOGIN_CONF" ] || LOGIN_CONF=/etc/slimski.conf; KEY=atlogin_cmd ;;
    slim) LOGIN_CONF=/etc/slim.conf; KEY=login_cmd ;;
esac
# the last line in the file wins, and a line counts only if it starts in the first column
setting() { grep -E "^$1([[:space:]]|$)" "$LOGIN_CONF" 2>/dev/null | tail -n 1 | sed -E "s/^$1[[:space:]]*//; s/[[:space:]]+$//" || true; }
own_block_removed() { sed '/^# >>> Feather OS/,/^# <<< Feather OS/d' "$1"; }
ATLOGIN=""
if [ -n "$LOGIN_CONF" ] && [ -e "$LOGIN_CONF" ]; then
    CLEAN=$(mktemp)
    own_block_removed "$LOGIN_CONF" > "$CLEAN"
    REAL_CONF=$LOGIN_CONF
    LOGIN_CONF=$CLEAN
    ATLOGIN=$(setting "$KEY")
    AUTO=$(setting autologin_enabled); [ -n "$AUTO" ] || AUTO=$(setting auto_login)
    AUTO_USER=$(setting default_user)
    LOGIN_CONF=$REAL_CONF
    rm -f "$CLEAN"
fi
case $ATLOGIN in
    "") echo "Login screen: $DM (its usual way of starting a session)"; PATCH_LOGIN=0 ;;
    *Xsession*|*xinitrc*) echo "Login screen: $DM, starts sessions through Feather's startup file"; PATCH_LOGIN=0 ;;
    *) echo "Login screen: $DM. Feather will add itself to it (your own login stays as it is)."; PATCH_LOGIN=1 ;;
esac
case $DM in
    slimski|slim|lightdm|gdm3|sddm) ;;
    *) echo "WARNING: this login screen ($DM) has not been tried with Feather. Keep this line." ;;
esac

# ---------- the network service ----------
# Feather joins Wi-Fi through ConnMan (antiX's own) or NetworkManager, so one of them has to be running.
on_bus() {
    dbus-send --system --print-reply --reply-timeout=3000 --dest=org.freedesktop.DBus /org/freedesktop/DBus \
        org.freedesktop.DBus.NameHasOwner "string:$1" 2>/dev/null | grep -q 'boolean true'
}
network_ok() { on_bus net.connman || on_bus org.freedesktop.NetworkManager; }
# Something else looking after the network: then ConnMan is not to be switched on beside it.
other_network() {
    on_bus net.connman.iwd && return 0
    pgrep -x 'NetworkManager|wicd|iwd' >/dev/null && return 0
    pgrep -f wicd-daemon >/dev/null && return 0
    grep -qsE '^[[:space:]]*iface[[:space:]]+wl' /etc/network/interfaces /etc/network/interfaces.d/*  # set up with ceni
}
network_warning() {
    echo "WARNING: no network service is running, so Feather cannot list or join Wi-Fi."
    if other_network; then
        echo "Something else looks after this computer's network (ceni, wicd or iwd), so ConnMan is left as it is."
        echo "To use Wi-Fi from Feather, switch to ConnMan with antiX's own 'WiFi Switch' tool, then restart."
    elif [ ! -x /usr/sbin/connmand ]; then
        echo "ConnMan is not installed here. Install it, or NetworkManager, and start it."
    fi
}

if [ "$CHECK" = 1 ]; then
    network_ok || network_warning
    if PLAN=$(LC_ALL=C apt-get install -s --no-remove --no-install-recommends "${BUILD_PACKAGES[@]}" 2>&1) &&
       ! grep -qE '^(Remv |Inst (systemd|systemd-sysv|libpam-systemd|systemd-shim|elogind|libpam-elogind|dbus-user-session) )' <<<"$PLAN"; then
        echo "The compiler for later updates can be installed."
    else
        tail -n 8 <<<"$PLAN"
        echo "WARNING: the compiler for later updates cannot be installed here. Keep the lines above."
    fi
    echo "$(cat /etc/antix-version 2>/dev/null || echo "Debian $(cat /etc/debian_version)"), init system: $INIT"
    echo
    echo "The checks passed. Feather was not installed. (Only apt's package list was refreshed.)"
    exit 0
fi

if [ "$NEED_LIB" = 1 ]; then
    ask "Allow this one library and continue?" n || die "nothing was installed. Feather cannot run without it."
    KEEP_PIN=1
fi

say "Installing the packages Feather needs"
apt-get install -y --no-remove --no-install-recommends "${PACKAGES[@]}"

say "Installing the compiler, for later updates"
# on its own step: if antiX cannot take these, Feather still installs, and only compiling is missing
CAN_BUILD=0
if PLAN=$(LC_ALL=C apt-get install -s --no-remove --no-install-recommends "${BUILD_PACKAGES[@]}" 2>&1) &&
   ! grep -qE '^(Remv |Inst (systemd|systemd-sysv|libpam-systemd|systemd-shim|elogind|libpam-elogind|dbus-user-session) )' <<<"$PLAN" &&
   apt-get install -y --no-remove --no-install-recommends "${BUILD_PACKAGES[@]}"; then
    CAN_BUILD=1
else
    tail -n 8 <<<"$PLAN"
    echo "WARNING: the compiler could not be installed. Updates work only with ready-made programs (tools/build-debian.sh)."
    echo "Keep the lines above."
fi

# ffmpeg records the screen. It too is on its own step: without it, only recording is missing.
if ! { PLAN=$(LC_ALL=C apt-get install -s --no-remove --no-install-recommends ffmpeg 2>&1) &&
       ! grep -qE '^(Remv |Inst (systemd|systemd-sysv|libpam-systemd|systemd-shim|elogind|libpam-elogind|dbus-user-session) )' <<<"$PLAN" &&
       apt-get install -y --no-remove --no-install-recommends ffmpeg; }; then
    echo "WARNING: ffmpeg could not be installed, so screen recording is off. Keep this line."
fi

BIN="$SRC/bin"
if [ "$BUILD" = 1 ]; then
    say "Compiling Feather (this takes several minutes on a hard disk)"
    rm -rf "$SRC/build"
    cmake -S "$SRC" -B "$SRC/build" || die "could not prepare the build"
    # one job at a time keeps a 4 GB computer out of swap
    cmake --build "$SRC/build" -j2 || die "compiling failed. Keep the lines above."
    BIN="$SRC/bin"
fi
say "Testing that the programs run here"
for p in $PROGRAMS; do
    chmod 755 "$BIN/$p"
    if MISSING=$(ldd "$BIN/$p" 2>&1 | grep -E 'not found'); then
        printf '%s\n' "$MISSING"
        die "$p cannot run on this system. Try again with --build."
    fi
done
TRY=$(mktemp -d)
cp -r "$SRC/qml" "$SRC/bin" "$SRC/apps" "$TRY/"
chmod -R a+rX "$TRY"
FEATHER_TEST=1 FEATHER_SHARE="$TRY" HOME="$TRY" "$TRY/bin/feather-shell" --self-test || die "the screens cannot load on this system. Keep the lines above."
rm -rf "$TRY"

say "Setting up accounts"
if ! id "$CHILD" >/dev/null 2>&1; then
    echo "Creating '$CHILD'. Choose the password your child will type to log in."
    adduser "$CHILD"
fi
# antiX puts every new account in the groups that may administer the computer (sudo, users and more).
# The child's account gets only what a desktop needs: sound, video and USB sticks.
GROUPS_WANTED=""
for g in audio video plugdev bluetooth; do
    if getent group "$g" >/dev/null; then GROUPS_WANTED="$GROUPS_WANTED${GROUPS_WANTED:+,}$g"; fi
done
usermod -G "$GROUPS_WANTED" "$CHILD"
if command -v visudo >/dev/null && [ -d /etc/sudoers.d ]; then
    TMP=$(mktemp)
    printf '# Added by Feather OS: the child account may run nothing as administrator. This file is read last.\n%s ALL=(ALL:ALL) !ALL\n' "$CHILD" > "$TMP"
    visudo -cf "$TMP" >/dev/null || die "could not write the sudo rule for $CHILD"
    install -m 440 "$TMP" /etc/sudoers.d/zz-feather-child
    rm -f "$TMP"
    for cmd in /sbin/reboot /usr/sbin/fdisk.distrib /usr/sbin/minstall /bin/sh; do
        if sudo -n -l -U "$CHILD" "$cmd" >/dev/null 2>&1; then
            printf '\nWARNING: sudo still lets %s run %s. Keep this line.\n' "$CHILD" "$cmd"
        fi
    done
fi
id feather-web >/dev/null 2>&1 || useradd --system --no-create-home --shell /usr/sbin/nologin feather-web
# updates are compiled as this account, which can do nothing else
id feather-build >/dev/null 2>&1 || useradd --system --user-group --no-create-home --shell /usr/sbin/nologin feather-build
say "Copying Feather to /usr/share/feather"
rm -rf /usr/share/feather.new
mkdir -p /usr/share/feather.new
cp -r "$SRC/bin" "$SRC/qml" "$SRC/data" "$SRC/ui" "$SRC/web" "$SRC/config" "$SRC/tools" "$SRC/apps" "$SRC/VERSION" /usr/share/feather.new/
chown -R root:root /usr/share/feather.new
chmod -R u=rwX,go=rX /usr/share/feather.new
chmod 600 /usr/share/feather.new/data/paths/*/lessons.json   # they hold the answers: only the service reads them
rm -rf /usr/share/feather
mv /usr/share/feather.new /usr/share/feather
install -m 755 "$SRC/config/feather-session" "$SRC/bin/feather-ctl" "$SRC/config/feather-login" /usr/local/bin/
install -D -m 644 "$SRC/config/98feather-session" /etc/X11/Xsession.d/98feather-session
install -D -m 755 "$SRC/tools/feather-update" /usr/local/sbin/feather-update
install -d -m 755 /etc/feather
# where updates come from: the address that came with the code, unless one is already set here
/usr/local/sbin/feather-update adopt "$SRC/config/update.json" || echo "WARNING: the update address could not be saved. It can be added on the dashboard."
/usr/local/sbin/feather-update lock-compiler || echo "WARNING: the compiler could not be closed to the child's account. Keep this line."
say "Installing the learning apps and games (each is its own package)"
DEBS=$(mktemp -d)
bash /usr/share/feather/apps/build.sh "$DEBS" || die "the app packages could not be built. Keep the lines above."
dpkg -i "$DEBS"/*.deb || die "the app packages could not be installed. Keep the lines above."
rm -rf -- "${DEBS:?}"
# private data is made (and moved from older versions' place) by featherd itself
[ -e /etc/feather/content-dir ] || { echo /featherOS > /etc/feather/content-dir; chmod 644 /etc/feather/content-dir; }
printf '{"child": "%s", "web_user": "feather-web"}\n' "$CHILD" > /etc/feather/config.json
printf '%s\n' "$CHILD" > /etc/feather/child
chmod 644 /etc/feather/config.json /etc/feather/child
HOME_DIR=$(getent passwd "$CHILD" | cut -d: -f6)
# antiX's login manager starts ~/.xinitrc, so the child's copy must start Feather. The old file is kept.
# The new one belongs to root and is marked unchangeable, so it cannot be swapped for another desktop.
for f in .xsession .xinitrc; do
    chattr -i "$HOME_DIR/$f" 2>/dev/null || true
    if [ -e "$HOME_DIR/$f" ] && ! grep -q feather-session "$HOME_DIR/$f"; then
        mv "$HOME_DIR/$f" "$HOME_DIR/$f.before-feather"
    fi
    rm -f "$HOME_DIR/$f"
    printf '#!/bin/sh\nexec /usr/local/bin/feather-session\n' > "$HOME_DIR/$f"
    chmod 755 "$HOME_DIR/$f"
    chattr +i "$HOME_DIR/$f" 2>/dev/null || echo "Note: could not lock $f on this file system."
done

if [ ! -e /etc/feather/parent.json ]; then
    say "Your parent password (for the dashboard, and to unlock at the computer)"
    /usr/share/feather/bin/featherd --set-password || die "no parent password was set. Run the installer again."
fi

if [ -n "$LOGIN_CONF" ] && [ -e "$LOGIN_CONF" ]; then
    say "Setting up the login screen"
    [ -e "$LOGIN_CONF.before-feather" ] || cp -p "$LOGIN_CONF" "$LOGIN_CONF.before-feather"
    sed -i '/^# >>> Feather OS/,/^# <<< Feather OS/d' "$LOGIN_CONF"
    BLOCK=""
    if [ "$PATCH_LOGIN" = 1 ]; then
        printf '%s\n' "$ATLOGIN" > /etc/feather/atlogin.orig
        chmod 644 /etc/feather/atlogin.orig
        case $ATLOGIN in
            "setsid "*) BLOCK="$KEY   setsid /usr/local/bin/feather-login %sessiontype" ;;
            *) BLOCK="$KEY   exec /usr/local/bin/feather-login %sessiontype" ;;
        esac
    fi
    add_line() { BLOCK="$BLOCK${BLOCK:+$'\n'}$1"; }
    if [ "$AUTO" = true ] || [ "$AUTO" = yes ]; then
        echo "This computer logs ${AUTO_USER:-someone} in without a password, so the login screen never shows."
        if ask "Turn automatic login off, so a password is asked for?" y; then
            add_line "$([ "$DM" = slim ] && echo 'auto_login   no' || echo 'autologin_enabled   false')"
        fi
    fi
    # Feather's login screen: the child's picture and name, with the password box ready to type in
    if [ "$DM" = slimski ] && [ -d /usr/share/slimski/themes ]; then
        SIZE=$(cat /sys/class/drm/card*-*/modes 2>/dev/null | head -n 1 || true)
        [[ $SIZE =~ ^[0-9]+x[0-9]+$ ]] || SIZE=1366x768
        SHOWN=$(getent passwd "$CHILD" | cut -d: -f5 | cut -d, -f1)
        [ -n "$SHOWN" ] || SHOWN=$CHILD
        THEME_DIR=/usr/share/slimski/themes/feather
        rm -rf "$THEME_DIR"
        mkdir -p "$THEME_DIR" /usr/local/share/fonts/feather
        cp /usr/share/feather/ui/fonts/Roboto-*.ttf /usr/local/share/fonts/feather/
        chmod 644 /usr/local/share/fonts/feather/*.ttf
        fc-cache -f /usr/local/share/fonts/feather >/dev/null 2>&1 || true
        if /usr/share/feather/bin/feather-shell --render-login "$THEME_DIR" "$SIZE" "$SHOWN" >/dev/null 2>&1; then
            cp /usr/share/feather/config/login/slimski.theme "$THEME_DIR/"
            chmod 755 "$THEME_DIR"
            chmod 644 "$THEME_DIR"/*
            add_line "current_theme   feather"
            add_line "default_user   $CHILD"
            add_line "passwdfocus_enabled   true"
            echo "  Login screen drawn for $SIZE with the name $SHOWN."
        else
            rm -rf "$THEME_DIR"
            echo "WARNING: the login screen pictures could not be drawn, so the usual login screen stays. Keep this line."
        fi
    fi
    if [ -n "$BLOCK" ]; then
        [ -z "$(tail -c 1 "$LOGIN_CONF")" ] || echo >> "$LOGIN_CONF"
        printf '# >>> Feather OS (removed by uninstall.sh)\n%s\n# <<< Feather OS\n' "$BLOCK" >> "$LOGIN_CONF"
        echo "  $LOGIN_CONF (the old file is kept as $LOGIN_CONF.before-feather)"
    fi
    printf '%s\n' "$LOGIN_CONF" > /etc/feather/login-conf
fi

# ---------- YouTube classes ----------
# Feather's service fetches a class with yt-dlp, as an account of its own that can do nothing else. This part
# is extra: if it cannot be set up, everything else still works.
say "Setting up the YouTube class downloader"
youtube_setup() {
    local plan yt=/var/lib/feather-ytdlp
    local packages=(python3-venv quickjs ffmpeg)
    plan=$(LC_ALL=C apt-get install -s --no-remove --no-install-recommends "${packages[@]}" 2>&1) || { tail -n 5 <<<"$plan"; return 1; }
    ! grep -qE '^(Remv |Inst (systemd|systemd-sysv|libpam-systemd|systemd-shim|elogind|libpam-elogind|dbus-user-session) )' <<<"$plan" || return 1
    apt-get install -y --no-remove --no-install-recommends "${packages[@]}" || return 1
    id feather-dl >/dev/null 2>&1 || useradd --system --no-create-home --shell /usr/sbin/nologin feather-dl || return 1
    # root keeps the folder itself; the download account may write only inside its own two
    install -d -m 755 -o root -g root "$yt" || return 1
    install -d -m 755 -o feather-dl "$yt/venv" "$yt/cache" || return 1
    [ -x "$yt/venv/bin/python3" ] || runuser -u feather-dl -- python3 -m venv "$yt/venv" || return 1
    runuser -u feather-dl -- env HOME="$yt" "$yt/venv/bin/python3" -m pip install --quiet --upgrade --no-cache-dir \
        --disable-pip-version-check "yt-dlp[default]" || return 1
    touch "$yt/renewed"
}
youtube_setup || echo "WARNING: YouTube classes are not set up, so the Download button will not work. Keep the lines above."

if [ "$TAILSCALE" = 1 ] && ! command -v tailscale >/dev/null; then
    say "Installing Tailscale from tailscale.com"
    mkdir -p -m 755 /usr/share/keyrings
    curl -fsSL "https://pkgs.tailscale.com/stable/debian/$CODENAME.noarmor.gpg" -o /usr/share/keyrings/tailscale-archive-keyring.gpg
    curl -fsSL "https://pkgs.tailscale.com/stable/debian/$CODENAME.tailscale-keyring.list" -o /etc/apt/sources.list.d/tailscale.list
    apt-get update
    apt-get install -y --no-remove --no-install-recommends tailscale iptables
fi

say "Starting the background services (now and at every boot)"
SVDIR=""
for d in /etc/service /etc/runit/runsvdir/current /etc/runit/runsvdir/default; do
    if [ -d "$d" ]; then SVDIR=$d; break; fi
done
if [ "$INIT" = runit ] && [ -z "$SVDIR" ]; then die "cannot find runit's service folder"; fi

# service NAME USER PROGRAM ARGS...   writes a runit service and a SysVinit script for it
service_add() {
    local name=$1 user=$2; shift 2
    mkdir -p "/etc/sv/$name" /etc/init.d
    {
        echo '#!/bin/sh'
        echo 'export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin'
        if [ "$name" = tailscaled ]; then
            echo 'modprobe tun 2>/dev/null'
            echo 'mkdir -p /run/tailscale /var/lib/tailscale'
        fi
        if [ "$user" = root ]; then echo "exec $* 2>&1"; else echo "exec chpst -u $user $* 2>&1"; fi
    } > "/etc/sv/$name/run"
    chmod 755 "/etc/sv/$name/run"
    # a script that came with a package is left as it is
    if [ ! -e "/etc/init.d/$name" ] || grep -q 'added by Feather OS' "/etc/init.d/$name"; then
        cat > "/etc/init.d/$name" <<EOF
#!/bin/sh
### BEGIN INIT INFO
# Provides:          $name
# Required-Start:    \$local_fs \$remote_fs
# Required-Stop:     \$local_fs \$remote_fs
# Default-Start:     2 3 4 5
# Default-Stop:      0 1 6
# Short-Description: $name (added by Feather OS)
### END INIT INFO
# Under runit the runit service does this job instead.
[ "\$(cat /proc/1/comm)" = runit ] && [ -e "$SVDIR/$name" ] && exit 0
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin
PID=/run/$name.pid
case "\$1" in
  start) modprobe tun 2>/dev/null; mkdir -p /run/tailscale /var/lib/tailscale
         start-stop-daemon --start --oknodo --background --make-pidfile --pidfile \$PID --chuid $user --startas $1 -- ${*:2} ;;
  stop)  start-stop-daemon --stop --oknodo --retry 5 --pidfile \$PID ;;
  restart) "\$0" stop; "\$0" start ;;
  status) start-stop-daemon --status --pidfile \$PID ;;
  *) echo "Usage: \$0 start|stop|restart|status"; exit 1 ;;
esac
EOF
        chmod 755 "/etc/init.d/$name"
        update-rc.d "$name" defaults >/dev/null
    fi
    if [ "$INIT" = runit ]; then
        ln -sfn "/etc/sv/$name" "$SVDIR/$name"
        sleep 6
        sv restart "$SVDIR/$name" >/dev/null || echo "Note: $name will start after the next reboot."
    else
        "/etc/init.d/$name" restart
    fi
    echo "  $name"
}

if command -v tailscaled >/dev/null; then
    NEEDED=1
    if [ "$INIT" = runit ] && [ -e "$SVDIR/tailscaled" ]; then NEEDED=0; fi
    if [ "$INIT" = init ] && [ -e /etc/init.d/tailscaled ]; then NEEDED=0; fi
    if [ -e /etc/feather/owns-tailscaled ]; then NEEDED=1; fi
    if [ "$NEEDED" = 1 ]; then
        touch /etc/feather/owns-tailscaled
        service_add tailscaled root "$(command -v tailscaled)" --state=/var/lib/tailscale/tailscaled.state --socket=/run/tailscale/tailscaled.sock
    fi
fi
service_add featherd root /usr/share/feather/bin/featherd
service_add feather-web feather-web /usr/share/feather/bin/feather-web

if ! network_ok; then
    say "Checking Wi-Fi"
    network_warning
    if ! other_network && [ -x /usr/sbin/connmand ] &&
       ask "Turn ConnMan, antiX's network service, on now and at every start?" y; then
        if [ "$INIT" = runit ]; then
            rm -f /etc/sv/connman/down
            [ -e "$SVDIR/connman" ] || ln -sfn /etc/sv/connman "$SVDIR/connman"
            sleep 6
            sv up "$SVDIR/connman" || true
        else
            update-rc.d connman defaults >/dev/null || true
            update-rc.d connman enable >/dev/null || true
            /etc/init.d/connman start || true
        fi
        sleep 5
        if on_bus net.connman; then
            echo "ConnMan is running."
        elif [ "$INIT" = runit ]; then
            echo "ConnMan did not start. Keep these lines:"
            sv status "$SVDIR/dbus" "$SVDIR/connman" || true
            tail -n 15 /var/log/runit/connman/current 2>/dev/null || true
        else
            echo "ConnMan did not start. Keep these lines:"
            /etc/init.d/connman status || true
        fi
    fi
fi

say "Done"
cat <<EOF
Next:
  1. Connect this computer to Tailscale:   sudo tailscale up
  2. Restart the computer:                 sudo reboot
  3. Log in as '$CHILD' to see Feather.
  4. From your phone (with Tailscale on):  http://THIS-COMPUTERS-TAILSCALE-IP:8787
     The address is printed by:            tailscale ip -4
  5. Updates: see Software Update on the dashboard. A public repository needs nothing more.
EOF
[ "$CAN_BUILD" = 1 ] || echo "Remember: the compiler was not installed (see the warning above)."
