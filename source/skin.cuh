// Material coordinates are attached to deforming vertices. Direct light
// and visibility are evaluated after articulation, for each shutter sample.
F V body(Hit h,V o,V d,bool wet){
 V p=o+d*h.l;
 Vertex *q=P.verts+h.id*3;
 float a=1-h.u-h.w;
 V N=unit(q[0].n*a+q[1].n*h.u+q[2].n*h.w);
 if(dot(N,d)>0)N=N*-1;
 V uv=q[0].uv*a+q[1].uv*h.u+q[2].uv*h.w;
 V aux=q[0].aux*a+q[1].aux*h.u+q[2].aux*h.w;
 int m=int(q[0].uv.z+.5f);
 V feather=q[0].vane*a+q[1].vane*h.u+q[2].vane*h.w;
 float rim=powf(sat(1+dot(N,d)),3);
 if(P.study){
  V L=unit(v(-.85f,1,.39f));
  float lit=trace(p+N*.0005f,L,7).id==~0u?1:.25f;
  V base=white(.42f);
  if(m==12||m==20)base=white(.043f);
  return base*(.14f+.23f*sat(N.y)+.94f*lit*sat(dot(L,N)))+v(.119f,.139f,.163f)*rim;
 }
 bool small=m>=11&&m<=20;
 V K=unit(v(-.41f,.93f,.44f));
 V L=wet?K:light();
 float df=sat(dot(N,L));
 V refl=mirror(d,N);
 float spec=sat(dot(L,refl));
 if(m==5)return v(.016f,.019f,.023f)+white(.081f*df);
 if(m==6)return (wet?v(.31f,.666f,.805f):v(1,.899f,.781f))*(.26f+.66f*df+.53f*rim+2*powf(spec,16))*(.62f+.54f*uv.x);
 if(m==31)return v(.51f,.523f,.561f);
 if(m==4)return v(.27f,.62f,.78f)*(.077f+.65f*df+powf(spec,21)*2);
 V eyeReturn=v();float eyeLock=0;
 float x=uv.x,y=uv.y;
 V albedo;
 float detail=fb(v(x*1791,y*841,m==30?2:m));
 float grain=fb(v(x*4283,y*2150,7));
 float cavity=1;

 if(m==12){
  float gaze=.117f*sinf(T*1.61f);
  float iris=sqrtf(sq(1.28f*(x+gaze))+sq(y*.45f));
  float through=sm(.98f,.65f,sqrtf(x*x+y*y))*sm(-.86f,-.11f,y);
  V al=image(P.iris,.5f+x*.62f+gaze*.5f,.5f+y*.253f);
  float film=fb(refl*6+v(T*.38f,0,T*.55f));
  V c=al*al*v(.14f,.33f,.29f)*(sm(.52f,.73f,iris)*sm(1.1f,.87f,iris));
  c+=v(.42f,.84f,1.f)*(.16f*sq(film)*sm(0,.72f,refl.y)+.32f*powf(spec,148));
  return c*through+v(.001f,.003f,.005f);
 }else if(m==11){
  float X=x*2060,Y=y*763;
  // Clear the photographic flipper under the joint. The near and far
  // flippers, their wet reflections and moving shadows have their own mesh.
  float f=sm(554,654,X)*sm(1058,974,X)*sm(49,17,fabsf(Y-396-(X-614)*.232f));
  V tex=image(P.whale,x,y);
  tex=mix(tex,image(P.whale,.531f+.00031f*(X-550),.511f+.001f*(Y-391)),f);
  float dx=(X-420)*.0133f,dy=(Y-378)*.0133f;
  float w=sm(.553f,.249f,fmaxf(fabsf(dx),fabsf(dy)*2));
  tex=mix(tex,image(P.whEye,.5f+dx/1.18f,.5f+dy/.59f),w);
  albedo=tex*tex*(.67f+.54f*detail);
  albedo=albedo*mix(v(.73f,.81f,.83f),white(1),sm(.44f,.67f,y));
 }else if(m==17||m==19){
  V raw=m==17?image(P.whale,(615+375*x)/2060,(395+78*x+16*(1-x)*(y-.5f))/763):
       image(P.whale,.43f+.276f*x,.452f+.047f*y);
  albedo=raw*raw*(.52f+.66f*detail);
 }else if(m==20){
  float stripes=.5f+.5f*sinf(527*x-2.61f*y+3*grain);
  albedo=v(.064f,.078f,.069f)*(.36f+stripes)*sm(.02f,.41f,y)*sm(.99f,.79f,y);
 }else if(m==21){albedo=v(.007f,.005f,.005f);cavity=.2f;}
 else if(m==22){albedo=v(.56f,.44f,.31f)*(.41f+.67f*detail);cavity=.37f+.55f*uv.y;}
 else if(m==34)albedo=v();
 else if(m==2||m==30){
  float Y=464+94*x+(y-.5f)*(121-111*x);
  V r=image(P.kun,(542+553*x)/1774,Y/887);
  albedo=r*r*(.87f+.71f*detail)*(.85f+.27f*fb(v(x*14,y*8,0)));
 }else{
  float X=x*1774,Y=y*887;
  V r=image(P.kun,x,y);
  float fin=sm(456,562,X)*sm(1173,1086,X)*sm(114,79,fabsf(Y-458-.138f*(X-524)))*sm(611,564,Y);
  r=mix(r,image(P.kun,x,(338-.39f*(Y-455)+6*detail)/887),fin);
  albedo=r*r*(.66f+.78f*detail);
  if(m==0&&T<28.58f){
   float u=(X-236)*.123f/5.6f,vv=(Y-391)*.135f/5.14f;
   float ex=u*5.6f;
   float lid=T>25.24f?fabsf(-vv*5.14f-.115f*sinf(.63f*ex)-.15f*sinf(.25f*ex))
                     -P.open*4.51f*sqrtf(sat(1-sq(ex/5.46f))):aux.x;
   float R=sqrtf(u*u+vv*vv);
   if(R<4.22f){
    float lim=sm(4.22f,1.43f,R);
    float yy=vv+(vv>0?1:-1)*(1-P.open)*1.14f*sqrtf(sat(1-u*u))*sm(2.8f,.67f,fabsf(vv));
    V skin=image(P.eyeMap,sat(.497f+.112f*u),sat(.492f+.196f*yy));
    albedo=mix(albedo,skin*skin*(.53f+1.21f*detail),lim);
    cavity=mix(1.f,.29f+.71f*sm(.012f,.59f,lid),lim);
    if(lid<0&&R<1.01f){
     float sx=u-.133f*sinf(T*.58f)*sm(7,9,T),sy=vv+.047f;
     V iris=image(P.iris,.5f+.491f*sx,.5f+.491f*sy);
     float z=sqrtf(sx*sx+sy*sy);
     float edge=sm(0,-.53f,lid)*sm(1,.83f,R);
     V eye=iris*iris*v(.54f,.47f,.33f)*(.37f+.55f*detail)*sm(.54f,.659f,z)*sm(1,.83f,z);
     float glint=fb(refl*6+v(T*.125f,0,T*.39f));
     V shine=v(.39f,.695f,.84f)*(.153f*sq(glint)*sm(.04f,.79f,refl.y)+.64f*powf(spec,207));
     if(T<14){
      Hit second=trace(p+N*.014f,refl,17);
      if(second.id!=~0u)shine=shine*.1f;
     }
     V globe=v(.001f,.003f,.004f)+(eye+shine)*edge;
     if(T<25.24f)return globe;
     eyeReturn=globe;eyeLock=sm(26.18f,25.24f,T);
     albedo=mix(globe*1.6f,albedo,sm(25.32f,27.81f,T));
    }
   }
  }
 }
 float gazeMask=0;V glance=v();
 float plumage=0;
 if(P.shot&&(m==0||m==1||m==2||m==30||m==34)){
  float u=sat((x*1774-12)/1454);
  plumage=m==0?metamorphosis(u,T):aux.z;
  V b=m==0?image(P.side,aux.y,aux.z):image(P.peng,aux.x,aux.y);
  if(m==0){
   if(P.shot==1&&T>25.24f){
    float X=aux.y*2172,Y=aux.z*724;
    if(X<420){
     float k=sm(.99f,.58f,fabsf(aux.x))*sm(342,280,Y)*sm(420,326,X);
     float along=sm(14,421,X);
     V crest=image(P.peng,.5f+aux.x*mix(.005f,.033f,along),(37+.483f*X)/887);
     b=mix(b,crest,k*sm(26.2f,28.54f,T));
    }
    // One line of sight survives the change of head. Carry the same
    // iris and reflection through the two slightly offset orbital charts.
    if(X>137&&X<344&&Y>194&&Y<378){
     float a=sm(25.51f,28.54f,T);
     float dx=mix((x*1774-236)/44.35f,(X-234)/16.45f,a);
     float dy=mix((y*887-391)/36.7f,(Y-282.8f)/14.9f,a);
     float r=sqrtf(dx*dx+dy*dy);
     if(r<1.21f){
      float xx=dx-.105f*sinf(T*.58f)*(1-a)+.149f*sm(28.45f,29.19f,T)*sm(30.11f,29.35f,T);
      float yy=dy+.041f+.073f*sm(28.87f,29.62f,T)-.049f*sm(30.76f,31.54f,T);
      float z=sqrtf(xx*xx+yy*yy);
      V map=image(P.iris,.5f+.476f*xx,.5f+.476f*yy);
      float threads=fb(v(xx*27,yy*27,6));
      float ring=sm(.531f-.17f*a,.66f-.157f*a,z)*sm(.995f,.811f,z);
      float brush=(.39f+.57f*threads)*(.231f+.77f*sm(-.63f,.31f,dy));
      V pigment=mix(map*map*v(.49f,.405f,.271f),v(.197f,.091f,.022f)*brush,.73f+.21f*a);
      float arc=sm(.152f,.038f,len(v(dx+.258f-.125f*a,dy+.147f,0)));
      float highlight=.103f*sq(fb(refl*6+v(.125f*T,0,.39f*T)))*sm(.1f,.77f,refl.y);
      float lid=sm(-.926f,-.58f,dy-.14f*dx+.055f*sinf(T*2)-.11f*sm(26.3f,27.58f,T));
      glance=v(.004f,.004f,.005f)+pigment*(ring*lid)+v(.92f,.88f,.769f)*((.33f*arc+highlight+.43f*powf(spec,170))*lid);
      gazeMask=sm(1.06f,.838f,r)*sm(25.24f,25.83f,T)*sm(32.09f,31.54f,T);
      b=mix(b,v(.111f,.093f,.077f),.72f*sm(1.21f,.94f,r));
     }
    }
   }
   float k=sm(.56f,.9f,N.y)*sm(.14f,.35f,u);
   if(P.shot==1){
    float mantle=sm(.18f,.32f,u);
    float pole=sm(.99f,.56f,fabsf(aux.x));
    float ventral=sm(343,466,aux.z*724);
    V down=image(P.peng,.5f+.046f*aux.x,(214+293*u)/887);
    b=mix(b,down,mantle*(.23f+.62f*pole+.11f*ventral));
   }else b=mix(b,image(P.peng,.5f+.03f*N.x,(16+625*u)/887),k);
  }
  if(b.y>1.02f*fmaxf(b.x,b.z)&&m!=0)b=image(P.peng,.37f+.017f*detail,.343f+.07f*grain);
  float shanks=.7f+.28f*detail;
  if(m==34){
   // Long warm shafts and a pale edge on the translucent tail. Atlas
   // sampling follows each feather's own axis rather than the entire fan.
   float web=feather.y,along=feather.x,id=feather.z;
   float c=.5f+.5f*sinf(id*8.46f);
   V tone=image(P.peng,.5f+(.011f+.005f*web)*(.82f+.5f*along),.715f+.192f*along);
   b=mix(b,tone,.42f);
   b=mix(b,v(.43f,.381f,.329f)*(.78f+.44f*c),.31f);
  }
  albedo=mix(albedo,b*b*(.91f+detail)*shanks,plumage);
  cavity=mix(cavity,1.f,plumage);
 }
 float vis=1;
 if(df>.008f&&trace(p+N*(small?.00061f:.021f),L,230).id!=~0u)vis=.12f;
 float scatter=powf(spec,46);
 albedo=albedo*((.69f+.6f*grain)*cavity);
 if(wet){
  if(P.shot==3 && small){
   // Cool diffuse light returning from the water column and a broken
   // warm grazing light. Keep the flippers' shadows on the ventral folds.
   V R=unit(v(.38f,.23f,-.91f)),B=unit(v(-.56f,-.71f,.53f));
   V q=(p-P.whaleCenter)*v(1.87f,1.24f,2.96f)+v(T*.57f,.8f*T,T*.34f);
   float n=fb(q+white(.68f*fb(q*2.67f)));
   float pool=.58f+n*.71f+.68f*sm(.091f,.005f,fabsf(n-.51f));
   float sky=trace(p+N*.0008f,R,6).id==~0u?1:.17f;
   float bounce=trace(p+N*.0008f,B,2).id==~0u?1:.33f;
   float side=sky*sat(dot(R,N)),fill=bounce*sat(.32f+.68f*dot(B,N));
   float keel=sm(.44f,.62f,y)*sm(.67f,.32f,x);
   float folds=1+.17f*keel*sinf(368*y+26*x+grain*2);
   V skin=albedo*(.38f*folds)+white(.018f+.016f*keel);
   V c=skin*v(.26f,.61f,.82f)*(.105f+.63f*fill+1.63f*side*pool);
   c+=v(.33f,.79f,.93f)*(sky*pool*(.133f*powf(sat(dot(R,refl)),24)+
      .32f*rim*side)+.054f*rim*(.12f+fill));
   return c;
  }
  V pp=(p-P.orbit)*(small?.89f:.107f);
  float f=fb(pp+v(.117f*T,T*.13f,T*.47f));
  float edge=sm(.088f,0,fabsf(f-.536f));
  float sun=.22f+sq(f)*2+.57f*edge;

  float torch=.17f+.27f*sat(N.y)+(.96f*df*vis+.11f)*sun;
  V col=albedo*v(.315f,.663f,.879f)*torch;
  col+=v(.32f,.698f,.927f)*((scatter*.41f+.31f*rim)*(.22f+.71f*sat(N.y))*sun*cavity);
  if(small)col=col*(1+.69f*sm(9.5f,12,T)+1.38f*sm(13,15,T));
  return col;
 }
 V key=v(1,.652f,.39f);
 V c=albedo*(v(.23f,.32f,.442f)*(.63f+.57f*sat(N.y))+key*(df*vis*2.78f));
 c+=key*((.77f*scatter+.94f*rim*df)*vis*(.39f+detail));
 if(plumage>0){
  V soft=albedo*(v(.43f,.46f,.53f)*(.63f+.68f*sat(N.y))+key*(df*vis*2.14f+.26f*rim));
  soft+=key*((.18f*scatter+.61f*rim*df)*vis*(.34f+detail));
  soft+=v(.51f,.313f,.148f)*(powf(sat(dot(L,d)),6)*(.18f+.73f*grain)*rim);
  if(feather.z>.01f){
   // Feather-local flow lines sweep out from the rachis. Limit their
   // frequency at distance. Broken bundles share the same stable seed.
   float u=feather.x,id=feather.z;
   float r=feather.y+.044f*sinf(u*4.11f+id)*sinf(u*3.14f);
   float x=fabsf(r);
   bool tail=m==34;
   float density=tail?56.f:m==30?48.f:17.f;
   float lod=sm(tail?442.f:299.f,76.f,h.l);
   float flow=u*(1+.074f*sinf(id*6.8f))-x*(.101f+.056f*u)+.021f*x*x;
   float tuft=fb(v(flow*density,1.73f*r,id));
   float fibre=fb(v(flow*density*4.3f,3.82f*r,id));
   float streak=sm(.57f,.79f,tuft)*sm(.25f,.87f,x);
   float shaft=sm((tail?.087f:.069f)*(1-.6f*u),0,x);
   float edge=sm(.812f,1,x);
   float lace=sm(.68f,.94f,u);
   float tint=.5f+.5f*sinf(id*9.86f);
   float tips=sat(.83f*edge+.65f*lace);
   float curvature=.87f+.18f*sm(.86f,.21f,x)+.12f*(tint-.5f);
   V color=soft*(curvature*(.78f+.42f*tuft+(.92f*lod)*(fibre-.5f)-.43f*streak));
   float gloss=(.092f+.56f*df*vis+.21f*rim)*(.49f+.62f*tuft);
   color+=v(.78f,.594f,.417f)*((tail?.79f:.37f)*shaft*gloss*(1-.62f*u));
   color+=v(.61f,.532f,.439f)*((tail?.38f:.19f)*tips*gloss*(.26f+fibre));
   if(m==0&&P.shot==1){
    float rear=sm(.42f,.72f,(uv.x*1774-12)/1454)*sm(30.2f,32.36f,T);
    V chest=image(P.peng,.5f+.013f*r+.019f*sinf(id),.36f+.061f*u+.024f*cosf(id));
    float weave=(.36f+.61f*u+.23f*tuft+.29f*shaft);
    V under=chest*chest*v(.397f,.41f,.448f)*(weave*(.61f+.61f*sat(N.y)));
    color=mix(color,under,.56f*rear);
   }
   if(tail){
    float sheen=sm(.45f,.77f,fibre)*(.41f+.59f*tint);
    float slit=sm(.5f,1,x)*sm(.6f,.76f,tuft);
    float fan=sm(.09f,.67f,u);
    // Backlight filters through the vane, leaving the rachis opaque.
    // Each vane has its own coherent grain and lighter worn terminal band.
    float wear=sm(.58f,.92f,u+.069f*sin(8*x+id)+.08f*tuft);
    float translucence=.18f+.56f*wear+.41f*edge;
    float fire=translucence*(.12f+.34f*sheen+.71f*tuft*tuft+.28f*slit);
    V transmitted=v(.369f,.216f,.103f)*fire*(.45f+.55f*tint);
    float stripe=sm(.06f,0,fabsf(r+.02f))*(1-.64f*u);
    color+=v(.127f,.132f,.156f)*(.06f+.08f*tint+.13f*sheen)*fan;
    if(P.shot==1){
     color=color*(.66f+.46f*tuft+.41f*sheen);
     color+=transmitted*(.25f+.66f*fan)*(.43f+.49f*lod);
     color+=v(.27f,.153f,.078f)*stripe*(.6f+.4f*tuft);
    }
   }
   soft=mix(soft,color,tail?1.f:.91f);
  }
  c=mix(c,soft,plumage);
  c=mix(c,glance,gazeMask);
  c=mix(c,eyeReturn,eyeLock);
  if(T>32)return c;
 }
 float height=p.y-P.sea-wave(p);
 V g=p+v(0,T*15.5f,T*.63f);
 float w=fb(g*v(.42f,.165f,.45f));
 float streaks=fb(g*v(2.31f,.19f,2.51f)+v(w,w,w));
 float water=sm(10+18*(w-.48f)+15*(streaks-.49f),0,height+3*(.52f-grain));
 float line=water*(.41f+.42f*sm(.3f,.76f,w))+.72f*sm(.622f,.81f,streaks)*sm(52,5,height);
 return mix(c,v(.52f,.62f,.708f)*(.17f+.9f*grain),sat(line));
}
