#pragma once
#include <optix.h>
#include <cuda_runtime.h>
using V=float3;
#ifdef __CUDACC__
#define F static __forceinline__ __device__
#else
#define F static inline
#endif
F V v(float x=0,float y=0,float z=0){return make_float3(x,y,z);}
F V operator+(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);}
F void operator+=(V& a,V b){a=a+b;}
F V operator-(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
F V operator*(V a,float b){return v(a.x*b,a.y*b,a.z*b);}
F V operator*(V a,V b){return v(a.x*b.x,a.y*b.y,a.z*b.z);}
F float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
F V cross(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
F V unit(V a){return a*(1.f/sqrtf(dot(a,a)+1e-16f));}
F float sat(float x){return fmaxf(0,fminf(1,x));}
F float sm(float a,float b,float x){x=sat((x-a)/(b-a));return x*x*(3-2*x);}
template<class T> F T mix(T a,T b,float u){return a+(b-a)*u;}

F float sq(float x){return x*x;}
F float len(V a){return sqrtf(dot(a,a));}
F V white(float q){return v(q,q,q);}
// Lengthen the rostrum-to-beak transition over the first third of
// the spine. Identical phase for body geometry and material coordinates.
F float metamorphosis(float u,float t){
 float face=sm(.47f,.16f,u);
 float muzzle=sm(.165f,.019f,u);
 // Narrow the jaw before finishing the hook. A longer, almost linear
 // middle phase avoids a late catch-up in the projected silhouette.
 float clock=sm(26.18f+.69f*u-.93f*face,28.46f+.63f*u+.15f*face,t);
 float arc=.52f*sm(25.24f,27.66f,t)+.48f*sm(26.01f,28.93f,t);
 return mix(clock,arc,muzzle);
}
struct Vertex{V p,n,uv,aux,vane;};
struct Params{
 int shot;cudaTextureObject_t side,peng;OptixTraversableHandle terrain;V* rock;uint3* index;
 OptixTraversableHandle gas; Vertex* verts; uchar4* out;
 cudaTextureObject_t noise,kun,env,whale,eyeMap,iris,whEye,wake;
 float t; int aa; V eye,aim;float focus,tilt,sea,open,fall,lift; V orbit,whaleCenter; V* exposure; int sample,passes,study;
};
