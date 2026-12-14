#include <algorithm>
#include <array>
constexpr float pi=3.141592654f;
std::vector<Vertex> mesh,grid;
struct Chart{
 int w,h;
 std::vector<uchar4> rgb;
 std::vector<int> top,bot;
 void load(int W,int H,const char *file,const char *out){
  w=W;h=H;rgb.resize(w*h);top.resize(w,h);bot.resize(w,-1);
  if(!std::ifstream(file,std::ios::binary).read((char*)rgb.data(),w*h*4))exit(5);
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   auto &c=rgb[y*w+x];
   bool bg=c.y>1.18f*fmaxf(c.z,c.x)+8;
   if(!bg){top[x]=(std::min)(top[x],y);bot[x]=y;}
   c.w=bg?0:255;
  }
  // Dilate albedo at UV island borders before bilinear filtering.
  for(int k=0;k<14;k++){
   auto b=rgb;
   for(int i=w+1;i<int(rgb.size())-w-1;i++)if(!b[i].w)
    for(int j:{i+1,i-1,i+w,i-w})if(b[j].w){rgb[i]=b[j];break;}
  }
  std::ofstream(out,std::ios::binary).write((char*)rgb.data(),w*h*4);
 }
 float edge(float x,bool up,int n=2){
  // The profile starts inside the transparent border. Exclude all empty columns.
  x=fmaxf(x,w==2060?19.05f:13.05f);
  int i=int(x);float a=0;
  for(int j=i-n;j<=i+n;j++)a+=mix(float(up?top[j]:bot[j]),float(up?top[j+1]:bot[j+1]),x-i);
  return a/(2*n+1);
 }
} fish,whale,bird,dorsal;
void initialize(){
 fish.load(1774,887,"kun.bin","skin.bin");
 whale.load(2060,763,"whale.bin","blue.bin");
 bird.load(2172,724,"side.bin","raptor.bin");dorsal.load(1774,887,"peng.bin","plume.bin");
 mesh.reserve(1500000);
}
Vertex point(V p,float x,float y,float id,V aux=v()){return {p,v(),v(x,y,id),aux,v()};}
template<class G>void patch(int a,int b,G fn){
 grid.resize((a+1)*(b+1));
 auto at=[&](int i,int j)->Vertex&{return grid[i*(b+1)+j];};
 for(int i=0;i<=a;i++)for(int j=0;j<=b;j++)at(i,j)=fn(float(i)/a,float(j)/b);
 for(int i=0;i<=a;i++)for(int j=0;j<=b;j++){
 V dx=at(i+(i<a),j).p-at(i-(i>0),j).p,dy=at(i,j+(j<b)).p-at(i,j-(j>0)).p;
 at(i,j).n=unit(cross(dx,dy));
 }
 for(int i=0;i<a;i++)for(int j=0;j<b;j++){
 Vertex q[]={at(i,j),at(i+1,j),at(i,j+1),at(i+1,j),at(i+1,j+1),at(i,j+1)};
 mesh.insert(mesh.end(),q,q+6);}
}

// Local length unit = 5 metres. Swim +Z. bend() integrates tangent directions
// instead of shifting cross sections, so the back retains its arc length.
struct Bone{
 V o,right,up,front;
 V at(float x,float y,float z=0)const{return o+right*x+up*y+front*z;}
};
Bone axes(float yaw,float pitch,float roll){
 V z=v(sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch));
 V r=v(cosf(yaw),0,-sinf(yaw)),u=cross(z,r);
 return {v(),r*cosf(roll)+u*sinf(roll),u*cosf(roll)-r*sinf(roll),z};
}
struct Spine{
 static const int N=400;
 Bone b[N+1];
 template<class G>void bend(G curve,float length,float pivot){
  for(int i=0;i<=N;i++){
   b[i]=curve(float(i)/N);
   if(i)b[i].o=b[i-1].o-(b[i-1].front+b[i].front)*(.5f*length/N);
  }
  V offset=sample(pivot).o;
  for(auto &s:b)s.o=s.o-offset;
 }
 Bone sample(float k)const{
  float u=sat(k)*N;int i=(std::min)(N-1,int(u));u-=i;
  return {mix(b[i].o,b[i+1].o,u),mix(b[i].right,b[i+1].right,u),
          mix(b[i].up,b[i+1].up,u),mix(b[i].front,b[i+1].front,u)};
 }
};
#include "wing.h"
struct Body{
 bool blue;
 Spine spine;
 float t,gape,opening;
 V base={};
 struct Ring {float x,top,bottom,seam,gap,rad; Bone frame;};
 Ring ring(float x){
  Chart &chart=blue?whale:fish;
  float lo=chart.edge(x,true),hi=chart.edge(x,false);
  if(blue&&x>1447&&x<1619)lo=mix(chart.edge(1447,true),chart.edge(1619,true),(x-1447)/172);
  float split=blue?354+.000348f*sq(x-253)+17*sm(311,404,x):426+.043f*x+.00049f*x*x;
  split=mix(split,(hi+lo)*.5f,sm(blue?413:310,blue?715:506,x));
  float seam=fminf(hi-1,fmaxf(lo+1,split));
  float gap=gape*sm(blue?386:322,blue?36:31,x);
  float rad=(hi-lo)*(blue?.00652f:.0488f)*sqrtf(sm(blue?18:12,blue?44:41,x));
  if(blue)rad*=1+.37f*sm(614,250,x);
  float k=blue?(x-18)/2020:(x-12)/1748;
  Bone B=spine.sample(k);B.o+=base;
  return {x,lo,hi,seam,gap,rad,B};
 }
 // An upper jaw and a lower jaw on a common curved spine. Each cheek
 // has its own pleats, eyelids, orbital relief and gill clearance.
 Vertex section(const Ring& s,float y,float side,bool lower){
  float x=s.x,fy=2*(y-s.top)/(s.bottom-s.top)-1;
  float rad=s.rad*sqrtf(sat(1-fy*fy));
  float h=(blue?(387-y)*.0133f:(439-y)*.123f);
  float veil=0;
  if(blue){
   float ventral=sm(18,46,x)*sm(s.seam+9,s.seam+66,y)*sm(1180,701,x);
   float swallow=expf(-sq((x-273-79*t)/269))*.13f;
   float bag=(.036f+.053f*sinf(t*1.53f-x*.0031f)+swallow+.59f*s.gap);
   float ridge=.007f*sinf(y*.774f-.12f*sqrtf(fabsf(x-572))-.07f*t);
   rad+=ventral*(bag+ridge)*sqrtf(sat(1-fy*fy));
   h-=ventral*(bag*.9f+ridge*.61f);
   float brow=expf(-sq((x-420)*.041f)-sq((y-378)*.068f));rad-=.027f*brow;
  }else{
   float gill=expf(-sq((x-457-36*fy)/47))*(.5f+.5f*sinf(t*1.36f));
   rad*=1+.071f*gill;
   float ex=(x-236)*.123f,ey=(391-y)*.135f;
   float rr=sqrtf(sq(ex/5.6f)+sq(ey/5.14f));
   float socket=sm(1.95f,1.12f,rr);
   float blink=.115f*sinf(.63f*ex)+.15f*sinf(.25f*ex);
   float lid=fabsf(ey-blink)-opening*4.51f*sqrtf(sat(1-sq(ex/5.46f)));
   float ridge=expf(-sq(lid/.51f))*sm(6.12f,4.92f,fabsf(ex));
   veil=lid;
   rad+=2.12f*sm(1.15f,0,rr)+.43f*ridge+.39f*expf(-sq((rr-1.22f)*5.53f));
   rad+=(.18f*sinf(rr*18+sin(ey))+.062f*cosf(3*ey+ex))*sm(.95f,1.37f,rr)*sm(3.26f,1.6f,rr);
   rad+=.19f*sm(-.09f,.43f,lid)*socket;
   h-=.63f*sm(570,207,x)*sm(400,575,y)*(.54f+.46f*sinf(1.19f*t));
  }
  h+=lower?-.89f*s.gap:.11f*s.gap;
  if(lower)rad*=1+s.gap*(blue?.08f:.0037f);
  V p=s.frame.at(side*rad,h);
  if(!blue&&t>25.24f){
   V atlas;float u=sat((x-12)/1454);
   V b=Flight(t).head(u,.5f+.5f*fy,side,atlas);
   p=mix(p,b,metamorphosis(u,t));
   return point(p,x/1774,y/887,0,atlas);
  }
  return point(p,x/(blue?2060:1774),y/(blue?763:887),blue?11:0,v(veil,side,lower?1.f:0.f));
 }
 void hull(){
  int nx=blue?217:268,ny=blue?47:57;
  // Additional rings near the iris and jaw.
  std::vector<Ring> rings;
  for(int i=0;i<=nx;i++){
   float u=float(i)/nx;
   float x=blue? (u<.5f?mix(18.f,623.f,u*2):mix(623.f,1850.f,(u-.5f)*2)):
      (u<.25f?mix(12.f,155.f,u*4):u<.55f?mix(155.f,316.f,(u-.25f)/.3f):mix(316.f,1466.f,(u-.55f)/.45f));
   rings.push_back(ring(x));
  }
  for(float side:{-1.f,1.f}){
   for(bool lower:{false,true})patch(nx,ny,[&](float a,float w){
    auto &s=rings[int(nx*a+.5f)];
    float y=mix(s.seam,lower?s.bottom:s.top,sinf(1.57079633f*w));
    return section(s,y,side,lower);
   });
   float start=blue?18:12,stop=blue?386:322;
   auto lip=[&](float u,float k){
    Ring s=ring(mix(start,stop,u));
    V a=section(s,s.seam,side,false).p,b=section(s,s.seam,side,true).p;
    V p=mix(a,b,k)-s.frame.right*(side*s.gap*(.21f*sinf(pi*k)*sm(0,.045f,u)));
    return point(p,u,k,blue?20:21);
   };
   if(blue||t<26.56f)patch(109,9,lip);
   if(!blue&&t<26.1f)for(int j=0;j<9;j++){
    // Blunt, irregular tooth tips set back inside the lower lip.
    float u=.031f+j*.069f+.008f*sinf(j*7.68f);
    Ring s=ring(mix(start,stop,u));
    V b=section(s,s.seam,side,true).p-s.frame.right*(side*.185f);
    float L=(1.01f+.22f*sinf(6.45f*j+1.72f*j))*(1-.43f*u)*sm(26.1f,24.13f,t);
    patch(8,13,[&](float a,float w){
     float r=(.45f+.06f*cosf(j*7.1f))*powf(1-a,.58f);
     V p=b+s.frame.up*(L*a-.18f)+s.frame.right*(r*cosf(w*2*pi)-side*.224f*a)+s.frame.front*(r*sinf(w*2*pi)-.12f*a);
     return point(p,w,a,22);
    });
   }
  }
 }
};
#include "blue.h"
#include "kun.h"
#include "camera.h"

