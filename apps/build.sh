#!/bin/bash
# Builds each learning app and game under apps/ as its own Debian package.
#   bash apps/build.sh [FOLDER]     the packages go into FOLDER (apps/dist when not given)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${1:-$HERE/dist}
VERSION=$(tr -d '[:space:]' < "$HERE/../VERSION")
mkdir -p "$OUT"
WORK=$(mktemp -d)
trap 'rm -rf -- "${WORK:?}"' EXIT
for dir in "$HERE"/*/ "$HERE"/games/*/; do
    [ -f "$dir/app.json" ] || continue
    read -r ID KIND < <(python3 -I -c 'import json,re,sys
a = json.load(open(sys.argv[1], encoding="utf-8"))
i = a["id"]
assert re.fullmatch(r"[a-z][a-z0-9-]{1,30}", i), "bad id"
print(i, "games" if a["type"] == "game" else "education")' "$dir/app.json")
    ROOT=$WORK/$ID
    mkdir -p "$ROOT/DEBIAN" "$ROOT/usr/share/feather-apps/$ID"
    cp -r "$dir". "$ROOT/usr/share/feather-apps/$ID/"
    printf 'Package: feather-app-%s\nVersion: %s\nArchitecture: all\nSection: %s\nPriority: optional\nMaintainer: Feather OS <feather@localhost>\nDescription: Feather app: %s\n' \
        "$ID" "$VERSION" "$KIND" "$ID" > "$ROOT/DEBIAN/control"
    chmod -R u=rwX,go=rX "$ROOT"
    dpkg-deb --root-owner-group --build "$ROOT" "$OUT/feather-app-${ID}_${VERSION}_all.deb" >/dev/null
    echo "  built feather-app-${ID}_${VERSION}_all.deb"
done
