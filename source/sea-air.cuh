// Intersect individual streams before the ordinary opaque shading pass.
// Warp filament density in Lagrangian coordinates, preserving see-through
// gaps and the bright backscattered edge against a dark wing.
F void streams(V o,V d,Hit &h,float bound,V &lightSum,float &trans){
 if(T<25.89f||T>32.4f)return;
 float travel=0.f;
 for(int k=0;k<12&&h.id!=~0u;k++){
  Vertex *q=P.verts+h.id*3;
  if(int(q->uv.z+.5f)!=31)break;
  if(h.l>bound){h.id=~0u;break;}
  float a=1-h.u-h.w;
  V uv=q[0].uv*a+q[1].uv*h.u+q[2].uv*h.w;
  V aux=q[0].aux*a+q[1].aux*h.u+q[2].aux*h.w;
  V p=o+d*h.l;
  float X=uv.x*aux.z,Y=uv.y,K=aux.x;
  float veil=fb(v(X*.69f+K,Y*4.1f-T*2.4f,K+T*.58f));
  float strand=fb(v(X*4.73f+K*3.32f+2.3f*veil,Y*12.9f-T*10,K));
  float spray=fb(v(X*19,Y*61-T*55,K+T*1.8f));
  float cover=sm(.026f,.46f,fminf(uv.x,1-uv.x)+.48f*(spray-.52f));
  float clump=sm(.19f,.82f,veil*.58f+strand*.57f+spray*.21f-.146f*Y);
  float torn=sm(.42f,.762f,strand*.44f+veil*.16f+spray*.59f);
  float alpha=sat(cover*sq(clump)*aux.y*torn*.58f);
  float amber=powf(sat(dot(d,light())),9);
  V tone=mix(v(.37f,.479f,.58f),v(.98f,.688f,.415f),.3f+.69f*amber);
  float beads=powf(sat(strand*spray*2.01f),4.f);
  V lit=tone*(.19f+sq(veil+.09f)*.59f+1.71f*beads+.27f*amber);
  lightSum+=lit*(trans*alpha);
  trans*=1-alpha;
  travel=h.l+.015f;
  h=trace(o+d*travel,d);
  h.l+=travel;
 }
}
// Turbulent curtains around the chest, at the impact points of the falls,
// and along the advancing pressure front of the first stroke.
F V breaker(V o,V d,float far,V c,float j){
 if(T<24.53f||T>32.28f||d.y>.55f)return c;
 float a=sm(24.53f,26.89f,T)*sm(32.28f,31.27f,T);
 float force=sm(30.46f,31.21f,T);
 float reach=206*sm(25.42f,28.77f,T);
 float mid=-dot(o,d);
 float l=fmaxf(0,mid-184);
 float tr=1;V air=v();
 for(int i=0;i<73&&tr>.007f;i++){
  float s=l+(i+j)*4.14f;if(s>far)break;
  V p=o+d*s;
  float y=p.y-P.sea;
  if(y<-.64f||y>53)continue;
  float x=fabsf(p.x),z=p.z;
  float r=sqrtf(sq(x*.94f)+sq(z-18));
  float shoulder=sm(98,32,r)*sm(31.7f,30.29f,T);
  float push=expf(-sq((r-59-39*force)/28));
  float pool=sm(reach+26,reach-13,x)*sm(33,73,x)*expf(-sq((z+31+21*force)/42));
  // Break from wrist outwards. A lag behind immersion lets the eye
  // read the downward motion before the sunlit spray obscures it.
  float release=T-30.474f-.024f*(p.x>0?1:-1)-.193f*sm(113,222,x);
  float drift=fmaxf(0,release);
  float pulse=sm(.0f,.304f,release)*sm(1.31f,.48f,release);
  float front=8+41*drift-13*sm(191,244,x);
  float lobe=expf(-sq((x-146-33*drift)/60)-sq((z-front)/26));
  float blast=lobe*pulse*sm(77,144,x);
  // At release a second, lower sheet travels from the keel outwards.
  float age2=T-30.67f-.0017f*x;
  float surge2=sm(0,.21f,age2)*sm(.97f,.23f,age2);
  float fan=expf(-sq((x-55-117*age2)/56)-sq((z-46-11*age2)/18));
  float churn=surge2*fan*sm(9,54,x);
  float valley=sm(29.41f,30.41f,T)*sm(32.14f,31.31f,T);
  shoulder*=1-.73f*valley;
  pool*=1-.71f*valley;
  push*=1-.77f*valley;
  // Trailing edges first touch on the outer primaries, then farther
  // inboard. Keep a moving low curtain in front of each wetted span.
  float delay=.026f*(p.x>0?1:-1)-.129f*sm(142,196,x);
  float age=T-27.97f-delay;
  float wet=sm(-.07f,.23f,age)*sm(1.55f,.37f,age);
  float foot=sm(67,122,x)*sm(245,187,x-14*age);
  float lip=-26+.069f*(x-113)+age*34;
  float slap=wet*foot*expf(-sq((z-lip)/(16+10*sat(age))));
  float f=shoulder+push+pool+2.03f*blast+1.84f*slap+1.72f*churn;
  if(f<.01f)continue;
  V q=p*v(.156f,.091f,.146f)+v(T*.17f,-T*1.92f,T*1.31f);
  if(T>30.38f){
   float flip=sm(30.38f,30.79f,T)*sm(32.13f,31.54f,T)*sm(92,175,x);
   q+=v((p.x<0?1.f:-1.f)*drift*2.41f,drift*(-2.01f+.46f*drift),-drift*3.71f)*flip;
  }
  float w=fb(q),b=fb(q*3.11f+v(w,2.46f*w,w));
  float detail=n(q*11.63f+v(0,T*.74f,b));
  float head=1.2f+6.3f*shoulder+5.6f*push+13*pool+33*blast+32*slap+17.8f*churn;
  head*=1+.43f*force;
  float height=head*(.87f+1.75f*(w-.46f)+1.04f*(b-.52f));
  float spark=sm(.41f,.89f,detail+.36f*(b-.46f));
  float dense=sm(height+5,0,y)*sm(.31f,.76f,w+.47f*(b-.5f)+.21f*(detail-.48f));
  float mist=sm(31+11*blast,0,y)*(.014f+.008f*force);
  float alpha=1-expf(-a*f*(dense*.46f+mist*w));
  float glint=.5f+.5f*powf(sat(dot(d,light())),7);
  V h=mix(v(.33f,.434f,.539f),v(1,.889f,.69f),glint);
  air+=h*((.054f+.92f*sq(w+.04f)+.43f*spark+.349f*blast+.56f*slap)*tr*alpha);
  tr*=1-alpha;
 }
 return air+c*tr;
}
