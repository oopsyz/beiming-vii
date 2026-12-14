#include "mantle.h"
constexpr float startClimb=20.25f;
struct Leviathan:Body{
 V eye;
 void swim(float time,bool emit,float seconds){
  t=time;blue=false;
  opening=.91f*sm(6.23f,9.71f,t);
  gape=1.9f+1.48f*sm(7,12.6f,t)-1.24f*sm(15.07f,18.9f,t)+.83f*sm(18.9f,22.55f,t);
  // A lateral tail beat continues during the pullback. The pitch wave,
  // fin opening and change of depth all wait for the wide silhouette.
  float beat=seconds-7;
  spine.bend([&](float u){
   float sweep=beat*.881f-u*5.01f;
   float yaw=(.026f+.74f*powf(u,2.51f))*sinf(sweep);
   float pitch=mix(.03235f,.04f+.034f*sinf(beat*.92f-2.81f*u),sm(startClimb,24.44f,seconds));
   pitch+=.66f*sm(startClimb+u*2.17f,27.94f+u,seconds);
   // A bend travels into the tail stock and recovers as the fins open.
   float drive=sm(startClimb,23.86f,seconds)*sm(20.32f,18.11f,beat);
   pitch+=drive*powf(u,1.76f)*.394f*sinf(1.48f*(beat-14.84f)-3.4f*u);
   yaw+=drive*u*u*.38f*sinf(1.22f*beat-4.37f*u+.94f);
   float roll=.069f*sinf(.69f*beat-u*2.41f)+.23f*sm(21.4f,17.51f,beat);
   return axes(yaw,pitch,roll*sm(startClimb,24.15f,seconds));
  },215,.43f);
  eye=section(ring(236),391,-1,false).p;
  if(!emit)return;
  gape*=sm(26.56f,24.13f,t);
  hull();
  Flight flight(t);float open=spreadWing(t);
  if(t>24&&t<36)contourFeathers(*this,flight);
  for(float side:{-1.f,1.f}){
   if(t>27.5f)rectrices(flight,side);
   // Upright forked tail including a thin, flexible trailing membrane.
   patch(55,20,[&](float a,float w){
    float x=1444+312*a;
    float outer=fish.edge(x,side>0,1);
    float inner=432-side*(sm(.581f,1,a)*.22f+sqrtf(sat((a-.59f)/.41f))*.78f)*271;
    float y=mix(inner,outer,w);
    auto B=spine.sample((x-12)/1748);
    float xoff=.86f*sinf(pi*w)+a*a*3.4f*sinf(.88f*beat-4.72f+w*.71f);
    V p=B.at(xoff,(432-y)*.123f);float m=sm(26.66f,29.61f,t);
    return point(mix(p,flight.tail(side,a*(1-.55f*sm(27.56f,29.4f,t)),w*.93f),m),x/1774,y/887,1,
                 v(.5f+side*w*(.033f+.069f*a),(480+378*a*(1-.31f*w*w))/887,m));
   });
   // Pectoral roots sit inside the shoulder. Spreading the fins precedes lift.
   auto B=spine.sample(.305f);
   V root=section(ring(545),449,side,true).p-B.right*(side*2.26f);
   auto membrane=[&](float a,float k,float thick){
    float flex=sinf(beat*.783f-1.58f*a+.32f*side);
    float spread=sm(startClimb+.67f*a,27.56f,seconds);
    float angle=.47f+.112f*flex+.94f*spread-.137f*a*a;
    float sweep=80*a;
    float reach=sweep*sinf(angle);
    float back=sweep*cosf(angle);
    float width=(8.9f+7.26f*sinf(a*pi))*sqrtf(1-powf(a,1.67f));
    float across=k*width;
    float drop=a*(8-7*flex+13*(1-spread))+5.21f*sinf(3*a+beat*.68f)*a;
    float twist=.095f+1.12f*spread+.28f*a+.24f*flex;
    float depth=width*(.206f*thick+.114f*k*k);
    float tangent=across*sinf(twist)+depth*cosf(twist);
    V p=root+B.right*(side*(reach+tangent*cosf(angle)))+
         B.front*(-back+tangent*sinf(angle))+
         B.up*(-depth*sinf(twist)+across*cosf(twist)-drop);
    if(!open)return point(p,a,.5f-.5f*k,2);
    float X=18+602*a,front=leading(X),aft=trailing(a);
    float Y=mix(front,aft,.5f-.5f*k);
    V alt=plumeUV(side,X,Y);alt.z=sm(24.73f+.37f*a,27.85f+.22f*a,t);
    V deployed=flight.wing(side,X,Y,(7.4f-4.7f*a)*thick+2.8f*sinf(.5f*pi*(1-k)));
    return point(mix(p,deployed,open),a,.5f-.5f*k,2,alt);
   };
   patch(78,t>24?40:39,[&](float a,float w){
    return membrane(a,cosf(2*pi*w),sinf(2*pi*w));
   });
   if(t>24){
    remiges(flight,side,membrane);
    if(t<36)coverts(flight,side,membrane);
   }
  }
 }
};
void shoal(float t,V center){
 std::mt19937 g(896);auto randf=[&](){return (g()%10000)*.0001f;};
 for(int i=0;i<490;i++){
  float a=randf(),b=randf(),c=randf(),r=randf(),d=randf();
  bool byWhale=i<184;
  V o=byWhale?center+v((a-.5f)*2.2f,-.84f+.31f*c+.36f*sinf(7*b-t*1.11f),b*7-3.5f+.093f*t):
    v(-32-30*a,center.y-18+11*c+2*sinf(7*b+.47f*t),-84+169*b+t*.67f);
  float s=(byWhale?.023f:.169f)*(.5f+.9f*r);
  if(byWhale)s*=sm(16,12,t);
  if(s<.001f)continue;
  patch(5,3,[&](float u,float w){
   float h=w*2*pi,rad=.143f*sinf(pi*u)+.25f*sm(.8f,1,u);
   return point(o+v(rad*.51f*cosf(h)+.18f*u*u*sinf(t*9+d*7-u*5),rad*sinf(h)+.26f*u*cosf(1.12f*t-7*b),1-2*u)*s,u,w,4);
  });
 }
}
