// Local coordinates x=lateral, y=dorsal, z=forward. The shoulder, elbow
// and wrist carry the entire surface, including the dripping trailing edge.
#include "tide.h"
struct Flight {
 float t,bank,pitch;
 Bone axesB;
 explicit Flight(float age):t(age){
  pitch=.68f-.612f*sm(26.1f,31.83f,t)+.061f*sinf((t-31)*1.18f)*sm(28,32,t);
  bank=-.08f*sinf(.75f*t)+.178f*sm(30,33.4f,t)-.53f*sm(34,38,t)
        +.62f*sm(38.5f,42.9f,t)-.38f*sm(43.5f,46,t);
  pitch=mix(pitch,.656f-.31f*sm(25.86f,28.61f,t)-.145f*sm(28.64f,30.65f,t),effort(t));
  bank=mix(bank,.038f*sinf(t*1.83f),effort(t));
  pitch+=.052f*sm(29.45f,30.52f,t)*sm(31.68f,30.74f,t);
  if(t>=46){bank=.058f*sinf(t);pitch=.02f;}
  float face=sm(28.76f,29.94f,t)*sm(35.01f,32.97f,t);
  bank*=1-.89f*face;
  bank+=.021f*sm(30.35f,30.94f,t)*sm(31.75f,30.98f,t)-.017f*sm(31.07f,31.69f,t)*sm(32.52f,31.72f,t);
  axesB=axes(.068f*sinf(t*.82f)*(1-.89f*face),pitch,bank);
 }
 V pose(float x,float y,float z) const {return axesB.at(x,y,z);}
 V head(float u,float a,float side,V &chart) const {
  // Keep the topological landmark of the eye from one skull to the next.
  float X=19+1761*u-60*sm(0,.147f,u)*sm(.48f,.158f,u);
  float L=bird.edge(X,true),H=bird.edge(X,false);
  float Y=mix(L,H,a);
  float rr=2*sqrtf(sat(a*(1-a)));
  float width=(H-L)*.037f*rr*sqrtf(sm(0,.021f,u));
  width*=.87f+.28f*sm(.12f,.33f,u);
  float z=81-144*u-1.62f*sm(345,425,Y)*sm(70,23,X);
  float y=(356-Y)*.085f-1.44f*sm(353,425,Y)*sm(62,24,X);
  float bend=sm(.39f,.076f,u);
  float turn=.11f*sinf(.71f*t+.17f)*bend;
  V q=pose(side*width+(z-21)*sinf(turn),y+1.68f*bend*sinf(t*1.73f),21+(z-21)*cosf(turn));
  if(t<33.44f){
   // Strong, deep chest and a hooked maxilla. Give the skull its own
   // yaw and pitch about the base of the neck while the keel stays low.
   float mantle=sm(.49f,.137f,u);
   float flex=sm(.355f,.16f,u);
   float neck=sm(.59f,.39f,u);
   float jaw=(356-Y)*.124f;
   float brow=expf(-sq((X-232)*.018f)-sq((Y-253)*.049f));
   float cheek=expf(-sq((X-236)*.034f)-sq((Y-282)*.061f));
   float r=width*(1+.43f*neck+.35f*mantle-.41f*sm(160,61,X));
   float mask=sm(114,170,X)*sm(370,271,X)*sm(80,37,fabsf(Y-285));
   float faceWidth=4.41f+8.8f*sm(161,284,X)+2*sm(251,327,X);
   // All corrective deltas must die out at the two poles of the ring.
   float weld=sqrtf(sm(0,.26f,a)*sm(1,.75f,a));
   r=mix(r,faceWidth*weld,mask*.94f)*(.985f+.082f*sm(272,446,X));
   // A raptor's maxilla turns down to a narrow blade. The profile
   // has a deep notch where the lower bill ends. Avoid carrying that
   // change in height into the cross-sectional width of the culmen.
   float horn=sm(88,43,X);
   float span=mix(H-L,fmaxf(1,383-L),horn);
   float rrTip=sqrtf(sat((Y-L)/span));
   float rim=sm(337,426,Y);
   float taper=sm(19,46,X);
   float halfBill=(.74f+1.62f*taper)*rrTip*sqrtf(sat(1-a))*
                   sqrtf(sm(0,.021f,u))*(1-.92f*rim);
   r=mix(r,halfBill*2.27f,sm(103,54,X));
   float W=side*(r+weld*(.89f*brow-.218f*cheek));
   float Z=1.27f*(z-40)-sm(29.94f,31.73f,t)*sm(.135f,.001f,u)*5.8f;
   float Yh=mix(y*1.39f,jaw-1.25f*sm(136,22,X),flex)+1.33f*flex*sinf(1.67f*t);
   float az=(.21f+.61f*sm(25.79f,28.89f,t)-.83f*sm(29.16f,30.24f,t))*flex;
   float bow=(-.223f-.215f*sm(26,28.86f,t)-.125f*sm(29.96f,31.5f,t))*flex;
   // The neck braces against the stroke, then extends before the stern.
   bow+=flex*(-.081f*sm(29.46f,30.54f,t)+.149f*sm(30.53f,31.27f,t)-.068f*sm(31.38f,32.24f,t));
   // The tip extends in front of the closed mouth before bending down.
   float tip=sm(.107f,.01f,u);
   float hook=sm(299,392,Y)*tip;
   float round=sm(25.29f,26.8f,t)*sm(28.76f,26.79f,t);
   Z+=round*(2.82f*tip-1.28f*hook);
   Yh+=round*1.84f*hook;
   Z+=sm(78,21,X)*(.98f*sm(407,342,Y)-.46f*rim);
   Yh-=1.09f*sm(65,28,X)*rim;
   az+=.113f*sm(30.49f,31.53f,t)*sm(32.45f,31.84f,t)*flex;
   float over=sm(31.06f,31.99f,t)*sm(33.36f,32.21f,t);
   az+=.19f*over*flex;
   bow-=.148f*over*flex;
   float Zc=Z*cosf(bow)-Yh*sinf(bow),Yc=Yh*cosf(bow)+Z*sinf(bow);
   V skull=pose(W*cosf(az)+Zc*sinf(az),Yc+5.81f*mantle+1.89f*sm(28.65f,29.75f,t)*neck,
                  40+Zc*cosf(az)-W*sinf(az));
   q=mix(q,skull,effort(t));
  }
  chart=v(side*rr,X/2172,Y/724);
  return q;
 }
 V wing(float side,float x,float y,float camber,float flutter=0)const{
  float q=x/880;
  float drive=(t-29.35f)*.83f+1.62f*sm(29.55f,31.48f,t)-.086f*side*sinf(.69f*t);
  float amp=1-.62f*sm(31.73f,35.7f,t)-.27f*sm(35.8f,39.1f,t);
  float upper=.112f+.62f*amp*cosf(drive)+.204f*sm(29,25.4f,t);
  float fore=upper+.19f*cosf(drive-.72f)*amp-.042f;
  float wrist=.078f+.79f*amp*cosf(drive-1.32f)-.26f*sm(30.3f,27.6f,t);
  float load=effort(t);
  float set=sm(25.4f,29.72f,t);
  float lift=sm(26.13f,27.38f,t);
  float strike=sm(29.77f,31.12f,t);
  upper=mix(upper,.27f+.195f*set+.07f*lift-.87f*strike+.033f*side*sinf(t*1.31f),load);
  fore=mix(fore,.427f+.352f*set-1.12f*sm(29.95f,31.34f,t),load);
  wrist=mix(wrist,-.48f+.55f*sm(27.23f,30.03f,t)-.31f*sm(30.34f,31.64f,t),load);
  // The shoulder starts first. The wrist loads later and fans out
  // against the surface before recovering. Leave the leading arc visible.
  float loaded=sm(29.43f,29.96f,t)*sm(32.91f,31.52f,t);
  if(loaded>0){
   float s=t-side*.023f;
   upper=mix(upper,.546f-.645f*sm(29.85f,30.93f,s)+.149f*sm(30.88f,31.57f,s),loaded);
   fore=mix(fore,.802f-.972f*sm(29.94f,31.02f,s)+.16f*sm(31.03f,31.59f,s),loaded);
   wrist=mix(wrist,.088f-.37f*sm(30.06f,30.92f,s)+.43f*sm(30.97f,31.64f,s),loaded);
  }
  // A preparatory power stroke before the launching stroke. The elbow
  // follows the shoulder and the wrist yields on contact with the sea.
  auto paddle=[&](float delay){
   float s=t-delay-.026f*side;
   return .196f*sm(26.06f,27.29f,s)-.566f*sm(27.32f,28.26f,s)
         +.37f*sm(28.26f,29.65f,s);
  };
  if(t>26&&t<30){
   upper+=paddle(0)*.87f;
   fore+=paddle(.071f)*1.12f;
   wrist+=paddle(.174f)*.48f;
  }
  // The chest rises while the wrists still carry the wet fan. Recover
  // in sequence rather than straightening the whole span at once.
  float recoil=sm(30.96f,31.43f,t)*sm(32.28f,31.55f,t);
  upper-=.129f*recoil;
  fore-=.174f*recoil;
  wrist-=.093f*sm(31.16f,31.57f,t)*sm(32.38f,31.67f,t);
  // Complete the power stroke underneath the climbing body. Recovery
  // starts at the shoulder and runs to the outer shafts after clearance.
  float time=t-.022f*side;
  auto follow=[&](float lag){
   float s=time-lag;
   return sm(30.91f,31.49f,s)*sm(32.46f,31.66f,s);
  };
  upper-=.222f*follow(0);
  fore-=.378f*follow(.098f);
  wrist-=.471f*follow(.172f);
  upper+=.127f*sm(31.68f,32.47f,time)*sm(33.63f,32.48f,time);
  float a=mix(mix(upper,fore,sm(.25f,.37f,q)),wrist,sm(.54f,.72f,q));
  // Smooth the spanwise derivatives without moving the wrist.
  auto roundHinge=[](float x){return (x+sqrtf(x*x+.00186f))*.5f;};
  float w=roundHinge(q-.628f),f=roundHinge(q-.316f)-w,h=q-f-w;
  float dx=h*cosf(upper)+f*cosf(fore)+w*cosf(wrist);
  float dy=h*sinf(upper)+f*sinf(fore)+w*sinf(wrist);
  float twist=.16f*sinf(drive-1.62f*q)+.086f;
  float chord=(y-220)/311;
  float d=camber+flutter-chord*twist*52+sin(pi*q)*2.2f;
  V p=pose(side*(265*dx-sinf(a)*d),265*dy+cosf(a)*d,34-(y-211)*.234f-15*q*q);
  if(load>0){
   // Loaded wings present the vanes to the camera. Lower the wrist and
   // twist the chord progressively from the shoulder to the fingers.
   float tilt=.47f+.20f*set+.074f*sinf(drive-1.42f*q)-.52f*strike;
   float sec=(y-212)*.289f;
   float depth=camber*1.51f+flutter+3.46f*sinf(pi*q)+5.21f*sm(.73f,.23f,q);
   float foreshorten=sec*sinf(tilt);
   float bow=depth-foreshorten;
   V fold=pose(side*(240*dx-sinf(a)*bow*.46f),240*dy+cosf(a)*bow,
              38-sec*cosf(tilt)-18*q*q-depth*sinf(tilt));
   p=mix(p,fold,load);
  }
  if(t>27.3f&&t<29.8f){
   float drop=sm(27.34f,28.32f,t)*sm(29.76f,28.33f,t);
   float below=fmaxf(0,seaLevel(t)-p.y);
   p.y+=drop*below*below/(12+below);
  }
  // Load on the primaries bends the trailing tips toward the free surface.
  // Below 34 units of clearance the compliance increases continuously.
  if(t>29.5f&&t<33.74f){
   float sea=seaLevel(t);
   // Progressive resistance as each web reaches the surface. The
   // outer vanes flex farther back than the elbow and linger on recovery.
   float soft=sm(29.5f,30.12f,t)*sm(33.74f,33.13f,t);
   p.y-=sm(30.9f,31.3f,t)*sm(31.83f,31.34f,t)*sm(.39f,.95f,q)*(6+5*chord);
   float depth=fmaxf(0,sea+2.5f-p.y);
   float cup=depth/(depth+9);
   p.y+=soft*depth*cup;
   p.z-=soft*cup*(2+9*q);
   p.x+=soft*side*cup*(2-4*q);

  }
  return p;
 }
 V tail(float side,float u,float w)const{
  float k=.13f+.87f*sm(27.6f,30.8f,t);
  return pose(side*(w-.01f)*(6+26*u*k),.89f*sinf(pi*u)-1.2f-2.16f*w*w+2.8f*u*sinf(.85f*t),
              -47-60*u*(1-.29f*w*w));
 }
};
float spreadWing(float t){return sm(24.4f,27.58f,t);}
V plumeUV(float side,float x,float y){return v((887+side*x)/1774,(y+3)/887,1);}


// Each feather carries coordinates along the shaft and across its two
// webs, in addition to its shared skin coordinates. Never reseed by pose.
Vertex vane(Vertex s,float a,float b,float id){
 s.vane=v(a,2*b-1,id);
 return s;
}
float leading(float x){return mix(244.f,dorsal.edge(887+x,true),sm(72,155,x));}
float trailing(float a){return 454-64*sm(.59f,1,a);}
float serration(float u,float j,float w){
 float e=sm(.23f,.86f,u)*sq(2*w-1);
 float split=sm(.76f,1,sinf(53*u+2.4f*j)*sinf(19*u+2*j));
 return 1-e*(.032f+.031f*sinf(134*u+7*j+w)+.146f*split);
}
// The folded primary tips lie on successive stations around the fin.
// The bases are embedded in it from the start. Only the free lengths
// can fan out. The anchor and vane share one surface and material chart.
template<class Anchor>void remiges(const Flight& f,float side,Anchor fin){
 float t=f.t;
 auto blade=[&](float x,float y,float camber,float drift,float u,float w,int j,bool outer){
  float id=1+j+(outer?20:0)+(side>0?37:0);
  float a=sat((x-18)/602),v0=sat((y-leading(x))/(trailing(a)-leading(x)));
  float tip=outer?.95f+.045f*sinf(j*.33f):a;
  float chord=outer?.073f+.098f*j:1;
  float slack=sm(0,.96f,u);
  float span=mix(a,tip,slack),bend=mix(v0,chord,slack);
  float k=1-2*bend;
  Vertex root=fin(span,k,-sqrtf(sat(1-k*k)));
  float lag=.092f*sinf(id*2.72f)+.102f*a;
  float roll=sm(24.08f+lag,27.59f+lag,t);
  float peel=sm(24.27f+lag,27.91f+lag,t);
  float open=roll*mix(.65f,1.f,peel);
  V p=f.wing(side,x,y,camber,drift);
  // Subtract the folded location on the extended wing. No acceleration
  // from a hidden point inside the chest and no separate birth frame.
  float X=18+602*span,Y=mix(leading(X),trailing(span),bend);
  V folded=f.wing(side,X,Y,-(7.4f-4.7f*span)*sqrtf(sat(1-k*k))+2.8f*sinf(pi*bend));
  root.p+=(p-folded)*(spreadWing(t)*open);
  V uv=plumeUV(side,x,y);
  root.aux.x=uv.x;
  root.aux.y=uv.y;
  root.uv.z=30;
  return vane(root,u,w,id);
 };
 for(int j=0;j<20;j++){
  float q=j/19.f,x=86+481*q;
  patch(32,10,[&](float u,float w){
   float width=sqrtf(1-.99986f*powf(u,6));
   float W=(w-.5f)*53*width*serration(u,j,w);
   float X=x+W+(29*q-9)*u;
   float jig=side*.67f+2.14f*j;
   float Y=mix(290.f,526-41*q+10*sinf(j*4.113f)+2.92f*sinf(jig),u);
   return blade(X,Y,(sinf(pi*w)*1.4f+2.67f*(w-.5f))*width+2.6f*sinf(pi*u)-.27f-(3.9f+.91f*sinf(j*2.19f))*sm(.27f,.7f,u),
       -sq(u)*(3+1.36f*sinf(t*2+j+side*.81f)+.44f*sinf(t*4.13f+jig)),u,w,j,false);
  });
 }
 float ends[][2]={{819,220},{864,265},{878,322},{878,381},{865,445},{829,504},{782,534},{711,550},{650,537},{597,510}};
 for(int j=0;j<10;j++)patch(56,12,[&](float u,float w){
  float x=ends[j][0],y=ends[j][1],bx=493+j*6.f,by=211+j*14.f;
  float W=(w-.5f)*(j==0?29.f:53.f)*sqrtf(1-.999f*u*u)*serration(u,19+j,w);
  float X=mix(bx,x,u)-W*(y-by)/320,Y=mix(by,y,u)+W*(x-bx)/340-8*sinf(pi*u);
  float h=1-sm(.73f,1,u);
  return blade(X,Y,1.41f*sinf(pi*w)*h+(2.2f-3.81f*w)*h,
    sq(u)*(5.4f*sinf(.94f*t+.39f*j)+2.18f*sinf(1.86f*t+j*4.71f)),u,w,j,true);
 });
}
// Twelve load-bearing rectrices and two graduated tiers of coverts, on
// a flexible fan. Tips flex later than roots. Width falls off near the
// rounded ends. Keep a continuous rachis despite worn edges.
void rectrices(const Flight& f,float side){
 float t=f.t;
 for(int tier=0;tier<3;tier++){
  int count=tier?10:6;
  for(int j=0;j<count;j++){
   float id=101+j+tier*19+(side>0?67:0),c=(j+.5f)/count;
   float phase=id*2.48f;
   float length=(tier==0?1.046f:tier==1?.67f:.424f)+.023f*sinf(phase);
   patch(tier?21:68,tier?8:16,[&](float u,float w){
    // Concentrate longitudinal segments around a round, frayed tip.
    u=1-sq(1-u);
    float z=u*length;
    float r=2*w-1;
    float edge=sqrtf(1-.9999f*powf(u,tier?5:10))*serration(u,id,w);
    float k=c+(.74f/count)*r*edge+.034f*sinf(phase+z*1.91f)*z;
    float flex=sinf(2.74f*t-2.6f*z+.7f*c)+.37f*sinf(5.72f*t+phase-3*z);
    float tube=.34f*expf(-r*r*34)*edge;
    float shell=(1-r*r)*.74f*edge+tube;
    V p=f.tail(side,z,k);
    // Offset adjacent vanes like shingles without alternating height.
    float wave=z*z*(1.34f*flex+.71f*sinf(phase));
    float lift=.64f*c-.52f*r*edge+.72f*sinf(z*pi);
    float under=tier==0?0.f:tier==1?-1.49f:-2.44f;
    p+=f.axesB.up*(lift+wave+under-shell*(tier?.78f:1));
    p+=f.axesB.right*(side*z*z*(1.93f*sinf(.95f*t+.6f*c)+.4f*sinf(t+phase)));
    p=p-f.axesB.front*(1.12f*z+z*z*(.63f*sinf(phase+2*t)-.52f*r*r*edge));
    float X=.5f+side*k*(.029f+.068f*z),Y=(478+369*z*(1-.31f*k*k))/887;
    return vane(point(p,u,k,34,v(X,Y,1)),u,w,id);
   });
  }
 }
}
