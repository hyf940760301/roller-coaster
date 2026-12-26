#pragma once
// Local +X nose, +Y back, -Z camera flank. Articulation time is relative
// to emergence. The dry brush, wash and surface splinters stay material-locked.
void creaturePoint(V,V,float,float);
inline void whale(float t){
 struct Bead{V p,c;float r,a,flap,drift;};
 static const vector<Bead> beads=[](){
  vector<Bead> dust;dust.reserve(598000);
  Rng rng{98243261};auto u=[&](){return rng.r();};auto g=[&](){return rng.g();};
  const V night=rgb(0x041137),blue=rgb(0x123787),azure=rgb(0x008EAC),ice=rgb(0x52EDE2),pearl=rgb(0xE5FAEE),gold=rgb(0xFFAF46),violet=rgb(0x54319B),scarlet=rgb(0xE62227),ruby=rgb(0x660838);
  auto point=[&](V p,V c,float r,float a,float flap=0.f,float drift=0.f){
   dust.push_back({p,c,r,a,flap,drift});
  };
  // A loft through asymmetric sections: x, back, belly, half breadth.
  auto body=[](float x,float h,int side){
   const V4 loft[]={
    {-.431f,.057f,.048f,.007f},{-.375f,.058f,.014f,.015f},
    {-.315f,.044f,-.021f,.021f},{-.24f,.046f,-.05f,.03f},
    {-.16f,.073f,-.069f,.041f},{-.08f,.097f,-.084f,.054f},
    {.03f,.114f,-.096f,.073f},{.115f,.116f,-.104f,.09f},
    {.2f,.113f,-.107f,.099f},{.29f,.101f,-.097f,.097f},
    {.39f,.082f,-.066f,.077f},{.447f,.069f,-.037f,.055f},
    {.481f,.056f,-.010f,.033f},{.496f,.045f,.01f,.016f},{.5f,.033f,.033f,.0f}};
   int j=0;while(j<13&&x>loft[j+1].x)j++;
   V4 a=loft[max(0,j-1)],b=loft[j],c=loft[j+1],d=loft[min(14,j+2)];
   float w=c.x-b.x,k=sat((x-b.x)/w);
   V4 r=b+(c-b)*(k*k*(3-2*k))+w*k*(1-k)*((1-k)*(c-a)/(c.x-a.x)-k*(d-b)/(d.x-b.x));
   return V{x,.5f*((r.y+r.z)+h*(r.y-r.z)),side*r.w*sqrtf(max(0.f,1-h*h))};
  };
  auto jaw=[](float x){float v=sat((x-.243f)/.257f);return -.213f+.53f*sinf(1.94f*v)-.17f*v*v;};
  auto pigment=[&](float phase,float light,float core){
   float m=sinf(phase*2.31f+.57f*cosf(4.41f*phase)+core);
   V c=mixv(night,blue,ss(-.98f,.14f,light));
   c=mixv(c,azure,ss(.03f,.69f,light));
   c=mixv(c,ice,ss(.55f,1.07f,light));
   c=mixv(c,pearl,ss(.98f,1.34f,light));
   c=mixv(c,violet,.44f*ss(-.15f,.75f,m)*ss(.42f,-.43f,light));
   float line=ss(.84f,1.f,m)*ss(.43f,1.1f,light);
   return c+line*mixv(ice,pearl,.55f);
  };
  // The map is continuous along x. Fine pigments break at the high-shear
  // edges of each stroke. Broad soft underpainting closes gaps in the skin.
  for(int i=0;i<278000;i++){
   int side=u()<.76f?-1:1;
   float x=-.426f+.926f*u();
   if(i%3)x=-.426f+.926f*sqrtf(.38f*u()+.62f*u());
   float h=i%3?2*u()-1:sinf((u()-.5f)*inkPi);
   V p=body(x,h,side);
   float swirl=h-.275f*sinf(12*x-1.45f*h)-.086f*sinf(23*x-1.3f*h+.58f*cosf(9*h+7*x))-.05f*cosf(33*x+5*h);
   float phase=6.6f*swirl+5*x+1.26f*sinf(2.1f*swirl+9*x);
   float fiber=phase*4.6f+.81f*sinf(13.4f*swirl-14*x)+.49f*cosf(25*x+19*h);
   float filament=.17f*sinf(fiber)+.106f*cosf(2.18f*fiber+42*x)+.065f*sinf(5.7f*fiber+16*x);
   float light=.50f*cosf(phase)+.30f*sinf(2.61f*swirl-14*x)+.26f*sinf(phase*2.3f+24*x)+filament+.18f*h;
   V col=pigment(phase,light,filament);
   float stripe=swirl-.145f+.18f*cosf(6*x+1.26f)-.12f*filament;
   float tide=ss(.28f,-.12f,x);
   float heat=ss(.13f,.052f,fabsf(stripe))*(.33f+.67f*tide)*ss(.38f,.21f,x);
   V sunset=mixv(ruby,scarlet,ss(-.16f,.19f,filament+.05f-.067f*cosf(16*x)));
   sunset=mixv(sunset,gold,ss(.069f,.014f,fabsf(stripe+.038f))*.85f);
   col=mixv(col,sunset,heat);
   float ventral=1-ss(-.57f,-.34f,h-.14f*sinf(9*x)-.09f*ss(.23f,.48f,x)-.065f*filament);
   float throat=(1-ss(jaw(x)-.07f,jaw(x)-.02f,h))*ss(.13f,.28f,x);
   float pleat=cosf(55*h-16*x+4*sinf(8*x)+10*sinf(2*h+x));
   V ivory=mixv(azure*.42f,pearl,sat(.42f+.072f*pleat+.26f*light+.28f*ss(-.3f,-.82f,h)));
   col=mixv(col,ivory,max(ventral,throat));
   float rim=ss(.87f,.999f,h);
   col+=mixv(azure,ice,ss(-.17f,.68f,light))*rim*(.26f+.48f*ss(.01f,.57f,light));
   col*=.76f+.45f*u();
   float edge=ss(.17f,.45f,fabsf(filament)+.14f*light);
   float spark=edge*ss(.25f,.0f,fabsf(stripe))+.42f*rim*edge+.62f*ss(.72f,1.27f,light);
   float seed=u();if(seed<.042f*spark)col=(u()<.55f?gold:pearl)*(.8f+1.42f*u());
   else if(seed<.16f*spark)col=mixv(col,ice,.63f);
   float size=.00043f+.00081f*u(),alpha=.67f+.3f*u();
   if(i%3==0){size=.00156f+.0014f*u();p.z*=.97f;alpha=.98f;}
   float drift=0.f;
   if(i%17==0){
    drift=u();float extra=.002f+(.0075f+.02f*spark)*drift*drift;
    p+=V{-u()*extra*3.5f,g()*extra,g()*extra};size*=.77f;
    col=mixv(col,ice,.18f);alpha*=.84f;
   }
   p+=V{g()*.00049f,g()*.00047f,g()*.00048f};
   point(p,col,size,alpha,0,drift);
  }
  // A shallow notch, rounded inner roots and tapered edges roll with the tail.
  auto fluke=[](float v,float e,int side){
   float width=(.085f+.016f*sinf(inkPi*v))*powf(1-v,.76f);
   float x=-.355f-.183f*powf(v,1.59f)-width*e-.035f*sinf(inkPi*v)*e;
   float radius=.183f*v;
   float y=.045f-side*(.66f*radius-.031f*powf(v,3.f)+.012f*sinf(v*inkPi));
   y+=.014f*sinf(v*4.f)+.008f*sinf(e*3.f)*(1-v)-.012f*sinf(6*v+e)*(v-v*v);
   return V{x,y,side*radius*.76f};
  };
  for(int i=0;i<54000;i++){
   int side=i%2?-1:1;float v=u(),e=u();
   V p=fluke(v,e,side);
   float draw=e+.108f*sinf(7*v+2*e)+.043f*cosf(23*v+e)+.009f*g();
   float hair=.19f*cosf(23*draw+9*v)+.15f*sinf(39*draw-4*v)+.12f*cosf(107*draw);
   float light=.36f+.47f*sinf(draw*8.6f-2*v)+hair;
   V c=pigment(5*draw,light,hair);
   c=mixv(c,scarlet,ss(.08f,.009f,fabsf(draw-.71f))*.81f);
   float edge=ss(.062f,.004f,min(1-e,e));
   c=mixv(c,ice,edge*(.48f+.41f*sinf(34*v)));
   if(u()<.036f*edge)c=mixv(gold,pearl,u())*1.74f;
   float spread=.00075f+.0011f*v+.007f*edge*powf(u(),4.f);
   p+=V{g()*spread,spread*g(),spread*g()};
   point(p,c*(.78f+.39f*u()),.00063f+.00143f*u(),.91f);
  }
  for(int i=0;i<59000;i++){
   int side=i%3?-1:1;
   float v=u(),edge=u();
   float w=(.074f+.029f*sinf(v*4.4f))*sqrtf(1-v)+.0011f;
   float x=.205f-.293f*powf(v,1.51f)-edge*w+.003f*sinf(49*v)*(1-edge);
   float y=-.049f-.148f*sinf(v*1.63f)-.012f*v+.023f*edge*sqrtf(1-v)-.008f*sinf(4.7f*v)+.034f*v*v*v;
   V p={x,y*(side<0?1.f:.78f),side*(.068f+.181f*v+.014f*sinf(5*v)+.008f*sinf(edge*3)*(1-v))};
   if(side>0)p.x+=.093f*v;
   float lane=edge+.078f*sinf(v*6+2*edge)+.023f*sinf(17*v+4*edge);
   float hair=.18f*cosf(42*lane-4*v)+.14f*sinf(65*lane+3*v)+.067f*sinf(132*lane);
   V c=pigment(lane*7.f,.27f+.56f*cosf(lane*10.f-v*2.4f)+hair,hair);
   float rim=ss(.11f,.0f,min(edge,1-edge));
   c=mixv(c,mixv(ice,pearl,ss(.59f,.86f,v)),rim*.92f);
   c=mixv(c,mixv(scarlet,gold,.45f+.36f*sinf(19*v)),ss(.063f,.02f,fabsf(lane-.84f))*.95f);
   if(u()<.016f*rim)c=pearl*1.7f;
   float spread=.0007f+(.001f+.004f*rim)*powf(u(),3.f);
   p+=V{spread*g(),spread*g(),spread*g()};
   point(p,c*(.78f+.39f*u()),.0006f+.00131f*u(),.92f,side*(.04f+.96f*v));
  }
  for(int i=0;i<4300;i++){
   float v=u(),q=u(); V p=body(-.115f-.084f*v+.073f*q*(1-v),1,1);
   p.y+=.031f*v+.0005f*g();p.z+=.004f*g();
   point(p,q<.17f?azure:blue,.0013f,.84f);
  }
  // Fine linework: dark lip in a pair of gilt borders and grooved throat.
  for(int i=0;i<12900;i++){
   float x=.245f+.252f*u();int side=i%4?-1:1;
   float arc=jaw(x);float h=arc;V c=night;float r=.00151f;
   if(i%3==0){h+=.034f+.004f*g();c=mixv(gold,pearl,u())*(.5f+u());r=.00083f;}
   else if(i%3==1){h=arc-(1+arc)*((1+i%11)/12.f);c=pearl;r=.00064f;}
   V p=body(x,h,side);p.z+=side*.0019f;p.y+=.00032f*g();
   point(p,c,r,.95f);
  }
  // Luminous tendrils sweeping along the body and slipping off the tail.
  for(int i=0;i<29900;i++){
   int j=i%13;
   float v=u(),x=.259f-.693f*v;
   float h=.73f-.074f*j+.14f*sinf(11*x+1.7f+.16f*j)+.19f*sinf(17*x+.38f*j)+.059f*sinf(29*x+.26f*j);
   V p=body(max(-.42f,x),min(.994f,h),-1);
   float drift=ss(.63f,.99f,v);
   p.x=x;p.y+=drift*(.006f*(j-6)+.018f*sinf(12*v+.4f*j));p.z-=.0016f+.016f*drift;
   p.y+=(.00051f+.002f*drift)*g();
   float light=.12f+.8f*ss(-.37f,.68f,sinf(12*v+j*.9f));
   point(p,(j%5==0?gold:ice)*(.54f+1.03f*u()),.00033f+.00056f*u(),light*ss(.0f,.25f,v)*(1-ss(.77f,1,v)),0,drift);
  }
  // A small almond-shaped eye, with an upper lid and a single reflection.
  for(int i=0;i<2300;i++){
   float a=inkPi*2*u(),r=sqrtf(u()),x=r*cosf(a),y=r*sinf(a);
   int side=i%2?1:-1;
   V p=body(.251f+.013f*x,-.092f+.059f*y+.018f*x,side);
   p.z+=side*.004f;
   V c=night*.23f;if(y<-.18f&&r>.69f)c=mixv(night,gold,ss(-.16f,-.76f,y));
   if(y>.22f&&r>.91f)c=blue;
   if((x-.13f)*(x-.13f)+.6f*(y-.23f)*(y-.23f)<.024f)c=pearl*2.f;
   point(p,c,.00082f,.98f);
  }
  // Distinct bristles shear off the tips and wind into long braided eddies.
  for(int i=0;i<142000;i++){
   int side=i%2?-1:1,j=(i/2)%13;
   float a=u(),s=u(),k=(j+.7f*s)/13.f;
   float v=.066f+.927f*k;
   V p=fluke(v,.86f+.14f*u(),side);
   float twist=7.7f*a+3.3f*k+side*1.31f+.45f*sinf(15*a+8*k);
   float open=ss(0.f,.59f,a);
   p.x-=a*(.344f+.146f*sinf(7*k+side))+.013f*open*cosf(twist*2);
   p.y+=open*(.047f*sinf(twist)+.014f*cosf(2.8f*twist)-.034f*side*k-.043f*a);
   p.z+=open*(.086f*cosf(twist)+.041f*side);
   float width=.00095f+.0036f*a+.014f*powf(u(),5);
   p+=V{width*g(),width*g(),width*g()};
   V c=pigment(twist,.18f+.57f*sinf(twist+3*s)+.18f*sinf(26*k+5*a),s);
   if(j==2||j==8||j==9)c=mixv(ruby,scarlet,.55f+.41f*sinf(13*a+3*k));
   if(j==6||j==10)c=mixv(azure,ice,.75f);
   if(j==3||(j==8&&s<.23f))c=mixv(scarlet,gold,.63f+.35f*u());
   if(u()<.055f&&s<.25f)c=pearl*1.4f;
   point(p,c*(.68f+.62f*u()),.00049f+.00131f*u(),.87f*ss(1.f,.29f,a),0,-.01f-a);
  }
  return dust;
 }();
 // Integrate a traveling tangent over rest arc length. The fluke follows
 // the rib cage, and continues to rise after the head has turned down.
 struct Wave{float x,y,cs,sn,turn;};
 Wave table[801];constexpr int mid=540;
 float arch=ss(.08f,1.51f,t)*ss(3.11f,1.53f,t);
 float kick=ss(1.52f,2.69f,t)*ss(4.0f,3.f,t);
 float thrust=ss(-.23f,.47f,t)*ss(1.46f,.52f,t);
 for(int j=0;j<=800;j++){
  float x=(j-mid)*.002f,s=ss(.12f,-.47f,x),bend=clamp(x,-.50f,.50f);
  float phi=-.71f*bend*arch+s*(.23f*thrust-.34f*kick+.212f*sinf(3.72f*t+7.3f*bend+.28f));
  phi+=.115f*ss(.03f,.43f,x)*(thrust-kick);
  phi*=ss(-.65f,-.46f,x);
  table[j]={0,0,cosf(phi),sinf(phi),s*.026f*sinf(t*2.7f+x*6.8f)};
 }
 table[mid].y=.035f*arch;
 for(int dir:{-1,1})for(int j=mid+dir;j>=0&&j<=800;j+=dir){
  auto &p=table[j],&a=table[j-dir];
  p.x=a.x+.001f*dir*(p.cs+a.cs);p.y=a.y+.001f*dir*(p.sn+a.sn);
 }
 float spread=ss(.01f,1.22f,t)*ss(3.12f,1.62f,t);
 float stroke=.52f*(1-spread)+.22f*sinf(3.15f*t+.32f);
 float current=.011f*sinf(2.72f*t),shed=ss(3.75f,3.f,t);
 for(const Bead& b:beads){
  V p=b.p;float v=fabsf(b.flap);
  if(v>0){
   float side=b.flap>0?1.f:-1.f,reach=(1.f-spread)*v;
   p.x-=.093f*reach;p.z-=side*.086f*reach;
   p.y+=v*(.071f*stroke+.016f*side*spread);
  }
  float x=v>0?.148f:p.x;
  float q=clamp(x*500.f+mid,0.f,799.99f);int j=int(q);
  auto &a=table[j],&d=table[j+1];
  float f=q-j,cs=a.cs+(d.cs-a.cs)*f,sn=a.sn+(d.sn-a.sn)*f,dx=p.x-x;
  V h={a.x+(d.x-a.x)*f+dx*cs-p.y*sn,a.y+(d.y-a.y)*f+dx*sn+p.y*cs,p.z+a.turn+(d.turn-a.turn)*f};
  float alpha=b.a;
  if(b.drift<0){
   float k=-b.drift;
   h.y+=current*k;h.z+=.028f*k*cosf(2.f*t+9.f*k);alpha*=shed;
  }else if(b.drift>0){h.z+=current*b.drift;h.y+=.6f*current*b.drift;}
  if(h.y<-.21f){float excess=-.21f-h.y;h.y=-.21f-.028f*excess/(excess+.028f);}
  creaturePoint(h,b.c,b.r,alpha);
 }
}
