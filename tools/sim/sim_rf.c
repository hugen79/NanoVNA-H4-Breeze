/* Host only: synthetic RF networks and Touchstone v1 import. */
#include "sim_rf.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <errno.h>
#include <complex.h>
#define PI 3.14159265358979323846
const char *rf_name(rf_model_t model){static const char *names[]={"Antenna","Band-pass filter","Cable (open)","Open","Short","50 ohm load","Touchstone"};return names[model];}
static void pair(float *p,double complex z){p[0]=creal(z);p[1]=cimag(z);}
static double complex convert(double a,double b,int format){if(format==0)return a+I*b;double mag=format==2?pow(10,a/20):a;return mag*cexp(I*b*PI/180);}
bool rf_load(rf_file_t *file,const char *path){
  const char *ext=strrchr(path,'.');int ports=ext&&!strcasecmp(ext,".s1p")?1:ext&&!strcasecmp(ext,".s2p")?2:0;
  if(!ports){fprintf(stderr,"Expected .s1p or .s2p: %s\n",path);return false;}
  FILE *fp=fopen(path,"r");if(!fp){perror(path);return false;}
  rf_file_t temp={.ports=ports};size_t cap=0;double scale=1e9,values[9];int format=1,n=0,want=ports==1?3:9;bool ok=true;
  char line[8192];unsigned lineno=0;
  while(ok && fgets(line,sizeof(line),fp)){
    ++lineno;if(!strchr(line,'\n')&&!feof(fp)){ok=false;break;}
    char *p=strchr(line,'!');if(p)*p=0;p=line;while(isspace((unsigned char)*p))++p;
    if(!*p)continue;
    if(*p=='#'){
      char unit[16],param[16],fmt[16],r[16],extra[2];double z=50;
      if(n||temp.count){ok=false;break;}
      int fields=sscanf(p+1,"%15s %15s %15s %15s %lf %1s",unit,param,fmt,r,&z,extra);
      if((fields!=3&&fields!=5)||strcasecmp(param,"S")||(fields==5&&(strcasecmp(r,"R")||z!=50))){ok=false;break;}
      scale=!strcasecmp(unit,"Hz")?1:!strcasecmp(unit,"kHz")?1e3:!strcasecmp(unit,"MHz")?1e6:!strcasecmp(unit,"GHz")?1e9:0;
      format=!strcasecmp(fmt,"RI")?0:!strcasecmp(fmt,"MA")?1:!strcasecmp(fmt,"DB")?2:-1;
      if(!scale||format<0)ok=false;
      continue;
    }
    while(*p){while(isspace((unsigned char)*p))++p;if(!*p)break;
      char *end;errno=0;double v=strtod(p,&end);if(end==p||errno||!isfinite(v)||(*end&&!isspace((unsigned char)*end))){ok=false;break;}p=end;values[n++]=v;
      if(n==want){n=0;double f=values[0]*scale;
        if(!isfinite(f)||f<0||(temp.count&&f<=temp.points[temp.count-1].f)){ok=false;break;}
        if(temp.count==cap){if(cap>=1000000){ok=false;break;}size_t next=cap?cap*2:256;if(next>1000000)next=1000000;void *mem=realloc(temp.points,next*sizeof(*temp.points));if(!mem){ok=false;break;}temp.points=mem;cap=next;}
        rf_point_t *q=&temp.points[temp.count++];q->f=f;
        pair(q->s,convert(values[1],values[2],format));
        if(ports==2)pair(q->s+2,convert(values[3],values[4],format));else q->s[2]=q->s[3]=NAN;
        if(!isfinite(q->s[0])||!isfinite(q->s[1])||(ports==2&&(!isfinite(q->s[2])||!isfinite(q->s[3])))){ok=false;break;}
      }
    }
  }
  if(ferror(fp)||n||temp.count<2)ok=false;
  fclose(fp);if(!ok){fprintf(stderr,"Invalid/unsupported Touchstone (v1, S, 50 ohm, increasing frequencies) at %s:%u\n",path,lineno);free(temp.points);return false;}
  free(file->points);*file=temp;return true;
}
void rf_sample(rf_model_t model,const rf_file_t *file,double f,double f0,double resistance,float out[4]){
  for(int j=0;j<4;++j)out[j]=NAN;
  if(model==RF_FILE){
    if(!file->count||f<file->points[0].f||f>file->points[file->count-1].f)return;
    size_t a=0,b=file->count-1;while(b-a>1){size_t m=a+(b-a)/2;if(file->points[m].f<=f)a=m;else b=m;}
    double t=(f-file->points[a].f)/(file->points[b].f-file->points[a].f);
    for(int j=0;j<4;++j)out[j]=file->points[a].s[j]+t*(file->points[b].s[j]-file->points[a].s[j]);
    return;
  }
  double complex refl=0,trans=0;double x=f/f0-f0/f;
  switch(model){
    case RF_ANTENNA:{double complex z=resistance+I*600*x;refl=(z-50)/(z+50);break;}
    case RF_FILTER:{double complex z=I*20*x;trans=1/(1+z);refl=z/(1+z);break;}
    case RF_CABLE:{/* open load, 5 m, velocity factor .66, illustrative loss */double delay=5/(.66*299792458.0);trans=exp(-0.02*sqrt(f/1e6))*cexp(-I*2*PI*f*delay);refl=trans*trans;break;}
    case RF_OPEN:refl=1;break;
    case RF_SHORT:refl=-1;break;
    case RF_LOAD:break;
    case RF_FILE:return;
  }
  pair(out,refl);pair(out+2,trans);
}
