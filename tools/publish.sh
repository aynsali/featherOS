#!/bin/bash
# Publish a new Feather version from YOUR OWN computer (not the child's).
#   bash tools/publish.sh 2.2.0 "What changed"
# It builds the programs, packs this folder, signs the pack with your release key and creates a
# GitHub release. Set FEATHER_KEY if your key is not ~/.ssh/feather_release.
set -euo pipefail
cd "$(dirname "$0")/.."
die() { echo "Error: $*" >&2; exit 1; }
VERSION=${1:-}; NOTES=${2:-}
[[ $VERSION =~ ^[0-9]+(\.[0-9]+){1,3}$ ]] || die 'give a version and notes, like: bash tools/publish.sh 2.2.0 "What changed"'
KEY=${FEATHER_KEY:-$HOME/.ssh/feather_release}
[ -f "$KEY" ] || die "no release key at $KEY. Make one with: ssh-keygen -t ed25519 -f $KEY -C feather-release"
command -v ssh-keygen >/dev/null || die "ssh-keygen is missing"
echo "$VERSION" > VERSION
if command -v cmake >/dev/null && [ "$(uname -s)" = Linux ]; then
    cmake -S . -B build
    cmake --build build -j2
elif [ "${AS_IS:-}" != 1 ]; then
    die "this computer cannot build the programs. If you changed nothing under src/, run again with AS_IS=1 in front."
fi
OUT=$(mktemp -d)
FOLDER=$(basename "$PWD")
mkdir "$OUT/feather-os-cpp"
tar -cf - --exclude=./build --exclude=./.git --exclude=__pycache__ . | tar -xf - -C "$OUT/feather-os-cpp"
tar -czf "$OUT/feather-os-cpp.tar.gz" -C "$OUT" feather-os-cpp
rm -rf "$OUT/feather-os-cpp"
ssh-keygen -Y sign -f "$KEY" -n feather-os "$OUT/feather-os-cpp.tar.gz"
if command -v gh >/dev/null; then
    gh release create "v$VERSION" "$OUT/feather-os-cpp.tar.gz" "$OUT/feather-os-cpp.tar.gz.sig" --title "Feather $VERSION" --notes "$NOTES"
    echo "Published $VERSION."
else
    echo "Now open your repository on github.com > Releases > Draft a new release:"
    echo "  tag v$VERSION, paste your notes, and attach both files in $OUT"
fi
