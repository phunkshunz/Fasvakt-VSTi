#!/bin/bash
# Installerar FASVAKT (eller FASVAKT DEMO). Kör från Terminal:  bash installera.command
set -e
cd "$(dirname "$0")"

VST3="$HOME/Library/Audio/Plug-Ins/VST3"
AU="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3" "$AU"
shopt -s nullglob

for p in *.vst3; do
  rm -rf "$VST3/$p"; cp -R "$p" "$VST3/"
  # Pluginet är osignerat, så macOS spärrar det. Detta tar bort spärren.
  xattr -dr com.apple.quarantine "$VST3/$p" 2>/dev/null || true
  echo "VST3: $p"
done
for p in *.component; do
  rm -rf "$AU/$p"; cp -R "$p" "$AU/"
  xattr -dr com.apple.quarantine "$AU/$p" 2>/dev/null || true
  echo "AU:   $p"
done

echo ""
echo "Klart! Pluginen ligger nu i:"
echo "  $VST3"
echo "Stäng Bitwig helt och starta igen. FASVAKT finns bland effekterna."
echo "Lägg FASVAKT på basen, skicka kicken till sidechain och vrid på ratten."
