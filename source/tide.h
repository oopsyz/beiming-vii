// All times here use the rig clock, seven seconds behind presentation.
inline float effort(float t){return sm(24,27.32f,t)*sm(33.44f,30.14f,t);}
inline float heave(float t){return .083f*sm(30.37f,31.04f,t)+.917f*sm(30.83f,32.68f,t);}
inline float seaLevel(float t){
 // A loaded shoulder sinks back into the crest as the tips are lifted.
 float u=sat((t-24)/.97f);
 float shoulder=-16.2f-18.8f*.97f*u*(1-.5f*u)+14.3f*sm(24.97f,27.81f,t)-4.8f*sm(27.8f,29.68f,t);
 // In the translating frame a rising sea is a sinking keel. Hold the
 // stern in the trough until the primaries have pushed water aside.
 shoulder+=5.65f*sm(29.15f,30.41f,t)*sm(31.75f,30.58f,t);
 float clear=-96.3f-28*sm(32,36,t);
 return mix(shoulder,clear,heave(t));
}
inline float angleAround(float t){
 return .256f+1.286f*sm(24.33f,28.79f,t)+.029f*sm(28.8f,29.69f,t);
}
