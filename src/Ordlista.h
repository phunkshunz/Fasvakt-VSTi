#pragma once

// FASVAKT: svensk text -> engelsk text. Nyckeln skrivs exakt som i koden.

namespace sprak
{
inline constexpr Par kOrdlista[] =
{
    { "KÖP FULLVERSIONEN (alla 12 lägen) ...", "BUY THE FULL VERSION (all 12 presets) ..." },
    { "VÄNDER", "FLIPS" },
    { "FLYTTAR", "SHIFTS" },
    { "BAS", "BASS" },
    { "BRED", "WIDE" },
    { "BOTTEN", "LOW END" },
    { "FLYTT", "SHIFT" },
    { "TRÖG", "SLOW" },
    { "UT", "OUT" },
    { "FRYS", "FREEZE" },
    { "NOLLA", "RESET" },
    { "KOPPLA KICKEN TILL SIDECHAIN", "ROUTE THE KICK TO SIDECHAIN" },
    { "VÄNTAR PÅ KICKEN", "WAITING FOR THE KICK" },
    { "Hur långt vakten får gå. Först mono och vändning, sedan får basen flyttas allt längre. På 0 rörs inget.", "How far the guard may go. Mono and polarity flip first, then the bass may be shifted further and further. At 0 nothing is touched." },
    { "Hur länge vakten lyssnar innan den bestämmer sig. Kort följer snabbt, lång står stadigt.", "How long the guard listens before it decides. Short follows quickly, long stands firm." },
    { "Nivå ut.", "Output level." },
    { "Vaktar det allra lägsta, under 90 Hz.", "Guards the very lowest, below 90 Hz." },
    { "Vaktar botten under 160 Hz. Passar de flesta basar.", "Guards the low end below 160 Hz. Suits most basses." },
    { "Vaktar upp till 300 Hz, för basar med mycket kropp.", "Guards up to 300 Hz, for basses with a lot of body." },
    { "Låser rättningen som den är nu. Slå på när det låter rätt, så rör den sig inte under låten.", "Locks the correction as it is now. Switch on when it sounds right, so it does not move during the track." },
    { "Glömmer det vakten har mätt och börjar lyssna om.", "Forgets what the guard has measured and starts listening again." },
    { "Föregående preset", "Previous preset" },
    { "Nästa preset", "Next preset" },
    { "Välj preset", "Choose preset" },
    { "AV", "OFF" },
    { "HÖR BOTTEN", "HEAR LOW END" },
    { "POL: AUTO", "POL: AUTO" },
    { "POL: NORMAL", "POL: NORMAL" },
    { "POL: VÄND", "POL: FLIPPED" },
    { "Botten under den här frekvensen läggs i mitten. Längst ner är mono av.", "The low end below this frequency is placed in the middle. All the way down, mono is off." },
    { "Så långt basen högst får flyttas när den stora ratten står i topp. 0 ger bara vändning.", "The furthest the bass may be shifted with the big knob at the top. 0 gives polarity flip only." },
    { "Din egen finjustering ovanpå vaktens flytt. Vrid tills botten sitter.", "Your own fine-tuning on top of the guard's shift. Turn until the low end sits." },
    { "AUTO: vakten väljer polaritet. NORMAL eller VÄND låser den.", "AUTO: the guard chooses polarity. NORMAL or FLIPPED locks it." },
    { "Lyssna bara på det vaktade området, kick och rättad bas tillsammans. Slå av när du är klar.", "Listen only to the guarded band, kick and corrected bass together. Switch off when you are done." },
};
} // namespace sprak
