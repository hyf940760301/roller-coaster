#pragma once
// Wing span 1, leading cephalic fins towards -Z. Rest positions and phase
// weights are cached so individual grains can be tracked through every stroke.
inline void manta(float t) {
 struct Seed {V p,col;float r,a,ys,yc,xs,xc;};
 static const vector<Seed> grains=[](){
   vector<Seed> out;
   out.reserve(226000);
   Rng q{0xd4cea192};
   V gold={2.3f,.92f,.18f}, pearl={3.4f,2.16f,1.06f};
   V dusk=rgb(0x0C143F), violet=rgb(0x2B1544), red=rgb(0xFF1B0C), silk=rgb(0xff6721);
   auto push=[&](V p,V c,float r,float a,float amp,float phase,float slip){
     float s=sinf(phase),k=cosf(phase);
     out.push_back({p,c,r,a,amp*k,-amp*s,slip*s,slip*k});
   };
   auto sq=[](float a){return a*a;};
   auto flap=[&](V p,V col,float r,float a){
     float u=2*fabsf(p.x), b=ss(0.f,1.f,u),w=ss(.09f,.87f,u);
     float amp=.192f*u*u+.018f*b+.009f*ss(-.1f,.25f,p.z);
     float phase=1.43f*u+3.48f*p.z+.11f*p.x;
     push(p,col,r,a,amp,phase,(p.x<0?-1:1)*w*.013f);
   };
   // Each chord is a tapered, cambered foil. The leading edge has a small
   // shoulder; the rear edge narrows to an arched, swept wingtip.
   auto wing=[&](float x,float f,float side){
     float u=2*fabsf(x), v=1-u;
     float fore=-.177f+.382f*u-.046f*sinf(inkPi*u)-.021f*ss(.07f,.18f,u)*ss(.32f,.16f,u);
     float aft=.223f-.284f*u+.266f*u*u+.009f*sinf(10*u)*v;
     float z=fore+(aft-fore)*f;
     float h=(.017f*v+.046f*expf(-sq(u*4.12f)))*sqrtf(max(0.f,4*f*(1-f)))*(1.28f-.73f*f);
     float y=.078f*u*u*u-.027f*sinf(u*inkPi)+.015f*sinf(inkPi*f)+.011f*sinf(14*u+3*f)*u*f;
     return V{x,y+side*h,z};
   };
   for(int i=0;i<168000;i++){
     float x=.5f*q.u(),u=2*fabsf(x);
     if(i%3==1)x*=q.r(),u=2*fabsf(x);
     float f=q.r(),side=(i%4)?1:-1;
     V p=wing(x,f,side);
     p.y+=.0013f*q.g();
     float arc=f+.16f*sinf(u*5.f+2.3f*f)+.045f*cosf(12.f*u-6.f*f)+.017f*sinf(37.f*u+9*f);
     float grain=.15f*sinf(42*arc-4*u)+.11f*sinf(21*arc-3*u)+.07f*cosf(74*arc+2*u)+.05f*q.g();
     float l=.43f+.26f*cosf(9*arc-2*u)+grain;
     V c=mixv(dusk,violet,ss(.05f,.71f,l)*.72f);
     c=mixv(c,red,ss(.06f,.86f,l+.25f-.35f*f+.12f*cosf(15*u)));
     c=mixv(c,silk,ss(.66f,1.f,l)*.81f);
     c*=.46f+.82f*q.r();
     // Shoulder marking and fine veins following the flow of the wings.
     float line=fabsf(f-.13f-.17f*ss(.0f,.28f,u)-.055f*sinf(11*u));
     float veins=fabsf(sinf(48.f*arc-4*u));
     if(veins<.092f&&u>.2f)c+=V{.55f,.102f,.035f}*q.r();
     if(line<.032f&&u>.056f&&u<.8f)c=mixv(c,V{1.66f,.52f,.12f},ss(.032f,.001f,line)*.87f);
     if(side<0)c=mixv(dusk*.46f,silk*.6f,.14f+.73f*sat(l));
     float marca=cosf(22*arc+6*u+2.3f*sinf(6*u)+grain*.56f);
     c=mixv(c,dusk*(.73f+1.35f*q.r()),ss(.30f,.74f,marca)*.97f*ss(.03f,.26f,u));
     float e=sqrtf(powf((u-.406f)*5.96f,2.f)+powf((f-.38f+.21f*sinf(10*u))*5.4f,2.f))+.10f*grain;
     if(e<1.29f){
       c=mixv(c,dusk,ss(1.29f,.98f,e));
       c=mixv(c,rgb(0x10E1C4)*1.72f,ss(.77f,.51f,e)*ss(.09f,.23f,e));
       c=mixv(c,pearl,ss(.17f,.09f,e));
     }
     float r=.00115f+.00123f*q.r(),a=.51f+.43f*q.r();
     if(i%57==0){c=mixv(gold,pearl,q.r());r=.00045f+.00119f*q.r();a=.94f;}
     if(i%32==1){p.y+=.008f*q.g();p.z+=.014f*q.g();r*=.49f;a*=.78f;}
     flap(p,c,r,a);
   }
   // Gilded outer contours, feathered into a wake.
   for(int i=0;i<18800;i++){
     float x=.5f*q.u(),u=2*fabsf(x), f=(i&1)?0.f:1.f;
     if(i%9==0)f=.059f+.032f*sinf(u*10.f);
     V p=wing(x,f,1);
     float dust=i%7==1?.011f:.0015f;
     p.y+=dust*q.g();p.z+=dust*q.g();
     V col=mixv(V{.97f,.092f,.061f},gold,q.r());
     if(i%6==0)col=pearl;
     flap(p,col,.00062f+.00091f*q.r(),.63f+.34f*q.r());
   }
   // Two rolled head fins, eyes, and gold irises.
   for(float sign:{-1.f,1.f}){
     for(int i=0;i<7400;i++){
       float k=q.r(),a=q.u()*2.96f+2.44f*k;
       float r=.027f-.016f*k;
       float x=.061f+.033f*sinf(k*4.2f)+r*cosf(a);
       float z=-.139f-.144f*k;
       float y=.013f+.05f*k*k+.024f*sinf(k*6.15f)+r*sinf(a);
       float edge=fabsf(a-2.44f*k);
       V col=mixv(dusk,red,sat(.4f+.6f*cosf(a-1)));
       if(edge>2.57f||k>.934f)col=mixv(gold,pearl,q.r());
       push(V{x*sign,y,z},col,.001f+.00089f*q.r(),.88f,.019f*k,1.7f*k,.007f*k*sign);
     }
     for(int i=0;i<1900;i++){
       float rad=sqrtf(q.r()),ang=q.r()*6.28318f;
       V pos=V{sign*(.095f+rad*.016f*cosf(ang)),.038f+rad*.013f*sinf(ang),-.169f+.007f*rad*rad};
       V col=rad>.84f?dusk*.36f:rad>.55f?gold*1.6f:dusk*.23f;
       if(rad<.27f)col=pearl;
       flap(pos,col,.00132f,.95f);
     }
   }
   for(int i=0;i<3700;i++){
     float x=.067f*q.u(),v=x/.067f;
     V p={x,-.003f+.007f*v*v+.002f*q.g(),-.181f+.01f*v*v+.0015f*q.g()};
     flap(p,i%8?dusk*.1f:gold,.00168f,.95f);
   }
   // Long central tail plus hair-fine pennants and falling sparks.
   for(int i=0;i<12100;i++){
     float u=q.r(),phase=(8.f*u+1.25f);
     float w=.009f*(1-u)+.00068f;
     float x=w*q.g(),y=.013f+w*q.g()+u*.073f;
     if(i%4==0){float sign=i%8==0?-1:1;x+=sign*.049f*u;y+=.026f*sinf(u*7.3f);}
     if(i%6==0)y+=.017f*q.g();
     V p={x,y,.186f+.65f*u};
     V col=(i%5==0)?pearl:mixv(red,gold,q.r());
     push(p,col,.00076f+.00108f*q.r(),.88f-.38f*u,.074f*u+.008f,phase,.118f*u);
   }
   // A loose dry brush wake trails each wing as the ray swims.
   for(int side:{-1,1})for(int i=0;i<61000;i++){
     int j=i%12;float a=j/11.f,v=q.r(),u=q.r(),gr=q.g();
     float x=(.21f+.265f*a+.154f*u)*side+(.025f+.037f*u)*sinf(12*u+4*a)+u*.25f;
     float y=.04f+.059f*sinf(6*u+5*a)+u*.051f+.032f*u*sinf(16*u+5*a);
     float z=.030f+.172f*a+u*(.59f+.265f*sinf(13*a));
     float dev=.0028f+.009f*u+.014f*powf(v,5);
     V c=(j==2||j==6||j==10)?dusk:(i%13==0?gold:red*(.38f+1.2f*q.r()));
     if(i%11==0)c=rgb(0xFF691A)*1.34f;
     V attach=wing(side*(.21f+.273f*a),.87f,1);
     float l=ss(.0f,.38f,u),j0=abs(attach.x)*2.f;
     V pp=mixv(attach,V{x,y,z},l)+V{dev*gr,dev*q.g(),dev*q.g()};
     push(pp,c,.00056f+.00191f*q.r(),ss(.95f,.13f,u)*.83f, (.192f*j0*j0+.02f)*(1-l)+(.022f+.115f*a*a)*l,(1.43f*j0+3.48f*attach.z+.11f*attach.x)*(1-l)+(1.3f*a+8*u+z*1.1f)*l,.023f*u);
   }
   return out;
 }();
 const float st=sinf(2.14f*t),ct=cosf(2.14f*t);
 for(auto& a:grains) {
   V p=a.p;
   p.x+=a.xs*st+a.xc*ct;
   p.y+=a.ys*st+a.yc*ct;
   creaturePoint(p,a.col,a.r,a.a);
 }
}
