/* Normalized complex arithmetic, single precision, 50-ohm S11 only.
 * All frequencies are in Hz. Internal values use nH or pF. */
#include "breeze_lc.h"
#include "breeze_cable_adaptive.h"
static bool lc_finite(float x) {
  uint32_t u;memcpy(&u,&x,sizeof u);return (u&0x7f800000u)!=0x7f800000u;
}
static lc_complex lc_sub(lc_complex a,lc_complex b){return (lc_complex){a.r-b.r,a.i-b.i};}
static lc_complex lc_mul(lc_complex a,lc_complex b){return (lc_complex){a.r*b.r-a.i*b.i,a.r*b.i+a.i*b.r};}
static float lc_abs2(lc_complex a){return a.r*a.r+a.i*a.i;}
static bool lc_impedance(lc_complex g,const lc_pair *p,lc_sample *out,bool inverse) {
  // Series residual followed by shunt admittance at DUT terminals.
  // Z = 2*Z0*(g-s)*(o-s)/((1-s)^2*(o-g)). Ideal fixture gives
  // Z0*(1+g)/(1-g) without ever forming infinite Zopen.
  lc_complex os=lc_sub(p->open,p->shorted),d=lc_sub((lc_complex){1,0},p->shorted);
  lc_complex n=lc_mul(lc_sub(g,p->shorted),os);
  d=lc_mul(lc_mul(d,d),lc_sub(p->open,g));
  // For OPEN compute 10000*Y directly, including exact zero at g=open.
  if(inverse){lc_complex tmp=n;n=d;d=tmp;}
  float den=lc_abs2(d);
  if(!lc_finite(den)||den<1e-12f||lc_abs2(os)<0.04f||lc_abs2(g)>1.21f)return false;
  float k=100.0f/den;
  out->r=k*(n.r*d.r+n.i*d.i);
  out->x=k*(n.i*d.r-n.r*d.i);
  out->mag2=100.0f*k*lc_abs2(n);
  return lc_finite(out->x)&&lc_finite(out->mag2);
}
static bool lc_convert(lc_complex g,const lc_pair *p,lc_sample *out){
  return lc_impedance(g,p,out,false);
}
static float lc_value(uint32_t f,float x){
  return x>0?x*(1e9f/6.28318530718f)/f:-(1e12f/6.28318530718f)/(f*x);
}
static unsigned lc_band(uint32_t f) {
  return f<LC_MID_HZ?0:f<LC_HIGH_HZ?1:f<=LC_MAX_HZ?2:3;
}
// Around a parallel peak use -Im(Y), around a series minimum use Im(Z).
static float lc_cross(lc_sample v,bool coil) {
  return coil?v.x/fmaxf(v.mag2,1e-12f):v.x;
}
static uint32_t lc_refine(lc_reader read,uint32_t a,uint32_t b,bool coil) {
  uint32_t lo=a-a/12,hi=b+b/12;
  if(lo<BR_CABLE_SD_START)lo=BR_CABLE_SD_START;
  if(hi>BR_CABLE_SD_UHF_STOP)hi=BR_CABLE_SD_UHF_STOP;
  lc_sample v;
  float first=0,last=0,peak=0,prev=0;
  uint32_t root=0,pf=0,ext=0;
  unsigned crossings=0;
  for(unsigned j=0;j<=16;j++){
    uint32_t f=lo+(hi-lo)*j/16;
    if(!read(f,&v))return 0;
    float y=lc_cross(v,coil)*(coil?1:-1);
    if(!j){first=peak=v.mag2;if(y<=0)return 0;}
    if(coil?v.mag2>=peak:v.mag2<=peak){peak=v.mag2;ext=f;}
    if(j && prev>0 && y<=0){
      ++crossings;
      root=pf+(uint32_t)((f-pf)*prev/(prev-y));
    }
    prev=y;pf=f;last=v.mag2;
  }
  if(crossings!=1||prev>=0||root<a||root>b ||
     (coil?peak<1.01f*fmaxf(first,last):peak>0.99f*fminf(first,last)) ||
     (ext>root?ext-root:root-ext)>(hi-lo)/6)return 0;
  // Repeat on either side of the candidate to reject isolated noise.
  uint32_t step=(hi-lo)/48;
  if(root<BR_CABLE_SD_START+step || root+step>BR_CABLE_SD_UHF_STOP)return 0;
  if(!read(root-step,&v) || (coil?v.x<=0:v.x>=0))return 0;
  float y=lc_cross(v,coil);
  if(!read(root+step,&v) || (coil?v.x>=0:v.x<=0))return 0;
  return root-step+(uint32_t)((2*step)*y/(y-lc_cross(v,coil)));
}
// A rolling plateau needs three consecutive, consistent series equivalents.
// Keep the first credible type. A higher-frequency sign reversal is not a
// new component. Stop after the first validated resonance.
static bool lc_search(lc_workspace *w,lc_reader read,uint32_t stop,bool find_srf) {
  float score=1e9f,prev=0,first=0;
  int type=0,run=0;
  uint32_t pf=0;
  lc_sample v={0},old={0};
  w->hz=0;
  for(uint32_t f=BR_CABLE_SD_START;;){
    if(read(f,&v)){
      int sign=v.x>0?1:-1;
      if(find_srf && type && pf && type*old.x>0 && type*v.x<=0){
        uint32_t root=lc_refine(read,pf,f,type>0);
        if(root){w->srf=root;break;}
      }
      float x=fabsf(v.x);
      if(f<=LC_MAX_HZ && x>=3 && x<=600 && x*x>=0.15f*v.mag2 && (!type || type==sign)){
        float value=lc_value(f,v.x);
        if(!run || old.x*v.x<=0 || fabsf(value-prev)>0.035f*prev ||
           fabsf(value-first)>0.055f*first){
          run=1;first=value;
        }else if(++run>=3){
          type=sign;
          float react=fabsf(old.x);
          float rank=react/50+50/react+25*fabsf(value-first)/prev;
          if(rank<score && pf>=53000 && pf<LC_MAX_HZ){
            w->hz=pf;w->nominal=prev*sign;score=rank;
          }
          first=prev;
        }
        prev=value;
      }else run=0;
      old=v;pf=f;
    }else {pf=0;run=0;}
    if(f==stop){
      // Keep the 100 MHz endpoint and the selected nominal intact. Only
      // continue past it for a sign change of an already identified part.
      if(!find_srf || stop!=LC_MAX_HZ || !w->hz)break;
      stop=BR_CABLE_SD_UHF_STOP;
    }
    f+=(f+8)/16;if(f>stop)f=stop;
  }
  return w->hz!=0;
}
static bool lc_find(lc_workspace *w,lc_reader read) {
  w->srf=0;
  if(!lc_search(w,read,LC_MAX_HZ,true))return false;
  // Restrict the measurement to the low-frequency side of the first SRF.
  if(w->srf && w->srf<=LC_MAX_HZ && w->hz>w->srf/5){
    if(w->srf/5<60000 || !lc_search(w,read,w->srf/5,false))return false;
  }
  return true;
}

// Reject unresolved series loss, wrong side of resonance and invalid ratios.
// 0.05 ohm is a guard against small denominators, not an accuracy claim.
static float lc_q_value(lc_sample v,float nominal){
  if(!(v.r>0.05f) || v.x*nominal<=0)return 0;
  float t=10*fabsf(v.x)/v.r;
  return lc_finite(t) && t>=0.5f && t<65535 ? t:0;
}
// 50 kHz * 2000^(i/200). Use the same rounded Hz for sampling and M1/M2.
// Binary powers avoid a 201-entry table and a runtime powf dependency.
static uint32_t lc_q_hz(const lc_workspace *w,unsigned i){
  if(!w->q_full && w->qstep)return w->qstart+w->qstep*i;
  if(i==200)return LC_MAX_HZ;
  static const float factor[]={1.0387359200f,1.0789723114f,1.1641812488f,1.3553179800f,1.8368868269f,3.3741532148f,11.3849099170f,129.6161738176f};
  float f=BR_CABLE_SD_START;
  for(unsigned j=0;i;j++,i>>=1)if(i&1)f*=factor[j];
  return (uint32_t)(f+0.5f);
}
static __attribute__((optimize("Os"))) bool lc_q_window(lc_workspace *w,lc_reader read){
  const unsigned low=BR_CABLE_SD_START;
  unsigned stop=w->srf && w->srf<=LC_MAX_HZ?w->srf-w->srf/20:
    w->hz>LC_MAX_HZ/5?LC_MAX_HZ:5*w->hz;
  if(stop>LC_MAX_HZ)stop=LC_MAX_HZ;
  if(stop<low+200)return false;
  // Score adjacent samples by the lower Q so a single spike cannot
  // select the window. Include the exact upper limit on every Redraw.
  unsigned center=0;
  float best=0,prev=0;
  lc_sample v;
  for(unsigned f=low;;){
    float t=read(f,&v)?lc_q_value(v,w->nominal):0;
    float score=t<prev?t:prev;
    if(score>best){best=score;center=f-f/32;}
    if(f==stop)break;
    prev=t;
    f+=f/16;
    if(f>stop)f=stop;
  }
  // Keep the full span for an unresolved peak or a rising upper edge.
  unsigned span=stop-low;
  if(center>low+100 && center<stop-stop/16){
    unsigned half=center-low;
    if(half>stop-center)half=stop-center;
    span=2*half;
    w->qstart=center-half;
  }else w->qstart=low;
  w->qstep=span/200;
  return true;
}
static __attribute__((optimize("Os"))) void lc_q_scan(lc_workspace *w,lc_reader read){
  w->peak=0;w->q[0]=0;
  if(w->z_plot){
    // Zero step selects the full logarithmic axis if SRF is out of span.
    w->qstep=0;
    unsigned f=w->srf;
    if(!w->q_full && f>=BR_CABLE_SD_START+100 && f<=LC_MAX_HZ-100){
      unsigned half=f-BR_CABLE_SD_START;
      if(half>LC_MAX_HZ-f)half=LC_MAX_HZ-f;
      w->qstep=half/100;
      w->qstart=f-100*w->qstep;
    }
  }else if(!w->q_full && !lc_q_window(w,read))return;
  float best=0;
  lc_sample v;
  for(unsigned i=0;i<=200;i++){
    uint32_t f=lc_q_hz(w,i);
    if(w->z_plot){
      w->q[i]=0;
      if(!read(f,&v))continue;
      float m=v.mag2;
      if(!w->q[w->peak] || m<best){best=m;w->peak=i;}
      w->impedance[i]=sqrtf(m);
      // 0.01..10000 Ohm. Clip only the drawing, never the marker value.
      w->q[i]=m<=1e-4f?1:m>=1e8f?161:(uint16_t)(1.5f+(4+log10f(m))*(160.f/12));
      continue;
    }
    // Keep the full axis, but never report inductive Q beyond the first SRF.
    float t=(!w->srf || f<w->srf) && read(f,&v)?lc_q_value(v,w->nominal):0;
    w->q[i]=(uint16_t)(t+0.5f);
    if(t>best){best=t;w->peak=i;}
  }
}
