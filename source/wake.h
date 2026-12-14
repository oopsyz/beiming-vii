// A forced damped wave field follows the section of the body cutting the surface.
// Units are 5 m. 1.5 units per cell and 48 updates per second.
constexpr int W=448;
struct Wake{
 std::vector<float2> out=std::vector<float2>(W*W);
 std::vector<float> prev=std::vector<float>(W*W),next=prev;
 int step=0;
 std::vector<float> load=prev;
 void footprint(float t){
  launch.solve();
  int tick=int((t-30)*48+.5f);
  std::fill(load.begin(),load.end(),0.f);
  for(int k=0;k<2;k++)for(int j=0;j<Launch::stations;j++){
   Contact c=launch.touch[k][tick][j];
   if(c.strength<.04f)continue;
   float power=sm(0,29,j)*sm(83,76,j)*sm(30.31f,30.64f,t)*sm(31.32f,30.87f,t);
   int cx=W/2+int(c.p.x/1.5f),cz=W/2+int(c.p.z/1.5f);
   for(int row=cz-10;row<=cz+19;row++)for(int col=cx-8;col<=cx+8;col++){
    float z=(row-W/2)*1.5f-c.p.z;
    float x=(col-W/2)*1.5f-c.p.x;
    float run=z+.42f*(k?x:-x);
    float f=power*sm(10,0,fabsf(x))*(.31f+.69f*sat(c.strength));
    float crest=sm(14,0,fabsf(run-12.4f)),dent=sm(12,0,fabsf(run+2));
    load[row*W+col]+=f*(crest-1.02f*dent);
   }
  }
 }
 void advance(float t){
  int target=int((t-18)*48);
  while(step<target){
   float a=step++/48.f-2;
   bool stroke=a>10.27f&&a<11.33f;
   if(stroke)footprint(a+20.f);
   float body=sm(-.39f,.82f,a)*sm(6.04f,4.43f,a);
   float radius=6+18*sm(.0f,1.68f,a);
   float center=70-23.8f*a;
   for(int k=1;k<W-1;k++)for(int j=1;j<W-1;j++){
    int i=k*W+j;
    float x=(j-W/2)*1.5f,z=(k-W/2)*1.5f;
    float h=out[i].x;
    float lap=out[i-1].x+out[i+1].x+out[i-W].x+out[i+W].x-4*h;
    float vel=(h-prev[i])*.99f+lap*.133f;
    float q=sqrtf(x*x+.49f*sq(z-center));
    float face=sm(radius+6,radius-6,q)*body;
    vel+=(10-h)*face*.019f-.27f*face*vel;
    // Impart one downward impulse and a raised forward ridge along
    // the contact strip. After release, only the wave solver carries it.
    if(a>7.65f&&a<8.69f){
     float span=fabsf(x);
     float age=a-7.97f-.026f*(x>0?1:-1)+.129f*sm(142,196,span);
     float push=sm(-.07f,.18f,age)*sm(.53f,.21f,age)*sm(68,121,span)*sm(217,192,span);
     float s=z+26-.069f*(span-113)-age*13;
     float trough=sm(16,0,fabsf(s)),rim=sm(13,0,fabsf(s-17));
     vel+=push*((4.8f*rim-2.3f*trough-h)*.024f-.17f*vel)*(trough+rim);
    }
    if(stroke){
     float hit=load[i];
     float front=sat(.303f*fabsf(hit));
     vel+=front*(.039f*((hit>0?7.42f:-3.47f)-h)-.214f*vel);
    }
    next[i]=h+vel;
    float steep=fabsf(out[i-1].x-out[i+1].x)+fabsf(out[i+W].x-out[i-W].x);
    float foam=sm(.95f,3.55f,steep)+sm(.27f,.61f,fabsf(vel));
    out[i].y=fminf(1,out[i].y*.988f+.12f*foam);
   }
   for(int i=0;i<W*W;i++){prev[i]=out[i].x;out[i].x=next[i];}
  }
 }
} wake;
