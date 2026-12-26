#include "giants.h"
int main(){
 initpath();probeGiants=true;
 for(int i=540;i<=2400;i++){float t=i/120.f;auto c=gaze(t,1920,960,0,0);clearance=1.e6;giants(t,c);float eye=1.e6;
 for(auto &p:creature)eye=min(eye,len(p.p.xyz-c.pos.xyz)-p.p.w);
 if(eye<100)printf("%.4f %.3f %.3f\n",t,clearance,eye);
 }
}
