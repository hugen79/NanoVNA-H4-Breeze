/* Standalone host tests; never built for STM32. */
#include "sim_rf.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
static void write_data(const char *path,const char *s){FILE *f=fopen(path,"w");assert(f);assert(fputs(s,f)>=0);assert(!fclose(f));}
static void near(float a,float b){assert(fabsf(a-b)<0.00001f);}
int main(void){
  char dir[]="/tmp/breeze-rf-XXXXXX";assert(mkdtemp(dir));char a[128],b[128];snprintf(a,sizeof(a),"%s/test.s1p",dir);snprintf(b,sizeof(b),"%s/test.s2p",dir);
  rf_file_t file={0};float v[4];
  write_data(a,"! RI example\n# MHz S RI R 50\n10 0.1 0.2\n12 0.3 0.4\n");assert(rf_load(&file,a));assert(file.count==2&&file.ports==1);
  rf_sample(RF_FILE,&file,11e6,0,0,v);near(v[0],.2f);near(v[1],.3f);assert(isnan(v[2]));
  rf_sample(RF_FILE,&file,9e6,0,0,v);assert(isnan(v[0]));rf_sample(RF_FILE,&file,13e6,0,0,v);assert(isnan(v[0]));
  write_data(b,"# kHz S DB R 50\n10000 -20 0 -6.020599913 90\n-40 0 -30 0\n12000 -20 0 -6.020599913 90 -40 0 -30 0\n");assert(rf_load(&file,b));assert(file.ports==2);rf_sample(RF_FILE,&file,11e6,0,0,v);near(v[0],.1f);near(v[2],0);near(v[3],.5f);
  write_data(a,"# GHz S MA R 50\n.01 .5 180\n.02 .5 180\n");assert(rf_load(&file,a));rf_sample(RF_FILE,&file,15e6,0,0,v);near(v[0],-.5f);near(v[1],0);
  write_data(b,"# Hz S RI R 75\n1 0 0 0 0 0 0 0 0\n2 0 0 0 0 0 0 0 0\n");assert(!rf_load(&file,b));assert(file.ports==1&&file.count==2);
  rf_sample(RF_ANTENNA,&file,14e6,14e6,50,v);near(v[0],0);near(v[1],0);
  rf_sample(RF_FILTER,&file,14e6,14e6,50,v);near(v[0],0);near(v[2],1);
  rf_sample(RF_OPEN,&file,14e6,14e6,50,v);near(v[0],1);
  rf_sample(RF_SHORT,&file,14e6,14e6,50,v);near(v[0],-1);
  rf_sample(RF_LOAD,&file,14e6,14e6,50,v);near(v[0],0);
  free(file.points);unlink(a);unlink(b);rmdir(dir);puts("RF / Touchstone: PASS");return 0;
}
