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
static void cable_near(float actual,float expected,float rel) {
  assert(fabsf(actual-expected)<=fabsf(expected)*rel);
}
static void cable_loss_tests(breeze_response_workspace_t *w) {
  const h4_range_t range={100000,100000000};
  float v[BR_POINTS_MAX][2];
  float a=powf(10.0f,-3.0f/20.0f), b=powf(10.0f,-3.0f/10.0f);
  eq(breeze_cable_loss((float[2]){a,0},true),3.0f);
  eq(breeze_cable_loss((float[2]){b,0},false),3.0f);
  eq(breeze_cable_loss((float[2]){1,0},true),0);
  assert(breeze_cable_loss((float[2]){1.01f,0},true)<0);
  union {float f;uint32_t u;} invalid={.f=breeze_cable_loss((float[2]){0,0},true)};
  assert((invalid.u&0x7f800000u)==0x7f800000u);
  const unsigned counts[]={51,101,201,301,401};
  for(unsigned k=0;k<5;++k) {
    unsigned n=counts[k];
    breeze_response_sweep_t sw={range,n,BR_GRAPH_LOSS_S21};
    const float length=12.48f;
    for(unsigned i=0;i<n;++i) {
      double phase=-6.283185307179586*length*breeze_response_frequency(&sw,i)/(299792458.0*.66);
      v[i][0]=a*cos(phase);v[i][1]=a*sin(phase);
    }
    float result=breeze_cable_s21_length(range,n,v,66);
    cable_near(result,length,.0005f);
    assert(breeze_cable_s21_limit(range,n,66)>result);
    v[n/2][0]=v[n/2][1]=0;
    assert(!breeze_cable_s21_length(range,n,v,66));
  }
  const unsigned n=101;
  breeze_response_sweep_t sw={range,n,BR_GRAPH_LOSS_S21};
  float limit=breeze_cable_s21_limit(range,n,66);
  for(unsigned i=0;i<n;++i) {
    double phase=-6.283185307179586*(limit*.95)*breeze_response_frequency(&sw,i)/(299792458.0*.66);
    v[i][0]=cos(phase);v[i][1]=sin(phase);
  }
  assert(!breeze_cable_s21_length(range,n,v,66));
  assert(breeze_response_begin(w,range,101,BR_GRAPH_LOSS_S21));
  for(unsigned i=0;i<101;++i)w->value[0][i]=i*.05f;
  breeze_response_commit(w);assert(breeze_response_store(w,0));assert(!breeze_response_store(w,1));
  assert(breeze_response_memory_compatible(BR_GRAPH_LOSS_S21,BR_GRAPH_LOSS_S21,0));
  assert(!breeze_response_memory_compatible(BR_GRAPH_LOSS_S21,BR_GRAPH_LOSS_S11,0));
  puts("Cable Loss: one-way dB / S21 phase slope / weak signal / phase limit / memory: PASS");
}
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
static void antenna_tests(breeze_response_workspace_t *w) {
  // Two crossings: a high-resistance one and one close to 50 ohm.
  float v[][2]={{0.7f,-0.1f},{0.7f,0.1f},{0.1f,0.1f},{0.1f,-0.1f},{0.05f,-0.02f}};
  for(unsigned g=BR_GRAPH_RX;g<=BR_GRAPH_SMITH;++g) {
    assert(breeze_response_begin(w,(h4_range_t){100,500},5,g));
    breeze_response_commit(w);w->marker=2;
    breeze_response_analyze_antenna(w,v,50);
    assert(w->antenna.res.hz==350 && w->antenna.min.hz==500);
    eq(w->antenna.res.x,0);eq(w->antenna.res.r,50*.98f/.82f);
    eq(w->antenna.min.swr,(1+sqrtf(.0029f))/(1-sqrtf(.0029f)));
    assert(w->marker==2 && !w->filter.valid);
  }
  // Invalid points break adjacency; do not bridge a missing sample.
  uint32_t nan=0x7fc00000u;
  float gap[][2]={{0,-.2f},{0,0},{0,.2f}};
  memcpy(&gap[1][0],&nan,4);
  assert(breeze_response_begin(w,(h4_range_t){100,300},3,BR_GRAPH_RX));
  breeze_response_commit(w);breeze_response_analyze_antenna(w,gap,50);
  assert(!w->antenna.res.hz && w->antenna.min.hz==100);
  // Singular and non-passive S11 values cannot be MIN or RES.
  gap[0][0]=1;gap[0][1]=0;gap[1][0]=1.01f;gap[1][1]=0;gap[2][0]=0;gap[2][1]=.2f;
  breeze_response_analyze_antenna(w,gap,50);assert(!w->antenna.res.hz && w->antenna.min.hz==300);
  gap[2][0]=2;breeze_response_analyze_antenna(w,gap,50);assert(!w->antenna.res.hz && !w->antenna.min.hz);
  // Exact zero point; port reference scaling must not change SWR.
  float zero[][2]={{.1f,-.2f},{.1f,0},{.1f,.2f}};
  breeze_response_analyze_antenna(w,zero,75);assert(w->antenna.res.hz==200 && w->antenna.min.hz==200);
  eq(w->antenna.res.r,75*1.1f/.9f);eq(w->antenna.res.swr,1.1f/.9f);
  // Flat matched load: minimum exists, but no unique zero crossing.
  memset(zero,0,sizeof(zero));breeze_response_analyze_antenna(w,zero,50);
  assert(!w->antenna.res.hz && w->antenna.min.hz==100);eq(w->antenna.min.swr,1);
  assert(breeze_response_begin(w,(h4_range_t){100,300},3,BR_GRAPH_RX));
  assert(!w->antenna.res.hz && !w->antenna.min.hz);
  puts("Antenna analysis: common S11 / multiple crossings / exact zero / invalid gap / passive guard / port reference / flat load / stale result: PASS");
}
static void detail_tests(void) {
  breeze_antenna_detail_t d;
  float v[2]={.2f,.1f};
  assert(breeze_response_antenna_detail(v,50,14200000,&d));
  eq(d.r,73.076923f);eq(d.x,15.384615f);eq(d.z,hypotf(d.r,d.x));
  eq(d.swr,(1+sqrtf(.05f))/(1-sqrtf(.05f)));
  assert(!d.matched && fabsf(d.equivalent*1e9f-172.432f)<.01f);
  v[1]=-.1f;
  assert(breeze_response_antenna_detail(v,50,14200000,&d));
  eq(d.x,-15.384615f);assert(fabsf(d.equivalent*1e12f-728.526f)<.02f);
  assert(breeze_response_antenna_detail(v,75,14200000,&d));eq(d.r,109.615385f);
  v[0]=v[1]=0;assert(breeze_response_antenna_detail(v,50,14200000,&d));
  assert(d.matched && d.equivalent==0);eq(d.swr,1);eq(d.r,50);
  v[0]=1;assert(!breeze_response_antenna_detail(v,50,14200000,&d));
  v[0]=1.01f;assert(!breeze_response_antenna_detail(v,50,14200000,&d));
  uint32_t nan=0x7fc00000u;memcpy(v,&nan,4);
  assert(!breeze_response_antenna_detail(v,50,14200000,&d));
  v[0]=0;assert(!breeze_response_antenna_detail(v,0,14200000,&d));
  assert(!breeze_response_antenna_detail(v,50,0,&d));
  puts("Antenna details: passive S11 / series L and C / matched / reference Z / invalid: PASS");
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
  for(unsigned g=BR_GRAPH_RX;g<BR_GRAPH_SMITH;++g){
    assert(breeze_response_begin(w,base,4,g));
    for(unsigned i=0;i<4;++i){w->value[0][i]=g==BR_GRAPH_SWR_X?1.5f:75;w->value[1][i]=i*20.0f-40;}
    breeze_response_commit(w);
    for(unsigned c=0;c<2;++c){
      breeze_response_scale_reset(w,c);assert(breeze_response_scale_update(w,c,BR_SCALE_AUTO_BOTH));
      for(unsigned i=0;i<4;++i)assert(w->axis[c].lo<=w->value[c][i] && w->axis[c].hi>=w->value[c][i]);
    }
    assert(breeze_response_store(w,0));assert(breeze_response_memory_at(w,base.start,&v));
    eq(v,w->value[0][0]);
    breeze_response_analyze(w,BR_ANALYSIS_BPF);assert(!w->filter.valid);
  }
  assert(breeze_response_begin(w,base,4,BR_GRAPH_RX));assert(!breeze_response_memory_at(w,base.start,&v));
  puts("Antenna axes, capture, memory compatibility and filter isolation: PASS");
  cable_loss_tests(w);
  antenna_tests(w);
  detail_tests();
  int sx,sy;
  assert(breeze_smith_xy(0,0,100,100,90,&sx,&sy)&&sx==100&&sy==100);
  assert(breeze_smith_xy(-1,0,100,100,90,&sx,&sy)&&sx==10&&sy==100);
  assert(breeze_smith_xy(1,0,100,100,90,&sx,&sy)&&sx==190&&sy==100);
  assert(breeze_smith_xy(0,.5f,100,100,90,&sx,&sy)&&sx==100&&sy==55);
  assert(breeze_smith_xy(0,-.5f,100,100,90,&sx,&sy)&&sx==100&&sy==145);
  assert(!breeze_smith_xy(.9f,.9f,100,100,90,&sx,&sy));
  uint32_t smith_nan_bits=0x7fc00000u;float smith_nan;memcpy(&smith_nan,&smith_nan_bits,4);
  assert(!breeze_smith_xy(smith_nan,0,100,100,90,&sx,&sy));
  assert(breeze_response_begin(w,base,4,BR_GRAPH_SMITH));
  w->value[0][0]=.2f;w->value[1][0]=-.3f;breeze_response_commit(w);
  assert(!breeze_response_store(w,1));assert(breeze_response_store(w,0));
  assert(w->memory[0]==.2f && w->smith_memory_im[0]==-.3f);
  assert(!breeze_response_memory_at(w,base.start,&v));
  assert(!breeze_response_memory_compatible(BR_GRAPH_SMITH,BR_GRAPH_RX,0));
  puts("Smith coordinates, passive bounds, invalid samples and complex memory: PASS");
  printf("Response workspace: %zu / %zu bytes; capture, frequency mapping, memory, phase, zoom: PASS\n",sizeof(*w),sizeof(scratch));
  return 0;
}
