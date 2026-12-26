#!/bin/bash
# Make the Mac installer: Packaged/ALTITUDE-<version>-mac.dmg, with a checksum next to it. Usage: Tools/dmg.sh [Shipping|Development]   (default Shipping)
#   BUILD=1        package the game first with Tools/package.sh
#   SIGN_ID="..."  sign for other Macs. Needs a "Developer ID Application" certificate; without it the app keeps its local signature
#   NOTARY="..."   name of a saved notarytool profile. Uploads the DMG to Apple to be checked, so nobody sees a warning
# Needs uv (https://docs.astral.sh/uv) for dmgbuild, which lays the window out without opening Finder.
set -euo pipefail; cd "$(dirname "$0")/.."; R="$PWD"; C="${1:-Shipping}"; APP="$R/Packaged/$C/ALTITUDE.app"
[ "${BUILD:-0}" = 1 ] && Tools/package.sh "$C"
[ -d "$APP" ] || { echo "No $C app yet. Run: BUILD=1 Tools/dmg.sh $C"; exit 1; }
command -v uv > /dev/null || { echo "uv is missing. Install it with: brew install uv"; exit 1; }
V="$(sed -n 's/^ProjectVersion=//p' Config/DefaultGame.ini | tr -d '\r')"; [ "$C" = Shipping ] && T="" || T="-dev"; OUT="$R/Packaged/ALTITUDE-$V-mac$T.dmg"
W="$(mktemp -d "${TMPDIR:-/tmp}/altdmg.XXXXXX")"; M="$W/mount"; trap 'hdiutil detach "$M" -quiet 2>/dev/null || true; rm -rf "$W"' EXIT
echo "1/4 copying the app"; cp -cR "$APP" "$W/ALTITUDE.app" 2>/dev/null || ditto "$APP" "$W/ALTITUDE.app"; find "$W/ALTITUDE.app" -name '.DS_Store' -delete; find "$W/ALTITUDE.app" -name '*.dSYM' -prune -exec rm -rf {} +
if [ -n "${SIGN_ID:-}" ]; then echo "    signing"; codesign --force --deep --options runtime --timestamp --entitlements Tools/Mac/altitude.entitlements --sign "$SIGN_ID" "$W/ALTITUDE.app"; else xattr -cr "$W/ALTITUDE.app"; codesign --force --deep --sign - "$W/ALTITUDE.app" 2>/dev/null; fi
codesign --verify --deep --strict "$W/ALTITUDE.app"
echo "2/4 making the DMG"; rm -f "$OUT" "$OUT.sha256"; ALT_APP="$W/ALTITUDE.app" ALT_ROOT="$R" ALT_FORMAT="${FORMAT:-ULFO}" uvx -q dmgbuild -s Tools/Mac/dmg_settings.py "ALTITUDE" "$OUT" > "$W/dmg.log" 2>&1 || { tail -20 "$W/dmg.log"; exit 1; }
if [ -n "${NOTARY:-}" ]; then echo "    sending to Apple for checking"; xcrun notarytool submit "$OUT" --keychain-profile "$NOTARY" --wait; xcrun stapler staple "$OUT"; fi
echo "3/4 opening it again to check"; hdiutil verify "$OUT" -quiet; mkdir -p "$M"; hdiutil attach "$OUT" -readonly -nobrowse -noautoopen -mountpoint "$M" -quiet; diff <(cd "$W/ALTITUDE.app" && find . -type f | LC_ALL=C sort) <(cd "$M/ALTITUDE.app" && find . -type f | LC_ALL=C sort) || { echo "The app inside the DMG is not complete"; exit 1; }; codesign --verify --deep --strict "$M/ALTITUDE.app"; [ -L "$M/Applications" ]; hdiutil detach "$M" -quiet
echo "4/4 checksum"; (cd "$R/Packaged" && shasum -a 256 "$(basename "$OUT")" | tee "$(basename "$OUT").sha256"); du -h "$OUT" | awk '{print "DMG OK, " $1}'
# GitHub takes files up to 2 GB. macOS can cut a DMG in two and open both as one, as long as they keep their names and lie side by side.
if [ -n "${SPLIT:-}" ]; then
	N="$(basename "$OUT" .dmg)"; P="$R/Packaged/Release"; rm -rf "$P"; mkdir -p "$P"; hdiutil segment -segmentSize 1900m -o "$P/$N.dmg" "$OUT" 2>&1 | grep -v WARNING
	hdiutil attach "$P/$N.dmg" -readonly -nobrowse -noautoopen -mountpoint "$M" -quiet; codesign --verify --deep --strict "$M/ALTITUDE.app"; hdiutil detach "$M" -quiet; (cd "$P" && shasum -a 256 "$N".* > SHA256.txt); echo "SPLIT OK, opened again from its parts:"; ls -la "$P" | awk 'NR>1 && $5>1000 {printf "  %s  %.0f MB\n", $NF, $5/1e6}'
fi
[ -n "${SIGN_ID:-}" ] || echo "Note: signed for this Mac only. On another Mac the first start needs System Settings > Privacy & Security > Open Anyway."
