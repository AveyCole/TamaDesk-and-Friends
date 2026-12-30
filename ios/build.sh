#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out="$PWD/build"
app="$out/Payload/Tama.app"
mkdir -p "$app"
sdk="$(xcrun --sdk iphoneos --show-sdk-path)"
xcrun --sdk iphoneos clang -arch arm64 -isysroot "$sdk" -miphoneos-version-min=15.0 \
 -O2 -fobjc-arc -fblocks -fvisibility=hidden -Wno-macro-redefined -Wno-deprecated-declarations \
 -DV1_TS_EXACT -DV1_REGB -DV1_BZ_HW -DV1_K1_PULL -DNOCRYPT -DUSE_FILE32API -Ivendor \
 -DTAMA_SMART -DT7_FASTRUN -DT7_VIDEO_CYCLES editions.c mini.c ura.c v7/bridge.c extended/smart_bridge.c extended/smart/unsp_core.c ios/Tama.m mac/core.c 3ds/s1port.c 3ds/s1/*.c \
 extended/machine.c extended/extra.c extended/pix/pix_{audio,cpu,hw,ppu,state,machine,pchost}.c \
 classic/{bridge,cpu,hw,tamalib}.c wii/t18/{t18cpu,t18soc}.c vendor/minizip/{ioapi,unzip}.c \
 -framework Foundation -framework UIKit -framework CoreGraphics -framework WebKit -framework UniformTypeIdentifiers -lz \
 -Wl,-dead_strip -o "$app/Tama"
cp Info.plist "$app"
ditto Art "$app/Art"
for spec in 'Icon60@2x:120' 'Icon60@3x:180' 'Icon76:76' 'Icon76@2x:152' 'Icon83.5@2x:167'; do
 sips -z "${spec#*:}" "${spec#*:}" AppIcon.png --out "$app/${spec%:*}.png" >/dev/null
done
plutil -lint "$app/Info.plist"
lipo "$app/Tama" -verify_arch arm64
xcrun vtool -show-build "$app/Tama" | grep -Ei 'platform[[:space:]]+ios'
ditto -c -k --keepParent "$out/Payload" "$out/Tama-iOS-unsigned.ipa"
