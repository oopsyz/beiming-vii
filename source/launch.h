// Wing and water exchange in the final stroke. X is a station on the
// flight atlas. Work in the animal's translating frame, Y relative to sea.
// At each station march from leading to trailing edge to find the wet front.
struct Contact { V p; float strength; };
Contact waterline(const Flight& rig,float side,float X){
 float lead=leading(X),aft=fminf(520,dorsal.edge(887+X,false));
 float sea=seaLevel(rig.t);
 V last=v();
 for(int j=0;j<=14;j++){
  float f=j/14.f;
  float h=-.94f-3.12f*sinf(f*2.71f);
  V q=rig.wing(side,X,mix(lead,aft,f),h);
  q.y-=sea;
  if(q.y<.8f){
   V loc=j?mix(last,q,sat((last.y-.8f)/(last.y-q.y+.0001f))):q;
   return {loc,sm(.8f,-1.15f,q.y)+sm(.8f,-1.15f,last.y)*.14f};
  }
  last=q;
 }
 return {last,0};
}
// An array indexed by wing-station and time. This also allows droplets
// and detached streams to sample positions from before a render restart.
struct Launch {
 static constexpr int samples=91,stations=83;
 Contact touch[2][samples][stations];
 bool ready=false;
 void solve(){
  if(ready)return;
  for(int i=0;i<samples;i++){
   Flight f(30+i/48.f);
   for(int k=0;k<2;k++)for(int j=0;j<stations;j++){
    touch[k][i][j]=waterline(f,k?1.f:-1.f,212.f+8*j);
   }
  }
  ready=true;
 }
} launch;

void castOff(float t){
 if(t<30.27f||t>32.76f)return;
 launch.solve();
 std::mt19937 rng(60811);

 // Droplets are emitted from the actual line of immersion. The long
 // axis follows local velocity. Centred offset keeps each drop closed.
 for(int i=0;i<3080;i++){
  int k=i%2,station=10+rng()%72;
  int tick=18+rng()%32;
  float side=k?1.f:-1.f;
  Contact e=launch.touch[k][tick][station];
  float power=sm(13,74,station)*sm(54,35,tick);
  if(e.strength<.11f)continue;
  float age=t-(30+tick/48.f);
  if(age<0||age>1.5f)continue;
  std::mt19937 cluster(8294+i*713);
  auto r=[&](){return float(cluster()%16384)/16384;};
  float speed=14+21*r()+19*power;
  float rise=7+24*r()+23*power;
  float scale=.43f+.48f*r();
  for(int j=0;j<21;j++){
   float a=age-.071f*r();
   float size=r(),azimuth=(r()-.5f)*.76f+.36f;
   float x=side*speed*(1+.3f*r());
   V vel=v(x*cosf(azimuth),rise*(.56f+.67f*r()),speed*sinf(azimuth)+9*r());
   float life=.46f+.99f*r();
   float drag=1.21f+.98f*r();
   float rad=scale*(.047f+.241f*sq(size))*sm(.0f,.12f,a)*sm(life,.4f*life,a);
   if(rad<.027f)continue;
   float span=(1-expf(-a*drag))/drag;
   V p=e.p+vel*span;
   p.y=seaLevel(t)+p.y-7.48f*a*a;
   if(p.y<seaLevel(t)-1.7f)continue;
   V dir=unit(vel*expf(-a*drag)+v(0,-14.96f*a,0));
   V A=unit(cross(dir,v(.74f,.32f,.47f)))*rad;
   V B=unit(cross(dir,A))*rad;
   V C=dir*(rad*(1.26f+2.01f*sq(1-a/life)));
   V pin[]={A,B,A*-1,B*-1,C,C*-1};
   for(int order:{4,0,1,4,1,2,4,2,3,4,3,0,5,1,0,5,2,1,5,3,2,5,0,3}){
    Vertex s=point(p+pin[order],size,power,6);
    s.n=unit(pin[order]);mesh.push_back(s);
   }
  }
 }
}
// Water peels away from the *moving* underside as load transfers back
// to the shoulder, with time between the breast and the outer feathers.
void drainage(float t){
 if(t<30.84f||t>32.71f)return;
 std::mt19937 rng(7338);
 auto r=[&](){return float(rng()%65536)/65536;};
 for(int i=0;i<433;i++){
  float side=i%2?1.f:-1.f,x=37+772*r(),phase=67*r();
  float y=337+140*r(),width=1.72f+18.9f*sq(r());
  float start=30.94f+.37f*x/833.f+.117f*r();
  float end=start+.36f+.42f*r(),life=.48f+.41f*r();
  float speed=23+18*r();
  if(t<=start||t>=end+life)continue;
  patch(18,2,[&](float u,float w){
   float age=mix(fmaxf(0,t-end),fminf(life,t-start),u);
   float born=t-age;
   float X=x+width*(w-.5f)*(1+.54f*age);
   V p=Flight(born).wing(side,X,y,-5.15f);
   float h=p.y-seaLevel(born);
   p.y+=seaLevel(t)-seaLevel(born)-speed*age-.981f*age*age;
   p.z-=(8+23*sm(30.91f,31.91f,born))*age;
   p.x+=age*(side*3.13f+1.61f*sinf(phase+born*6.1f));
   float flow=sm(start,start+.093f,born)*sm(end,end-.22f,born);
   flow*=sm(1,8,h)*sm(.02f,.13f,age)*sm(life,.45f*life,age);
   return point(p,w,age,31,v(phase,flow*1.03f,width));
  });
 }
}
