#!/usr/bin/env bash
# Smoke test of the Linux package in a clean ubuntu:24.04 container (no Qt, no
# MediaInfo installed). Run by scripts/deploy-linux.ps1:
#   docker run --rm -v <repo>/deploy-linux:/pkg:ro -v <repo>/docker:/scripts:ro ubuntu:24.04 \
#       bash /scripts/verify-linux-package.sh
set -euo pipefail
export LANG=C.UTF-8
mkdir -p /t && cd /t
tar xzf /pkg/matryoshkav2-*-linux-x86_64.tar.gz
cd matryoshkav2-*-linux-x86_64

echo "== Libraries with typical desktop packages"
apt-get update -qq && apt-get install -y -qq libgl1 libegl1 libfontconfig1 libx11-xcb1 \
    libwayland-client0 libwayland-cursor0 libwayland-egl1 >/dev/null
missing="$(find bin lib plugins qml -type f \( -name '*.so*' -o -path 'bin/matryoshkav2' \) -print0 |
           xargs -0 ldd 2>/dev/null | grep 'not found' | sort -u || true)"
if [ -n "$missing" ]; then echo "MISSING:"; echo "$missing"; exit 1; fi
echo "no missing libraries"

# A private data folder: the test never touches a real user's library.
export MATRYOSHKA_DATA_DIR=/t/data

echo "== Start (offscreen platform)"
set +e
QT_QPA_PLATFORM=offscreen timeout 6 ./matryoshkav2; code=$?
set -e
echo "exit code: $code (124 = still running after 6 s -> started fine)"
[ "$code" -eq 124 ]
[ -d /t/data ] || { echo "data folder not created"; exit 1; }

echo "== Start on a real X server (xcb platform plugin, via Xvfb)"
apt-get install -y -qq xvfb xauth >/dev/null
set +e
xvfb-run -a sh -c 'timeout 6 ./matryoshkav2'; code=$?
set -e
echo "exit code: $code"
[ "$code" -eq 124 ]
echo "== ALL CHECKS PASSED"
