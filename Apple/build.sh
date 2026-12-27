#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
out="$PWD/build"
mkdir -p "$out/Payload"
common=(-project Pidge.xcodeproj -configuration Release "SYMROOT=$out/products" "OBJROOT=$out/intermediates")
fail=0
if xcodebuild "${common[@]}" -target Pidge -sdk macosx ARCHS=arm64 CODE_SIGNING_ALLOWED=NO build; then
 app="$out/products/Release/Pidge.app"
 codesign --force --sign - "$app"
 codesign --verify --strict "$app"
 lipo "$app/Contents/MacOS/Pidge" -verify_arch arm64
 ditto -c -k --keepParent "$app" "$out/Pidge-M1.zip"
else fail=1; fi
if xcodebuild "${common[@]}" -target "Pidge Home" -sdk iphoneos CODE_SIGNING_ALLOWED=NO build; then
 ditto "$out/products/Release-iphoneos/Pidge Home.app" "$out/Payload/Pidge Home.app"
 lipo "$out/Payload/Pidge Home.app/Pidge Home" -verify_arch arm64
 ditto -c -k --keepParent "$out/Payload" "$out/Pidge-Home-unsigned.ipa"
else fail=1; fi
exit "$fail"
