# FASVAKT

MASKINHALLEN · ONE KNOB. FASVAKT ligger på basen och lyssnar på kicken via sidechain. Den mäter hur kickens och basens botten drar mot varandra och rättar basen så att de drar åt samma håll.

- **Ratten (LÅS):** hur långt vakten får gå. Först MONO och VÄNDER (polaritet), sedan FLYTTAR den basen upp till 12 ms.
- **Avläsning:** BOTTEN visar ungefär hur många dB botten som vunnits, FLYTT hur många ms basen är fördröjd.
- **Områden:** SUB (under 90 Hz), BAS (under 160 Hz), BRED (upp till 300 Hz).
- **TRÖG / UT / FRYS / NOLLA** under områdena.
- 12 presets. SV | EN-knapp, gemensam för alla MASKINHALLEN-maskiner.
- **Licens:** fullversionen låses upp med en nyckel från köpet (eller bundle-nyckeln). Utan nyckel går ljudet rakt igenom. Bara hashar av nycklarna finns i koden (`src/LicensPool.h`).
- **FASVAKT DEMO** (`-DFASVAKT_DEMO=ON`, workflow `demo.yml`, release `demo-senaste`): eget plugin, två lägen per grupp.

Kräver att kicken skickas till pluggens sidechain-ingång. Utan kick gör den bara mono-delen.

Det här repot hette tidigare koloss-VSTi. KOLOSS 0.1 finns kvar i historiken.

## Bygga

GitHub Actions bygger Mac (VST3 + AU), Windows (VST3) och Linux (VST3 + LV2) vid varje push till `main`.

Motortestet körs utan JUCE:

    g++ -std=c++17 -O2 -Isrc tests/engine_test.cpp -o engine_test && ./engine_test
