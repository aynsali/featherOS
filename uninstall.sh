#!/bin/bash
# Removes Feather OS, including the update token and key. The child's account and files stay. Tailscale and the installed packages stay,
# including the one library antiX would normally block (/etc/apt/preferences.d/00feather-libsystemd0).
#   sudo ./uninstall.sh           keep XP, coins and the parent password
#   sudo ./uninstall.sh --purge   delete those too
set -u
[ "$(id -u)" = 0 ] || { echo "Run it with sudo."; exit 1; }
names="featherd feather-web"
[ -e /etc/feather/owns-tailscaled ] && echo "The Tailscale service stays, so the computer remains on your tailnet."
for name in $names; do
    for d in /etc/service /etc/runit/runsvdir/current /etc/runit/runsvdir/default; do
        if [ -L "$d/$name" ]; then sv down "$d/$name" >/dev/null 2>&1; rm -f "$d/$name"; fi
    done
    [ -x "/etc/init.d/$name" ] && "/etc/init.d/$name" stop >/dev/null 2>&1
    update-rc.d -f "$name" remove >/dev/null 2>&1
    rm -rf "/etc/sv/$name" "/etc/init.d/$name"
done
# the power button goes back to antiX's own handlers (after featherd has stopped, so it is not taken again)
[ -x /usr/local/sbin/feather-button ] && /usr/local/sbin/feather-button unwire
rm -f /usr/local/sbin/feather-button
rm -rf /etc/feather/acpi
CHILD=$(cat /etc/feather/child 2>/dev/null || true)
LESSONS=$(cat /etc/feather/content-dir 2>/dev/null || echo /featherOS)
if [ -n "$CHILD" ]; then
    H=$(getent passwd "$CHILD" | cut -d: -f6)
    for f in .xsession .xinitrc; do
        chattr -i "$H/$f" 2>/dev/null
        if grep -q feather-session "$H/$f" 2>/dev/null; then
            rm -f "$H/$f"
            [ -e "$H/$f.before-feather" ] && mv "$H/$f.before-feather" "$H/$f"
        fi
    done
fi
LOGIN_CONF=$(cat /etc/feather/login-conf 2>/dev/null || true)
if [ -n "$LOGIN_CONF" ] && [ -e "$LOGIN_CONF" ]; then
    sed -i '/^# >>> Feather OS/,/^# <<< Feather OS/d' "$LOGIN_CONF"
fi
rm -rf /usr/share/feather /usr/share/feather.previous /usr/share/feather.new /usr/share/themes/Feather /var/spool/feather-upload
rm -rf /usr/share/slimski/themes/feather /usr/local/share/fonts/feather
rm -f /usr/local/sbin/feather-update /etc/feather/update-token /etc/feather/release.signers /etc/feather/update.json
rm -f /usr/local/bin/feather-session /usr/local/bin/feather-ctl /usr/local/bin/feather-login /etc/X11/Xsession.d/98feather-session
rm -f /etc/sudoers.d/zz-feather-child /etc/feather/login-conf /etc/feather/atlogin.orig
# the learning apps and games, and the YouTube downloader
for name in $(dpkg-query -W -f '${db:Status-Abbrev} ${Package}\n' 'feather-app-*' 2>/dev/null | awk '$1 != "un" {print $2}'); do
    dpkg --purge "$name" >/dev/null
done
# the compiler goes back to being usable by everyone
while read -r tool; do
    [ -n "$tool" ] && dpkg-statoverride --remove "$tool" >/dev/null 2>&1 && chmod 755 "$tool"
done < <(cat /etc/feather/blocked-tools 2>/dev/null)
rm -rf /etc/feather/blocked-tools /var/cache/feather-build
id feather-build >/dev/null 2>&1 && userdel feather-build 2>/dev/null
rm -rf /var/lib/feather-ytdlp
id feather-dl >/dev/null 2>&1 && userdel feather-dl 2>/dev/null
if [ "${1:-}" = --purge ]; then
    rm -rf /var/lib/featherOS /var/lib/feather /var/lib/feather-classes /etc/feather/config.json /etc/feather/child /etc/feather/parent.json /etc/feather/content-dir
fi
[ -d "$LESSONS" ] && echo "Lesson videos stay in $LESSONS. Delete that folder yourself if you no longer want them."
echo "Feather is removed."
