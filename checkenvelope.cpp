// Conservative horizontal envelope in the transverse section z = constant.
// max |C'(z)_xy| is bounded by the largest control-polygon speed (<1.3).
#include "world.h"
int main(){
 initpath();buildTrack();float maxRail=0;
 for(int j=0;j+2<geometry.size();j+=3){
  for(int i=0;i<3;i++){
   V p=geometry[j+i].p.xyz;
   float dz=max(fabsf(p.z-geometry[j+(i+1)%3].p.z),fabsf(p.z-geometry[j+(i+2)%3].p.z));
   maxRail=max(maxRail,len(p-center(p.z))+dz*1.30f);
  }
 }
 printf("rail xy radius <= %.3f m\n",maxRail);
}
