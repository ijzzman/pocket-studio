#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
p=tools/preview
gcc -std=gnu11 -O2 -Wall -Wextra -Iinclude "$p/host.c" source/ui.c source/studio.c source/random.c -lm -o "$out/host"
"$out/host" "$out"
clang --target=wasm32 -std=gnu11 -O2 -nostdlib -ffreestanding -fno-builtin -I"$p/shim" -Iinclude "$p/bridge.c" "$p/shim.c" source/studio.c source/random.c source/ui.c -Wl,--no-entry -Wl,--export-all -Wl,--allow-undefined -Wl,--initial-memory=4194304 -o "$out/preview.wasm"
node "$p/verify.cjs" "$out"
mkdir -p dist
python3 "$p/embed.py" "$out/preview.wasm" dist/pocket-studio-preview.html
