#!/bin/bash
# Builds <Name>-macOS-Installer.pkg with the Paris Valas Audio branding from installer/brand.
#   ./installer/make-pkg.sh <Name>
# Installs the AU to /Library/Audio/Plug-Ins/Components and, when FORMATS has vst3, the VST3 to /Library/Audio/Plug-Ins/VST3
set -euo pipefail
P=${1:-Kit84}; FORMATS=${FORMATS:-"au vst3"}; VER=1.0.0
ID=com.parisvalas.$(echo "$P" | tr A-Z a-z)
ART=build/${P}_artefacts/Release; BRAND=installer/brand
W=$(mktemp -d); mkdir -p "$W/pkgs" "$W/res"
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
           --install-location "$3" "$W/pkgs/$P-$1.pkg"
}
LINES=; CHOICES=
for f in $FORMATS; do
  case $f in
    au)   mkpart au "$ART/AU/$P.component" /Library/Audio/Plug-Ins/Components; T="$P for Logic Pro (Audio Unit)" ;;
    vst3) mkpart vst3 "$ART/VST3/$P.vst3" /Library/Audio/Plug-Ins/VST3; T="$P for other DAWs (VST3)" ;;
  esac
  LINES+="<line choice=\"$f\"/>"
  CHOICES+="<choice id=\"$f\" title=\"$T\"><pkg-ref id=\"$ID.$f\"/></choice><pkg-ref id=\"$ID.$f\" version=\"$VER\">$P-$f.pkg</pkg-ref>"
done
cp "$BRAND"/background-*.png "$BRAND"/*.html "$W/res/"
[ "$FORMATS" = au ] && CUSTOM=never || CUSTOM=allow
cat > "$W/dist.xml" <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>$P by Paris Valas Audio</title>
  <organization>com.parisvalas</organization>
  <options customize="$CUSTOM" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_anywhere="false" enable_currentUserHome="false" enable_localSystem="true"/>
  <volume-check><allowed-os-versions><os-version min="11.0"/></allowed-os-versions></volume-check>
  <background file="background-light.png" mime-type="image/png" alignment="bottomleft" scaling="none"/>
  <background-darkAqua file="background-dark.png" mime-type="image/png" alignment="bottomleft" scaling="none"/>
  <welcome file="welcome.html" mime-type="text/html"/>
  <conclusion file="conclusion.html" mime-type="text/html"/>
  <choices-outline>$LINES</choices-outline>
  $CHOICES
</installer-gui-script>
X
productbuild --distribution "$W/dist.xml" --resources "$W/res" --package-path "$W/pkgs" --version "$VER" "$P-macOS-Installer.pkg"
