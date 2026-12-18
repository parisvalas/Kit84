#!/bin/bash
# Builds Kit84-macOS-Installer.pkg: AU -> /Library/Audio/Plug-Ins/Components, VST3 -> /Library/Audio/Plug-Ins/VST3
set -euo pipefail
P=Kit84; ID=com.parisvalas.kit84; VER=1.0.0
ART=build/${P}_artefacts/Release
W=$(mktemp -d)
mkpart () { # name bundlePath installLocation
  mkdir -p "$W/$1/root"; cp -R "$2" "$W/$1/root/"
  # non-relocatable, so the installer never "moves" the update onto some other copy of the bundle
  cat > "$W/$1/comp.plist" <<PL
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><array><dict>
  <key>RootRelativeBundlePath</key><string>$(basename "$2")</string>
  <key>BundleIsRelocatable</key><false/>
  <key>BundleIsVersionChecked</key><false/>
  <key>BundleHasStrictIdentifier</key><false/>
  <key>BundleOverwriteAction</key><string>upgrade</string>
</dict></array></plist>
PL
  pkgbuild --root "$W/$1/root" --component-plist "$W/$1/comp.plist" --identifier "$ID.$1" --version "$VER" \
           --install-location "$3" "$W/$1.pkg"
}
mkpart au   "$ART/AU/$P.component" /Library/Audio/Plug-Ins/Components
mkpart vst3 "$ART/VST3/$P.vst3"    /Library/Audio/Plug-Ins/VST3
productbuild --package "$W/au.pkg" --package "$W/vst3.pkg" "$P-macOS-Installer.pkg"
