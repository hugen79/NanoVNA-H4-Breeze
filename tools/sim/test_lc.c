/* Reference DUT + fixture in double precision; firmware under -ffast-math. */
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <complex.h>
#include <string.h>
#include "breeze_lc.inc"
static lc_workspace w;
static double nominal,resonance,noise;
static unsigned seed;
static lc_complex split(double complex g){return (lc_complex){creal(g),cimag(g)};}
static double complex gamma50(double complex z){return (z-50)/(z+50);}
static double jitter(void){seed=1664525u*seed+1013904223u;return ((double)(seed>>8)/8388608-1)*noise;}
static bool model(uint32_t f,lc_sample *v){
  assert(f>=50000 && f<=900000000);
  double omega=2*M_PI*f,k=resonance?f/resonance:0;
  double complex z=nominal>0?1/(1e-5-I*(1-k*k)/(omega*nominal*1e-9)):
                    0.2+I*(1-k*k)/(omega*nominal*1e-12);
  double complex s=0.03+I*omega*1.2e-9,y=I*omega*0.45e-12;
  lc_pair p={split(gamma50(s+1/y)),split(gamma50(s))};
  return lc_convert(split(gamma50(s+1/(y+1/z))+jitter()+I*jitter()),&p,v);
}
static bool z_gap(uint32_t f,lc_sample *v){
  if(f<100000 || f==100000000)return false;
  v->mag2=f<1000000?1e10f:1e-6f;
  return true;
}
static bool flat(uint32_t f,lc_sample *v){(void)f;v->x=0;v->mag2=2500;return true;}
int main(void){
  lc_sample qv;
  lc_pair ideal={{1,0},{-1,0}};
  for(int sign=-1;sign<=1;sign+=2){
    assert(lc_convert(split(gamma50(.4+sign*I*40)),&ideal,&qv));
    assert(fabsf(lc_q_value(qv,sign)-1000)<.1f);
    assert(!lc_q_value(qv,-sign));
  }
  qv.r=-1;assert(!lc_q_value(qv,1));
  qv.r=.001f;assert(!lc_q_value(qv,1));
  qv.r=NAN;assert(!lc_q_value(qv,1));
  static const double values[]={6,10,20,47,100,1000,47000,100000,500000,-3,-5,-10,-47,-100,-4700,-100000,-200000,-220000};
  for(unsigned i=0;i<sizeof(values)/sizeof(*values);i++){
    nominal=values[i];assert(lc_find(&w,model));assert(!w.srf);
    assert(fabs(w.nominal/nominal-1)<.001);
  }
  assert(lc_band(999999)==0 && lc_band(1000000)==1);
  assert(lc_band(9999999)==1 && lc_band(10000000)==2);
  assert(lc_band(100000000)==2 && lc_band(100000001)==3 && lc_band(900000000)==3);
  nominal=150;assert(lc_find(&w,model));lc_q_scan(&w,model);
  assert(w.qstart+200*w.qstep<=100000000 && w.q[w.peak]);
  nominal=4700;resonance=32.6e6;assert(lc_find(&w,model));w.q_full=true;lc_q_scan(&w,model);
  assert(lc_q_hz(&w,0)==50000 && lc_q_hz(&w,200)==100000000);
  for(unsigned i=0;i<=200;i++){
    unsigned f=lc_q_hz(&w,i);
    assert(!i || f>lc_q_hz(&w,i-1));
    assert(fabs(f-50000*pow(2000.,i/200.))<1+f*1e-6);
    if(f>=w.srf)assert(!w.q[i]);
  }
  assert(w.q[w.peak] && lc_q_hz(&w,w.peak)<w.srf);
  w.q_full=false;
  w.z_plot=true;nominal=-10000;resonance=25e6;
  assert(lc_find(&w,model));lc_q_scan(&w,model);
  assert(w.peak==100 && lc_q_hz(&w,100)==w.srf && fabs(w.impedance[100]-.2)<.001);
  assert(w.q[0]>w.q[100] && w.q[200]>w.q[100]);
  for(int k=0;k<2;k++){
    w.srf=k?225000000:0;lc_q_scan(&w,model);
    assert(lc_q_hz(&w,0)==50000 && lc_q_hz(&w,200)==100000000);
    for(unsigned j=0;j<=200;j++){
      lc_sample z;assert(model(lc_q_hz(&w,j),&z));
      assert(w.q[j] && fabs(w.impedance[j]-sqrt(z.mag2))<.001);
      assert(w.impedance[w.peak]<=w.impedance[j]);
    }
  }
  lc_q_scan(&w,z_gap);
  assert(!w.q[0] && !w.q[200] && w.q[50]==161 && w.q[w.peak]==1);
  assert(w.impedance[50]>99999 && w.impedance[w.peak]<.002);
  w.z_plot=false;
  static const double examples[][2]={{47,612.3e6},{4700,32.6e6},{100000,4.52e6},{-102,225e6},{-10000,25e6},{-100000,2.1e6}};
  for(unsigned i=0;i<sizeof(examples)/sizeof(*examples);i++){
    nominal=examples[i][0];resonance=examples[i][1];
    noise=0;assert(lc_search(&w,model,LC_MAX_HZ,false));
    unsigned base_hz=w.hz;float base_value=w.nominal;
    for(seed=1,noise=0;noise<=0.0002;noise+=.0001){
      assert(lc_find(&w,model));
      assert(w.hz<=LC_MAX_HZ);
      if(!noise && resonance>LC_MAX_HZ)assert(w.hz==base_hz && w.nominal==base_value);
      printf("%g -> %g @ %u Hz SRF %u expected %.0f\n",nominal,w.nominal,w.hz,w.srf,resonance);
      assert(fabs(w.nominal/nominal-1)<.05 && fabs(w.srf/resonance-1)<.002);
    }
  }
  assert(!lc_find(&w,flat));
  lc_pair p={{1,0},{-1,0}};lc_sample v;
  assert(!lc_convert(p.open,&p,&v));
  assert(!lc_convert((lc_complex){NAN,0},&p,&v));
  p.open=p.shorted;assert(!lc_convert((lc_complex){0,0},&p,&v));
  printf("LC synthetic S11, fixture and SRF: PASS, workspace %zu B\n",sizeof w);
}
