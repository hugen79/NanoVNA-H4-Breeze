#ifndef BREEZE_SOLT_TERMS_H
#define BREEZE_SOLT_TERMS_H
/* Native ideal OPEN/SHORT/LOAD/ISOLATION/THRU equations, shared by
 * the ordinary calibration and the bounded SD calibration workspace. */
static inline void solt_es(const float o[2],const float s[2],const float ed[2],float out[2]) {
  float or=o[0]-ed[0],oi=o[1]-ed[1],sr=s[0]-ed[0],si=s[1]-ed[1];
  float nr=sr+or,ni=si+oi,dr=or-sr,di=oi-si,d=dr*dr+di*di;
  out[0]=(nr*dr+ni*di)/d;
  out[1]=(ni*dr-nr*di)/d;
}
static inline void solt_er(const float s[2],const float ed[2],const float es[2],int sign,float out[2]) {
  float sr=s[0]-ed[0],si=s[1]-ed[1],r=es[0],i=es[1];
  if(sign>0){r=-r;i=-i;}
  r=1+r;
  float re=r*sr-i*si,im=r*si+i*sr;
  if(sign<0){re=-re;im=-im;}
  out[0]=re;out[1]=im;
}
static inline void solt_et(const float t[2],const float ex[2],float out[2]) {
  float r=t[0]-ex[0],i=t[1]-ex[1],d=r*r+i*i;
  out[0]=r/d;out[1]=-i/d;
}
#endif
