#!/bin/bash
# Construit Quai.app sans Xcode (swiftc + bundle à la main) et l'installe dans /Applications/Outils maison.
# Le moteur côté Ally (ally/quai_ally.py) est embarqué : l'app le redéploie sur l'Ally s'il a changé.
set -euo pipefail
cd "$(dirname "$0")"
APP="build/Quai.app"; RES="$APP/Contents/Resources"
echo "→ nettoyage"; rm -rf build && mkdir -p "$APP/Contents/MacOS" "$RES"
echo "→ vérification du moteur"; python3 -m py_compile ally/quai_ally.py
echo "→ compilation"
swiftc -O -swift-version 5 -parse-as-library -module-name Quai -framework AppKit -framework SwiftUI \
    App/Quai.swift -o "$APP/Contents/MacOS/Quai"
cp ally/quai_ally.py "$RES/quai_ally.py"
cp ally/sonde/sonde_manette.exe ally/sonde/SDL2-2.0.14.dll ally/sonde/SDL2-2.0.12.dll "$RES/"
[ -f icone/AppIcon.icns ] && cp icone/AppIcon.icns "$RES/AppIcon.icns"
cat > "$APP/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key><string>Quai</string>
    <key>CFBundleDisplayName</key><string>Quai</string>
    <key>CFBundleExecutable</key><string>Quai</string>
    <key>CFBundleIdentifier</key><string>com.quai.app</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleIconFile</key><string>AppIcon</string>
    <key>CFBundleShortVersionString</key><string>1.0</string>
    <key>CFBundleVersion</key><string>1</string>
    <key>LSMinimumSystemVersion</key><string>14.0</string>
    <key>LSApplicationCategoryType</key><string>public.app-category.utilities</string>
    <key>NSPrincipalClass</key><string>SilentApplication</string>
    <key>NSHighResolutionCapable</key><true/>
    <key>NSHumanReadableCopyright</key><string>Quai — outil personnel</string>
</dict>
</plist>
PLIST
printf 'APPL????' > "$APP/Contents/PkgInfo"
IDENTITE="Outils maison"
echo "→ signature"
if security find-identity -p codesigning 2>/dev/null | grep -q "$IDENTITE"; then
    codesign --force --deep --sign "$IDENTITE" "$APP" 2>&1 | sed 's/^/   /'
else
    codesign --force --deep --sign - "$APP" 2>&1 | sed 's/^/   /'
    echo "   certificat « $IDENTITE » introuvable : signature ad hoc"
fi
echo "→ installation"
DEST="/Applications/Outils maison"
mkdir -p "$DEST"
# Ne jamais fermer un Quai ouvert : il peut suivre une installation de plus
# d'une heure sur l'Ally (fermé ainsi en plein travail le 25/11/2026).
# On attend que Jean le quitte lui-même, puis on installe.
if pgrep -x Quai >/dev/null; then
    echo "   Quai est ouvert : la nouvelle version s'installera quand tu l'auras quitté."
    while pgrep -x Quai >/dev/null; do sleep 1; done   # 1 s : Jean le rouvre vite
fi
rm -rf "$DEST/Quai.app"
cp -R "$APP" "$DEST/Quai.app"
touch "$DEST/Quai.app"
echo "→ terminé : $DEST/Quai.app"
