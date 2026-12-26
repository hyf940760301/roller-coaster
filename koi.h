#pragma once
// Original butterfly koi. Local frame +X forward, +Y dorsal, +Z port.
// Host supplies simd_float3 V, rgb, mixv and Ktri. All colour values are linear.
#include <algorithm>
#include <cmath>
#include <simd/simd.h>

namespace ink_koi_private {
constexpr float pi = 3.1415926535897932f;
constexpr float twopi = 2.f*pi;
inline float sat(float f){return std::max(0.f,std::min(f,1.f));}
inline float smooth(float l,float h,float x){x=sat((x-l)/(h-l));return x*x*(3.f-2.f*x);}
inline float sq(float a){return a*a;}
inline float hash(int i){unsigned a=(unsigned)i*0x234517b5u;a^=a>>15;a*=0x7feb352du;a^=a>>16;return (a&0xffffu)*(1.f/65535.f);}
inline V norm(V p,V backup=V{0,1,0}){float d=simd_dot(p,p);return d>1e-18f?p*(1.f/std::sqrt(d)):backup;}
struct Point { V p,n,c; };
inline void tri(const Point &a,const Point &b,const Point &c,float opacity=1.f,float gloss=.22f,float emission=.09f){
    Ktri(a.p,b.p,c.p,a.n,b.n,c.n,a.c,b.c,c.c,opacity,gloss,emission);
}
inline void quad(const Point&a,const Point&b,const Point&c,const Point&d,float opacity=1.f,float gloss=.22f,float emission=.09f){
    tri(a,b,c,opacity,gloss,emission);tri(c,d,a,opacity,gloss,emission);
}
struct Frame { V p,T,U,B; };
struct Skin {V p,n;};
struct Stripe {
    V ink,base,middle,high,gold,pearl,shade,edge,opal;
    Stripe(int variant){
        ink=rgb(0x220f29);gold=rgb(0xffc547);pearl=rgb(0xfff3d8);
        shade=rgb(0xcd819c);opal=rgb(0xfffbeb);
        if(variant==2) {
            base=rgb(0x26218b);middle=rgb(0x5264f9);high=rgb(0x19eada);
            shade=rgb(0x947ed2);pearl=rgb(0xffeafd);edge=rgb(0xed80fd);
        } else if(variant==1) {
            base=rgb(0xd42723);middle=rgb(0xff7b08);high=rgb(0xffbe22);
            shade=rgb(0xe18769);edge=rgb(0xff8b35);
        } else {
            base=rgb(0x99132b);middle=rgb(0xf52a24);high=rgb(0xff7a2f);edge=rgb(0xff5f75);
        }
    }
};

struct Koi {
    float ph;
    int detail,pattern,count;
    Stripe dye;
    Frame frames[97];
    Koi(float phase,int q,int v):ph(phase),detail(q),pattern(v),count(q==2?96:q==1?48:16),dye(v) {
        // Integrate the tangent of the travelling body wave first, so the
        // peduncle cannot stretch while the translucent fins are streaming.
        float ds=1.20f/count;
        V c={0,0,0},prev={-1,0,0};
        for(int i=0;i<=count;i++){
            float s=i*ds;
            float w=ph-7.35f*s;
            float theta=(.059f+.238f*sq(smooth(.095f,.70f,s))+.236f*smooth(.56f,1.03f,s))*sinf(w)
                       + .042f*sinf(ph*.5f+1.87f-4.1f*s);
            float lift=(.014f+.077f*smooth(.37f,1.03f,s))*sinf(w*.67f-.84f);
            float co=cosf(theta),si=sinf(theta),x=cosf(lift),y=sinf(lift);
            V T={-co*x,y,si*x},U={co*y,x,-si*y},B={si,0,co};
            if(i)c+=(prev+T)*(.5f*ds);
            frames[i]={c,T,U,B};prev=T;
        }
        V pivot=spine(.31f).p;
        for(int i=0;i<=count;i++)frames[i].p-=pivot;
    }
    Frame spine(float s) const {
        float fi=std::min(float(count),std::max(0.f,s*(count/1.20f)));
        int i=std::min(count-1,int(fi));float k=fi-i;
        const Frame &a=frames[i],&b=frames[i+1];
        return {mixv(a.p,b.p,k),mixv(a.T,b.T,k),mixv(a.U,b.U,k),mixv(a.B,b.B,k)};
    }
    // Midline elevation, dorsoventral and lateral half widths.
    static V profile(float u) {
        static const V rings[]={
            {-.016f,.0010f,.0010f},{-.012f,.0370f,.0420f},{-.006f,.0530f,.0550f},
            {.000f,.0670f,.0640f},{.004f,.0790f,.0700f},{.006f,.0880f,.0755f},
            {.008f,.0950f,.0790f},{.010f,.0990f,.0800f},{.010f,.100f,.0790f},
            {.009f,.0980f,.0765f},{.007f,.0940f,.0720f},{.006f,.0870f,.0650f},
            {.004f,.0780f,.0570f},{.003f,.0680f,.0485f},{.002f,.0570f,.0400f},
            {.001f,.0470f,.0320f},{.000f,.0370f,.0250f},{.001f,.0310f,.0190f},
            {.002f,.0270f,.0150f},{.003f,.0260f,.0115f},{.004f,.0290f,.0070f}};
        float a=sat(u)*20.f;int k=std::min(int(a),19);float t=a-k;
        V p=rings[k],q=rings[k+1],m=(q-rings[std::max(0,k-1)])*.5f,n=(rings[std::min(20,k+2)]-p)*.5f;
        if(k==0)m=(q-p)*1.95f;
        return p+(m+(3.f*(q-p)-m*2.f-n+(2.f*(p-q)+m+n)*t)*t)*t;
    }
    Skin skin(float u,float a) const {
        Frame f=spine(u*.61f);V r=profile(u),dr=(profile(u+.001f)-profile(u-.001f))*(.5f/(.001f*.61f));
        float y=cosf(a),z=sinf(a);
        V p=f.p+f.U*(r.x+y*r.y)+f.B*(z*r.z);
        V n=norm(simd_cross(f.T+f.U*(dr.x+y*dr.y)+f.B*(z*dr.z),f.B*(r.z*y)-f.U*(r.y*z)));
        return {p,n};
    }
    V bodyPaint(float u,float a) const {
        float t=cosf(a),z=sinf(a);
        float bend=detail==0?0.f:.045f*sinf(47.f*u+4.2f*z+pattern)+.026f*sinf(75.f*u-8.9f*t+2.7f*z);
        float X=u+.035f*z+.018f*sinf(a*3.f+pattern)+.011f*bend;
        float red=std::max({1.f-sq((X-.132f)*8.9f)-sq((t-.70f)*1.45f),
            1.f-sq((X-.383f)*7.3f)-sq((t-.36f+.20f*z)*1.20f),
            .97f-sq((X-.663f)*9.65f)-sq((t-.74f)*1.58f),
            .85f-sq((X-.785f)*14.f)-sq((t+.06f+.12f*z)*1.96f),
            .57f-sq((X-.941f)*11.5f)-sq((t-.47f)*1.2f)});
        red+=bend*2.5f;
        float f=smooth(-.19f,.13f,red);
        if(pattern==1)f=std::max(smooth(-.71f,-.2f,t+bend)*.78f,f);
        if(pattern==2)f=std::max(smooth(-.82f,.55f,t+bend)*.65f,f);
        V ivory=mixv(dye.shade,dye.pearl,.38f+.59f*smooth(-1.f,.2f,t));
        V patch=mixv(dye.base,dye.middle,.15f+.85f*smooth(-.58f,.84f,t));
        patch=mixv(patch,dye.high,smooth(.36f,1.f,t)*.39f+.12f);
        V c=mixv(ivory,patch,f);
        c=mixv(c,dye.gold,.26f*smooth(.81f,1.f,t));
        if(detail==0)return mixv(c,dye.middle,.28f);
        float g=.4f+.4f*sinf(42.f*u+10.f*z+2.f*t);
        c+=dye.gold*(.16f*(1.f-smooth(.0f,.13f,fabsf(red)))*g);
        return c*(.96f+bend*.7f);
    }
    void fishBody() const {
        int rings=detail==2?58:detail==1?23:6;
        int arcs=detail==2?42:detail==1?16:6;
        Point rows[2][43];
        for(int i=0;i<=rings;i++){
            float ratio=float(i)/rings;
            float u=ratio*(.61f+ratio*.39f);
            if(detail==0)u=ratio;
            Point* curr=rows[i&1],*old=rows[(i+1)&1];
            Frame f=spine(.61f*u); V r=profile(u);
            V dr=(profile(u+.001f)-profile(u-.001f))*(.5f/(.001f*.61f));
            for(int j=0;j<arcs;j++){
                float a=j*twopi/arcs;
                float y=cosf(a),z=sinf(a);
                V p=f.p+f.U*(r.x+y*r.y)+f.B*(z*r.z);
                V n=norm(simd_cross(f.T+f.U*(dr.x+y*dr.y)+f.B*(z*dr.z),f.B*(r.z*y)-f.U*(r.y*z)));
                if(i==0)n=-f.T;
                curr[j]={p,n,bodyPaint(u,a)};
            }
            curr[arcs]=curr[0];
            if(i)for(int j=0;j<arcs;j++)
                quad(old[j],curr[j],curr[j+1],old[j+1],1,.34f,.12f);
            if(detail&&(!i||i==rings)){
                Point c={f.p+f.U*r.x,!i?-f.T:f.T,bodyPaint(u,0)};
                for(int j=0;j<arcs;j++)tri(c,curr[j],curr[j+1]);
            }
        }
    }
    // Broad, overlapping cycloid scales. A thin broken gold lunule on
    // each rear rim catches light as the body bends.
    void scales(int side) const {
        for(int row=0;row<11;row++){
            for(int i=0;i<14;i++){
                float u=.279f+i*.0458f+(row&1)*.0215f;
                float angle=.19f+float(row)*.207f+.058f*sinf(6.f*u-.25f*row);
                if(u>.907f||(angle>2.18f&&u>.69f))continue;
                int id=i+row*117+(side+1)*350;
                float seed=hash(id),glint=hash(id+73);
                float gain=.70f+.29f*smooth(.06f,.43f,cosf(angle))+.14f*seed;
                float a=angle*side;
                const Skin mid=skin(u,a);
                V c=bodyPaint(u,a)*gain;
                V shade=mixv(c,dye.ink,.17f);
                V rim=mixv(c,dye.gold,.055f+.24f*seed+.30f*sq(glint));
                if(glint>.86f)rim=mixv(rim,dye.opal,.26f);
                float k=1.f-.38f*smooth(.63f,.92f,u);
                Point root={mid.p+.0011f*k*mid.n,mid.n,shade};
                Point prev={},edge={};
                for(int j=0;j<=5;j++){
                    float t=-1.68f+.672f*j;
                    float x=u+.032f*k*cosf(t),b=a+.119f*sinf(t);
                    auto p=skin(x,b);
                    V n=norm(p.n+spine(x*.61f).T*(.048f+.08f*seed));
                    Point tip={p.p+.0013f*k*p.n,n,mixv(c,rim,.55f+.43f*cosf(t+.32f))};
                    Point inner={mixv(root.p,tip.p,.828f)+.00049f*k*n,n,mixv(c,shade,.12f)};
                    if(j){tri(root,prev,inner,1,.33f,.10f);quad(prev,edge,tip,inner,1,.54f,.16f);}
                    prev=inner;edge=tip;
                }
            }
        }
    }
    void eye(int side) const {
        float u=.132f,a=1.335f*side;
        auto S=skin(u,a);
        V n=S.n,Y=norm(V{0,1,0}-n*n.y),X=norm(simd_cross(Y,n))*float(side);
        int N=detail==2?20:9;
        float radii[]={.0150f,.0140f,.0129f,.0117f,.0108f,.0074f,.0067f,.0036f,0.f};
        V colors[]={dye.base,dye.gold,dye.ink,dye.ink,rgb(0xffa527),dye.gold,dye.ink,rgb(0x080a22),rgb(0x020b1c)};
        Point rows[2][21];
        int tiers=detail==2?8:4;
        for(int j=0;j<=tiers;j++){
            int k=detail==2?j:(j==0?0:j==1?2:j==2?4:j==3?6:8);
            float r=radii[k],h=.0014f+.0063f*(1.f-sq(r/.015f));
            Point* curr=rows[j&1],*prev=rows[(j+1)&1];
            for(int i=0;i<N;i++){
                float a=twopi*i/N;
                V q=Y*sinf(a)+X*cosf(a);
                curr[i]={S.p+q*r+n*h,norm(n+q*(r*44.f)),colors[k]*(.78f+.22f*sinf(a+.65f))};
            }
            curr[N]=curr[0];
            if(j)for(int i=0;i<N;i++){
                if(k==8)tri(prev[i],curr[i],prev[i+1],1,.34f,.10f);
                else quad(prev[i],curr[i],curr[i+1],prev[i+1],1,.42f,.1f);
            }
        }
        V gl=S.p+n*.0083f+Y*.0033f+X*.0033f;
        Point c={gl,n,dye.opal*1.45f};
        for(int i=0;i<7;i++){
            float a=i*twopi/7,b=(i+1)*twopi/7;
            tri(c,{gl+.00205f*(Y*sinf(a)+X*cosf(a)),n,dye.pearl},{gl+.00205f*(Y*sinf(b)+X*cosf(b)),n,dye.pearl},1,.32f,.75f);
        }
    }
    void face(int side) const {
        eye(side);
        int steps=detail==2?24:8;
        for(int line=0;line<(detail==2?3:2);line++){
            Point left={},right={};
            for(int i=0;i<=steps;i++){
                float t=float(i)/steps,arch=sinf(pi*t);
                float u=line==0?.009f+.084f*t*t:.176f+.079f*arch+.025f*t;
                float a=line==0?pi-.98f*sqrtf(t):.58f+2.09f*t;
                if(line==2){u-=.018f;a+=.035f;}
                float w=(.25f+arch)*(line==2?.00205f:.004f);
                V c=line==2?dye.gold:mixv(dye.ink,dye.base,.28f);
                const auto edge=[&](float d){
                    Skin s=skin(u+(line?d:0.f),side*(a+(line?0.f:d*12.f)));
                    return Point{s.p+.00195f*s.n,s.n,c};
                };
                Point p=edge(w),q=edge(-w);
                if(i)quad(left,right,q,p,1,.23f,.12f);
                left=p;right=q;
            }
        }
        const int N=detail==2?18:7;
        for(int b=0;b<(detail==2?2:1);b++){
            Skin anch=skin(.073f+.017f*b,side*(2.13f-.34f*b));
            Point ring[2][5];
            auto at=[&](float t){
                float sway=.015f*t*t*sinf(ph-5.2f*t+.58f*side);
                return anch.p+V{(.036f*sinf(3.4f*t)-(.129f-.057f*b)*t*t),
                        (-.057f+.03f*b)*sinf(t*2.95f)-.032f*t+sway*.61f,
                        (.042f*sinf(2.1f*t)+.021f*t)*side+sway};
            };
            for(int i=0;i<=N;i++){
                float t=float(i)/N,r=(.0021f-.0005f*b)*(1.04f-.98f*t);
                V c=at(t),T=norm(at(t+.01f)-at(t-.01f));
                V X=norm(simd_cross(T,V{0,1,0})),Y=simd_cross(T,X);
                Point *curr=ring[i&1],*old=ring[(i+1)&1];
                for(int k=0;k<4;k++){
                    V n=k==0?X:k==1?Y:k==2?-X:-Y;
                    curr[k]={c+r*n,n,mixv(dye.high,dye.gold,smooth(.25f,.85f,t))};
                }
                curr[4]=curr[0];
                if(i)for(int k=0;k<4;k++)quad(old[k],curr[k],curr[k+1],old[k+1],1,.28f,.28f);
            }
        }
    }
    // f runs across a membrane, t runs from the attached part out to a free edge.
    // Surfaces maintain their own flutter on top of the spine's travelling wave.
    V finShape(int kind,int side,float t,float f) const {
        float dir=float(side);
        if(kind==0){ // caudal lobe
            float r=smooth(.22f,.99f,f);
            float reach=.222f+.297f*r-.074f*smooth(.87f,1.f,f);
            reach+=.018f*sinf(5.f*pi*f)*sinf(pi*f)+.017f*dir*r;
            float s=.583f+t*reach;
            float angle=ph-7.35f*s+1.15f*f;
            float d=.022f*f+.018f*t+.19f*f*t*(1.36f-.36f*t);
            d+=.015f*sinf(angle*1.16f)*t*t*f+.018f*sinf(t*6.f-f*3.8f)*t*f;
            float fold=(.018f*t+.006f*t*t)*sinf(17.5f*f-.5f+angle*.4f)*f;
            float ripple=.050f*sinf(angle+dir*.88f)*t*f;
            Frame a=spine(s);
            return a.p+a.U*(.003f+dir*d)+a.B*(fold+ripple+.010f*t*sinf(ph-5.f*t));
        }
        if(kind==1||kind==2){ // pectoral and pelvic fans
            bool front=kind==1;
            float r=front?1.f:.64f;
            float wave=ph*(front?.83f:1.f)-.9f*dir-2.9f*t+2.2f*f;
            float u=front?.277f+.106f*f:.566f+.082f*f;
            float angle=front?1.88f+.33f*f:2.22f+.37f*f;
            Frame root=spine(u*.61f);V rad=profile(u);
            float s=u*.61f+r*t*(.189f+.043f*sinf(f*3.14f)+.015f*sinf(4.f*pi*f));
            Frame a=spine(s);
            float sweep=.60f+.4f*cosf(pi*f);
            float flutter=.69f+.27f*sinf(wave-.2f)+.098f*sinf(16.f*f+2.8f*t);
            float dY=rad.x+rad.y*cosf(angle)-r*t*(.017f+.094f*flutter+.045f*f);
            float dZ=dir*(rad.z*sinf(angle)+r*t*(.036f+.16f*sweep)*(.72f+.35f*sinf(.92f+wave*.62f)));
            // Blend heading back to the fin's base to avoid a rubbery rigid tail.
            return mixv(a.p,root.p+root.T*(s-u*.61f),.62f)+a.U*dY+a.B*dZ;
        }
        // Dorsal flag and ventral anal fin
        const bool dorsal=kind==3;
        float k=dorsal?1.f:-1.f;
        float u=dorsal?.315f+.461f*f:.678f+.138f*f;
        float amp=dorsal?1.f:.70f;
        V r=profile(u);
        float wave=ph-5.4f*u-2.6f*t;
        float sweep=(.157f+.041f*sinf(pi*f)-.019f*f)*t*amp;
        Frame a=spine(u*.61f+sweep);
        float ny=r.x+k*(r.y-.003f+amp*t*(.111f-.066f*f+.014f*cosf(f*7.8f)+.007f*sinf(f*31.f))-.040f*t*t);
        float nz=(.021f*t+.011f*t*t)*amp*(sinf(wave)+.26f*sinf(26.f*f+wave));
        return a.p+a.U*ny+a.B*nz;
    }

    void fin(int kind,int side) const {
        const bool tail=kind==0,hi=detail==2,mid=detail==1;
        const int rows=hi?(tail?26:kind==1?16:11):mid?(tail?13:kind==1?8:5):tail?3:1;
        const int cols=hi?(tail?30:kind==1?20:kind==3?24:12):mid?(tail?12:kind==3?12:8):2;
        Point net[27][31];
        for(int i=0;i<=rows;i++){
            float t=float(i)/rows;
            for(int j=0;j<=cols;j++){
                float f=float(j)/cols;
                V pos=finShape(kind,side,t,f);
                float stripe=.5f+.5f*cosf(2.f*pi*(f*float(cols)/3.f+.084f*sinf(5.f*t)));
                float hue=t+.098f*sinf(pi*f*3.f+.34f);
                V col=mixv(dye.base,dye.middle,.44f+.51f*f);
                col=mixv(col,dye.edge,.63f*smooth(.19f,.60f,hue));
                col=mixv(col,dye.high,.55f*smooth(.48f,.94f,hue));
                col=mixv(col,dye.pearl,.73f*smooth(.65f,1.f,hue));
                col=mixv(col,dye.gold,stripe*.19f*smooth(.14f,.7f,t));
                if(detail==0)col=mixv(dye.middle,dye.gold,t*.38f);
                net[i][j]={pos,{0,0,0},col};
            }
        }
        for(int i=0;i<=rows;i++)for(int j=0;j<=cols;j++){
            V a=net[std::min(rows,i+1)][j].p-net[std::max(0,i-1)][j].p;
            V b=net[i][std::min(cols,j+1)].p-net[i][std::max(0,j-1)].p;
            net[i][j].n=norm(simd_cross(a,b),V{0,0,1});
        }
        // Paint the thin rays first. With depth-writing translucency this keeps
        // the warm edge visible from both above and below the swimming animal.
        if(detail){
            const int stride=hi?3:4;
            for(int j=0;j<=cols;j+=stride){
                float f=float(j)/cols;
                bool rim=j==0||j==cols;
                Point prev0={},prev1={};
                for(int i=0;i<=rows;i++){
                    float t=float(i)/rows;
                    Point p=net[i][j];
                    float width=(rim?.00138f:.00055f)*(tail?1.f:.77f)*(1.f-.79f*t);
                    V b=norm(net[i][std::min(cols,j+1)].p-net[i][std::max(0,j-1)].p);
                    V color=mixv(dye.gold,dye.opal,.2f+.44f*t);
                    if(!rim)color=mixv(p.c,color,.65f);
                    Point a={p.p-b*width,p.n,color},c={p.p+b*width,p.n,color};
                    if(i)quad(prev0,a,c,prev1,rim?.93f:.66f,.35f,rim?.39f:.22f);
                    prev0=a;prev1=c;
                }
                if(hi&&tail&&j>0&&(j==cols-3||j==cols-9||j==cols-15||j==cols-21)){
                    // Hair-thin extensions on alternating rays.
                    Point a=prev0,b=prev1;
                    V p=net[rows][j].p;
                    V n=net[rows][j].n;
                    V T=norm(p-net[rows-2][j].p);
                    float L=.025f+.058f*hash(j*31+side*3);
                    V edge=norm(net[rows][j].p-net[rows][j-1].p);
                    for(int m=1;m<=9;m++){
                        float z=float(m)/9.f;
                        V h=p+T*(L*z)+n*(.018f*z*sinf(4.8f*z-ph+f*3.f));
                        float w=.0006f*(1.01f-z);
                        V col=mixv(dye.gold,dye.opal,z);
                        Point c={h-w*edge,n,col},d={h+w*edge,n,col};
                        quad(a,c,d,b,.86f-.34f*z,.27f,.49f);a=c;b=d;
                    }
                }
            }
        }
        for(int i=0;i<rows;i++)for(int j=0;j<cols;j++){
            float t=(i+.5f)/rows;
            float opacity=detail?.89f-.48f*smooth(.16f,1.f,t)+.07f*cosf((j+.5f)*2.0944f):.86f;
            quad(net[i][j],net[i+1][j],net[i+1][j+1],net[i][j+1],opacity,.29f,.21f);
        }
    }
    void build() const {
        fishBody();
        for(int s:{-1,1}){
            if(detail==2)scales(s);
            if(detail)face(s);
        }
        for(int s:{-1,1}){
            fin(0,s);fin(1,s);
            if(detail)fin(2,s);
        }
        fin(3,1);
        if(detail)fin(4,1);
    }
};
} // namespace ink_koi_private

inline void koi(float phase,int quality,int variant){
    ink_koi_private::Koi(phase,quality,variant).build();
}
