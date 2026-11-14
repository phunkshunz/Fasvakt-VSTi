#!/bin/bash
# Installerar FASVAKT. Kör från Terminal:  bash installera.command
set -e
cd "$(dirname "$0")"

VST3="$HOME/Library/Audio/Plug-Ins/VST3"
AU="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3" "$AU"

rm -rf "$VST3/FASVAKT.vst3" "$AU/FASVAKT.component"
cp -R FASVAKT.vst3 "$VST3/"
cp -R FASVAKT.component "$AU/"

# Pluginet är osignerat, så macOS spärrar det. Detta tar bort spärren.
xattr -dr com.apple.quarantine "$VST3/FASVAKT.vst3" "$AU/FASVAKT.component" 2>/dev/null || true

echo ""
echo "Klart! FASVAKT ligger nu i:"
echo "  $VST3"
echo "Stäng Bitwig helt och starta igen. FASVAKT finns bland effekterna."
echo "Lägg FASVAKT på basen, skicka kicken till sidechain och vrid på ratten."
