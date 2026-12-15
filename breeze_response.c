#include "breeze_response.h"
#include <string.h>
#include <math.h>

static bool valid_sweep(const breeze_response_sweep_t *s) {
  return s->range.start < s->range.stop && s->points >= 2 &&
         s->points <= BR_POINTS_MAX && s->graph < BR_GRAPH_COUNT;
}
/* The target uses -ffast-math, so do not depend on isfinite(). */
static bool finite_value(float v) {
  uint32_t bits;
  memcpy(&bits,&v,sizeof(bits));
  return (bits & UINT32_C(0x7f800000)) != UINT32_C(0x7f800000);
}
void breeze_response_open(breeze_response_workspace_t *w,h4_range_t base,
                          uint16_t points) {
  memset(w,0,sizeof(*w));
  w->base=base;
  w->zoom=1;
  w->marker=points/2;
}
bool breeze_response_begin(breeze_response_workspace_t *w,h4_range_t range,
                           uint16_t points,breeze_response_graph_t graph) {
  w->ready=false;
  w->filter.valid=0;
  w->live=(breeze_response_sweep_t){range,points,0};
  if ((unsigned)graph>=BR_GRAPH_COUNT) {w->live.points=0;return false;}
  w->live.graph=graph;
  if (!valid_sweep(&w->live)) return false;
  if (w->marker>=points) w->marker=points-1;
  return true;
}
void breeze_response_commit(breeze_response_workspace_t *w) {
  w->ready=valid_sweep(&w->live);
}
bool breeze_response_store(breeze_response_workspace_t *w,unsigned trace_id) {
  if (!w->ready || trace_id>=2 || !valid_sweep(&w->live)) return false;
  memcpy(w->memory,w->value[trace_id],w->live.points*sizeof(float));
  w->stored=w->live;
  w->stored_trace=trace_id;
  w->memory_valid=w->memory_visible=true;
  return true;
}
void breeze_response_clear(breeze_response_workspace_t *w) {
  w->memory_valid=w->memory_visible=false;
  w->stored.points=0;
}
uint32_t breeze_response_frequency(const breeze_response_sweep_t *s,unsigned i) {
  if (!valid_sweep(s) || i>=s->points) return 0;
  uint32_t steps=s->points-1,span=s->range.stop-s->range.start;
  return s->range.start+(span/steps)*i+(steps/2+(span%steps)*i)/steps;
}
/* Walk out from a peak/notch within a contiguous run of valid samples.
 * Never bridge invalid measurements or extrapolate outside the sweep. */
static bool filter_cutoff(const breeze_response_workspace_t *w, unsigned anchor,
                          int dir, bool notch, float level, uint32_t *hz) {
  int i=(int)anchor;
  for (;;) {
    int j=i+dir;
    if (j<0 || j>=w->live.points) return false;
    float a=w->value[0][i], b=w->value[0][j];
    if (!finite_value(b)) return false;
    if (notch ? b>=level : b<=level) {
      uint32_t fa=breeze_response_frequency(&w->live,i);
      uint32_t fb=breeze_response_frequency(&w->live,j);
      // Interpolate with ascending frequency, so rounding is symmetric.
      if (fa>fb) {uint32_t f=fa;fa=fb;fb=f;float v=a;a=b;b=v;}
      if (fa==fb) {*hz=fa;return true;}
      float t=(level-a)/(b-a);
      // The endpoint may be exactly on the threshold. Clamp before the
      // integer conversion, including on very wide uint32_t ranges.
      uint32_t span=fb-fa;
      float offset=t*(float)span+0.5f;
      *hz=offset<=0.0f?fa:offset>=(float)span?fb:fa+(uint32_t)offset;
      return true;
    }
    i=j;
  }
}
void breeze_response_analyze(breeze_response_workspace_t *w,unsigned analysis) {
  breeze_response_filter_t *r=&w->filter;
  *r=(breeze_response_filter_t){0};
  if (!w->ready || !valid_sweep(&w->live) || analysis==BR_ANALYSIS_OFF ||
      analysis>=BR_ANALYSIS_COUNT) return;
  int peak=-1, dip=-1;
  for (unsigned i=0;i<w->live.points;++i) {
    float v=w->value[0][i];
    if (!finite_value(v)) continue;
    if (peak<0 || v>w->value[0][peak]) peak=i;
    if (dip<0 || v<w->value[0][dip]) dip=i;
  }
  if (peak<0) return;
  float level=w->value[0][peak]-3.0f;
  if (!(level<w->value[0][peak])) return;
  bool notch=analysis==BR_ANALYSIS_BSF;
  unsigned anchor=notch?dip:peak;
  if (notch && !(w->value[0][anchor]<level)) return;
  r->level_db=level;
  if (analysis!=BR_ANALYSIS_LPF && filter_cutoff(w,anchor,-1,notch,level,&r->low_hz))
    r->valid|=BR_CUT_LOW;
  if (analysis!=BR_ANALYSIS_HPF && filter_cutoff(w,anchor,1,notch,level,&r->high_hz))
    r->valid|=BR_CUT_HIGH;
}
bool breeze_response_memory_at(const breeze_response_workspace_t *w,uint32_t f,
                               float *value) {
  const breeze_response_sweep_t *s=&w->stored;
  if (!w->memory_valid || !w->memory_visible || !valid_sweep(s) ||
      f<s->range.start || f>s->range.stop || !value) return false;
  /* A saved second trace is meaningful only on the matching vertical scale.
   * S21 LogMag always has the same scale in all three graph combinations. */
  if (w->stored_trace==1 && s->graph!=w->live.graph) return false;
  unsigned lo=0,hi=s->points-1;
  while (lo<hi) {
    unsigned mid=(lo+hi)/2;
    if (breeze_response_frequency(s,mid)<f) lo=mid+1;
    else hi=mid;
  }
  uint32_t upper=breeze_response_frequency(s,lo);
  float b=w->memory[lo];
  if (!finite_value(b)) return false;
  if (upper==f || !lo) {*value=b;return true;}
  uint32_t lower=breeze_response_frequency(s,lo-1);
  float a=w->memory[lo-1];
  if (!finite_value(a) || upper<=lower) return false;
  float t=(float)(f-lower)/(float)(upper-lower);
  if (w->stored_trace==1 && s->graph==BR_GRAPH_S21_PHASE) {
    float d=b-a;
    if (d>180.0f) d-=360.0f;
    if (d<-180.0f) d+=360.0f;
    float v=a+t*d;
    if (v>180.0f) v-=360.0f;
    if (v<-180.0f) v+=360.0f;
    *value=v;
  } else *value=(1.0f-t)*a+t*b;
  return true;
}
bool breeze_response_zoom_range(h4_range_t base,uint32_t center,unsigned zoom,
                                h4_range_t *out) {
  if (!out || base.start>=base.stop || (zoom!=1 && zoom!=2 && zoom!=4)) return false;
  uint32_t width=(base.stop-base.start)/zoom;
  if (!width) return false;
  if (center<base.start) center=base.start;
  if (center>base.stop) center=base.stop;
  uint32_t start=center-base.start>=width/2 ? center-width/2 : base.start;
  if (start>base.stop-width) start=base.stop-width;
  *out=(h4_range_t){start,start+width};
  return true;
}

/* UI display limit only: absurd finite values are not useful axis bounds.
 * Actual measured samples and marker readings are never modified. */
#define BR_AXIS_LIMIT 1000000.0f
static unsigned axis_kind(const breeze_response_workspace_t *w,unsigned c) {
  return c==0 || w->live.graph==BR_GRAPH_S21_S11 ? 0 :
         w->live.graph==BR_GRAPH_S21_PHASE ? 2 : 1;
}
static bool axis_sample(float v,unsigned kind) {
  return finite_value(v) && (kind!=1 || v>=1.0f) &&
         (kind!=2 || (v>=-180.0f && v<=180.0f));
}
static float nice_step(float v) {
  float decade=1.0f;
  if (v<=0.0f) return 1.0f;
  while (v>10.0f*decade) decade*=10.0f;
  while (v<=decade) decade*=0.1f;
  float f=v/decade;
  return decade*(f<=1.00001f?1.0f:f<=2.00001f?2.0f:f<=2.50001f?2.5f:f<=3.00001f?3.0f:f<=4.00001f?4.0f:f<=5.00001f?5.0f:f<=6.00001f?6.0f:f<=8.00001f?8.0f:10.0f);
}
void breeze_response_scale_reset(breeze_response_workspace_t *w,unsigned c) {
  if(c>=2) return;
  unsigned kind=axis_kind(w,c);
  w->axis[c]=(breeze_response_axis_t){kind==0?-60.0f:kind==1?1.0f:-180.0f,
                                    kind==0?0.0f:kind==1?5.0f:180.0f,0,false};
}
bool breeze_response_scale_update(breeze_response_workspace_t *w,unsigned c,unsigned policy) {
  if(c>=2) return false;
  unsigned kind=axis_kind(w,c);
  float dlo=kind==0?-60.0f:kind==1?1.0f:-180.0f;
  float dhi=kind==0?0.0f:kind==1?5.0f:180.0f;
  float minspan=kind==0?6.0f:kind==1?0.6f:60.0f;
  float lo=dlo,hi=dhi, mn=BR_AXIS_LIMIT,mx=-BR_AXIS_LIMIT;
  bool any=false;
  bool amin=policy==BR_SCALE_AUTO_MIN || policy==BR_SCALE_AUTO_BOTH;
  bool amax=policy==BR_SCALE_AUTO_MAX || policy==BR_SCALE_AUTO_BOTH;
  if((amin||amax) && w->ready && valid_sweep(&w->live)) for(unsigned i=0;i<w->live.points;++i) {
    float v=w->value[c][i];if(!axis_sample(v,kind)) continue;
    v=fmaxf(-BR_AXIS_LIMIT,fminf(BR_AXIS_LIMIT,v));
    mn=fminf(mn,v);mx=fmaxf(mx,v);any=true;
  }
  if(any && (amin||amax)) {
    float pad=fmaxf((mx-mn)*0.05f,minspan/12.0f);
    if(amin && amax) {
      lo=mn-pad;hi=mx+pad;
      if(hi-lo<minspan) {float mid=(hi+lo)*0.5f;lo=mid-minspan*0.5f;hi=mid+minspan*0.5f;}
      if(kind==1 && lo<1.0f) {hi+=1.0f-lo;lo=1.0f;}
      if(kind==2) {lo=fmaxf(-180.0f,lo);hi=fminf(180.0f,hi);if(hi-lo<minspan){if(lo<=-180.0f)hi=lo+minspan;else lo=hi-minspan;}}
      float step=nice_step((hi-lo)/6.0f), bottom;
      for(;;) {
        bottom=floorf(lo/step+0.00001f)*step;
        if(kind==1) bottom=fmaxf(1.0f,bottom);
        if(kind==2) bottom=fmaxf(-180.0f,bottom);
        if(bottom+6.0f*step>=hi-0.00001f) break;
        step=nice_step(step*1.1f);
      }
      lo=bottom;hi=bottom+6.0f*step;
      if(kind==2 && hi>180.0f){hi=180.0f;lo=fmaxf(-180.0f,hi-6.0f*step);}
    } else if(amax) {
      hi=lo+6.0f*nice_step(fmaxf(minspan,mx+pad-lo)/6.0f);
      if(kind==2) hi=fminf(180.0f,hi);
    } else {
      lo=hi-6.0f*nice_step(fmaxf(minspan,hi-mn+pad)/6.0f);
      if(kind==1) lo=fmaxf(1.0f,lo);
      if(kind==2) lo=fmaxf(-180.0f,lo);
    }
  }
  breeze_response_axis_t *a=&w->axis[c];
  if(a->valid && !any && (amin||amax)) return false;
  if(a->valid && any && (amin||amax)) {
    float span=a->hi-a->lo;
    // Expand immediately only if data cross an automatic edge; contract
    // after three consecutive frames with a meaningful reduction/shift.
    bool expand=(amin && mn<a->lo && lo<a->lo) || (amax && mx>a->hi && hi>a->hi);
    bool change=(amin && fabsf(lo-a->lo)>=span/6.0f) || (amax && fabsf(hi-a->hi)>=span/6.0f);
    if(!expand) {
      if(!change){a->shrink=0;return false;}
      if(++a->shrink<3) return false;
    }
  }
  bool changed=!a->valid || lo!=a->lo || hi!=a->hi;
  *a=(breeze_response_axis_t){lo,hi,0,true};return changed;
}
bool breeze_response_clip(const breeze_response_axis_t *axis,float *x0,float *a,float *x1,float *b) {
  if(!finite_value(*a)||!finite_value(*b)) return false;
  float lo=axis->lo,hi=axis->hi;
  if((*a<lo && *b<lo)||(*a>hi && *b>hi)) return false;
  if(*a>=lo && *a<=hi && *b>=lo && *b<=hi) return true;
  // Scale very large finite samples before computing intersections to
  // avoid overflow in the difference, without creating an edge plateau.
  float m=fmaxf(1.0f,fmaxf(fabsf(*a),fabsf(*b)));
  float aa=*a/m,bb=*b/m,dx=*x1-*x0,ox=*x0;
  if(*a<lo||*a>hi){float v=*a<lo?lo:hi;*x0=ox+dx*((v/m-aa)/(bb-aa));*a=v;}
  if(*b<lo||*b>hi){float v=*b<lo?lo:hi;*x1=ox+dx*((v/m-aa)/(bb-aa));*b=v;}
  return true;
}
