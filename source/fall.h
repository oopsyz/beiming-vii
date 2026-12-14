// Each ribbon is a streak surface. Its horizontal coordinate identifies a
// strand of wet primaries, its vertical coordinate is the time of release.
// Older fluid falls from a *previous* pose and shears away from the wrist.
void pours(float t){
 if(t<25.91f||t>32.32f)return;
 std::mt19937 rng(19470);
 auto u=[&](){return (rng()%65536)/65536.f;};
 for(int i=0;i<416;i++){
  float side=i%2?1.f:-1.f;
  float sample=83+u()*703;
  float finger=sm(559,805,sample);
  float along=i<295?495-16*sample/800+23*(u()-.5f)-94*finger:322+92*u()+26*finger;
  float lateral=sample-18;
  float key=u()*97;
  float start=25.9f+.00108f*lateral+.26f*u();
  float stop=28.9f+1.42f*u();
  float duration=1.62f+.65f*u(),speed=44+27*u(),sideSpeed=6+19*u();
  float width=(.77f+22*sq(u()))*(1-.22f*finger);
  if(t<start||t>stop+duration)continue;
  float from=fmaxf(0,t-stop),to=fminf(duration,t-start);
  patch(34,3,[&](float z,float w){
   float age=mix(from,to,z),event=t-age;
   float scale=sm(start,start+.18f,event)*sm(stop,stop-.46f,event)*sm(.01f,.22f,age);
   float lambda=age/duration;
   float X=lateral+(w-.5f)*width*(1+.45f*lambda);
   float Y=along+.14f*(X-lateral)+1.8f*sinf(X*.17f);
   auto source=[&](float e){
    V p=Flight(e).wing(side,X,Y,i<295?-1.4f:-8.71f);
    float a=sm(25.7f,28.33f,e);
    return mix(Flight(e).wing(side,32+X*.59f,333,-4.6f),p,a);
   };
   V p=source(event);
   V vel=(p-source(event-.044f))*(1/.044f);
   // Water shed before the fast downstroke keeps descending. Avoid
   // connecting it to newly wetted vanes through an inverted ribbon.
   float drain=sm(27.34f,26.91f,event);
   scale*=drain*sm(27.53f,27.19f,t)+.72f*sm(28.24f,28.88f,event);
   vel.y=fminf(22.f,vel.y);
   float drag=(1-expf(-age*3.8f))*.245f;
   float drift=age*(4.3f*sinf(key+age*2.4f)+sideSpeed*.41f);
   p+=vel*drag+v(side*drift,-age*(speed+1.84f*age),age*(6*sinf(key)-11));
   p.y+=seaLevel(t)-seaLevel(event);
   p.y+=age*2.46f*sinf(2*pi*w+key+event*6.5f);
   p.x+=sin(key+event*5.23f)*age*2.7f;
   p.z+=age*3.1f*cosf(key+event*6.67f);
   return point(p,w,age,31,v(key,scale*sm(1,.56f,lambda),width));
  });
 }
}
