#include "common.h"
extern "C" {__constant__ Params P;}
#define T P.t

F float n(V p){return tex3D<float>(P.noise,p.x/128,p.y/128,p.z/128);}
F float fb(V p){
 float f=0,a=.51f;
 for(int i=0;i<6;i++){f+=a*n(p);p=v(1.64f*p.x+1.23f*p.z,2.03f*p.y,1.64f*p.z-1.23f*p.x);a*=.51f;}return f;
}
F V image(cudaTextureObject_t id,float x,float y){
 float4 c=tex2D<float4>(id,x,y);
 return v(c.x,fminf(c.y,fmaxf(c.x,c.z)*1.06f),c.z);
}
F float hash(unsigned int a){
 a^=a>>16;a*=0x7feb352du;a^=a>>15;a*=0x846ca68bu;a^=a>>16;
 return float(a&0xffffff)/16777216.f;
}
F V mirror(V d,V N){return d-N*(2*dot(N,d));}
struct Hit {unsigned id;float l,u,w;};
extern "C" __global__ void __miss__sky(){}
extern "C" __global__ void __closesthit__surface(){
 float2 b=optixGetTriangleBarycentrics();
 optixSetPayload_0(optixGetPrimitiveIndex());optixSetPayload_1(__float_as_uint(optixGetRayTmax()));
 optixSetPayload_2(__float_as_uint(b.x));optixSetPayload_3(__float_as_uint(b.y));
}
F Hit trace(V o,V d,float far=10000){
 unsigned id=~0u,z=__float_as_uint(far),u=0,w=0;
 optixTrace(P.gas,o,d,.000025f,far,0,255,OPTIX_RAY_FLAG_DISABLE_ANYHIT,0,1,0,id,z,u,w);
 return {id,__uint_as_float(z),__uint_as_float(u),__uint_as_float(w)};
}
F V light(){if(P.shot==2)return unit(v(-.22f,1,.53f));if(P.shot==1){float a=-.144f+1.52f*sm(24.62f,28.87f,T);return unit(v(cosf(a),.206f+.049f*sm(25,28,T),-sinf(a)));}return unit(v(1,.208f,.145f));}
// Fixed distant sky radiance above a live height field. Only positive latitudes
// above the painted horizon are sampled. Sun radiance is reconstructed separately.
F V sky(V d){
 V L=light();float h=fmaxf(.001f,d.y);
 float a=atan2f(d.x*L.z-d.z*L.x,d.x*L.x+d.z*L.z);
 float x=.218f+a*.257f,y=.545f-asinf(sat(h))*.483f;
 float r=len(L-d);
 V tex=image(P.env,fminf(.999f,fmaxf(.001f,x)),fmaxf(.001f,y));
 V zen=mix(v(.31f,.353f,.39f),v(.038f,.09f,.133f),sm(-.06f,.68f,h))*(.48f+.84f*fb(d*8));
 V c=mix(zen,tex*tex*(1.02f+.012f/(.003f+r*r)),sm(-.06f,.07f,x)*sm(1.05f,.92f,x)*sm(-.06f,.13f,y));
 if(P.shot==1){
  float k=sm(24.2f,26.41f,T);
  V chroma=v(.86f,.935f,1.008f);
  c=mix(c,c*chroma*(.341f+.48f*sm(.72f,0,r)),k);
  if(d.y>.42f){
   V parcel=d*4.8f+v(.069f*T,-.026f*T,-.034f*T);
   float cloud=fb(parcel);
   float w=fb(parcel*2.12f+v(cloud,cloud,0));
   V high=mix(v(.032f,.078f,.107f),v(.43f,.457f,.493f),sm(.36f,.75f,w*.36f+cloud*.64f));
   high+=v(1,.779f,.513f)*(.45f*sm(.64f,.38f,cloud)*sm(33.47f,35.97f,T));
   c=mix(c,high,sm(.42f,.83f,d.y));
  }
 }
 if(d.y<.001f)c=mix(c,v(.25f,.285f,.304f),sm(.001f,-.038f,d.y));
 c+=v(1,.65f,.32f)*(.016f/(.003f+r*r)+21*sm(.023f,.019f,r));
 return c;
}
F float2 displacement(V p){
 return tex2D<float2>(P.wake,(p.x+336.75f)/672,(p.z+336.75f)/672);
}
F float wave(V p){
 V delta=p-P.eye;
 float rise=displacement(p).x;
 float t=T-20;
 p.z+=(T-20)*10;float a=.136f*p.z+.081f*p.x+1.25f*t+.72f*sinf(.059f*p.x-.106f*p.z+t);
 float b=.19f*p.x-.14f*p.z+1.51f*t+.9f*sinf(.0534f*p.z+t*.61f);
 float c=.338f*p.z+.074f*p.x+1.83f*t+.71f*sinf(b);
 float rough=fb(p*.059f+v(.17f*t,.246f*t,0));
 float full=rise+1.68f*(rough-.51f)+.66f*sinf(a+.35f*sinf(b))+.29f*sinf(b)+.20f*sinf(c)+.06f*sinf(2.4f*b+c+t);
 if(P.shot==1){
  float h=sm(24.2f,26.12f,T)*sm(32.41f,31.41f,T);
  float r=len(v(p.x,0,p.z-(T-20)*10-32));
  float distance=44+15*(T-25);
  float swell=expf(-sq((r-distance)/55));
  full+=h*swell*(1.97f+1.63f*sinf(.56f*a+.57f*c)+1.46f*sinf(.64f*b-1.05f*a)+.74f*sinf(b*1.13f));
 }
 float rip=.49f*sinf(delta.x*.29f+.36f*delta.z+2*t)+.083f*sinf(delta.z*1.58f+t*3)
            +.48f*(fb(delta*.56f+v(1.77f*t,t,-2*t))-.5f);
 return mix(rip,full,sm(17,81,len(delta)));
}
F float chop(V p){
 float t=T-20; p.z+=t*10;
 V q=v(p.x*1.16f,t*.91f,p.z*.82f+t*1.5f);
 return .37f*n(q)+.13f*n(q*3.8f)+.028f*n(q*11.5f)+.009f*n(q*29.5f);
}
#include "skin.cuh"
F float boundary(V o,V d,bool wet){
 float side=wet?-1:1;
 float slope=-d.y*side;
 float h=(o.y-P.sea)*side;
 if(T>21.76f&&h<15&&fabsf(d.y)<.22f){
  // At grazing angles a single tangent-plane estimate loses the crest.
  // Traverse the near swells and the wake, then refine the first crossing.
  float s=0;
  bool nearWing=P.shot==1&&T>26.74f&&T<31.32f;
  for(int i=0;i<(nearWing?211:114);i++){
   float gap=(o.y+d.y*s-P.sea-wave(o+d*s))*side;
   if(gap>17&&slope<0)return 11000;
   float step=nearWing?mix(.94f,4.51f,sm(1.8f,5.6f,gap)):(s<42?1.16f:4.51f);
   float u=s+fmaxf(gap*.89f,step);
   if((o.y+d.y*u-P.sea-wave(o+d*u))*side<=0){
    for(int k=0;k<6;k++){
     float m=(s+u)*.5f;
     if((o.y+d.y*m-P.sea-wave(o+d*m))*side>0)s=m;
     else u=m;
    }
    return u;
   }
   s=u;
  }
  return slope>0?fmaxf(s,h/slope):11000;
 }
 if(slope<=.0001f&&h>14)return 11000;
 if(P.shot==1&&h>14&&h>790*slope)return h/fmaxf(.0001f,slope);
 float s=fmaxf(0,(h-13.5f)/fmaxf(.004f,slope));
 if(s>2200)return 11000;
 for(int i=0;i<35;i++){
  V p=o+d*s;
  float gap=(p.y-P.sea-wave(p))*side;
  if(gap<.002f)return s;
  if(slope<0&&gap>17)return 11000;
  s+=gap/(.62f+fmaxf(0,slope));
 }
 return slope>.001f?fmaxf(.001f,h/slope):11000;
}
F V waterNormal(V m,float l){
 float e=fminf(.43f,.013f+l*.00082f);
 V X=v(e,0,0),Z=v(0,0,e);
 float H=wave(m),r=chop(m);
 return unit(v(H-wave(m+X)+.31f*(r-chop(m+X)),e,H-wave(m+Z)+.31f*(r-chop(m+Z))));
}
F V waterSurface(V o,V d,float l,bool wet){
 V p=o+d*l;
 V N=waterNormal(p,l);V r=mirror(d,N);
 V L=light();float c=fabsf(dot(d,N));
 float F0=.02f+.88f*powf(1-sat(c),5);
 float2 field=displacement(p);
 float f=fb(p*.51f+v(0,.7f*T,T*.273f));
 float foam=sat(field.y*sm(.23f,.63f,f)+sm(1.74f,2.46f,wave(p))*sm(.46f,.73f,f));
 if(wet){
  // Snell window and a broken mirror across the overhanging swell.
  float k=1-1.777f*(1-c*c);
  V transmitted=unit(d*1.333f+N*(sqrtf(fmaxf(0,k))-1.333f*c));
  float window=sm(-.29f,.386f,k);
  float bright=powf(sat(dot(transmitted,L)),15);
  V ref=v(.012f,.093f,.143f)*(.66f+.74f*f+.31f*r.y);
  if(l<355&&trace(p-N*.082f,r,360).id!=~0u)ref=ref*.28f;
  V blue=v(.16f,.534f,.647f)*(.35f+.95f*sq(f))+v(.82f,.947f,.89f)*bright*.93f;
  return mix(mix(ref,blue,window*(1-F0)),v(.32f,.73f,.78f)*(.5f+f),foam);
 }
 r.y=fabsf(r.y);
 V above=sky(r);
 if(l<550&&trace(p+N*.12f,r,550).id!=~0u)above=above*.046f;
 V sea=v(.009f,.044f,.064f)*(.38f+.91f*f);
 V col=mix(sea,above,F0);
 if(P.shot==1)foam*=1-.47f*sm(24,26,T);
 float k=1-.562f*(1-c*c);
 V under=unit(d*.75f+N*(.75f*c-sqrtf(k)));
 if(l<120){
  Hit h=trace(p-N*.08f,under,220);
  if(h.id!=~0u)col=mix(col,body(h,p-N*.08f,under,true),.72f*expf(-h.l*.045f)*(1-F0));
 }
 V horizon=sky(unit(v(d.x,.002f,d.z)));
 if(P.shot==1){
  float fog=sm(24,29,T);
  V diffuse=mix(v(.273f,.34f,.39f),v(.59f,.48f,.34f),powf(sat(dot(d,L)),4));
  horizon=mix(horizon,diffuse,.92f*fog);
 }
 return mix(mix(col,v(.69f,.73f,.75f)*(.36f+.77f*f),foam),horizon,1-expf(-.00081f*l));
}
F V deep(V o,V d,V c,float l,bool hit,float j){
 V L=unit(v(.66f,.68f,.41f));
 float hot=powf(sat(dot(d,L)),13);
 float far=sm(8,16,T);
 float high=sm(-.29f,.61f,d.y);
 float sun=.3f+1.52f*high;
 V tint=v(.002f,.035f,.057f);
 float vis=expf(-l*(.00271f+.009f*(1-far)));
 if(!hit){
  if(l>1024)c=tint*sun;
  else c=mix(tint*sun,c,expf(-l*.0057f));
  c+=v(.198f,.46f,.557f)*(.136f+hot*1.48f)*powf(sat(d.y),2);
 }else c=mix(tint*(.27f+.78f*high),c,vis);
 // Integrate shafts through the shadow of the rising animal.
 float dl=fminf(l,343.f)/21;
 float f=0;
 for(int i=0;i<21;i++){
  V p=o+d*((j+i)*dl);
  V q=p+L*((P.sea-p.y)/L.y);
  float a=n(q*.054f+v(.06f*T,.13f*T,T*.36f));
  float b=n(q*.19f+v(.11f*T,.33f*T,T*1.32f));
  V sh=p-L*(p.y/L.y);
  float occ=sm(.68f,1.61f,len(sh*v(.046f,0,.0121f)))+.056f+sm(-5,19,p.y);
  f+=sq(a)*sq(b+.4f)*sat(occ);
 }
 c+=v(.188f,.601f,.767f)*(f*dl*.0018f*(.18f+hot*.93f));
 // Depth-stratified detritus. Use a coarser layer after the pullback.
 for(int k=0;k<22;k++){
  float a=.081f*powf(1.349f,k); if(a>=l)break;
  float sc=(.27f+a)*.196f;
  V q=(o+d*a+v(.029f*T,190.6f-P.sea-.075f*T,T*.23f))*(1/sc);
  int key=int(floorf(q.x))*71+int(floorf(q.y))*173+int(floorf(q.z))*1163;
  V e=v(q.x-floorf(q.x)-.16f-.68f*hash(key),q.y-floorf(q.y)-.16f-.68f*hash(key+1),q.z-floorf(q.z)-.16f-.68f*hash(key+2));
  float radius=.016f+.044f/(1+a*16);
  c+=v(.41f,.73f,.88f)*((.013f+.069f*hash(key+3))*expf(-dot(e,e)/sq(radius)));
 }
 return c;
}
F V froth(V o,V d,V c,float l,float j,bool wet){
 if(T<19.5f)return c;
 float a=T-20;
 float mid=dot(v(0,P.sea,67-23*a)-o,d);
 float start=fmaxf(0,mid-104),end=fminf(mid+104,l);
 V color=v();float tr=1;
 for(int i=0;i<46&&tr>.023f;i++){
  float z=start+(i+j)*4.6f;if(z>=end)break;
  V p=o+d*z;
  float h=fabsf(p.y-P.sea);
  if(h>76)continue;
  float rad=len(v(p.x,0,(p.z-68+23.5f*a)*.74f));
  V g=p*v(.15f,.092f,.162f)+v(0,(wet?1:-1)*a*1.61f,2.99f*a);
  float w=fb(g);
  float bell=expf(-sq((rad-11-10*a+28*(w-.5f))/(13+3*a)));
  float rise=sm(1+56*sm(-.33f,2.52f,a)+39*(w-.5f),0,h);
  float hot=sm(.36f,.73f,w)*rise*bell+displacement(p).y*sm(21,0,h)*.31f;
  float surge=sm(-.27f,.92f,a);
  float edge=rad-12-15*sm(-.23f,.96f,a)-9*a;
  float s=fb(g*3.14f+v(0,-2.6f*a,a));
  float crown=sm(8+14*sq(s)+35*(w-.51f),0,h)
             *expf(-sq((edge+45*(s-.51f))/21))*sm(.23f,.655f,w);
  float alpha=(1-expf(-.122f*hot-(wet?.205f:.43f)*crown))*surge;
  V rgb=wet?v(.25f,.62f,.72f):v(.776f,.684f,.558f);
  color+=rgb*(tr*alpha*(.186f+.92f*sq(w+.16f)+.51f*crown));tr*=1-alpha;
 }
 return color+c*tr;
}
#include "valley.cuh"
#include "after.cuh"
#include "sea-air.cuh"
F V photo(float x,float y,float j){
 V o=P.eye,z=unit(P.aim-o),right=unit(cross(v(P.tilt,1,0),z)),up=cross(z,right);
 if(P.shot==1&&T>30.29f){
  // Parallel-transport the screen right axis across the zenith.
  V guide=unit(cross(v(0,0,1),z));
  right=unit(mix(right,guide+cross(z,guide)*P.tilt,sm(30.29f,31.67f,T)));up=cross(z,right);
 }
 if(P.shot==2){
  V guide=unit(cross(v(0,1,.11f+1.8f*sm(38,43,T)),z));
  right=unit(guide+cross(z,guide)*P.tilt);up=cross(z,right);
 }
 V d=unit(z*P.focus+right*x+up*y);
 if(P.study){
  Hit h=trace(o,d);
  return h.id==~0u?v(.023f,.032f,.044f)*(.82f+d.y):body(h,o,d,true);
 }
 if(P.shot==2)return valley(o,d,j);
 if(P.shot==3)return beneath(o,d,j);
 // Wide underwater dome port. Trace the wavy interface independently
 // for every ray, including the brief period when it bisects the lens.
 o+=d*(12.26f*sm(19,22,T)*sm(25.94f,24,T));
 float height=o.y-P.sea-wave(o);
 bool wet=height<0;
 // A thin meniscus curves rays as the port crosses the free surface.
 float meniscus=expf(-sq(height/.37f))*sm(21.9f,22.27f,T);
 if(meniscus>.0001f){
  float streak=fb(o*2.3f+v(T,0,3*T));
  d=unit(d+up*(meniscus*(height*.189f+.073f*(streak-.51f))));
 }
 float l=boundary(o,d,wet),waterDistance=l;
 Hit h=trace(o,d);
 V cascade=v();float tr=1;
 if(P.shot==1)streams(o,d,h,l,cascade,tr);
 // Grazing rays in the dome can encounter several short waves. Allow
 // transmission back into the same medium for the distant silhouette.
 if(h.id!=~0u&&h.l>l){
  V p=o+d*h.l;
  if((P.shot==1&&!wet)||T<21.4f || (p.y<P.sea+wave(p))!=wet)h.id=~0u;
 }
 bool hit=h.id!=~0u;V c;
 if(hit){l=h.l;c=body(h,o,d,wet);}
 else if(P.shot==1&&!wet&&d.y<0&&l>1750){
  float distance=fminf(l,16700);
  V diffuse=mix(v(.273f,.34f,.39f),v(.59f,.48f,.34f),powf(sat(dot(d,light())),4));
  V horizon=sky(unit(v(d.x,.002f,d.z)));
  float level=sm(24,29,T);
  V haze=mix(horizon,diffuse,level*.92f);
  c=mix(waterSurface(o,d,distance,false),haze,sm(1750,5400,distance));
  c=mix(c,horizon,sm(-.031f,-.0001f,d.y));
 }else if(l<3000)c=waterSurface(o,d,l,wet);
 else c=wet?v():sky(d);
 if(wet){
  c=deep(o,d,c,l,hit,j);
  if(hit&&l>56){
   // At long distances forward scatter erases fine silhouettes in deep
   // water. Approximate contrast loss for the whale and its small escorts.
   int m=int(P.verts[h.id*3].uv.z+.5f);
   if(m==4||(m>=11&&m<=20)){
    // The upstroke stirs a veil of suspended material in the old
    // depth layer. Let the small silhouette read through lift-off.
    float column=l*(1+1.65f*sm(10,134,P.lift));
    float fog=sm(158,294,column);
    V skyWater=waterDistance<3000?waterSurface(o,d,waterDistance,true):v();
    c=mix(c,deep(o,d,skyWater,waterDistance,false,j),fog);
   }
  }
 }
 else if(hit)c=mix(c,v(.29f,.323f,.393f),1-expf(-l*.00036f));
 if(P.shot==1)c=breaker(o,d,l,c*tr+cascade,j);
 if(T<31)c=mix(c,froth(o,d,c,l,j,wet),sm(31,28.6f,T));
 if(meniscus>.0001f){
  float roll=fb(o*3.53f+v(T,-T,T));
  c=mix(c,v(.084f,.255f,.286f)*(.16f+sq(roll)*1.65f),meniscus*.67f);
  c+=v(.975f,.891f,.742f)*sm(.52f,.83f,roll)*expf(-sq((height-.27f)/.086f));
 }
 // The convex port drains in patches rather than switching media
 // perfectly cleanly. The last clinging film scatters overhead light.
 if(T>22.1f&&T<23.43f){
  float g=sm(22.1f,22.39f,T)*sm(23.36f,22.68f,T);
  V panel=v(x*19,y*15+T*7,T*.71f);
  float swirl=fb(panel);
  float beads=fb(panel*4.52f+v(0,swirl*2.3f,T));
  float film=expf(-sq((height+.17f+1.62f*(swirl-.5f))/1.05f));
  float eddy=sm(.37f,.74f,swirl+.33f*(beads-.5f));
  V through=mix(v(.072f,.259f,.31f),v(.59f,.532f,.43f),sm(-.55f,.65f,height));
  float scatter=(.27f+.62f*film)*(.44f+.6f*eddy);
  float wash=wet?sm(-.05f,.085f,d.y)*sm(22.99f,22.59f,T):sm(22.72f,22.38f,T);
  c=mix(c,through*(.69f+.68f*beads),sat(g*(scatter+wash*.49f)));
 }
 if(P.shot==1)c=c*(1-.248f*sm(31.44f,32.97f,T)*sm(35.36f,34.4f,T));
 if(!wet)c+=v(1,.64f,.34f)*((.0047f-.00349f*sm(24.74f,26.89f,T))/(.025f+sq(len(d-light()))));
 return c;
}
F float grade(float x){return powf(sat(x*(2.51f*x+.03f)/(x*(2.43f*x+.59f)+.14f)),.45455f);}
extern "C" __global__ void __raygen__film(){
 uint3 k=optixGetLaunchIndex(),sz=optixGetLaunchDimensions();int i=k.x+k.y*sz.x;
 float j=hash(i);
 V c=v();
 for(int s=0;s<P.aa;s++){
 int samples=P.aa*P.passes,ix=s*P.passes+P.sample;
 float x=(2*(k.x+(ix+.5f)/samples)-sz.x)/sz.x,y=(sz.y-2*(k.y+((ix*(samples==3?2:(samples==5?3:(samples==4?3:5))))%samples+.5f)/samples))/sz.x;
 if(fabsf(y)<.421f)c+=photo(x,y,(j+ix)/samples)*(1-.31f*(x*x+y*y));
 }
 if(P.sample)c+=P.exposure[i];
 if(P.sample<P.passes-1){P.exposure[i]=c;return;}
 c=c*((P.study?1:sm(0,.57f,T)*sm(52.91f,51.4f,T))/(P.aa*P.passes));
 P.exposure[i]=c;
 float g=(hash(i+int(T*24)*3781)-.5f)*2.57f*sm(0,.012f,c.y);
 P.out[i]=make_uchar4(fmaxf(0,grade(c.x)*252+g),fmaxf(0,grade(c.y)*252+g),fmaxf(0,grade(c.z)*252+g),255);
}
