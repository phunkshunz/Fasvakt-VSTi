#include "DemoPolicy.h"
#include <cassert>
#include <cstdio>
int main(){
 int count=0;int modeCounts[3]={};for(int i=0;i<fas::kNumPresets;++i)if(fas::demo::allowed(i)){++count;++modeCounts[fas::kPresets[i].mode];}
 assert(count==6&&modeCounts[0]==2&&modeCounts[1]==2&&modeCounts[2]==2);
 for(int m=0;m<3;++m)for(int i=-1;i<=fas::kNumPresets;++i){auto n=fas::demo::effective(i,m);assert(fas::demo::allowed(n)&&fas::kPresets[n].mode==m);fas::Settings p;p.mode=m;p.amount=.83f;p.outDb=-2;p.hor=true;p.compareDry=true;fas::demo::apply(p,i);auto q=fas::kPresets[n];assert(p.troghet==q.troghet&&p.monoHz==q.mono&&p.maxMs==q.maxMs&&p.pol==q.pol&&!p.frys&&!p.restoreHold&&p.extraMs==0&&p.amount==.83f&&p.outDb==-2&&p.hor&&p.compareDry);}
 puts("FASVAKT demo policy PASS: six recipes, all 3 groups, canonical locked settings, core controls unchanged");
}
