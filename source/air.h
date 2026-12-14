#include "launch.h"
#include "fall.h"
// Flight in the bird's co-moving frame. Water breaks away in correlated
// strings from individual coverts. Integrate drift, drag and gravity.
void shedding(float t,float sea){
 if(t<25.52f||t>34.02f)return;
 std::mt19937 rng(478);
 auto roll=[&](){return (rng()%65536)/65536.f;};
 for(int i=0;i<1250;i++){
  float sign=i&1?1.f:-1.f,x=56+604*roll(),y=371+87*roll();
  float born=25.62f+4.87f*roll(),speed=roll(),r=roll();
  float span=.84f+1.87f*roll(),delay=.26f+.78f*roll();
  if(t<born||t>born+delay+span)continue;
  std::mt19937 loc(132+983*i);
  auto u=[&](){return (loc()%65536)/65536.f;};
  for(int j=0;j<56;j++){
   float event=born+delay*(j+u())/56;
   float X=x+5*u(),Y=y-6*u(),z=u(),size=u(),jit=u();
   float a=t-event;
   if(a<0||a>span)continue;
   auto exitPoint=[&](float s){
    V pocket=Flight(s).wing(sign,X,Y,-1.13f);
    return mix(v(sign*32,6,8),pocket,spreadWing(s));};
   V p=exitPoint(event),vel=(p-exitPoint(event-.061f))*12;
   float drag=1-expf(-a*2);
   p+=vel*(.34f*drag)+v(sign*(11*speed+4*(jit-.5f)),-18-7*z-.981f*a,-15-12*r-3*z)*a;
   float radius=(.058f+.481f*size*size)*(1.14f-.11f*a)*sm(25.6f,27.33f,event)*sm(30.41f,27.65f,event)*sm(span,.54f*span,a)*sm(0,.048f,a);
   if(p.y<sea||radius<.034f)continue;
   V dir=unit(vel*(.68f*(1-drag))+v(sign*9*speed,-18-7*z-1.962f*a,-15-12*r));
   V A=unit(cross(dir,v(.26f,.81f,-.54f)))*radius;
   V B=unit(cross(dir,A))*radius;
   V C=dir*(radius*(2+3*jit));
   V tip[]={p+A+B*.64f-C*.5f,p-A+B*.64f-C*.5f,p-B-C*.5f,p+C};
   for(int j:{0,1,2,0,3,1,1,3,2,2,3,0}){
    Vertex q=point(tip[j],size,speed,6);q.n=unit(tip[j]-p);mesh.push_back(q);
   }
  }
 }
}
void flock(float t,float sea){
 std::mt19937 gen(773);
 auto u=[&](){return (gen()%65536)/65536.f;};
 for(int i=0;i<82;i++){
  float a=u(),b=u(),c=u(),k=u(),r=u();
  float d=t-24;
  float fly=sm(.5f+4*r,5+4*r,d);
  V p=v((i%2?-1:1)*(87+164*a+5*d),sea+1.2f+5*k+(28+39*a+16*c)*fly,148+153*b-25*d+5*r*d);
  float length=(.21f+.38f*k)*fly;
  if(length<.01f)continue;
  for(float s:{-1.f,1.f})patch(6,2,[&](float x,float y){
   float h=sin(t*(6+3*r)+k*7-1.22f*x);
   V off=v(s*x,.69f*x*h+.21f*sinf(pi*x),-.42f*x*x+.26f*y*(1-x));
   return point(p+off*length,x,y,5);
  });
 }
}
// A few close surface birds turn away from the pressure front. Their
// wings, heads and torsos have independent perspective and occlusion.
void witnesses(float t,float sea){
 if(t<25||t>31.42f)return;
 std::mt19937 rng(220);
 auto rand=[&](){return (rng()%16384)/16384.f;};
 for(int i=0;i<28;i++){
  float x=rand(),y=rand(),z=rand(),r=rand(),phase=rand()*2*pi;
  float a=t-27.4f;
  float side=i%2?1:-1;
  float roll=sm(26.36f+x,29.03f+y,t);
  float size=(.32f+.68f*sq(r))*sm(25,26.21f,t)*sm(31.37f,30.71f,t);
  V p=v(side*(12+54*x+3*a+10*roll),sea+6.08f+3.8f*y+roll*(3+8*z)+.38f*sinf(phase+2.71f*a),107+79*z+3*a);
  if(i<2){p.x=side*(4+5*x+6.13f*a);p.z=189+1.42f*a;p.y=sea+10.45f+1.77f*x+1.23f*a;size*=1.41f;}
  Bone rig=axes(side*(.14f+.64f*x),.084f+.254f*roll,side*.51f*sinf(phase+a*1.53f));
  for(float s:{-1.f,1.f})patch(13,3,[&](float u,float w){
   float beat=(6.71f+4.4f*z)*a+phase;
   float h=.63f*u*sinf(beat-1.33f*u)+.23f*sinf(pi*u)+.22f*u*u*sinf(beat-3.2f);
   V q=rig.at(s*u,h,.08f-.27f*u*u+.24f*w*(1-u*u));
   return point(p+q*size,u,w,5);
  });
  patch(8,6,[&](float u,float w){
   float rad=.088f*sinf(pi*u)+.076f*sm(.69f,1,u);
   V q=rig.at(rad*cosf(2*pi*w),rad*sinf(2*pi*w)+.062f*sm(.41f,.11f,u),.53f-.94f*u);
   return point(p+q*size,u,w,5);
  });
 }
}
void flightScene(Params& P,float t){
 if(P.study==2){P.eye=v(-282,167,-355);P.aim=v();P.focus=1.53f;P.tilt=0;return;}
 P.sea+=8.8f*cruise(t,24,26.35f)-42*sm(30.69f,32.56f,t);
 if(P.shot==1){
  P.sea=seaLevel(t);
  if(t<27)spray(t,P.sea);
  pours(t);castOff(t);drainage(t);
  shedding(t,P.sea);flock(t,P.sea);witnesses(t,P.sea);
  float az=angleAround(t);
  float r=266.69f+19*sm(24,25.97f,t)-57*sm(25.96f,29.6f,t)
            -9.6f*cruise(t,29.37f,30.39f)-81*cruise(t,30,32.8f);
  float hold=sm(28.71f,30.49f,t)*sm(32.43f,30.99f,t);
  // Extra separation keeps even the submerged primaries within the
  // horizontal bounds through the pressure peak.
  r+=hold*19+22.5f*sm(28.89f,30.66f,t)*sm(32.9f,31.29f,t);
  float y=P.sea+12.4f+3.7f*sm(24.3f,26.45f,t)-7.11f*sm(26.51f,29.81f,t);
  y+=.36f*sinf(3.1f*t)*sm(25,28,t)+1.2f*sm(31.21f,31.65f,t)*sm(32.55f,31.65f,t);
  y+=hold*3.8f;
  float focus=1.467f+.195f*sm(24.46f,26.21f,t)-.092f*sm(26.4f,28,t)+.118f*sm(28.37f,29.88f,t);
  P.focus=mix(focus,1.227f,sm(29.66f,31.4f,t))+.31f*sm(32.48f,34.24f,t);
  // Widen on the loaded stroke. Keep the water below the outer wrists in frame.
  P.focus=mix(P.focus,.963f,sm(28.73f,30.51f,t)*sm(32.91f,31.28f,t));
  float center=9+10*sm(24,26,t)+5*sm(26.4f,28.8f,t);
  V shift=v(8*sm(29.95f,29.04f,t),0,31)*sm(24.47f,28.77f,t);
  P.aim=v(0,center,6)+shift;
  P.eye=v(-r*cosf(az),y,6+r*sinf(az));
  // One physical station near the water. The animal moves +Z through
  // it, with a delayed camera tilt as the leading edge passes overhead.
  float pitch=.16f+.244f*sm(30.14f,31.62f,t)+.43f*sm(31.08f,33.05f,t)+.782f*sm(32.31f,34.43f,t);
  pitch+=.033f*sm(34.08f,36,t)-.076f*sm(30.98f,31.98f,t)*sm(33.45f,32.13f,t);
  float contactPitch=.165f-.08f*sm(29.37f,30.57f,t)+.121f*sm(30.98f,31.71f,t);
  pitch=mix(pitch,contactPitch,sm(29.22f,29.71f,t)*sm(32.45f,31.24f,t));
  V ray=v(.003f*sinf(t*2.67f),sinf(pitch),-cosf(pitch));
  if(t>29.3f)P.aim=P.eye+unit(mix(unit(P.aim-P.eye),ray,sm(29.3f,30.24f,t)))*180;
  P.tilt=-.0001f-.037f*sm(25,26.71f,t)+.041f*sm(26.68f,29.12f,t)+.021f*sinf(t*3)*sm(31.54f,33,t);
 }else if(P.shot==2){
  float u=(t-36)*.1f,b=sm(40.52f,46.2f,t);
  P.eye=v(271-184*u,117+401*u,-384+230*u);
  P.aim=mix(v(0,6,32),v(93,-408,-217),b);
  P.focus=1.39f+.34f*b;P.tilt=.076f*cosf(t*.86f);
 }else{
  P.sea=0;
  for(auto &q:mesh)q.p+=v(0,78,(t-49.37f)*104);
  float yaw=1.41f+.101f*sinf((t-46)*.78f);
  V center=v(-7.16f+.72f*(t-46),-170.34f,4.42f+.077f*(t-46));
  P.orbit=P.whaleCenter=center;
  size_t base=mesh.size();
  Cetacean whale;whale.swim((t+7)*.53f,center);
  Bone axis=axes(yaw,.098f*cosf(.85f*(t-46)),.45f+.27f*sinf(.83f*(t-46)));
  auto rotate=[&](V p){return axis.at(p.x,p.y,p.z);};
  for(size_t i=base;i<mesh.size();i++){
   Vertex& q=mesh[i];q.p=center+rotate(q.p-center);q.n=rotate(q.n);
  }
  P.eye=v(-.63f+.063f*(t-46),-190.94f,-.61f+.042f*(t-46));
  P.aim=P.eye+v(0,1,.073f);
  P.focus=1.32f;P.tilt=0;
 }
}
