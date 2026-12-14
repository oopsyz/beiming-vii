F Hit landTrace(V o,V d,float far){
 unsigned id=~0u,z=__float_as_uint(far),u=0,w=0;
 optixTrace(P.terrain,o,d,.02f,far,0,255,OPTIX_RAY_FLAG_DISABLE_ANYHIT,0,1,0,id,z,u,w);
 return {id,__uint_as_float(z),__uint_as_float(u),__uint_as_float(w)};
}
F V valley(V o,V d,float j){
 V travel=v(0,0,(T-36)*125);
 V L=light();
 Hit b=trace(o,d);
 V col=v();float l=b.l;
 V sun=v(1,.682f,.359f);
 if(b.id!=~0u)col=body(b,o,d,false);
 else {
  float plane=d.y<0?(-426-o.y)/d.y:14000;
  Hit h=landTrace(o+travel,d,fminf(plane,14000));
  l=h.l;V q=o+travel+d*l,local=o+d*l;
  if(h.id==~0u&&plane>13000)return sky(d);
  // Integrate the solar disc. A ridge near the wing has a sharper edge
  // than the shadow reaching the river far below it.
  float shade=0;
  for(int i=0;i<4;i++){
   float a=2.399963f*i+j*6.2831853f;
   float r=.0047f*sqrtf((i+j)*.25f);
   V D=unit(L+v(cosf(a)*r,0,sinf(a)*r));
   shade+=trace(local,D,2000).id==~0u?.25f:0;
  }
  float canopy=fb(q*.035f);
  if(h.id==~0u){
   V g=q*v(.47f,0,.75f)+v(0,T*.41f,T*.78f);
   V N=unit(v((fb(g)-.51f)*.31f,1,(fb(g+v(7,0,0))-.51f)*.42f));
   V ray=mirror(d,N);
   float hot=powf(sat(dot(ray,L)),56);
   col=v(.022f,.091f,.123f)*(.65f+.44f*canopy)+sun*(.095f+1.57f*hot*(.07f+.93f*shade));
   if(landTrace(q+v(0,.43f,0),L,1400).id!=~0u)col=col*.54f;
  }else{
   uint3 f=P.index[h.id];V A=P.rock[f.x],B=P.rock[f.y],C=P.rock[f.z];
   V N=unit(cross(B-A,C-A));if(N.y<0)N=N*-1;
   N=unit(N+v(n(q*.68f)-.5f,n(q*1.7f)-.5f,n(q*.71f)-.5f)*.81f);
   float g=fb(q*v(.12f,.056f,.12f));
   float stone=sm(.79f,.18f,N.y+.33f*(canopy-.46f));
   V albedo=mix(v(.033f,.072f,.031f),v(.224f,.156f,.046f),sm(.41f,.82f,canopy+.24f*(g-.45f)));
   albedo=mix(albedo,v(.214f,.186f,.148f)*(.31f+1.86f*sq(g)),stone)*(.44f+1.27f*sq(n(q*.92f)));
   float oc=landTrace(q+N*.39f,L,1800).id!=~0u?0.f:1.f;
   col=albedo*(v(.28f,.399f,.56f)*(.48f+.43f*N.y)+sun*(2.09f*oc*sat(dot(N,L))));
   col+=v(.038f,.034f,.02f)*sm(9,0,q.y+426);
  }
  col=col*mix(v(.073f,.154f,.212f),white(1),shade);
 }
 // Advect lit low cloud through the valley and resolve breaks in its shadow.
 float tr=1;
 V air=v();
 if(d.y<-.003f){
  float z=fmaxf(0,(o.y+136)/-d.y);
  for(int i=0;i<26&&z<l;i++){
   float step=12.9f/-d.y;
   V q=o+d*(z+step*j)+travel;
   float s=fb(q*.0107f+v(T*.062f,0,0));
   float rho=sm(.485f,.795f,s)*sm(159,0,fabsf(q.y+289));
   float alpha=(1-expf(-rho*step*.009f));
   if(alpha>.001f){
    float occ=trace(q-travel,L,1300).id==~0u?1:.154f;
    air+=v(.729f,.692f,.599f)*(alpha*tr*occ);tr*=1-alpha;
   }
   z+=step;
  }
 }
 col=air+col*tr;
 float extinction=b.id==~0u? .000194f:.000059f;
 return mix(col,v(.403f,.442f,.482f),1-expf(-extinction*l));
}


