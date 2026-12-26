// Coordinates painted around a wandering eddy in world space. Ink varies
// rapidly across a streamline and slowly along it, also driving the foam.
float3 inkBank(float a,float mode,float hot,float vein,float fleck){
 float3 navy=float3(.005,.013,.069),ocean=float3(.002,.095,.21);
 float3 jade=float3(.004,.48,.47),foam=float3(.23,.88,.89);
 float3 scarlet=float3(.92,.011,.014),vermilion=float3(1.33,.068,.013);
 float3 plum=float3(.21,.017,.12),pink=float3(1.0,.175,.32),peach=float3(1.21,.39,.22);
 float3 cream=float3(1.21,1.1,.77),champagne=float3(2.3,1.19,.26);
 float3 c=mix(navy,ocean,smoothstep(-.39,-.08,a));
 c=mix(c,jade,smoothstep(-.18,.11,a));
 c=mix(c,foam,smoothstep(.087,.32,a));
 c=mix(c,float3(.018,.124,.48),smoothstep(.18,.32,vein)*.63);
 float3 sun=mix(plum,scarlet,smoothstep(-.37,.015,a));
 sun=mix(sun,vermilion,smoothstep(-.01,.16,a));
 sun=mix(sun,float3(1.75,.34,.036),smoothstep(.165,.30,a));
 float3 p=mix(float3(.09,.016,.207),float3(.68,.035,.184),smoothstep(-.34,-.042,a));
 p=mix(p,pink,smoothstep(-.16,.14,a));
 p=mix(p,peach,smoothstep(.155,.34,a));
 sun=mix(sun,p,mode);
 c=mix(c,sun,hot);
 c=mix(c,mix(cream,champagne,hot),smoothstep(.305,.43,a));
 c+=mix(float3(.14,.30,.32),float3(.64,.41,.27),hot)*fleck;
 return c;
}
float3 paintFlow(float3 p,float2 across,float t,float far,texture3d<float> n,float3 sky,float deep){
 float z=p.z;
 float3 coarse=noise3(n,p*.019+float3(.13,-.10,.013*t));
 float3 finer=noise3(n,p*.057+coarse*.57+.006*t);
 float3 flecks=noise3(n,p*.133+finer*.32+coarse*.8+.01*t);
 float swell=.15+.86*smoothstep(-.46,.62,-cos(.093*z)+coarse.x*1.15);
 across+=(coarse.xy*3.68+finer.zx*1.39+flecks.zy*.44)*swell;
 float a=atan2(across.y,across.x);
 float r=length(across);
 float angle=a+.119*z+.116*t+1.29*sin(.082*z-.21*t)+.44*cos(a*2+.165*z+.16*t)-.084*r;
 float2 arc=float2(cos(angle),sin(angle));
 float drift=z-t*1.46;
 float3 coord=float3(arc*.25f,.0038*drift);
 float3 n0=noise3(n,coord);
 float3 n1=noise3(n,float3(arc*.89f,.009*drift)+.23*n0);
 float d=angle+.25*n0.x+.094*n1.y+.021*sin(a*9+.09*z+t*.21);
 float2 u=float2(cos(d),sin(d));
 float3 broad=noise3(n,float3(u*.56f,drift*.0082)+.054*n1);
 float3 med=noise3(n,float3(u*2.15f,drift*.023)+.12*broad);
 float k=d+.027*med.x+.018*broad.x;
 float2 sl=float2(cos(k),sin(k));
 float3 fibers=noise3(n,float3(sl*7.94f,drift*.046)+med*.12);
 float3 bristle=noise3(n,float3(sl*23.63f,drift*.123f)+.21*med+.05*fibers);
 float3 dust=noise3(n,p*float3(.35,.35,.29)+.22*med+t*.014);
 float3 salt=noise3(n,p*.905f+fibers*.09f+t*.022);
 float nib=.46*n0.y+.81*broad.x+.53*med.y+.39*fibers.x+.14*bristle.z+.13*dust.z+.094*salt.y+.38*finer.z+.26*flecks.x;
 float crest=smoothstep(.115,.41,med.y+fibers.y*.19);
 float hotZ=smoothstep(16.,63.,z)*(1-smoothstep(72.,105.,z))+smoothstep(126.,165.,z)*(1-smoothstep(173.,205.,z));
 float heat=.47*n0.x+.48*broad.z+.23*med.z+.08*fibers.y+.06*dust.x+.026*salt.x+.29*hotZ-.173+.17*finer.y+.079*flecks.x;
 heat+=.123*cos(angle*2-.034*drift);
 float hot=smoothstep(-.037,.023,heat);
 float vein=med.y+.51*fibers.x+.26*dust.x;
 float fleck=smoothstep(.27,.46,bristle.y+salt.x*.48+.41*med.x);
 float flare=smoothstep(124.,160.,z)*(1.-smoothstep(174.,199.,z));
 float3 color=inkBank(nib,.095+.14*sin(z*.056+1.53)+.73*flare,hot,vein,fleck);
 float glaze=smoothstep(.06,.34,.63*n1.y+med.x*.34+.4*broad.x+.13*dust.z);
 color=mix(color,float3(.52,.76,1.21),glaze*.39);
 float bleach=saturate(.85*crest+.67*smoothstep(.19,.41,broad.y));
 color=mix(color,mix(float3(1.42,1.15,1.07),float3(1.24,.66,.37),hot),bleach*.24);
 color*=clamp(.58+.77*n0.z+.53*n1.z+.36*med.z+.26*fibers.z+.19*bristle.z+.23*salt.x+.36*dust.x,.10,1.33);
 color+=smoothstep(.38,.53,.5*salt.x+.61*dust.y+.68*bristle.z+crest*.13)*float3(1.84,1.4,.91);
 float3 distant=mix(float3(.035,.28,.43),float3(1.25,.28,.12),hotZ*.83);
 color=mix(color,distant,smoothstep(23.,79.,far)*.61);
 float bleed=smoothstep(-.11,.31,n0.z+.7*coarse.z+.41*finer.z+.21*dust.x);
 float3 white=mix(float3(.56,.85,1.21),float3(1.8,1.31,.98),.5+.5*n0.y);
 float3 steam=mix(float3(.034,.054,.16),white,bleed);
 color=mix(color,steam,.40*swell*smoothstep(-.23,.26,n1.z+coarse.x+.4*finer.x));
 float jet=.6*coarse.x+.27*finer.x+.19*flecks.y+.18*n0.y+.19*broad.x+.14*dust.z+.075*salt.x;
 float3 lilac=mix(float3(.084,.11,.39),float3(.69,.45,.77),smoothstep(-.2,.13,jet));
 lilac=mix(lilac,float3(1.18,.88,.91),smoothstep(.02,.29,jet));
 lilac=mix(lilac,float3(1.88,.17,.24),smoothstep(.15,.33,coarse.y+.52*finer.y+.34*med.z+.21*dust.z));
 color=mix(color,lilac,.73*flare*smoothstep(-.24,.15,jet+.73*coarse.z));
 color*=.78+smoothstep(.08,.42,n1.x+finer.x*.46)*.33;
 return color;
}
float3 pool(float3 origin,float3 rd,constant View& v,const device float4*G,texture3d<float> n,float3 sky,float deep){
 float t=v.pos.w;
 float dst=0,prev=-12.f;
 float2 xy=0,old=0;
 float amount=0;
 for(int i=0;i<54;i++){
   float step=.53f+.035f*dst;
   dst+=step;float3 p=origin+rd*dst;
   float j=clamp(p.z*4+120.f,0.f,1534.f);
   float4 g=mix(G[uint(j)],G[uint(j)+1],fract(j));
   float3 bend=noise3(n,p*.0076+t*.0017);
   xy=(p.xy-g.xy)+4.9*bend.xy;
   float open=g.w;
   float radius=length(xy*float2(1.,1.19));
   float width=10.5*g.z+2.35*sin(p.z*.155f+.6f)+3.25*bend.z;
   float distance=radius-width;
   if(distance>=0){
     float f=distance/(distance-prev);dst-=f*step;
     xy=mix(xy,old,f);
     float air=smoothstep(-.89,.063,xy.y/max(length(xy),.1));
     amount=(1.-open*air)*(1.-smoothstep(54.,83.,dst));
     break;
   }
   prev=distance;old=xy;
 }
 float opening=smoothstep(74.f,98.f,origin.z)*(1-smoothstep(113.,132.,origin.z));
 float clear=smoothstep(167.,208.,origin.z);
 amount*=(1.-clear)*(1.-opening*smoothstep(-.61f,.13f,rd.y));
 if(amount<.001)return sky;
 float3 ink=paintFlow(origin+rd*dst,xy,t,dst,n,sky,deep);
 float3 atmosphere=mix(float3(.005,.09,.16),float3(.46,.055,.06),deep);
 ink=mix(ink,atmosphere,.08*smoothstep(11.,43.,dst));
 return mix(sky,ink,amount);
}
