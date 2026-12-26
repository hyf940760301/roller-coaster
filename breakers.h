#pragma once
// Each wave is a family of overlapping, curling pigment sheets. The crest
// rolls inwards. Grains which separate from the lip are carried by the wind.
void breakers(float density){
 Rng rng{0x6dea4192u};
 auto r=[&](){return rng.r();};auto g=[&](){return rng.g();};
 auto emit=[](V p,V c,float radius,float alpha){
    if(p.y< -4.4f||p.z>323.f||alpha<.005f)return;
    drops.push_back({ext(p,radius),ext(c,-alpha)});
 };
 struct Breaker{float z,along,side,height,width,phase;int hue;};
 Breaker waves[]={
 {217,15,-11,6.2,7,1.74,0},{224,18,14,5.2,8,-2,3},
 {235,20,-7.6,5.1,5.4,2.3,4},{242,18,8.4,3.45,5,1,7},
 {250,22,-8.6,5.2,6.4,.4,0},{258,15,6.1,4.65,4.15,-1,0},
 {269,17,-7.3,4.5,5.1,-1.5,7},{278,21,10.2,5.3,7.15,2.1,1},
 {286,23,-15.1,6.1,11,.4,2},{296,19,16,5.6,12,1.8,4},
 {265,26,-22,7,7.1,3.5,1},{238,25,27,4.9,10.6,4,3}};
 for(auto &w:waves){
  int sign=w.side<0?-1:1;
  auto pal=pigment[w.hue];
  for(int j=0;j<int(287000*density);j++){
    float a=rng.u(),f=r();
    if(j%7==0)f=.68f+.25f*r();
    float line=a*6.9f+w.phase;
    float edge=(1-a*a);
    float h=w.height*edge*(.726f+.167f*sinf(line)+.138f*cosf(1.45f*line)+.065f*sinf(3*line));
    float z=w.z+w.along*a+w.width*.27f*sinf(3.15f*f+line*.46f);
    float base=abs(w.side)+w.width*(.23f*sinf(line*.63f)+.085f*cosf(line*1.58f));
    float curl=ss(.53f,.995f,f),fall=ss(.78f,1.f,f);
    float l=f+.034f*sinf(2.04f*line+7*f)+.013f*sinf(35*f+line);
    float xx=base+w.width*(.56f*sinf(l*2.85f-1.25f)-.92f*curl+.15f*fall);
    float y=-4.17f+h*(ss(.06f,.76f,l)-.48f*fall+.033f*sinf(l*25+line));
    float crest=ss(.60f,.795f,f)*ss(.97f,.827f,f)*(.69f+.30f*sinf(line*1.68f+.14f*cosf(line*13)));
    float dev=.017f+.066f*r()+.19f*r()*r()*crest;
    if(j%17==0)dev+=.42f;
    xx+=g()*dev;
    y+=g()*dev*.76f;
    float minx=3.f+.33f*cosf(.4f*z);
    if(xx<minx)xx=minx+.31f*(minx-xx);
    float x=center(z).x+sign*xx;
    float brush=l*11+line*.76f+.56f*cosf(5*f-1.34f*line);
    float pool=.30f+.23f*sinf(brush)+.16f*sinf(brush*2.57f)+.085f*cosf(l*97+line)+.13f*crest+.105f*g();
    V c=shade(pal,pool);
    float red=ss(.84f,1.f,sinf(1.68f*brush+sin(line))) * ss(-.4f,.52f,sinf(2.f*line));
    c=mixv(c,shade(pigment[2],.33f+.55f*f),red*.86f);
    if(crest>.4f&&r()<.41f*crest)c=mixv(V{1.45f,1.38f,.94f},pal.tip,r())*(.38f+1.4f*r());
    if(j%19==0)c=pal.tip*(.6f+2.f*r());
    float radius=.007f+.029f*r()*r(),opacity=.39f+.53f*r();
    if(j%5==0){radius=.048f+.092f*r();opacity=.16f+.33f*r();}
    if(j%23==0){radius=.106f+.159f*r();opacity=.13f+.165f*r();}
    emit(V{x,y,z+dev*g()},c,radius,opacity*ss(0,.46f,edge)*ss(-4.4f,-3.7f,y));
  }
 }
 // Long lines of grains on the foam carry the laminated colours over the sea.
 for(int j=0;j<109;j++){
   float ox=58*rng.u()+5,z0=206.f+104.f*r(),slope=.6f*rng.u();
   float phase=6.28f*r(),freq=.13f+.14f*r();
   for(int i=0;i<int(9800*density);i++){
     float u=rng.u(),f=i%10*.037f+.065f*g(),z=z0+u*14.f;
     float a=z*freq+phase;
     float x=ox+u*14.f*slope+2.17f*sinf(a)+f*(2.47f+1.4f*cosf(a*3))+.79f*cosf(2.3f*a+.9f*f);
     float y=-3.86f+.25f*cosf(1.4f*a+.42f*x)+.10f*g()+.27f*f;
     V c= j%5==1?rgb(0xFF5321):j%3==0?rgb(0x04AFCC):j%4==0?rgb(0x091435):rgb(0xFFDD98);
     emit(V{x,y,z},c*(.48f+1.6f*r()),.014f+.036f*r(),(.17f+.49f*r())*(1-u*u)*ss(-.93f,.67f,sinf(a*2.3f+phase)));
   }
 }
}
