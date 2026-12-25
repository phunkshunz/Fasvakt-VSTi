#pragma once
#include "Presets.h"
namespace fas::demo {
inline constexpr bool allowed(int i) {
 if(i<0||i>=kNumPresets)return false;
 int rank=0;for(int k=0;k<i;++k)if(kPresets[k].mode==kPresets[i].mode)++rank;
 return rank<2;
}
inline constexpr int effective(int i,int mode) {
 if(allowed(i)&&kPresets[i].mode==mode)return i;
 for(int k=0;k<kNumPresets;++k)if(allowed(k)&&kPresets[k].mode==mode)return k;
 return 0;
}
inline void apply(Settings& s,int preset) {
 const auto& p=kPresets[effective(preset,s.mode)];
 s.troghet=p.troghet;s.monoHz=p.mono;s.maxMs=p.maxMs;s.extraMs=0;s.pol=p.pol;s.frys=false;s.restoreHold=false;
}
}
