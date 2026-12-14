// Optional CPU-only check, using the same vertices as the renderer.
#include <cstdio>
#include <string>
#include <cmath>
#include <vector>
#include <random>
#include <fstream>
#include <iterator>
#include "common.h"
#include "animals.h"
int main(){
 initialize();
 size_t topology[4]={};
 float keelLow=100,keelHigh=-100,maxSpread=0;
 for(int frame=744;frame<1032;frame++){
  float seconds=(frame+.5f)/24;
  float t=shotClock(seconds);
  bool launchShot=frame>=880&&frame<=954;
  Params p={};p.t=seconds;
  if(launchShot)scene(p);
  else{ mesh.clear();Leviathan k;k.swim(t,true,seconds); }
  V ray=unit(p.aim-p.eye);
  V right=unit(cross(v(p.tilt,1,0),ray));
  float spread=0;
  size_t n[4]={};
  int ntip[2]={},wet[2]={};
  float depth[2]={1000,1000};
  for(size_t i=0;i<mesh.size();i+=3){
   const auto &s=mesh[i];
   if(s.vane.z==0)continue;
   if(!std::isfinite(dot(s.p,s.p)))return 3;
   int m=int(s.uv.z),group=m==0?0:m==2?1:m==30?2:3;
   n[group]++;
   if(m==30&&launchShot){
    V delta=s.p-p.eye;
    spread=fmaxf(spread,fabsf(dot(right,delta)*p.focus/dot(ray,delta)));
   }
   if(m!=30||s.vane.x<.90f||fabsf(s.p.x)<95)continue;
   int side=s.p.x>0;
   float h=s.p.y-seaLevel(t);
   ntip[side]++;wet[side]+=h<0;
   depth[side]=fminf(depth[side],h);
  }
  for(int i=0;i<4;i++){
   if(i==3 && t<=27.5f)continue;
   if(!topology[i])topology[i]=n[i];
   if(!n[i]||topology[i]!=n[i])return 4;
  }
  if(launchShot){
   V chart;float keel=Flight(t).head(.34f,1,1,chart).y-seaLevel(t);
   if(frame>=896&&frame<=918)maxSpread=fmaxf(maxSpread,spread);
   if(frame>=896&&frame<=906)keelLow=fminf(keelLow,keel);
   if(frame>=912&&frame<=920)keelHigh=fmaxf(keelHigh,keel);
   if(frame%3==0)printf("%.3f, keel %.2f, projected outer limit %.3f, wetted sample ratio %.3f %.3f\n",
      seconds,keel,spread,float(wet[0])/ntip[0],float(wet[1])/ntip[1]);
  }
  if(frame>=816 && frame<880 && !(frame%4)){
   printf("%.2fs   tips below mean water L %4.0f%% R %4.0f%%    minimum clearance %6.2f %6.2f\n",
    seconds,100.f*wet[0]/ntip[0],100.f*wet[1]/ntip[1],depth[0],depth[1]);
  }
  if(frame==848||frame==880||frame==921||frame==908||frame==950){
   for(int j=0;j<2;j++)if(ntip[j]==0||((frame==848||frame==921||frame==908)?wet[j]<ntip[j]/3:wet[j]>ntip[j]/5))return 5;
  }
 }
 printf("Keel station rise %.2f to %.2f, maximum horizontal extent %.4f at impact (frames 896-918)\n",keelLow,keelHigh,maxSpread);
 if(keelHigh-keelLow<9.f || maxSpread>1.f)return 8;
 printf("Stable triangle counts on active tracts, body %zu, coverts %zu, remiges %zu, tail %zu\n",
 topology[0],topology[1],topology[2],topology[3]);
 for(int frame:{1272,1332,1362,1384,1410}){
  Params p={};p.t=(frame+.5f)/24;scene(p);
  V z=unit(p.aim-p.eye),right=unit(cross(v(p.tilt,1,0),z));
  float lo=1,hi=-1;
  for(const Vertex& a:mesh){
   if(a.uv.z<11||a.uv.z>20)continue;
   V d=a.p-p.eye;float x=p.focus*dot(d,right)/dot(d,z);
   lo=fminf(x,lo);hi=fmaxf(x,hi);
  }
  printf("Frame %d, whale occupies %.1f%% of the frame width\n",frame,50*(hi-lo));
  if(hi-lo>.41f||hi-lo<.22f)return 6;
 }
}
