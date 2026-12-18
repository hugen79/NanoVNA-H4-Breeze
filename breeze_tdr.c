#include "breeze_tdr.h"
#include <string.h>
#include "vna_math.h"

_Static_assert(2*BR_TDR_BINS<BR_TDR_FFT,"Hermitian spectrum must not overlap");
static bool finite_tdr(float v) {
  uint32_t bits; memcpy(&bits,&v,sizeof bits);
  return (bits&0x7f800000u)!=0x7f800000u;
}
static bool valid_plan(const breeze_tdr_plan_t *p) {
  return p && p->range_m && p->range_m<=120 && p->vf_tenth>=10 && p->vf_tenth<=1000 &&
    p->step_hz>=BR_TDR_DC1 && p->step_hz<=(p->uhf?BR_CABLE_SD_UHF_STOP:BR_CABLE_SD_STOP)/BR_TDR_BINS &&
    p->last && p->last<BR_TDR_SAMPLES && finite_tdr(p->spacing_m) && p->spacing_m>0;
}
bool breeze_tdr_plan(breeze_tdr_plan_t *p,unsigned range_m,unsigned vf_tenth,bool uhf) {
  if(!p)return false;
  *p=(breeze_tdr_plan_t){0};
  if(!range_m || range_m>120 || vf_tenth<10 || vf_tenth>1000)return false;
  // Unambiguous distance = v/(2*df). Keep it >= twice the requested range.
  const uint64_t velocity=(uint64_t)299792458u*vf_tenth;
  uint32_t step=velocity/(4000u*range_m);
  const uint32_t full_cap=BR_CABLE_SD_UHF_STOP/BR_TDR_BINS;
  if(step>full_cap)step=full_cap;
  bool reduced=!uhf && step>BR_CABLE_SD_STOP/BR_TDR_BINS;
  if(reduced)step=BR_CABLE_SD_STOP/BR_TDR_BINS;
  if(step<BR_TDR_DC1)return false;  // no calibrated harmonic grid below 50 kHz
  uint64_t numerator=(uint64_t)range_m*2000u*BR_TDR_FFT*step;
  unsigned last=(numerator+velocity-1)/velocity;
  *p=(breeze_tdr_plan_t){.step_hz=step,.spacing_m=(float)velocity/(2000.0f*BR_TDR_FFT*step),
    .range_m=range_m,.vf_tenth=vf_tenth,.last=last,.uhf=uhf,.reduced=reduced};
  return valid_plan(p);
}
unsigned breeze_tdr_band(const breeze_tdr_plan_t *p,uint32_t hz) {
  return hz<BR_CABLE_SD_SWITCH?0:p->uhf && hz>=BR_CABLE_SD_UHF_SWITCH?2:1;
}
static bool read_bin(const breeze_tdr_plan_t *p,breeze_cable_read_fn read,void *ctx,uint32_t hz,float out[2]) {
  return read(ctx,breeze_tdr_band(p,hz),hz,out) && finite_tdr(out[0]) && finite_tdr(out[1]);
}
bool breeze_tdr_collect(breeze_tdr_workspace_t *w,breeze_cable_read_fn read,void *ctx) {
  if(!w)return false;
  w->collected=w->ready=false;
  if(!read || !valid_plan(&w->plan))return false;
  float a[2],b[2];
  if(!read_bin(&w->plan,read,ctx,BR_TDR_DC1,a) || !read_bin(&w->plan,read,ctx,BR_TDR_DC2,b))return false;
  // Re(S11) is even for a real impulse response: cancel the leading f^2
  // term using two low-frequency probes. DC is estimated, never measured.
  w->dc=(4*a[0]-b[0])/3.0f;
  if(!finite_tdr(w->dc))return false;
  for(unsigned k=1;k<=BR_TDR_BINS;++k)
    if(!read_bin(&w->plan,read,ctx,k*w->plan.step_hz,w->spectrum[k-1]))return false;
  w->collected=true;
  return true;
}
bool breeze_tdr_transform(breeze_tdr_workspace_t *w,float buf[BR_TDR_FFT][2],unsigned window) {
  if(!w)return false;
  w->ready=false;
  if(!buf || !w->collected || !valid_plan(&w->plan) || window>BR_TDR_MAXIMUM || !finite_tdr(w->dc))return false;
  const unsigned beta=window==BR_TDR_NORMAL?6:window==BR_TDR_MAXIMUM?13:0;
  // Correct DC-inclusive Hermitian grid: bins [-201..201], zeros in gap.
  // Native FFT is unnormalized. Divide by the symmetric window sum so an
  // ideal unit reflection exactly on a time bin has unit peak amplitude.
  memset(buf,0,BR_TDR_FFT*sizeof *buf);
  float weight=breeze_tdr_window_weight(BR_TDR_BINS,2*BR_TDR_BINS+1,beta),sum=weight;
  buf[0][0]=weight*w->dc;
  for(unsigned k=1;k<=BR_TDR_BINS;++k) {
    const float *s=w->spectrum[k-1];
    if(!finite_tdr(s[0]) || !finite_tdr(s[1]))return false;
    weight=breeze_tdr_window_weight(BR_TDR_BINS+k,2*BR_TDR_BINS+1,beta);
    sum+=2*weight;
    buf[k][0]=buf[BR_TDR_FFT-k][0]=s[0]*weight;
    buf[k][1]=s[1]*weight;buf[BR_TDR_FFT-k][1]=-buf[k][1];
  }
  fft_inverse(buf);
  for(unsigned k=0;k<BR_TDR_SAMPLES;++k) {
    w->impulse[k]=buf[k][0]/sum;
    if(!finite_tdr(w->impulse[k]))return false;
  }
  w->ready=true;
  return true;
}
