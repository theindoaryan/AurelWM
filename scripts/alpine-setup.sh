#!/bin/sh
# AurelWM - Alpine Linux setup
#
# Installs the build dependencies, builds neuwld and neuswc from source,
# then builds and installs AurelWM with bmake and clang.
#
# Run from the repository root, as your normal user (it calls doas itself):
#   sh scripts/alpine-setup.sh
#
# Needs doas configured, e.g. in /etc/doas.d/doas.conf:
#   permit persist :wheel
set -eu

PREFIX=${PREFIX:-/usr/local}
BUILD=${XDG_CACHE_HOME:-$HOME/.cache}/aurelwm-build
NEUWLD_URL=https://git.sr.ht/~shrub900/neuwld
NEUSWC_URL=https://git.sr.ht/~shrub900/neuswc
ROOT=$(pwd)

say() { printf '\033[38;5;179m==>\033[0m %s\n' "$*"; }

[ -f "$ROOT/aurelwm.c" ] || { echo "run this from the AurelWM repository root" >&2; exit 1; }
command -v doas >/dev/null 2>&1 || { echo "doas is required (apk add doas)" >&2; exit 1; }

say "installing packages"
doas apk add --no-cache \
	bmake clang musl-dev linux-headers git pkgconf meson samurai \
	wayland-dev wayland-protocols libdrm-dev libinput-dev \
	libxkbcommon-dev pixman-dev eudev-dev fontconfig-dev freetype-dev \
	foot bemenu

PKG_CONFIG_PATH=$PREFIX/lib/pkgconfig:$PREFIX/lib64/pkgconfig:${PKG_CONFIG_PATH:-}
export PKG_CONFIG_PATH

fetch() { # url dir
	if [ -d "$2/.git" ]; then git -C "$2" pull --ff-only; else git clone --depth 1 "$1" "$2"; fi
}

mkdir -p "$BUILD"

say "building neuwld"
fetch "$NEUWLD_URL" "$BUILD/neuwld"
rm -rf "$BUILD/neuwld/build"
CC=clang meson setup "$BUILD/neuwld/build" "$BUILD/neuwld" --prefix="$PREFIX"
meson compile -C "$BUILD/neuwld/build"
doas meson install -C "$BUILD/neuwld/build"

say "building neuswc"
fetch "$NEUSWC_URL" "$BUILD/neuswc"
rm -rf "$BUILD/neuswc/build"
CC=clang meson setup "$BUILD/neuswc/build" "$BUILD/neuswc" --prefix="$PREFIX" \
	-Dinput=libinput -Dxwayland=disabled -Dextra=true -Dexample=false
meson compile -C "$BUILD/neuswc/build"
doas meson install -C "$BUILD/neuswc/build"

say "building AurelWM"
cd "$ROOT"
bmake clean
bmake
doas bmake install

say "done. From a TTY run:  swc-launch aurelwm"
