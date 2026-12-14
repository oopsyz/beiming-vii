#include <cstdio>
#include <string>
#include <cmath>
#include <vector>
#include <random>
#include <fstream>
#include <iterator>
#include <fcntl.h>
#include <io.h>
#include "common.h"
#include <optix_function_table_definition.h>
#include <optix_stubs.h>
#include "animals.h"

#include "wake.h"
#define OK(x) do{int rc=int(x);if(rc){fprintf(stderr,"%s error %d at %d\n",#x,rc,__LINE__);exit(2);}}while(0)
struct Buffer{
 CUdeviceptr p=0;size_t n=0;
 CUdeviceptr get(size_t bytes){if(bytes>n){if(n)OK(cudaFree((void*)p)); n=bytes+4096;OK(cudaMalloc((void**)&p,n));}return p;}
 template<class T> CUdeviceptr put(T* a,size_t bytes=sizeof(T)){get(bytes);OK(cudaMemcpy((void*)p,a,bytes,cudaMemcpyHostToDevice));return p;}
};
#include "karst.h"
struct alignas(OPTIX_SBT_RECORD_ALIGNMENT) Record{char h[OPTIX_SBT_RECORD_HEADER_SIZE];};

#include "track.h"
int main(int argc,char**argv){
 if(argc==2&&!strcmp(argv[1],"--track"))return inspect();
 if(argc<6)return 1;
 int w=atoi(argv[1]),h=w*9/16,begin=atoi(argv[2]),end=atoi(argv[3]),step=atoi(argv[4]);
 _setmode(_fileno(stdout),_O_BINARY);
 OK(cudaFree(0));OK(optixInit());
 OptixDeviceContext ctx;OptixDeviceContextOptions opts={};
 opts.logCallbackFunction=[](unsigned int,const char*,const char* m,void*){fprintf(stderr,"%s\n",m);};opts.logCallbackLevel=2;
 OK(optixDeviceContextCreate(0,&opts,&ctx));
 std::ifstream file("light.ptx");std::string src((std::istreambuf_iterator<char>(file)),{});
 OptixModule mod;OptixModuleCompileOptions mo={}; OptixPipelineCompileOptions po={};
 po.traversableGraphFlags=OPTIX_TRAVERSABLE_GRAPH_FLAG_ALLOW_SINGLE_GAS;po.numPayloadValues=4;po.numAttributeValues=2;po.pipelineLaunchParamsVariableName="P";po.usesPrimitiveTypeFlags=OPTIX_PRIMITIVE_TYPE_FLAGS_TRIANGLE;
 OK(optixModuleCreate(ctx,&mo,&po,src.data(),src.size(),0,0,&mod));
 OptixProgramGroupDesc desc[3]={};
 desc[0].kind=OPTIX_PROGRAM_GROUP_KIND_RAYGEN;desc[0].raygen={mod,"__raygen__film"};
 desc[1].kind=OPTIX_PROGRAM_GROUP_KIND_MISS;desc[1].miss={mod,"__miss__sky"};
 desc[2].kind=OPTIX_PROGRAM_GROUP_KIND_HITGROUP;desc[2].hitgroup.moduleCH=mod;desc[2].hitgroup.entryFunctionNameCH="__closesthit__surface";
 OptixProgramGroup g[3];OptixProgramGroupOptions go={};OK(optixProgramGroupCreate(ctx,desc,3,&go,0,0,g));
 OptixPipeline pipe;OptixPipelineLinkOptions link={};link.maxTraceDepth=1;
 OK(optixPipelineCreate(ctx,&po,&link,g,3,0,0,&pipe));OK(optixPipelineSetStackSize(pipe,0,0,4096,1));
 Record rec[3];for(int i=0;i<3;i++)OK(optixSbtRecordPackHeader(g[i],rec+i));
 Buffer rb,fb,vb,scratch,gas,params;
 OptixShaderBindingTable sb={};sb.raygenRecord=rb.put(rec,sizeof(rec));sb.missRecordBase=sb.raygenRecord+sizeof(Record);sb.hitgroupRecordBase=sb.missRecordBase+sizeof(Record);sb.missRecordStrideInBytes=sb.hitgroupRecordStrideInBytes=sizeof(Record);sb.missRecordCount=sb.hitgroupRecordCount=1;
 Params p={};p.study=std::getenv("BEIMING_STUDY")?atoi(std::getenv("BEIMING_STUDY")):0;p.aa=atoi(argv[5]);std::vector<uchar4> img(w*h);size_t bytes=w*h*4;p.out=(uchar4*)fb.get(bytes);
 const int N=128;std::vector<unsigned char> data(N*N*N);std::mt19937 rng(310);for(auto& x:data)x=rng()%256;
 cudaArray_t arr;auto fmt=cudaCreateChannelDesc<unsigned char>();auto ext=make_cudaExtent(N,N,N);OK(cudaMalloc3DArray(&arr,&fmt,ext));
 cudaMemcpy3DParms cp={};cp.srcPtr=make_cudaPitchedPtr(data.data(),N,N,N);cp.dstArray=arr;cp.extent=ext;cp.kind=cudaMemcpyHostToDevice;OK(cudaMemcpy3D(&cp));
 cudaResourceDesc rd={};rd.resType=cudaResourceTypeArray;rd.res.array.array=arr;
 cudaTextureDesc td={};td.normalizedCoords=1;td.filterMode=cudaFilterModeLinear;td.readMode=cudaReadModeNormalizedFloat;
 OK(cudaCreateTextureObject(&p.noise,&rd,&td,0));
 cudaArray_t ocean;auto cf=cudaCreateChannelDesc<float2>();
 OK(cudaMallocArray(&ocean,&cf,W,W));rd.resType=cudaResourceTypeArray;rd.res.array.array=ocean;
 cudaTextureDesc wt=td;wt.readMode=cudaReadModeElementType;wt.addressMode[0]=wt.addressMode[1]=cudaAddressModeClamp;
 OK(cudaCreateTextureObject(&p.wake,&rd,&wt,0));
 auto texture=[&](const char* path,int w,int h){
 std::vector<uchar4> raw(w*h);
 std::ifstream in(path,std::ios::binary);
 if(!in.read((char*)raw.data(),w*h*4))exit(4);
 cudaArray_t image;auto format=cudaCreateChannelDesc<uchar4>();
 OK(cudaMallocArray(&image,&format,w,h));
 OK(cudaMemcpy2DToArray(image,0,0,raw.data(),w*4,w*4,h,cudaMemcpyHostToDevice));
 rd.res.array.array=image;cudaTextureObject_t handle;
 OK(cudaCreateTextureObject(&handle,&rd,&td,0));return handle;
 };
 initialize(); p.kun=texture("skin.bin",1774,887);p.env=texture("env.bin",1942,809);
 p.whale=texture("blue.bin",2060,763);p.eyeMap=texture("eye.bin",1774,887);p.iris=texture("iris.bin",1254,1254);p.whEye=texture("whEye.bin",1774,887);
 p.side=texture("raptor.bin",2172,724);p.peng=texture("plume.bin",1774,887);
 Buffer landpos,faces,topo,landtmp;
 if(end>1032&&begin<1272)landscape(ctx,p,landpos,faces,topo,landtmp);
 Buffer exposure;p.exposure=(V*)exposure.get(size_t(w)*h*sizeof(V));p.passes=argc>6?atoi(argv[6]):1;
 for(int f=begin;f<end;f+=step){
 for(p.sample=0;p.sample<p.passes;p.sample++){
 float shutter=.44f;
 if(p.passes==12&&f>=984&&f<1032)shutter-=.184f*sm(984,993,float(f));
 p.t=(f+.5f+shutter*((p.sample+.5f)/p.passes-.5f))/24;scene(p);
 if((p.t>=18&&p.t<=32.05f)||f==begin){wake.advance(p.shot>1?0.f:fminf(p.t,32.f));OK(cudaMemcpy2DToArray(ocean,0,0,wake.out.data(),W*8,W*8,W,cudaMemcpyHostToDevice));}
 p.verts=(Vertex*)vb.put(mesh.data(),mesh.size()*sizeof(Vertex));
 OptixBuildInput bi={};bi.type=OPTIX_BUILD_INPUT_TYPE_TRIANGLES;auto& tr=bi.triangleArray;unsigned flags=OPTIX_GEOMETRY_FLAG_DISABLE_ANYHIT;
 tr.vertexFormat=OPTIX_VERTEX_FORMAT_FLOAT3;tr.vertexStrideInBytes=sizeof(Vertex);tr.vertexBuffers=&vb.p;tr.numVertices=(unsigned)mesh.size();tr.flags=&flags;tr.numSbtRecords=1;
 OptixAccelBuildOptions bo={};bo.operation=OPTIX_BUILD_OPERATION_BUILD;bo.buildFlags=OPTIX_BUILD_FLAG_PREFER_FAST_BUILD;OptixAccelBufferSizes sizes;
 OK(optixAccelComputeMemoryUsage(ctx,&bo,&bi,1,&sizes));OK(optixAccelBuild(ctx,0,&bo,&bi,1,scratch.get(sizes.tempSizeInBytes),sizes.tempSizeInBytes,gas.get(sizes.outputSizeInBytes),sizes.outputSizeInBytes,&p.gas,0,0));
 OK(optixLaunch(pipe,0,params.put(&p),sizeof(p),&sb,w,h,1));}
 OK(cudaMemcpy(img.data(),p.out,bytes,cudaMemcpyDeviceToHost));
 if(std::getenv("BEIMING_HDR")&&(f==228||f==670||f==867||f==1139||f==1363)){
  std::vector<V> hdr(w*h);
  OK(cudaMemcpy(hdr.data(),p.exposure,hdr.size()*sizeof(V),cudaMemcpyDeviceToHost));
  std::ofstream out("linear-"+std::to_string(f)+".pfm",std::ios::binary);
  out<<"PF\n"<<w<<" "<<h<<"\n-1.0\n";
  for(int y=h-1;y>=0;y--)out.write((char*)&hdr[y*w],sizeof(V)*w);
  if(!out)exit(8);
 }
 if(fwrite(img.data(),1,bytes,stdout)!=bytes)return 3;
 if(f==begin||f%48==0){
  size_t avail,cap; cudaMemGetInfo(&avail,&cap);
  fprintf(stderr,"frame %d, %zu triangles, GPU total in use %.0f MiB\n",f,mesh.size()/3,(cap-avail)/1048576.);
 }
 }
}
