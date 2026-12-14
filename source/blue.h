// Rig evaluated in metres, then placed alongside Kun at a fixed scale.
struct Cetacean:Body{
 V eye,shoulder;
 void swim(float time,V center){
  t=time;blue=true;opening=1;
  bool coda=time>26;
  float impulse=coda?sm(29.61f,30.25f,t)*sm(31.61f,30.38f,t):0;
  const float beat=1.54f*t+(coda?1.42f*(t-28.09f)+.61f*impulse:0);
  gape=.052f+.174f*sm(.72f,2.58f,t)*sm(5.41f,3.02f,t)+.087f*sm(6.1f,7.4f,t);
  spine.bend([&](float u){
   float a=beat-5.23f*u;
   float yaw=-.21f*cosf(.95f*t-2.67f*u-1.8f)+.065f*sinf(a);
   float pitch=.078f*sinf(a+.62f)+.55f*powf(u,2.6f)*sinf(a-1.35f)+.042f*cosf(.66f*t);
   if(coda){
    // The passing shade elicits a single, delayed effort in the flukes.
    pitch+=(.25f+.45f*impulse)*powf(u,2.4f)*sinf(a-1.35f);
    yaw+=.15f*impulse*(u-.4f)+.073f*powf(u,2.f)*sinf(a-2);
   }
   float roll=.216f*sinf(.99f*t-2.47f*u+.86f)-.11f*cosf(a-.72f);
   return axes(yaw,pitch,roll);
  },26.6f,.49f);
  size_t begin=mesh.size();
  hull();
  patch(21,13,[&](float u,float w){
   float phi=2*pi*w;
   float x=1520+56*u+97*(1-u)*cosf(phi);
   auto a=ring(x);V p=section(a,a.top,1,false).p;
   p+=a.frame.right*(.12f*(1-u)*sinf(phi))+a.frame.up*(.52f*u-.116f);
   return point(p,x/2060,(a.top-31*u)/763,11);
  });
  Ring face=ring(420);
  eye=section(face,378,-1,true).p;
  shoulder=spine.sample(.31f).o;
  float squint=1-.78f*sm(1.18f,1.57f,t)*sm(2.3f,1.57f,t);
  for(float side:{-1.f,1.f}){
   V E=section(face,378,side,true).p;
   patch(18,40,[&](float a,float b){
    float h=a*pi,w=2*pi*b;
    float x=.085f*sinf(h)*cosf(w),y=.022f*sinf(h)*sinf(w)*squint;
    return point(E+face.frame.right*(side*(.021f*cosf(h)-.001f))+face.frame.up*y+face.frame.front*x,x/.085f,-y/.022f,12);
   });
   // Spanwise flex and delayed leading edge, with a rotating shoulder.
   Ring root=ring(607);
   V joint=section(root,399,side,true).p-root.frame.right*(side*.16f);
   patch(51,22,[&](float a,float b){
    float sweep=.76f+.22f*sinf(t*1.24f-.83f*a+side*.47f);
    float drop=.46f+.33f*sinf(1.43f*t-1.1f*a+side*.36f)+.09f*side;
    if(coda)drop-=.24f*impulse+.137f*side*cosf(t*1.96f-.93f*a);
    float chord=.58f*sqrtf(1-a*a)*(.81f+.26f*sinf(a*pi));
    float k=cosf(b*pi*2)*chord;
    float h=sinf(b*pi*2)*chord*(.26f-.13f*a);
    float reach=5.37f*a;
    float out=reach*cosf(drop)*cosf(sweep);
    float back=reach*sinf(sweep)+.51f*a*a;
    float down=sinf(drop)*reach+.17f*a;
    V p=joint+root.frame.right*(side*(out+k*sinf(sweep)))-root.frame.front*(back-k*cosf(sweep))
       +root.frame.up*(h-down+.26f*k*cosf(2*t-a)+k*(.46f+.32f*a)*sm(4.21f,5.46f,t)*sm(6.48f,5.4f,t));
    return point(p,a,.5f+.5f*cosf(b*2*pi),17);
   });
   // Broad horizontal flukes twist behind the last vertebra.
   patch(50,21,[&](float a,float b){
    float q=cosf(2*pi*b),s=sqrtf(1-a*a);
    float u=.857f+.123f*powf(a,1.83f)+(.082f+.033f*sinf(pi*a))*s*(1-q)*.5f;
    Bone B=spine.sample(u);
    float tip=a*a*.58f*sinf(beat-6.48f-.39f*a);
    V p=B.at(side*3.74f*a,tip+.208f*s*sinf(2*pi*b)+q*.32f*s*cosf(beat-6.4f),-.55f*a*a);
    return point(p,a,.5f+.5f*q,19);
   });
  }
  for(size_t i=begin;i<mesh.size();++i)mesh[i].p=center+mesh[i].p*.2f;
  shoulder=center+shoulder*.2f;eye=center+eye*.2f;
 }
};
