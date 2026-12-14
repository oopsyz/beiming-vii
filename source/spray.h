// Correlated groups of spray clumps and entrained bubbles. Launch events
// are deterministic in scene time, independent of playback or shutter count.
void spray(float t,float sea){
 if(t<19.62f)return;
 std::mt19937 g(5613);
 auto r=[&](){return float(g()%100000)/100000;};
 for(int i=0;i<1180;i++){
  float born=4.57f*r()-.37f;
  float age=t-20-born;
  float phi=2*pi*r(),speed=7+18*r(),out=4+24*r(),life=.52f+1.83f*r();
  bool wet=r()<.34f;
  float radius=9+19*sm(-.45f,.81f,born);
  float spread=.04f+.28f*r();
  float phase=7*r();
  // Keep the stream stable when groups enter and leave the shutter.
  std::mt19937 local(882+i*159);
  if(age<0||age>life)continue;
  auto next=[&](){return float(local()%10000)*.0001f;};
  for(int m=0;m<66;m++){
   float a=age-next()*.47f;
   if(a<=0)continue;
   float ang=phi+(next()-.5f)*spread*(.32f+a);
   float u=next(),speedY=speed*(1.14f-.71f*u+.27f*next());
   float drag=wet?.68f:1;
   float xz=radius+out*drag*a*(.52f+.67f*next())+next()*3;
   float y=drag*a*(speedY-.981f*a)+1.7f*next();
   float x=cosf(ang)*xz+.82f*sinf(a*3+phase);
   float z=68-23.8f*born-16.9f*a+1.28f*sinf(ang)*xz;
   V pos=v(x,sea+(wet?-y:y),z);
   float size=(.049f+.37f*u*u)*sm(life,.54f*life,a)*sm(0,.075f,a);
   if(size<.021f)continue;
   V down=unit(v(out*cosf(ang),wet?-speedY:speedY,-16.9f+out*sinf(ang)));
   V X=unit(cross(down,v(.38f,.04f,.76f)))*size;
   V Y=unit(cross(down,X))*size;
   V Z=down*(size*(1.14f+1.35f*next()));
   V cap[4]={pos+X+Y*.64f-Z*.42f,pos-X+Y*.64f-Z*.42f,pos-Y-Z*.42f,pos+Z};
   for(auto j:{0,1,2,0,3,1,1,3,2,2,3,0}){
    auto q=point(cap[j],u,phase,6);
    q.n=unit(cap[j]-pos);mesh.push_back(q);
   }
  }
 }
}
