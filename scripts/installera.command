#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
NAME=FASVAKT
ROOT="$HOME/Library/Audio/Plug-Ins"
VST3="$ROOT/VST3"; CLAP="$ROOT/CLAP"
SOURCE_V="$PWD/$NAME.vst3"; SOURCE_C="$PWD/$NAME.clap"
DEST_V="$VST3/$NAME.vst3"; DEST_C="$CLAP/$NAME.clap"
ID_V="com.phunkshunz.fasvakt.rhythm"; ID_C="com.phunkshunz.fasvakt.rhythm.clap"
if [ "$(uname -s)" != Darwin ]; then echo "Installeraren är endast för macOS."; exit 1; fi
identifier() { /usr/libexec/PlistBuddy -c 'Print CFBundleIdentifier' "$1/Contents/Info.plist" 2>/dev/null || true; }
check_source() {
 [ -f "$1/Contents/MacOS/$NAME" ] || { echo "Installationspaketet saknar $1. Packa upp hela ZIP-filen."; exit 1; }
 [ "$(identifier "$1")" = "$2" ] || { echo "Fel pluginidentifierare för $1. Avbryter."; exit 1; }
 /usr/bin/lipo "$1/Contents/MacOS/$NAME" -verify_arch x86_64 || { echo "Paketet saknar Intel-versionen."; exit 1; }
}
check_source "$SOURCE_V" "$ID_V"; check_source "$SOURCE_C" "$ID_C"
mkdir -p "$VST3" "$CLAP"
if [ -e "$DEST_V" ] && [ "$(identifier "$DEST_V")" != "$ID_V" ]; then
 echo "Äldre FASVAKT VST3 lämnas orörd."; DEST_V="$VST3/FASVAKT-Rhythm.vst3"
fi
if [ -e "$DEST_C" ] && [ "$(identifier "$DEST_C")" != "$ID_C" ]; then
 echo "Äldre FASVAKT CLAP lämnas orörd."; DEST_C="$CLAP/FASVAKT-Rhythm.clap"
fi
if [ -e "$DEST_V" ] && [ "$(identifier "$DEST_V")" != "$ID_V" ]; then echo "En annan plugin använder alternativt VST3-namn. Avbryter."; exit 1; fi
if [ -e "$DEST_C" ] && [ "$(identifier "$DEST_C")" != "$ID_C" ]; then echo "En annan plugin använder alternativt CLAP-namn. Avbryter."; exit 1; fi
TMP="$(mktemp -d "$ROOT/.FASVAKT-install.XXXXXX")"
DONE=0;NEW_V=0;NEW_C=0
cleanup() {
 if [ "$DONE" = 0 ]; then
   if [ "$NEW_V" = 1 ]; then rm -rf "$DEST_V"; fi
   if [ "$NEW_C" = 1 ]; then rm -rf "$DEST_C"; fi
   if [ -e "$TMP/old.vst3" ] && [ ! -e "$DEST_V" ]; then mv "$TMP/old.vst3" "$DEST_V"; fi
   if [ -e "$TMP/old.clap" ] && [ ! -e "$DEST_C" ]; then mv "$TMP/old.clap" "$DEST_C"; fi
 fi
 rm -rf "$TMP"
}
trap cleanup EXIT
ditto "$SOURCE_V" "$TMP/new.vst3"; ditto "$SOURCE_C" "$TMP/new.clap"
for package in "$TMP/new.vst3" "$TMP/new.clap"; do
 /usr/bin/codesign --verify --deep --strict "$package" 2>/dev/null || /usr/bin/codesign --force --deep --sign - "$package"
 /usr/bin/codesign --verify --deep --strict "$package"
 xattr -dr com.apple.quarantine "$package" 2>/dev/null || true
done
BACKUP="$HOME/Library/Application Support/Phunkshunz/FASVAKT/Backups"; STAMP="$(date +%Y%m%d-%H%M%S)-$$"
if [ -e "$DEST_V" ] || [ -e "$DEST_C" ]; then mkdir -p "$BACKUP"; fi
if [ -e "$DEST_V" ]; then ditto "$DEST_V" "$BACKUP/FASVAKT-$STAMP.vst3"; mv "$DEST_V" "$TMP/old.vst3"; fi
if [ -e "$DEST_C" ]; then ditto "$DEST_C" "$BACKUP/FASVAKT-$STAMP.clap"; mv "$DEST_C" "$TMP/old.clap"; fi
mv "$TMP/new.vst3" "$DEST_V"; NEW_V=1
mv "$TMP/new.clap" "$DEST_C"; NEW_C=1
DONE=1
echo "FASVAKT VST3 och CLAP installerade."
echo "$DEST_V"
echo "$DEST_C"
echo "Starta Bitwig och gör Rescan under Settings > Locations > Plug-ins."
