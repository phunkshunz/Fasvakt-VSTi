#pragma once

// FASVAKT · presets. FASVAKT är ett verktyg som rättar, så här finns lägen för olika sorters bas
// i stället för en lång lista med klanger.

#include "FasEngine.h"

namespace fas
{
struct Preset
{
    const char* name;
    int mode;
    float amount, troghet;
};

inline constexpr Preset kPresets[] =
{
    { "VAKTEN", Bas, 0.60f, 1.5f },
    { "BARA VÄND", Bas, 0.10f, 1.5f },
    { "BARA MONO", Bas, 0.25f, 1.5f },
    { "SUBVAKT", Sub, 0.70f, 2.0f },
    { "RULLANDE BAS", Bas, 0.80f, 1.0f },
    { "RUMBLE", Sub, 1.00f, 2.5f },
    { "ACIDLINJE", Bred, 0.55f, 0.8f },
    { "LÅNG SUBTON", Sub, 0.85f, 3.5f },
    { "SNABB VAKT", Bas, 0.75f, 0.4f },
    { "TRÖG VAKT", Bas, 0.75f, 4.5f },
    { "HELA BOTTEN", Bred, 0.90f, 1.5f },
    { "HÅRT LÅS", Bas, 1.00f, 1.2f },
};

inline constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
} // namespace fas
