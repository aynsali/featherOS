#!/bin/bash
# Builds each learning app and game under apps/ as its own Debian package.
#   bash apps/build.sh [FOLDER]     the packages go into FOLDER (apps/dist when not given)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${1:-$HERE/dist}
VERSION=$(tr -d '[:space:]' < "$HERE/../VERSION")
# Two screen files with one name can be mixed up by Qt, and one of the screens then stays black.
TWICE=$(for f in "$HERE"/../qml/*.qml "$HERE"/*/*.qml "$HERE"/games/*/*.qml; do [ -f "$f" ] && basename "$f"; done | sort | uniq -d)
[ -z "$TWICE" ] || { echo "Two screen files share a name: $TWICE" >&2; exit 1; }
mkdir -p "$OUT"
WORK=$(mktemp -d)
trap 'rm -rf -- "${WORK:?}"' EXIT
for dir in "$HERE"/*/ "$HERE"/games/*/; do
    [ -f "$dir/app.json" ] || continue
    read -r ID KIND OWN < <(python3 -I -c 'import json,re,sys
a = json.load(open(sys.argv[1], encoding="utf-8"))
i = a["id"]
assert re.fullmatch(r"[a-z][a-z0-9-]{1,30}", i), "bad id"
v = str(a.get("version", ""))
assert re.fullmatch(r"(\d{1,6}(\.\d{1,6}){0,3})?", v), "bad version"
print(i, "games" if a["type"] == "game" else "education", v)' "$dir/app.json")
    ROOT=$WORK/$ID
    mkdir -p "$ROOT/DEBIAN" "$ROOT/usr/share/feather-apps/$ID"
    cp -r "$dir". "$ROOT/usr/share/feather-apps/$ID/"
    printf 'Package: feather-app-%s\nVersion: %s\nArchitecture: all\nSection: %s\nPriority: optional\nMaintainer: Feather OS <feather@localhost>\nDescription: Feather app: %s\n' \
        "$ID" "${OWN:-$VERSION}" "$KIND" "$ID" > "$ROOT/DEBIAN/control"
    chmod -R u=rwX,go=rX "$ROOT"
    dpkg-deb --root-owner-group --build "$ROOT" "$OUT/feather-app-${ID}_${OWN:-$VERSION}_all.deb" >/dev/null
    echo "  built feather-app-${ID}_${OWN:-$VERSION}_all.deb"
done
