// Interpolate the same skull, chest and wing coordinates as the hull.
// Vanes are present from the first frames of the breach. The free ends
// bend away from the underlying material as water drains off them.
void contourFeathers(Body& body,const Flight &f){
 float t=f.t;
 std::mt19937 engine(781);
 auto r=[&](){return (engine()%16384)/16384.f;};
 auto surface=[&](float z,float angle){
  float x=12+1454*fminf(z,.995f);
  auto ring=body.ring(x);
  float y=mix(ring.top,ring.bottom,.5f+.5f*cosf(angle));
  return body.section(ring,y,angle<0?-1.f:1.f,y>ring.seam);
 };
 for(int row=0;row<34;row++){
  float m=row/33.f;
  float station=.147f+.812f*(.67f*m+.33f*m*m);
  int count=55-int(27*sm(.6f,1,station));
  for(int j=0;j<count;j++){
   float k=(j+.48f*(row&1)+.57f*r())/count;
   float arc=(k-.5f)*4.93f;
   float u=station+.021f*(r()-.46f)+.021f*sq(sinf(arc*1.4f));
   float phase=2*pi*r();
   float length=(.052f+.027f*r())*(.57f+.56f*sm(.13f,.42f,u));
   float width=(.98f+.51f*r())*(5.1f/count);
   float natural=sm(.133f,.27f,u)*sm(1.07f,.72f,u);
   float delay=.87f*u+.24f*sinf(phase);
   float open=sm(24.79f+delay,28.61f+delay,t);
   if(u<.222f&&fabsf(arc)>1.08f)continue;
   patch(8,6,[&](float a,float b){
    float taper=sqrtf(1-.998f*powf(a,3.67f));
    float drape=(.04f+.119f*(1-natural))*sinf(arc);
    float al=arc+(b-.5f)*width*1.62f*taper-drape*a;
    float z=u+a*length+.002f*sinf(pi*b)*taper;
    Vertex q=surface(z,al);
    V out=f.axesB.up*(-cosf(al))+f.axesB.right*sinf(al);
    float gust=.46f*sinf(t*4.17f+phase+a*2)+.31f*sinf(t*6.35f+al);
    float rise=2.18f*sm(.03f,.98f,a)+(.42f*sinf(pi*b)-.22f*sq(2*b-1))*taper+gust*a*a;
    float h=(-.55f+rise*open)*(.52f+natural*.61f);
    float eddy=sm(31.69f,33.43f,t)*sm(.48f,.7f,z);
    h+=eddy*a*a*(.72f+.51f*sinf(5.12f*t+phase));
    q.p+=f.axesB.right*(eddy*a*a*.51f*sinf(4.47f*t+phase-2*a));
    q.p+=out*h;
    if(z>.995f)q.p=q.p-f.axesB.front*((z-.995f)*142*open);
    return vane(q,a,b,1+phase*11);
   });
  }
 }
 // Separate fine, swept crest feathers, rooted behind the orbit.
 for(int j=0;j<213;j++){
  float u=.167f+.297f*r(),al=(r()-.5f)*1.91f,phase=r()*2*pi;
  float open=sm(25.02f+u+.21f*sinf(phase),28.48f+u,t);
  patch(7,4,[&](float a,float b){
   float theta=al+(b-.5f)*.171f*sqrtf(1-.999f*a*a);
   float z=u+a*(.059f+.014f*sinf(phase));
   Vertex q=surface(z,theta<0?-pi-theta:pi-theta);
   float amp=sm(.17f,.24f,z);
   q.p+=f.axesB.up*(-.36f+open*((1.75f*a+.31f*a*a*sinf(t*3.31f+phase))*(.41f+.67f*amp)+.29f*sinf(b*pi)));
   return vane(q,a,b,1+phase*7);
  });
 }
}
template<class Anchor>void coverts(const Flight& f,float side,Anchor fin){
 float t=f.t;
 std::mt19937 gen(side>0?1392:2781);
 auto r=[&](){return (gen()%8192)/8192.f;};
 for(int layer=0;layer<5;layer++){
  int count=41+6*layer;
  for(int i=0;i<count;i++){
   float k=(i+.71f*r())/count;
   float x0=42+519*k;
   float y0=.052f+layer*.125f+.094f*r();
   float ph=r()*2*pi;
   float length=.31f+.088f*r();
   float open=sm(24.38f+.31f*k+.23f*sinf(ph),27.92f+.37f*k+.21f*sinf(ph),t);
   V out=unit(f.wing(side,x0,330,-2)-f.wing(side,x0,330,1));
   patch(10,6,[&](float a,float b){
    float x=x0+(b-.5f)*1042/count*sqrtf(1-.997f*powf(a,4))+(k-.33f)*34*a;
    float y=fminf(.986f,y0+length*a);
    float chord=1-2*y;
    Vertex q=fin(sat((x-18)/602),chord,-sqrtf(sat(1-chord*chord)));
    float curl=sm(.08f,1,a)*(2.65f+.47f*sinf(3*t+ph))+.46f*sinf(pi*b);
    q.p+=out*(open*curl-.61f);
    return vane(q,a,b,1+ph*10);
   });
  }
 }
}
