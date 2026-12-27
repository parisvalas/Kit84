#!/bin/bash
# Signs the Mac bundles, then the .pkg, and has Apple notarize it.
#   ./installer/sign-mac.sh bundles   before make-pkg.sh
#   ./installer/sign-mac.sh pkg       after make-pkg.sh
# Without the MAC_CERTS_P12 secret it only signs ad hoc, which is fine for testing but not for downloads.
set -euo pipefail
P=Kit84; ART=build/${P}_artefacts/Release; KC="${RUNNER_TEMP:-/tmp}/sign.keychain-db"
if [ -z "${MAC_CERTS_P12:-}" ]; then
  echo "::warning::No signing certificate set. The Mac build is unsigned."
  if [ "$1" = bundles ]; then for b in "$ART/AU/$P.component" "$ART/VST3/$P.vst3" "$ART/Standalone/$P.app"; do codesign --force --deep -s - "$b"; done; fi
  exit 0
fi
ident () { security find-identity -v "$KC" | grep "$1" | head -1 | awk '{print $2}'; }
if [ "$1" = bundles ]; then
  PW=$(uuidgen);   security create-keychain -p "$PW" "$KC"; security set-keychain-settings -lut 21600 "$KC"; security unlock-keychain -p "$PW" "$KC"
  while IFS= read -r line; do [ -n "$line" ] || continue   # one certificate per line
    printf %s "$line" | base64 --decode > "$RUNNER_TEMP/certs.p12"
    security import "$RUNNER_TEMP/certs.p12" -k "$KC" -P "$MAC_CERTS_PASSWORD" -T /usr/bin/codesign -T /usr/bin/productsign
  done <<< "$MAC_CERTS_P12"
  rm -f "$RUNNER_TEMP/certs.p12"
  security set-key-partition-list -S apple-tool:,apple:,codesign: -s -k "$PW" "$KC" > /dev/null
  security list-keychains -d user -s "$KC" login.keychain-db
  ID=$(ident "Developer ID Application"); [ -n "$ID" ] || { echo "::error::No Developer ID Application certificate in the .p12"; exit 1; }
  for b in "$ART/AU/$P.component" "$ART/VST3/$P.vst3" "$ART/Standalone/$P.app"; do
    codesign --force --deep --options runtime --timestamp --keychain "$KC" -s "$ID" "$b"; codesign --verify --strict "$b"
  done
else
  ID=$(ident "Developer ID Installer"); [ -n "$ID" ] || { echo "::error::No Developer ID Installer certificate in the .p12"; exit 1; }
  productsign --keychain "$KC" --sign "$ID" "$P-macOS-Installer.pkg" signed.pkg; mv signed.pkg "$P-macOS-Installer.pkg"
  xcrun notarytool submit "$P-macOS-Installer.pkg" --apple-id "$APPLE_ID" --team-id "$APPLE_TEAM_ID" --password "$APPLE_APP_PASSWORD" --wait
  xcrun stapler staple "$P-macOS-Installer.pkg"
  spctl --assess --type install -v "$P-macOS-Installer.pkg"
fi
