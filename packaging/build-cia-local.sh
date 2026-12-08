#!/usr/bin/env bash
# Local packaging.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${MAKEROM:?Set MAKEROM to trusted local makerom-v0.18.3 executable}"
: "${BANNERTOOL:?Set BANNERTOOL to trusted local bannertool v1.2.2 executable}"
: "${SAMPLER_UNIQUE_ID:?Set a confirmed unused homebrew title UniqueId (0xF8D24 for this application)}"
[[ "$SAMPLER_UNIQUE_ID" =~ ^0[xX][0-9A-Fa-f]{5}$ ]] || { echo 'UniqueId must be five hex digits prefixed by 0x' >&2; exit 1; }
(( SAMPLER_UNIQUE_ID >= 0xF0000 && SAMPLER_UNIQUE_ID <= 0xFFFFF && SAMPLER_UNIQUE_ID != 0xF8D23 )) || { echo 'Use a distinct project homebrew UniqueId, not Pocket Studio' >&2; exit 1; }
test -x "$MAKEROM" && test -x "$BANNERTOOL"
make -j2
mkdir -p dist build/cia
sed "s/@UNIQUE_ID@/$SAMPLER_UNIQUE_ID/" packaging/pocket-sampler.rsf.in > build/cia/pocket-sampler.rsf
python3 packaging/assets.py
"$BANNERTOOL" makesmdh -s 'Pocket Sampler' -l 'Pocket Sampler Native Test 01' -p 'Pocket Sampler' -i build/cia/icon.png -o build/cia/icon.icn
"$BANNERTOOL" makebanner -i build/cia/banner.png -a build/cia/banner.wav -o build/cia/banner.bnr
"$MAKEROM" -f cia -target t -exefslogo -o dist/pocket-sampler-native-test01.cia -elf build/pocket-sampler.elf -rsf build/cia/pocket-sampler.rsf -icon build/cia/icon.icn -banner build/cia/banner.bnr -major 0 -minor 1 -micro 0
python3 packaging/check-cia.py dist/pocket-sampler-native-test01.cia
(cd dist && sha256sum pocket-sampler-native-test01.cia > SHA256SUMS.txt)
echo 'Package built; target verification pending.'
