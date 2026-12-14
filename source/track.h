// Project each deformed vertex into the active scope aperture. The bounds
// deliberately include hidden geometry, so clipping tests are conservative.
struct Extent {
 float x1=1e6f,x2=-1e6f,y1=1e6f,y2=-1e6f,top=-1e6f;
 void add(float x,float y,float h){
  x1=fminf(x1,x);x2=fmaxf(x2,x);y1=fminf(y1,y);y2=fmaxf(y2,y);top=fmaxf(h,top);
 }
 void print(){printf(",%.5f,%.5f,%.5f,%.5f",x1,x2,y1,y2);}
};
int inspect(){
 initialize();
 puts("frame,time,range,focus,cx,cy,cz,port_height,kun_height,kleft,kright,kbottom,ktop,wleft,wright,wbottom,wtop,whale_x,whale_y,eye_x,eye_y,whale_depth,eye_depth,whale_z,lift");
 for(int i=0;i<744;i++){
  Params p={};p.t=(i+.5f)/24;
  scene(p);
  V z=unit(p.aim-p.eye),x=unit(cross(v(p.tilt,1,0),z)),y=cross(z,x);
  Extent kun,whale;
  for(const auto &vtx:mesh){
   int m=int(vtx.uv.z+.5f);
   if(m==4||m==6)continue;
   V e=vtx.p-p.eye;
   float zf=dot(e,z);if(zf<=.0001f)continue;
   float q=p.focus/zf;
   auto &ext=(m>=11&&m<=20)?whale:kun;
   ext.add(q*dot(x,e),q*dot(y,e)/.421f,vtx.p.y-p.sea);
  }
  printf("%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f",i,(i+.5f)/24,len(p.aim-p.eye),p.focus,p.eye.x,p.eye.y,p.eye.z,p.eye.y-p.sea,kun.top);
  kun.print();whale.print();
  for(V a:{p.whaleCenter,p.orbit}){
   V d=a-p.eye;float f=p.focus/dot(z,d);
   printf(",%.5f,%.5f",dot(d,x)*f,dot(d,y)*f/.421f);
  }
  printf(",%.5f,%.5f,%.5f,%.5f\n",p.sea-p.whaleCenter.y,p.sea-p.orbit.y,p.whaleCenter.z,p.lift);
 }
 return 0;
}
