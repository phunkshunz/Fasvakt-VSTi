# FASVAKT 1.0.1 – Hybridinstrument
Egen DSP, inget samplat eller kopierat ljud. Framför allt korta, mörka
rytmiska syntslag, organiska perkussiva rörelser och dub-stabs för minimal techno.
240 fabriksrecept, 12 ljudroller × 5 karaktärer × 4 variationer. Spela MIDI eller
slå på den 16-stegs host-synkroniserade sequencern. Varje steg kan ha egna toner,
cent, velocity, gate, sannolikhet, 1–4 ratchets, slide, individuell mikrotiming och två parameterlås
(Cutoff/Drive: −1 = av). Scala .scl, 19 och 24 EDO och tonartslås.
Separat rollstyrd randomisering för Sound, Pattern, Groove och Modulation, plus Vary/Undo. DENSITY formar repetitiva fyra-stegsceller; CHAOS låter enstaka accenter muteras mjukt vid sista takten i fyrataktsfrasen. Tonarten och skalan låses.
Gränssnittet är skalbart, med sparad SV/EN-knapp. MORPH blandar nuvarande ljud med valfri av de 240 fabriksrecepten. Sequencer-MIDI-utgång skickar närmaste halvton; mikrotonaliteten renderas i den egna ljudmotorn.
Ren grundsignal, valbar kontrollerad drive, mjuka parameterövergångar och rundad slutbegränsning. Två oberoende filter, serial/parallel/split, tre oscillatorer, sub/noise,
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
