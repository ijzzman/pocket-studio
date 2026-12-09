#!/usr/bin/env bash
set -euo pipefail
mkdir -p build/cia dist
tool_dir="$(mktemp -d)"
trap 'rm -rf "$tool_dir"' EXIT
curl --fail --location --retry 3 'https://github.com/3DSGuy/Project_CTR/releases/download/makerom-v0.18.3/makerom-v0.18.3-ubuntu_x86_64.zip' -o "$tool_dir/makerom.zip"
echo "6f36f77946742d2b8286a92d887e845e06d430998ed4a9c4856d8ea2d4eebd6f  $tool_dir/makerom.zip" | sha256sum -c -
unzip -oj "$tool_dir/makerom.zip" -d "$tool_dir"
curl --fail --location --retry 3 'https://github.com/Epicpkmn11/bannertool/releases/download/v1.2.2/bannertool.zip' -o "$tool_dir/bannertool.zip"
echo "e4259c08fe8944ebadd5f4b96f9a8603e5427338074cfc46323fbbc3410d51ed  $tool_dir/bannertool.zip" | sha256sum -c -
unzip -oj "$tool_dir/bannertool.zip" 'linux-x86_64/bannertool' -d "$tool_dir"
chmod +x "$tool_dir/makerom" "$tool_dir/bannertool"
sed 's/@UNIQUE_ID@/0xF8D24/' packaging/pocket-sampler.rsf.in > build/cia/pocket-sampler.rsf
python3 packaging/assets.py
"$tool_dir/bannertool" makesmdh -s "Pocket Sampler" -l "Pocket Sampler Audio Test 03" -p "Pocket Sampler" -i build/cia/icon.png -o build/cia/icon.icn
"$tool_dir/bannertool" makebanner -i build/cia/banner.png -a build/cia/banner.wav -o build/cia/banner.bnr
"$tool_dir/makerom" -f cia -target t -exefslogo -o dist/audio-test03.cia -elf build/pocket-sampler.elf -rsf build/cia/pocket-sampler.rsf -icon build/cia/icon.icn -banner build/cia/banner.bnr -major 0 -minor 2 -micro 1
python3 packaging/check-cia.py dist/audio-test03.cia
(cd dist && sha256sum audio-test03.cia > SHA256SUMS.txt)
