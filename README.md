# FASVAKT 1.1.1 – Hybridinstrument
Egen DSP, inget samplat eller kopierat ljud. Framför allt korta, mörka
rytmiska syntslag, organiska perkussiva rörelser och dub-stabs för minimal techno.
312 fabriksrecept i 18 ljudmappar. De 240 äldre recepten har samma ID och ljud,
bland annat **Deep Chord / Basement Dry**. 72 nya ljud fördelas på sex mappar
med 12 i varje: Basement Chords, Offbeat Dub, Muted Plucks, Ghost Textures,
Tonal Fragments och Dry Sequences. Prova **Basement Chords / Dry Cellar**
för torrt, djupt ackordspel. De nya fabriksrecepten använder enbart egen syntes.
Välj mapp och ljud
högst upp, eller bläddra med **‹ / ›**. Pilarna går runt i den valda mappen,
inte vidare till nästa. Egna presets sparas som tidigare i din DAW.
Spela MIDI eller
slå på den 16-stegs host-synkroniserade sequencern. Varje steg kan ha egna toner,
cent, velocity, gate, sannolikhet, 1–4 ratchets, slide, individuell mikrotiming och två parameterlås
(Cutoff/Drive: −1 = av). Scala .scl, 19 och 24 EDO och tonartslås.
**SLUMPA LJUD** byter klang inom mappen utan att ändra frasen. **VARIERA** gör en mindre klangändring i det aktuella ljudet, också utan att ändra frasen. **SLUMPA MÖNSTER**, **SLUMPA GROOVE** och **SLUMPA MOD** ändrar varsin del separat. **ÅNGRA** tar tillbaka senaste åtgärden. DENSITY formar repetitiva fyra-stegsceller; CHAOS låter enstaka accenter muteras mjukt vid sista takten i fyrataktsfrasen. Tonarten och skalan låses.
Gränssnittet är skalbart, med sparad SV/EN-knapp. MORPH blandar nuvarande ljud med valt mål. MORPH PRESET har kvar sitt befintliga
0–239-intervall och sin automation. TONAL TARGET är 0 för det äldre målet eller
1–72 för de nya mapparna i ordning. Värdprogrammets 240 befintliga programsiffror
är oförändrade; de 72 nya ljuden väljs i pluginens browser och sparas i projektet. Sequencer-MIDI-utgång skickar närmaste halvton; mikrotonaliteten renderas i den egna ljudmotorn.
Ren grundsignal, valbar mild asymmetrisk drive, DC-blockering, mjuka parameterövergångar och rundad slutbegränsning. ANALOG DRIFT styr individuella mjuka VCO-avvikelser, långsam filter/amp-vandring, fasvariation i FREE-läge och små nya komponentvariationer per anslag (0 % är stabilt och repeterbart). Två oberoende filter, serial/parallel/split, tre oscillatorer, sub/noise,
klassisk syntes, hypersaw, puls, mipmappad, bandbegränsad wavetable-morph,
FM genom fasmodulation, tre ADSR, tre LFO:er med fria/tempo-synkroniserade hastigheter, fyra vågformer och valbara modulationsdestinationer, makron, delay och reverb.

## Installera på Intel-Mac
1. Packa upp **hela** ZIP-paketet från GitHub Actions.
2. Dubbelklicka `installera.command` (installerar både VST3 och CLAP).
3. Starta Bitwig, gör Rescan under Settings → Locations → Plug-ins.

Ingen betald Apple Developer ID / notarisation behövs för den lokala installationen.
Installeraren kontrollerar Intel-arkitektur och bundle-ID, tar säkerhetskopia av
tidigare versioner av nya FASVAKT Rhythm och verifierar ad-hoc-signatur. En eventuell äldre FASVAKT med annan plugin-ID lämnas orörd; nya plugin installeras sidledes som FASVAKT-Rhythm.vst3. Endast den installerade kopians
karantänattribut tas bort. Gatekeeper stängs inte av globalt. Om macOS frågar om
tillåtelse att öppna själva scriptet, kontrollera källan innan du väljer Öppna.

## Bygg/test
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=x86_64
cmake --build build --config Release --target FASVAKT_VST3 FASVAKT_CLAP FasvaktTests FasvaktPluginTests -j 3
ctest --test-dir build -C Release --output-on-failure
```
`FASVAKT_CORE_ONLY=ON` bygger DSP-tester utan JUCE. VST3/CLAP/UI/Bitwig-prov på Intel
måste verifieras separat. Ny unik pluginidentitet för att äldre DAW-sessioner inte ska förväxla pluggar.
