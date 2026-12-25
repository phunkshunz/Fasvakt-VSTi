#pragma once
#include "FasEngine.h"
namespace fas {
struct Preset{const char* name;int mode;float amount,troghet,mono,maxMs;int pol;};
// Stable first twelve names and indices. Tool presets, not synth sounds.
// Each recipe defines explicit independent bounds; role/group and output trim never change.
inline constexpr Preset kPresets[]={
 {"VAKTEN",Bas,.60f,1.5f,0,12,0},
 {"BARA VÄND",Bas,1.f,1.5f,0,0,0},
 {"BARA MONO",Bas,1.f,1.5f,120,0,1},
 {"SUBVAKT",Sub,.70f,2.f,90,8,0},
 {"RULLANDE BAS",Bas,.80f,1.f,100,10,0},
 {"RUMBLE",Sub,.80f,2.5f,120,8,0},
 {"ACIDLINJE",Bred,.55f,.8f,0,5,0},
 {"LÅNG SUBTON",Sub,.85f,3.5f,80,10,0},
 {"SNABB VAKT",Bas,.75f,.4f,0,8,0},
 {"TRÖG VAKT",Bas,.75f,4.5f,0,12,0},
 {"HELA BOTTEN",Bred,.75f,1.5f,0,10,0},
 {"HÅRT LÅS",Bas,1.f,1.2f,120,15,0}
};
inline constexpr int kNumPresets=(int)(sizeof kPresets/sizeof kPresets[0]);
}
