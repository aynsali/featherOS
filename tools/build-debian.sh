#!/bin/bash
# Run on YOUR OWN computer (Arch or anything with podman or docker), from anywhere in the repository.
# It compiles Feather inside a Debian 13 container, the same system antiX 26 is built on, and puts the
# programs in bin/ with a note of the source they were made from. Commit bin/ with your change and the
# child's laptop installs these programs instead of compiling. If you skip this, the laptop compiles.
#   bash tools/build-debian.sh
set -euo pipefail
cd "$(dirname "$0")/.."
ENGINE=$(command -v podman || command -v docker) || { echo "Install podman first: sudo pacman -S podman"; exit 1; }
OWNER=
[ "$(basename "$ENGINE")" = docker ] && OWNER="$(id -u):$(id -g)"   # docker writes files as root
rm -rf ./bin
"$ENGINE" run --rm -v "$PWD":/src -e OWNER="$OWNER" docker.io/library/debian:trixie bash -euc '
    apt-get update
    apt-get install -y --no-install-recommends g++ cmake make pkg-config qt6-base-dev qt6-declarative-dev qt6-svg-dev \
        nlohmann-json3-dev libssl-dev libxcb1-dev libgtk-3-dev libwebkit2gtk-4.1-dev
    cmake -S /src -B /tmp/build
    cmake --build /tmp/build -j"$(nproc)"
    [ -z "$OWNER" ] || chown -R "$OWNER" /src/bin'
python3 -I tools/feather-update stamp . > bin/SOURCES.sha256
echo "Done. The programs in bin/ match the source as it is now. Commit them together with your change."
