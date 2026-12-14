#include "spray.h"
// A single camera in the translating frame of the large animal.
// Monotone Hermite interpolation through measured camera distances.
float pull(float t){
 const float times[]={0,1,2,3.4f,5,7,9,11,13,15,17,19,21,24};
 const float radii[]={.181f,.422f,1.97f,4.98f,7.23f,9.85f,14.77f,25.11f,63,151,206,231,248,267};
 const float rates[]={.038f,.67f,2.32f,1.84f,1.23f,1.6f,3.32f,8.2f,33.7f,40,17,10,7,4};
 int i=0;while(i<12&&times[i+1]<t)i++;
 float dt=times[i+1]-times[i],q=sat((t-times[i])/dt);
 return mix(radii[i],radii[i+1],q*q*(3-2*q))+dt*q*(1-q)*((1-q)*rates[i]-q*rates[i+1]);
}
// Antiderivative of smoothstep. At b, the velocity has reached cruise.
float cruise(float t,float a,float b){
 float x=sat((t-a)/(b-a));
 return (b-a)*x*x*x*(1-.5f*x)+fmaxf(0,t-b);
}
float shotClock(float seconds){
 // Stretch the opening. Join the original speed before the wide view.
 // Ease into a moving wide view before the first propulsive stroke.
 float ease=cruise(seconds,17.75f,20.25f)-cruise(seconds,21.75f,24.25f);
 return .75f*seconds+.25f*cruise(seconds,14,18)-.75f*ease;
}
#include "air.h"
void scene(Params& P){
 mesh.clear();
 float seconds=P.t;
 float t=P.t=shotClock(seconds);
 P.shot=t<=24?0:t<36?1:t<46?2:3;
 Leviathan huge;huge.swim(t,P.study!=1,seconds);
 // Work in Kun's translating frame with Y=0 at the spine pivot.
 // The surface and the whale have fixed world heights. Kun rises
 // above the camera's initial station, accelerating gently into the climb.
 const float seaAtRest=59+18.8f*(20-13.f);
 float lift=18.8f*cruise(seconds,startClimb,23.25f)+32.9f*sm(startClimb,26.75f,seconds);
 P.lift=lift;
 P.sea=seaAtRest-lift;
 P.fall=sm(19.68f,20.9f,t);
 // Keep the big head almost still as its eye opens, releasing the counter-
 // rotation of the torso as the animal pitches upward.
 V correction=(v(-21.2f,8,63)-huge.eye)*(1-sm(10.7f,16.9f,t));
 correction.y=(8-huge.eye.y)*(1-sm(startClimb,23.25f,seconds));
 for(auto &vertex:mesh)vertex.p+=correction;
 P.orbit=huge.eye+correction;P.open=huge.opening;
 if(P.shot||P.study==2){flightScene(P,t);return;}
 V center=v(-28.2f,7.85f-lift,63+.49f*(seconds-11.2f));
 P.whaleCenter=center;
 Cetacean blue;blue.swim(.53f*seconds,center);
 if(P.study){
  P.eye=center+v(-5.67f,-.82f,1.71f);P.aim=center;P.focus=1.69f;P.tilt=0;return;
 }
 shoal(t,center);
 spray(t,P.sea);
 float r=pull(t)*(1+.074f*sm(11.7f,15,t)*sm(18.71f,15.3f,t));
 V target=mix(blue.eye,blue.shoulder,sm(1,3.18f,t));
 target=mix(target,center,sm(2.5f,5.17f,t));
 target=mix(target,v(-26.5f,center.y,63),sm(5.24f,9.84f,t));
 target=mix(target,v(0,0,-11),sm(11.45f,16.28f,t));
 target+=v(0,9,17)*sm(18.63f,22.65f,t)+v(0,-13,-9)*sm(15.23f,17.26f,t)*sm(19.55f,17.55f,t)
        +v(0,-9,-9)*sm(18.32f,20.56f,t)*sm(23.61f,21.54f,t);
 float az=.117f+.814f*sm(.32f,2.97f,t)-.78f*sm(2.85f,6.91f,t)
          +.19f*sm(8,14,t)-.215f*sm(13,16.35f,t)+.56f*sm(16.3f,20.21f,t)-.43f*sm(20.21f,23.94f,t);
 float dip=.02f+.23f*sm(1.1f,3.7f,t)-.171f*sm(3.66f,7,t)+.71f*sm(startClimb,26.97f,seconds);
 float dy=-r*sinf(dip);
 float cut=t-22.74f;
 float follow=P.sea-target.y+cut*(2.82f+4.43f*cut*cut);
 dy=mix(dy,follow,sm(19.23f,22.56f,t));
 float d=sqrtf(fmaxf(.01f,r*r-dy*dy));
 V pos=target+v(-d*cosf(az),dy,d*sinf(az));
 float tilt=.055f*sinf(t*.838f)*(1-.87f*sm(5.5f,8.5f,t)*sm(16.8f,13,t))+.048f*sm(14.5f,19,t)-.1f*sm(19,22,t);
 P.aim=target;P.eye=pos;P.focus=1.95f-.378f*sm(.32f,5.48f,t)-.265f*sm(11,15.45f,t)-.33f*sm(15.45f,18.83f,t)+.49f*sm(20.43f,24,t);P.tilt=tilt;
 // Pan and rise on a dolly. The whale swims level in world space. Solve
 // the camera track to keep that glide level in the image through the eye
 // reveal, then let the giant take over as the lens dives beneath it.
 if(seconds>5.2f && seconds<26.4f){
  V f=unit(target-pos),R=unit(cross(v(tilt,1,0),f)),U=cross(f,R);
  float x=.052f-.773f*sm(9.24f,20.85f,seconds)-.026f*sm(19.2f,23.45f,seconds);
  float y=.082f-.354f*sm(23.42f,25.25f,seconds);
  V ray=f+R*(x/P.focus)+U*(y*.421f/P.focus);
  float travel=(center.x-pos.x)/ray.x;
  float slide=(center.z-pos.z-ray.z*travel)*sm(7,10.3f,seconds)*sm(26.4f,23.32f,seconds);
  V offset=v(0,0,slide);
  float k=y*.421f/P.focus;
  V residual=center-(pos+offset);
  float heave=(dot(residual,U)-k*dot(residual,f))/(U.y-k*f.y);
  offset.y=heave*sm(5.2f,10.3f,seconds)*sm(25.62f,24.48f,seconds);
  P.aim+=offset;P.eye+=offset;
 }
}
