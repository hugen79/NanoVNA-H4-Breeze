#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
/* Match the legacy nanovna.h macro environment before the shared header. */
#define trace current_props._trace
#include "breeze_plot_memory.h"
#undef trace
static breeze_plot_memory_t scratch;
static void eq(float a,float b) {assert(fabsf(a-b)<0.001f);}
static void filter_sample(breeze_response_workspace_t *w,const float *db,unsigned n) {
  assert(breeze_response_begin(w,(h4_range_t){100,100*n},n,BR_GRAPH_S21_PHASE));
  memcpy(w->value[0],db,n*sizeof(float));
  // Deliberately unrelated second curve and stored data.
  for(unsigned i=0;i<n;++i) {w->value[1][i]=99;w->memory[i]=-99;}
  w->memory_valid=w->memory_visible=true;
  breeze_response_commit(w);
}
static void filter_tests(breeze_response_workspace_t *w) {
  const float bpf[]={-12,-4,-1,-5,-12};
  filter_sample(w,bpf,5);w->marker=1;
  breeze_response_analyze(w,BR_ANALYSIS_BPF);
  assert(w->filter.valid==3 && w->filter.low_hz==200 && w->filter.high_hz==375);
  eq(w->filter.level_db,-4);assert(w->marker==1);
  // A scale change must not change the cutoffs.
  breeze_response_scale_reset(w,0);breeze_response_scale_update(w,0,BR_SCALE_AUTO_BOTH);
  breeze_response_analyze(w,BR_ANALYSIS_BPF);assert(w->filter.low_hz==200 && w->filter.high_hz==375);
  breeze_response_analyze(w,BR_ANALYSIS_OFF);assert(!w->filter.valid);
  const float lpf[]={-1,-2,-5,-8,-10},hpf[]={-10,-8,-5,-2,-1};
  filter_sample(w,lpf,5);breeze_response_analyze(w,BR_ANALYSIS_LPF);
  assert(w->filter.valid==BR_CUT_HIGH && w->filter.high_hz==267);
  filter_sample(w,hpf,5);breeze_response_analyze(w,BR_ANALYSIS_HPF);
  assert(w->filter.valid==BR_CUT_LOW && w->filter.low_hz==333);
  const float bsf[]={-1,-3,-12,-6,-2};
  filter_sample(w,bsf,5);breeze_response_analyze(w,BR_ANALYSIS_BSF);
  eq(w->filter.level_db,-4);assert(w->filter.valid==3 && w->filter.low_hz==211 && w->filter.high_hz==450);
  const float multi_peak[]={-9,-1,-6,-2,-9};
  filter_sample(w,multi_peak,5);breeze_response_analyze(w,BR_ANALYSIS_BPF);
  assert(w->filter.valid==3 && w->filter.low_hz==163 && w->filter.high_hz==260);
  const float truncated[]={-2,-1,-2,-4,-5};
  filter_sample(w,truncated,5);breeze_response_analyze(w,BR_ANALYSIS_BPF);
  assert(w->filter.valid==BR_CUT_HIGH && w->filter.high_hz==400);
  const float flat[]={-2,-2,-2};
  filter_sample(w,flat,3);
  for(unsigned mode=BR_ANALYSIS_BPF;mode<BR_ANALYSIS_COUNT;++mode) {
    breeze_response_analyze(w,mode);assert(!w->filter.valid);
  }
  filter_sample(w,bpf,5);uint32_t nan=0x7fc00000u;
  memcpy(&w->value[0][1],&nan,4);breeze_response_analyze(w,BR_ANALYSIS_BPF);
  assert(w->filter.valid==BR_CUT_HIGH && w->filter.high_hz==375);
  for(unsigned i=0;i<5;++i)memcpy(&w->value[0][i],&nan,4);
  breeze_response_analyze(w,BR_ANALYSIS_BPF);assert(!w->filter.valid);
  filter_sample(w,bpf,5);breeze_response_analyze(w,BR_ANALYSIS_BPF);assert(w->filter.valid==3);
  assert(breeze_response_begin(w,(h4_range_t){100,501},5,BR_GRAPH_S21_SWR));
  assert(!w->filter.valid);breeze_response_analyze(w,BR_ANALYSIS_BPF);assert(!w->filter.valid);
  memcpy(w->value[0],bpf,sizeof(bpf));breeze_response_commit(w);breeze_response_analyze(w,BR_ANALYSIS_BPF);
  assert(w->filter.low_hz==200 && w->filter.high_hz==376);
  puts("Filter analysis: BPF / LPF / HPF / BSF / relative -3 dB / interpolation / truncated sweeps / invalid samples / OFF: PASS");
}
int main(void) {
  breeze_response_workspace_t *w=&scratch.response;
  assert(sizeof(scratch)==8020);
  h4_range_t base={100,503};
  breeze_response_open(w,base,401);
  assert(w->marker==200 && w->zoom==1 && !w->ready && !w->memory_valid);
  assert(!breeze_response_store(w,0));
  assert(!breeze_response_begin(w,base,402,BR_GRAPH_S21_SWR));
  breeze_response_commit(w);assert(!w->ready);
  assert(breeze_response_begin(w,base,4,BR_GRAPH_S21_SWR));
  assert(breeze_response_frequency(&w->live,0)==100);
  assert(breeze_response_frequency(&w->live,1)==234);
  assert(breeze_response_frequency(&w->live,2)==369);
  assert(breeze_response_frequency(&w->live,3)==503);
  assert(!breeze_response_store(w,0));
  for(unsigned i=0;i<4;i++){w->value[0][i]=(float)i*-10;w->value[1][i]=1+i;}
  breeze_response_commit(w);
  assert(!breeze_response_store(w,2));
  assert(breeze_response_store(w,0));
  float v;
  assert(breeze_response_memory_at(w,167,&v));eq(v,-5);
  assert(!breeze_response_memory_at(w,99,&v));
  assert(!breeze_response_memory_at(w,504,&v));
  assert(breeze_response_begin(w,(h4_range_t){150,250},21,BR_GRAPH_S21_PHASE));
  assert(breeze_response_memory_at(w,167,&v));eq(v,-5);
  assert(!breeze_response_store(w,1));
  assert(breeze_response_begin(w,(h4_range_t){100,200},2,BR_GRAPH_S21_PHASE));
  w->value[1][0]=170;w->value[1][1]=-170;
  breeze_response_commit(w);assert(breeze_response_store(w,1));
  assert(breeze_response_memory_at(w,150,&v));eq(fabsf(v),180);
  assert(breeze_response_memory_at(w,175,&v));eq(v,-175);
  w->memory_visible=false;assert(!breeze_response_memory_at(w,150,&v));
  w->memory_visible=true;
  assert(breeze_response_begin(w,base,401,BR_GRAPH_S21_S11));
  assert(!breeze_response_memory_at(w,150,&v));
  assert(breeze_response_begin(w,base,401,BR_GRAPH_S21_PHASE));
  assert(breeze_response_memory_at(w,150,&v));
  uint32_t invalid=0x7f800000u;memcpy(&w->memory[1],&invalid,4);
  assert(!breeze_response_memory_at(w,150,&v));
  assert(breeze_response_memory_at(w,100,&v));eq(v,170);
  breeze_response_clear(w);assert(!breeze_response_memory_at(w,100,&v));
  h4_range_t r;
  assert(breeze_response_zoom_range(base,300,4,&r) && r.start==250 && r.stop==350);
  assert(breeze_response_zoom_range(base,0,4,&r) && r.start==100 && r.stop==200);
  assert(breeze_response_zoom_range(base,UINT32_MAX,4,&r) && r.start==403 && r.stop==503);
  assert(breeze_response_zoom_range(base,300,1,&r) && r.start==100 && r.stop==503);
  assert(!breeze_response_zoom_range(base,300,8,&r));
  assert(breeze_next_zoom(1)==2 && breeze_next_zoom(2)==4 && breeze_next_zoom(4)==1);
  assert(breeze_response_zoom_range((h4_range_t){100,104},104,4,&r)&&r.start==103&&r.stop==104);
  // Axis policies share grid division positions but never share value bounds.
  assert(breeze_response_begin(w,base,4,BR_GRAPH_S21_SWR));
  for(unsigned i=0;i<4;i++){w->value[0][i]=-18.0f+5.0f*i;w->value[1][i]=1.1f+0.1f*i;}
  breeze_response_commit(w);
  for(unsigned policy=0;policy<BR_SCALE_COUNT;++policy) {
    breeze_response_scale_reset(w,0);assert(breeze_response_scale_update(w,0,policy));
    breeze_response_axis_t a=w->axis[0];assert(a.lo<=-18 && a.hi>=-3);
    if(policy==BR_SCALE_DEFAULT||policy==BR_SCALE_AUTO_MAX)eq(a.lo,-60);
    if(policy==BR_SCALE_DEFAULT||policy==BR_SCALE_AUTO_MIN)eq(a.hi,0);
    if(policy==BR_SCALE_AUTO_MIN||policy==BR_SCALE_AUTO_BOTH)assert(a.lo>-60);
  }
  breeze_response_scale_reset(w,1);assert(breeze_response_scale_update(w,1,BR_SCALE_AUTO_BOTH));
  assert(w->axis[1].lo>=1 && w->axis[1].lo<=1.1f && w->axis[1].hi>=1.4f);
  assert(w->axis[1].hi<3);
  w->value[1][3]=20;assert(breeze_response_scale_update(w,1,BR_SCALE_AUTO_BOTH));assert(w->axis[1].hi>=20);
  w->value[1][3]=1.4f;assert(!breeze_response_scale_update(w,1,BR_SCALE_AUTO_BOTH));
  assert(!breeze_response_scale_update(w,1,BR_SCALE_AUTO_BOTH));assert(breeze_response_scale_update(w,1,BR_SCALE_AUTO_BOTH));
  assert(w->axis[1].hi<3);
  for(unsigned i=0;i<4;++i)memcpy(&w->value[1][i],&invalid,4);
  assert(!breeze_response_scale_update(w,1,BR_SCALE_AUTO_BOTH));assert(w->axis[1].hi<3);
  assert(breeze_response_begin(w,base,4,BR_GRAPH_S21_PHASE));
  for(unsigned i=0;i<4;++i)w->value[1][i]=175;
  breeze_response_commit(w);breeze_response_scale_reset(w,1);assert(breeze_response_scale_update(w,1,BR_SCALE_AUTO_BOTH));
  assert(w->axis[1].hi<=180 && w->axis[1].hi>=175 && w->axis[1].lo>=-180 && w->axis[1].lo<w->axis[1].hi);
  breeze_response_axis_t bounds={-60,0,0,true};
  float xa=0,xb=10,ya=-70,yb=-80;
  assert(!breeze_response_clip(&bounds,&xa,&ya,&xb,&yb));
  xa=0;xb=10;ya=-100;yb=20;assert(breeze_response_clip(&bounds,&xa,&ya,&xb,&yb));
  eq(xa,10.0f/3);eq(xb,25.0f/3);eq(ya,-60);eq(yb,0);
  xa=0;xb=10;ya=20;yb=-100;assert(breeze_response_clip(&bounds,&xa,&ya,&xb,&yb));
  eq(xa,10.0f/6);eq(xb,20.0f/3);eq(ya,0);eq(yb,-60);
  puts("Y scales: independent policies / limits / hysteresis / invalid samples / segment clipping: PASS");
  filter_tests(w);
  printf("Response workspace: %zu / %zu bytes; capture, frequency mapping, memory, phase, zoom: PASS\n",sizeof(*w),sizeof(scratch));
  return 0;
}
