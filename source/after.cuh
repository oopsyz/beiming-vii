// Advection of blown foam along the track of the port wing. The ray
// segment is clipped by the animal or the displaced surface, whichever
// is closer. The low sheet expands and sprays outward as the tip rebounds.
F V skim(V o,V d,V c,float length,float j){
 if(T<30.87f||T>34.51f)return c;
 float age=T-31.49f;
 float a=sm(30.94f,31.41f,T)*sm(34.5f,32.12f,T);
 V center=v(-199-3*age,P.sea,-26-46*age);
 float along=dot(center-o,d);
 float across=len(o+d*along-center);
 if(across>132||along-111>length)return c;
 float tr=1;V air=v();
 for(int i=0;i<38;i++){
  float z=along-112+(i+j)*5.91f;if(z>=length)break;
  V p=o+d*z-center;
  float r=sqrtf(sq(p.x*1.04f+p.z*.21f)+sq(p.z*.449f));
  if(r>96||p.y>54||p.y< -2.8f)continue;
  V q=p*v(.128f,.086f,.131f)+v(1.83f*age,-2.11f*age,-.31f*age);
  float w=fb(q),s=fb(q*3.7f);
  float radius=15+11*age+36*(w-.49f)+19*(s-.51f);
  float veil=expf(-sq((r-radius)/23))*(.24f+.74f*sm(.17f,.71f,s));
  float height=(10+6*age+19*(s-.43f)+37*(w-.42f));
  float bell=sm(height,0,p.y);
  float alpha=sat(a*veil*bell*sm(.27f,.72f,w)*.83f);
  air+=v(.78f,.76f,.697f)*(alpha*tr*(.54f+.81f*sq(s)));
  tr*=1-alpha;
 }
 return c*tr+air;
}
// Looking into the refracted window. Both the foreground whale and the
// silhouette on the other side of the interface are intersected in 3D.
F V beneath(V o,V d,float j){
 float l=-o.y/d.y;
 Hit h=trace(o,d,l);
 V m=o+d*l;
 V q=v(m.x*.083f,T*.67f,m.z*.067f+T*1.26f);
 float n1=fb(q),n2=fb(q*2.92f),n3=fb(q*8.91f);
 float ax=d.x*1.333f+.086f*(n1-.5f)+.035f*(n3-.49f);
 float az=d.z*1.333f+.103f*(n2-.5f)+.027f*(n3-.5f);
 float k=1-ax*ax-az*az;
 V ray=unit(v(ax,sqrtf(sat(k)),az));
 Hit skyHit=trace(m,ray,1500);
 float visible=skyHit.id==~0u?1.f:.058f;
 float caustic=sm(.297f,.031f,fabsf(n2*.36f+n1*.64f-.61f));
 V sun=unit(v(.33f,1,.356f));
 float beam=.0057f/(.003f+sq(len(ray-sun)));
 float w=.095f+n1*.238f+caustic*.19f+beam;
 V col=v(.244f,.616f,.725f)*(w*visible)*sm(-.06f,.71f,k);
 col+=v(.008f,.071f,.12f)*(.68f+n2*.76f)*sm(.57f,0,k);
 col+=v(.39f,.49f,.45f)*(caustic*n3*beam*visible);
 if(h.id!=~0u){
  l=h.l;
  // The sightline to the near animal ends at its skin. The overhead
  // eclipse also travels over the animal along the sun direction.
  V p=o+d*l;
  V gate=p-sun*(p.y/sun.y);
  float shade=0;
  for(int i=-2;i<=2;i++){
   V s=unit(sun+v(.008f*i,0,.026f*i));
   if(trace(gate,s,1440).id==~0u)shade+=.2f;
  }
  col=body(h,o,d,true)*(.55f+.45f*shade);
 }
 float shafts=0;
 for(int i=0;i<10;i++){
  V p=o+d*(l*(j+i)*.1f);
  V u=p-sun*(p.y/sun.y);
  float fil=fb(u*.113f+v(T*.34f,T*.41f,T*.83f));
  V penumbra=unit(sun+v(.11f*(j-.5f),0,.58f*((i+j)*.1f-.5f)));
  float gap=trace(u,penumbra,1440).id==~0u?1.f:.31f;
  shafts+=gap*(.012f+.142f*sq(fil));
 }
 float optical=l*.063f;
 // Resolve the short, near column separately from the path to the sky.
 if(h.id!=~0u)optical=2.84f*l/20.6f;
 col=col*expf(-.058f*optical)+v(.045f,.26f,.38f)*((1-expf(-.054f*optical))*(.235f+shafts));
 return col;
}
