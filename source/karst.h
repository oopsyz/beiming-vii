// Stationary terrain surface in valley coordinates. Extra density in the
// flight corridor, progressively longer facets in the far background.
constexpr int CX=1153,CZ=1793;
float lattice(int x,int y){
 unsigned i=unsigned(x)*987331u+unsigned(y)*831317u+524432u;
 i^=i>>16;i*=0x7feb352du;i^=i>>15;i*=0x846ca68bu;i^=i>>16;
 return (i&0xffff)/65535.f;
}
float noise2(float x,float y){
 int i=int(floorf(x)),j=int(floorf(y));
 x=sm(0,1,x-i);y=sm(0,1,y-j);
 return mix(mix(lattice(i,j),lattice(i+1,j),x),mix(lattice(i,j+1),lattice(i+1,j+1),x),y);
}
float massif(float X,float Z){
 float river=121*sinf(Z*.0061f)+39*sinf(Z*.0127f)+226*sinf(Z*.0021f);
 float margin=fabsf(X-river)-(39+35*noise2(.005f*Z,63));
 float x=X+.5f*river+131*noise2(.003f*X,14+.004f*Z);
 float z=Z+74*noise2(.004f*X+34,.004f*Z);
 float f=0,warp=0,amp=.5f;
 for(int k=0;k<9;k++){
  float a=noise2(.0044f*x,.0036f*z);
  float ridge=1-fabsf(a*2-1);
  f+=amp*ridge*ridge; warp+=amp*(a-.45f);
  float u=x*1.621f-z*1.238f;z=1.238f*x+1.621f*z;x=u;amp*=.536f;
 }
 float broad=noise2(X*.0024f+199,Z*.00187f);
 float m=margin+47*warp+8*(f-.38f);
 float pillar=powf(sm(.214f,.941f,broad+.83f*warp),2.45f);
 float h=4+244*pillar+132*sq(f)+52*warp+9*noise2(X*.26f,Z*.23f);
 h=fmaxf(h,13+12*f)*sm(-7,44+133*sq(1-broad),m);
 return -433+h+sm(800,2500,fabsf(X))*420*sq(broad)+sm(2000,4100,Z)*820*broad;
}
void landscape(OptixDeviceContext ctx,Params& p,Buffer& positions,Buffer& indexes,Buffer& acceleration,Buffer& tmp){
 std::vector<V> nodes(CX*CZ);std::vector<uint3> faces;faces.reserve((CX-1)*(CZ-1)*2);
 for(int j=0;j<CZ;j++)for(int i=0;i<CX;i++){
  float x=(i-CX/2)*1.83f,z=j*1.87f-862;
  x+=x*3.5f*powf(fabsf(x)/1055,8);z+=fmaxf(0,z-2150)*9;
  x+=.79f*(lattice(i,j)-.5f);z+=.79f*(lattice(-j,i)-.5f);
  int k=i+j*CX;
  nodes[k]=v(x,massif(x,z),z);
  if(i&&j){faces.push_back(make_uint3(k,k-1,k-CX));faces.push_back(make_uint3(k-1,k-1-CX,k-CX));}
 }
 positions.put(nodes.data(),nodes.size()*sizeof(V));indexes.put(faces.data(),faces.size()*sizeof(uint3));
 p.rock=(V*)positions.p;p.index=(uint3*)indexes.p;
 OptixBuildInput bi={};bi.type=OPTIX_BUILD_INPUT_TYPE_TRIANGLES;auto& tr=bi.triangleArray;unsigned flags=OPTIX_GEOMETRY_FLAG_DISABLE_ANYHIT;
 tr.vertexFormat=OPTIX_VERTEX_FORMAT_FLOAT3;tr.vertexBuffers=&positions.p;tr.numVertices=(unsigned)nodes.size();tr.flags=&flags;tr.numSbtRecords=1;
 tr.indexFormat=OPTIX_INDICES_FORMAT_UNSIGNED_INT3;tr.indexBuffer=indexes.p;tr.numIndexTriplets=(unsigned)faces.size();
 OptixAccelBuildOptions bo={};bo.operation=OPTIX_BUILD_OPERATION_BUILD;bo.buildFlags=OPTIX_BUILD_FLAG_PREFER_FAST_TRACE;OptixAccelBufferSizes sizes;
 OK(optixAccelComputeMemoryUsage(ctx,&bo,&bi,1,&sizes));OK(optixAccelBuild(ctx,0,&bo,&bi,1,tmp.get(sizes.tempSizeInBytes),sizes.tempSizeInBytes,acceleration.get(sizes.outputSizeInBytes),sizes.outputSizeInBytes,&p.terrain,0,0));
}
