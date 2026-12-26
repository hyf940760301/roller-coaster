#include <metal_stdlib>
using namespace metal;
struct View{float4 pos,r,u,f,res,sun,settings;};
struct Vert{float4 p,n,c;};
struct Drop{float4 p,c;};
constexpr sampler linearRepeat(coord::normalized,address::repeat,filter::linear);
constexpr sampler linearClamp(coord::normalized,address::clamp_to_edge,filter::linear);
float hsh(float3 a){
 a=fract(a*.1031f);
 a+=dot(a,a.zyx+33.33f);
 return fract((a.x+a.y)*a.z);
}
float4 rand4(uint3 p,uint m){
 p%=m;
 uint x=(p.x*0x4adf12a9u ^ p.y*0x67ca34a7u ^ p.z*0x8b78ff7bu)+37279957u;
 x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;
 return float4(x&255u,(x>>8)&255u,(x>>16)&255u,(x>>24)&255u)/255.f;
}
float4 baseNoise(float3 p,uint m){
 uint3 i=uint3(floor(p)); float3 f=fract(p);
 f=f*f*(3-2*f);
 float4 a=mix(mix(rand4(i,m),rand4(i+uint3(1,0,0),m),f.x),mix(rand4(i+uint3(0,1,0),m),rand4(i+uint3(1,1,0),m),f.x),f.y);i.z++;
 float4 b=mix(mix(rand4(i,m),rand4(i+uint3(1,0,0),m),f.x),mix(rand4(i+uint3(0,1,0),m),rand4(i+uint3(1,1,0),m),f.x),f.y);
 return mix(a,b,f.z);
}
kernel void field(texture3d<float,access::write> dest [[texture(0)]],uint3 i [[thread_position_in_grid]]){
 float3 p=(float3(i)+.5f)/float(dest.get_width());
 float4 s=0;
 for(uint j=0;j<5;j++){uint n=6u<<j;s+=(baseNoise(p*n,n)-.5f)*pow(.5f,.81f*float(j));}
 dest.write(s*.7f+.5f,i);
}
float3 noise3(texture3d<float> n,float3 p){return n.sample(linearRepeat,p,level(0.f)).xyz-.5f;}
float2 guidePos(const device float4 *g,float z){
 float a=clamp(4*z+120.f,0.f,1534.f);return mix(g[uint(a)].xy,g[uint(a)+1].xy,fract(a));
}
float3 clouds(float3 p,float t,texture3d<float> n){
 float3 q=p*float3(.012f,.016f,.009f)+float3(.034f,.55f,.02f);
 float3 a=noise3(n,q+float3(-t*.0016f,t*.0021f,0));
 float3 b=noise3(n,q*2.45f+float3(a.y,-a.x,a.z)*.39f+float3(.0f,-.006f*t,0));
 return .63f*a+.53f*b+.26f*noise3(n,q*5.3f+.39f*b+.7f*a);
}
//include_current
//include_sunset
kernel void paint(texture2d<half,access::write> dest [[texture(0)]],texture3d<float> n [[texture(1)]],constant View& v [[buffer(0)]],const device float4 *G [[buffer(1)]],uint2 i [[thread_position_in_grid]]){
 if(i.x>=dest.get_width()||i.y>=dest.get_height())return;
 float2 ndc=(float2(i)+.5f)/float2(dest.get_width(),dest.get_height())*2.f-1;
 float3 rd=normalize(v.f.xyz+(v.r.xyz*ndc.x-v.u.xyz*ndc.y*v.res.z)*v.f.w);
 float3 o=v.pos.xyz;
 float t=v.pos.w,z=o.z,evening=smoothstep(174.f,222.f,z),deep=smoothstep(17.f,55.f,z)*(1-smoothstep(87.f,109.f,z))+.98f*smoothstep(135.f,164.f,z)*(1-smoothstep(167.f,195.f,z));
 float3 light=normalize(mix(float3(.07f,.88f,1.f),float3(-.25f,.28f,1.f),smoothstep(131.f,158.f,z)));
 float d=length(rd-light),sunlit=exp(-d*3.9f);
 float3 tint=mix(float3(.035f,.82f,1.12f),float3(.18f,.40f,1.0f),deep);
 tint=mix(tint,float3(1.0f,.41f,.44f),evening);
 float3 base=mix(float3(.044f,.075f,.25f),tint,.28f+.72f*smoothstep(-.8f,.28f,rd.y));
 float3 vapor=clouds(rd*82.f+o*.1f,t,n);
 base=mix(base,float3(.012f,.064f,.27f),smoothstep(.05f,.97f,rd.y));
 base=mix(base,mix(float3(.78f,1.67f,1.62f),float3(1.41f,.43f,.66f),evening),smoothstep(-.33f,.43f,vapor.x)*.87f);
 base+=float3(1.9f,.52f,.11f)*sunlit;
 base+=float3(2.9f,1.9f,.79f)*exp(-d*7.f)+float3(3.1f,2.2f,1.45f)*evening*(1-smoothstep(.085f,.088f,d));
 float3 acc=0;float trans=1;
 float jitter=hsh(float3(float2(i),12.34f));
 float step=.39f,dist=1.05f+jitter*step;
 for(int k=0;k<59;k++){
  float3 p=o+rd*dist;
  float j=clamp(4*p.z+120.f,0.f,1534.f);float4 guide=mix(G[uint(j)],G[uint(j)+1],fract(j));
  float2 perp=p.xy-guide.xy;
  float3 q=clouds(p,t,n);
  float2 shape=(perp+q.xy*9.5f)/float2(1.f,.86f);
  float open=guide.w;
  shape.y*=1-.62f*open*smoothstep(-1.f,6.f,perp.y);
  float radius=length(shape);
  float dens=smoothstep(6.6f,16.f,radius/guide.z+q.z*5);
  dens*=1.f-.95f*open*smoothstep(1.f,9.f,perp.y);
  float vcloud=saturate(.34f+q.y*1.45f+perp.y*.033f);
  float vert=smoothstep(-.36f,.33f,q.x+.055f*sin(p.z*.5f));
  float warm=smoothstep(.03f,.65f,sin(p.z*.084f-2.1f)+q.z*1.3f+shape.x*.049f);
  warm=mix(warm,1.f,evening*.55f);
  float3 ink=mix(float3(.004f,.018f,.095f),float3(.096f,.006f,.13f),warm);
  float3 hue=mix(mix(float3(.015f,.12f,.58f),float3(.008f,.70f,.66f),vert),mix(float3(.58f,.027f,.245f),float3(1.3f,.21f,.038f),vert),warm);
  float3 rim=mix(float3(.31f,1.38f,1.75f),float3(1.98f,.87f,.45f),warm);
  float3 col=mix(ink,hue,smoothstep(-.12f,.99f,vcloud)*.67f);
  float edge=powr(1.f-dens,2.7f);
  col+=rim*edge*(.84f*vcloud+.17f)*(1.f+sunlit*3.f);
  col+=.36f*hue*powr(1-abs(sin(q.y*24.f+q.z*9.f)),5.f);
  float fog=0.005f+.004f*deep;
  float3 ambient=mix(tint,float3(1.25f,1.04f,.62f),sunlit)*(.47f+.25f*rd.y);
  float sigma=dens*.27f+fog;
  float weight=(1-exp(-sigma*step))*trans;
  acc+=weight*mix(col,ambient,fog/sigma);
  trans-=weight;if(trans<.008f)break;
  dist+=step;step*=1.037f;
 }
 float opening=smoothstep(79.f,102.f,z)*(1-smoothstep(121.f,139.f,z));
 float cloudveil=smoothstep(-.085f,.16f,vapor.x+.092f*sin(vapor.y*12.f))*.78f;
 float3 dawn=mix(float3(.016f,.028f,.13f),float3(.54f,.105f,.29f),saturate(.64f-rd.y*.69f+vapor.y*.77f));
 dawn=mix(dawn,mix(float3(.027f,.40f,.78f),float3(1.62f,.4f,.25f),smoothstep(-.25f,.29f,vapor.z+rd.y*.11f)),cloudveil);
 float3 ocean=mix(float3(.003f,.029f,.095f),float3(.003f,.53f,.63f),smoothstep(.03f,.68f,rd.y+vapor.x*.49f));
 float beams=noise3(n,float3(atan2(rd.x-light.x,rd.y-light.y)*.17f,t*.004f,.45f)).g;
 ocean+=float3(.10f,1.4f,1.36f)*powr(saturate(rd.y*.96f),3.2f)*(.58f+beams*.93f+.55f*cloudveil);
 float3 sky=mix(ocean,dawn,evening);
 sky+=mix(float3(.44f,1.4f,1.68f),float3(2.3f,.68f,.16f),evening)*sunlit+float3(4.04f,2.9f,1.7f)*evening*(1-smoothstep(.076f,.079f,d));
 sky=mix(sky,base,.04f);
 float3 result=acc*.224f+trans*base*.65f;
 result=mix(result,sky,saturate(opening+evening)*(.26f+.74f*smoothstep(-.19f,.20f,rd.y)));
 float glow=smoothstep(.04f,.51f,rd.y)*(.36f+.64f*sunlit);
 result+=glow*float3(.0f,.13f,.21f)*(1-evening);
 result*=.50f+.50f*smoothstep(-.65f,.45f,rd.y);
 result=mix(result,float3(.75f,.91f,1.02f)+.91f*vapor.y+float3(0.f,.14f,.24f)*vapor.x,opening*.68f*smoothstep(-.32,.41,rd.y));
 if(t>11.5f)result=mix(result,sunset(rd,o,t,n),smoothstep(11.5f,13.19f,t));
 result=pool(o,rd,v,G,n,result,deep);
 dest.write(half4(half3(result),1),i);
}
struct Screen{float4 p[[position]];float2 uv;};
vertex Screen bgvert(uint id[[vertex_id]]){
 float2 t=float2((id<<1)&2,id&2);return {float4(t*2-1,0,1),float2(t.x,1-t.y)};
}
fragment half4 bgfrag(Screen x[[stage_in]],texture2d<half> bg[[texture(0)]]){
 return bg.sample(linearClamp,x.uv);
}
float4 project(float3 p,constant View& v){
 float3 rel=p-v.pos.xyz; float z=dot(rel,v.f.xyz);
 return float4(dot(rel,v.r.xyz)/v.f.w+v.r.w*z,dot(rel,v.u.xyz)/(v.f.w*v.res.z)+v.u.w*z,(z-.067f),z);
}
struct Surf{float4 p[[position]];float4 v;float4 n;half4 c;};
vertex Surf surface(uint id [[vertex_id]],constant View& v[[buffer(0)]],const device Vert *g[[buffer(1)]]){
 Vert a=g[id];return {project(a.p.xyz,v),a.p,a.n,half4(a.c)};
}
fragment half4 shade(Surf a[[stage_in]],constant View& v[[buffer(0)]],texture2d<half> bg[[texture(0)]],texture3d<float> noise[[texture(1)]]){
 float3 n=normalize(a.n.xyz),e=normalize(v.pos.xyz-a.v.xyz);
 if(dot(e,n)<0)n=-n;
 float3 r=reflect(-e,n),l=normalize(float3(.48f,.85f,.33f));
 float edge=1-saturate(dot(e,n));
 bool rail=a.n.w>4.f;float gl=rail?a.n.w-5.f:a.n.w;
 float3 albedo=float3(a.c.rgb);
 float3 warm=float3(1.35f,1,.68f),cool=float3(.39f,.72f,1.2f);
 float light=saturate(dot(n,l)*.6f+.48f);
 float3 spec=warm*(powr(saturate(dot(r,l)),44.f)*3+powr(saturate(1-abs(r.y-.39f)),11.f)*1.37f)+cool*powr(saturate(1-abs(r.x+.65f)),10.f);
 float3 col=albedo*(.27f+warm*light*1.13f+cool*saturate(n.y)*.47f+a.v.w);
 col+=spec*gl*(.26f+.94f*albedo)+gl*gl*.33f*albedo*(.6f+.4f*r.y);
 col+=powr(edge,3)*(.25f*cool+.45f*warm*light)*(gl+.31f);
 float3 grain=noise3(noise,a.v.xyz*.29f);
 col*=1.f+.16f*grain.x+.06f*grain.y;
 if(rail){
    float3 patina=noise3(noise,a.v.xyz*float3(.68f,.75f,.22f)+grain*.047f);
    float ripple=.48f+.43f*sin(4.f*a.v.y+1.9f*a.v.z+r.y*3.f+grain.x*.36f);
    float3 glint=mix(float3(.08f,.59f,.86f),float3(1.8f,.36f,.08f),smoothstep(-.2f,.28f,noise3(noise,a.v.xyz*.018f+.132f*r).x));
    float3 leaf=noise3(noise,a.v.xyz*float3(2.51f,3.54f,1.2f)+patina*.24f);
    col*=.185f+.12f*patina.y+.17f*grain.x+.23f*ripple+.21f*leaf.y;
    col+=glint*(gl*.34f*powr(saturate(ripple+.077f),6.f)+gl*.085f*edge);
    col+=.09f*albedo*smoothstep(.24f,.32f,patina.x);
 }else{
    float glimmer=noise3(noise,a.v.xyz*.14f+grain*.17f).x;
    col*=.80f+.46f*glimmer;
    col+=float3(.32f,.77f,.95f)*powr(edge,4.f)*.46f;
    col*=.74f+.52f*light;
 }
 float len=distance(v.pos.xyz,a.v.xyz);
 float fog=1-exp(-max(0.f,len-2.f)*(.011f+max(len-16.f,0.f)*.00072f));
 col=mix(col,float3(bg.sample(linearClamp,a.p.xy/v.res.xy).rgb),fog);
 return half4(half3(col),a.c.a);
}
struct Point{float4 p[[position]];float size[[point_size]];half4 c;half2 state;};
vertex Point droplet(uint id[[vertex_id]],constant View& v[[buffer(0)]],const device Drop *data[[buffer(1)]],texture3d<float> n[[texture(1)]]){
 Drop a=data[id];float t=v.pos.w;
 float3 p=a.p.xyz;
 bool bubble=a.p.w<0,sea=a.c.a<0;
 float3 q=p*.019f;
 float3 drift=noise3(n,q+float3(.013f*t,-.009f*t,.007f*t));
 float3 b=noise3(n,q*2.1f+float3(drift.y,-drift.x,drift.z)*.34f+float3(0,-t*.010f,.13f));
 float3 c=noise3(n,q*4.8f+b*.29f+drift*.32f+t*.0034f);
 float3 delta=float3(drift.y,-drift.x,drift.z)*2.65f+float3(b.z,b.y,-b.x)*1.15f+c*.29f;
 if(sea){
   float high=smoothstep(-4.1f,-1.f,p.y);
   float spin=sin(1.67f*t+p.z*.56f+p.x*.24f);
   p+=delta*float3(.61f,.18f+.37f*high,.47f);
   p.x+=high*.49f*spin;p.y+=.28f*high*cos(t*2.39f+.41f*p.z);
   p.z+=.415f*sin(.12f*p.x+.36f*p.z+t*1.46f);
 }else if(bubble){p+=delta*.27f;p.y+=t*.38f;}else p+=delta;
 float4 proj=project(p,v);
 float d=proj.w;
 float radius=abs(a.p.w);
 float sz=radius*v.res.x/(max(.1f,d)*v.f.w);
 float opacity=abs(a.c.a)*smoothstep(.38f,2.25f,d)*(1-smoothstep(30.f,65.f,d));
 opacity*=mix(.79f,.47f,smoothstep(.022f,.10f,radius))*(sea?(smoothstep(11.6f,13.46f,t)*smoothstep(-4.5f,-3.79f,p.y)):(1.f-.36f*smoothstep(185.f,212.f,p.z))*(1.f-smoothstep(215.f,240.f,p.z))*(1.f-smoothstep(12.45f,14.78f,t)));
 float3 col=a.c.rgb;
 float lamp=drift.y+b.z*.64f+c.y*.17f;
 col*=.58f+.64f*smoothstep(-.3f,.25f,lamp)+.78f*smoothstep(.21f,.52f,lamp);
 float wash=1.f-abs(sin(6.f*b.y+2.f*c.z+drift.z*6.f+p.y*1.35f));
 col+=float3(1.f,.66f,.34f)*powr(wash,8.f)*saturate(.12f+lamp*1.5f)*.63f;
 col=mix(col,float3(.044f,.13f,.23f),.74f*smoothstep(16.f,52.f,d));
 if(radius<.030f&&col.r+col.g+col.b>2.4f&&hsh(float3(float(id),29.1f,2.f))>.945f)col*=4.7f;
 if(sea){
   float sun=saturate(.36f+.67f*exp(-abs((p.x-v.pos.x)+.18f*(p.z-v.pos.z))*.19f));
   col+=float3(.61f,.17f,.044f)*sun*sun*smoothstep(-.04,.32,b.y+drift.x);
 }
 float sharp=1.f-smoothstep(.027f,.112f,radius);
 float minSize=sharp>.5f?1.25f:1;
 opacity*=saturate(sz*sz/(minSize*minSize));
 if(opacity<.002f)proj=float4(-3,-3,0,1);
 return {proj,clamp(sz,minSize,270.f),half4(half3(col),half(opacity)),half2(bubble?1.f:0.f,sharp)};
}
fragment half4 pigment(Point a[[stage_in]],float2 tc[[point_coord]]){
 half2 uv=half2(tc*2-1);
 half d=dot(uv,uv);if(d>=1)discard_fragment();
 half4 c=a.c;
 half f=1-d;
 if(a.state.x>.5h){
   half spec=dot(uv,half2(-.55h,-.83h));
   c.rgb*=.24h+powr(saturate(spec+.22h),6.h)*3.5h;
   c.a*=.09h+powr(d,4.h)*1.1h+smoothstep(.75h,.99h,spec);
 }else{
   c.a*=mix(f*f*f,smoothstep(0.h,.68h,f),a.state.y);
 }
 return c;
}
kernel void bloom(texture2d<half,access::sample> src[[texture(0)]],texture2d<half,access::write> out[[texture(1)]],uint2 i[[thread_position_in_grid]]){
 if(i.x>=out.get_width()||i.y>=out.get_height())return;
 float2 step=1.f/float2(src.get_width(),src.get_height());
 float2 uv=(float2(i)+.5f)/float2(out.get_width(),out.get_height());
 half3 col=0;
 for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++){
   half3 s=src.sample(linearClamp,uv+float2(x,y)*step*1.12f,level(0.f)).rgb;
   col+=s*(x==0?2.h:1.h)*(y==0?2.h:1.h);
 }
 out.write(half4(col/16.h,1.h),i);
}
kernel void accumulate(texture2d<half,access::read> src[[texture(0)]],texture2d<half,access::read_write> sum[[texture(1)]],constant View& v[[buffer(0)]],uint2 i[[thread_position_in_grid]]){
 if(i.x>=sum.get_width()||i.y>=sum.get_height())return;
 half4 col=src.read(i);
 if(v.settings.z>.5f)col+=sum.read(i);
 sum.write(col,i);
}
kernel void finish(texture2d<half,access::sample> src[[texture(0)]],texture2d<half,access::sample> b1[[texture(1)]],texture2d<half,access::sample> b2[[texture(2)]],texture2d<half,access::sample> b3[[texture(3)]],texture2d<half,access::sample> b4[[texture(4)]],device uchar4 *pixels[[buffer(1)]],constant View& v[[buffer(0)]],uint2 i[[thread_position_in_grid]]){
 if(i.x>=src.get_width()||i.y>=src.get_height())return;
 float2 uv=(float2(i)+.5f)/v.res.xy,xy=uv-.5f;
 float3 raw=float3(src.sample(linearClamp,uv,level(0.f)).rgb)/v.settings.w;
 float3 small=float3(b1.sample(linearClamp,uv,level(0.f)).rgb)/v.settings.w;
 float3 med=float3(b2.sample(linearClamp,uv,level(0.f)).rgb)/v.settings.w;
 float3 large=float3(b3.sample(linearClamp,uv,level(0.f)).rgb)/v.settings.w;
 float3 soft=float3(b4.sample(linearClamp,uv,level(0.f)).rgb)/v.settings.w;
 float3 col=raw*1.065f-small*.079f+med*.006f+large*.004f+soft*.004f;
 col+=max(float3(0),small-.72f)*.10f+max(float3(0),large-.58f)*.123f+max(float3(0),soft-.47f)*.15f;
 float3 spike=0.f;
 for(int k=1;k<=6;k++){
    float dd=k*k*.51f+1.f;
    float2 du=float2(dd,.075f*dd)/v.res.xy;
    float2 dv=float2(-.075f*dd,dd)/v.res.xy;
    float3 s=float3(b1.sample(linearClamp,uv+du,level(0.f)).rgb+b1.sample(linearClamp,uv-du,level(0.f)).rgb);
    s+=float3(b1.sample(linearClamp,uv+dv,level(0.f)).rgb+b1.sample(linearClamp,uv-dv,level(0.f)).rgb);
    spike+=max(s/v.settings.w-2.8f,0.f)*.18f/(.67f+dd);
 }
 col+=spike;
 col=max(col*(1.01f-.95f*dot(xy,xy)),.0f);
 col=mix(float3(dot(col,float3(.213f,.715f,.072f))),col,1.02f);
 col=max(.0f,col);
 col=saturate((col*(2.25f*col+.19f))/(col*(2.04f*col+.71f)+.173f));
 col=powr(col,float3(.50f));
 col+=float3(.009f,.012f,.026f)*(1-col);
 col+=(hsh(float3(float2(i),floor(v.pos.w*24.f)))-.5f)*.014f;
 col=mix(col,float3(.004f,.008f,.020f),smoothstep(19.48f,20.f,v.pos.w));
 pixels[i.y*src.get_width()+i.x]=uchar4(uchar3(255.f*saturate(col)+.5f),255);
}
vertex Point animal(uint id[[vertex_id]],constant View& v[[buffer(0)]],const device Drop *data[[buffer(1)]]){
 Drop a=data[id];float4 proj=project(a.p.xyz,v);
 float d=proj.w,sz=a.p.w*v.res.x/(max(.1f,d)*v.f.w);
 float opacity=a.c.a*smoothstep(.1f,1.6f,d)*(1-smoothstep(48.f,80.f,d));
 float3 col=a.c.rgb;
 col*=.40f+.39f*smoothstep(.02f,.085f,a.p.w);
 if(col.x+col.y+col.z>2.65f)col*=1.53f;
 float fog=.41f*smoothstep(20.f,67.f,d);
 col=mix(col,float3(.035f,.23f,.29f),fog);
 float minSize=1.27f; opacity*=saturate(sz*sz/(minSize*minSize));
 return {proj,clamp(sz,minSize,195.f),half4(half3(col),half(opacity)),half2(0.h,half(mix(.96f,.34f,smoothstep(.06f,.18f,a.p.w))))};
}
