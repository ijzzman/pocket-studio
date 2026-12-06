#!/usr/bin/env bash
# Run in the selected build environment. Does not install software or print secrets.
set -eu
printf 'UTC: '; date -u +%FT%TZ
printf 'Kernel: '; uname -srm
if [ -r /etc/os-release ]; then grep -E '^(NAME|VERSION_ID)=' /etc/os-release; fi
for c in gcc clang wasm-ld node python3; do
  if command -v "$c" >/dev/null; then "$c" --version | head -n 1; else printf '%s: absent\n' "$c"; fi
done
arm="${DEVKITARM:-/opt/devkitpro/devkitARM}/bin/arm-none-eabi-gcc"
if [ -x "$arm" ]; then "$arm" --version; else echo 'ARM SDK not installed here'; fi
if command -v dkp-pacman >/dev/null; then dkp-pacman -Q; fi
