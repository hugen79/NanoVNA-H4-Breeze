"""Compile the production SD reader and adaptive estimator with mocked RF/FatFs.
No physical SD, hardware calibration, or internal flash is accessed."""
from pathlib import Path
import os, re, shlex, subprocess, tempfile

root = Path(__file__).resolve().parents[1]
h = (root/'nanovna.h').read_text()
storage = (root/'data_storage.c').read_text()
def part(s,a,b):
    start=s.index(a); return s[start:s.index(b,start)]
header = '#include <stdint.h>\n#include <stddef.h>\n#include <stdbool.h>\n#include <string.h>\n#include <math.h>\n#include <assert.h>\n#include <stdio.h>\n#include <stdlib.h>\n'
header += 'typedef uint32_t freq_t;\n'
for name in ['SWEEP_POINTS_MAX','CAL_TYPE_COUNT','MAX_PALETTE','PROPERTIES_MAGIC']:
    header += re.search(r'^#define '+name+r'\s+.*$',h,re.M).group()+'\n'
header += '\n'.join(re.findall(r'^#define CALSTAT_.*$',h,re.M))+'\n'
header += part(h,'#define STORED_TRACES','void set_trace_type(')
header += 'static inline uint32_t __ROR(uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));}\n'
header += part(storage,'uint32_t caldata_checksum_update(', '\nstatic uint32_t checksum(')
# Real structures and checksum, stand-ins for the hardware only.
test = r'''
#include "breeze_cable_adaptive.h"
properties_t current_props;
static properties_t files[2], snapshot;
float measured[2][SWEEP_POINTS_MAX][2];
typedef unsigned UINT;
typedef enum {FR_OK,FR_NO_FILE,FR_DISK_ERR,FR_NOT_READY} FRESULT;
#define FA_OPEN_EXISTING 0
#define FA_READ 1
static unsigned fs_obj,fs_file_obj;
#define fs_volume (&fs_obj)
#define fs_file (&fs_file_obj)
static bool mounted,present[2]={true,true},mount_error,usb,error_read,short_read,close_error;
static int active=-1;
static unsigned pos,opens,reads,bytes,points,finishes,abort_at,harmonic_threshold=300000000;
static unsigned operation_requested;
static double length=.4,vf=.66,z0=50,loss=0;
static bool shorted,matched;
static int band_for(const char *p){assert(!strcmp(p,"CABLOW.CAL")||!strcmp(p,"CABHIGH.CAL"));return !strcmp(p,"CABHIGH.CAL");}
static bool breeze_usb_storage_active(void){return usb;}
static void lcd_bulk_finish(void){assert(!mounted);}
static FRESULT f_mount(void *obj,const char *path,int now){(void)path;(void)now;assert(active<0);mounted=obj!=NULL;return obj&&mount_error?FR_NOT_READY:FR_OK;}
static FRESULT f_stat(const char *p,void *info){(void)info;assert(mounted&&active<0);return present[band_for(p)]?FR_OK:FR_NO_FILE;}
static FRESULT f_open(void *f,const char *p,int flags){(void)f;assert(mounted&&active<0&&flags==FA_READ);int b=band_for(p);if(!present[b])return FR_NO_FILE;active=b;pos=0;++opens;return FR_OK;}
static FRESULT f_close(void *f){(void)f;assert(active>=0);active=-1;return close_error?FR_DISK_ERR:FR_OK;}
static unsigned f_size(void *f){(void)f;assert(active>=0);return sizeof(properties_t);}
static FRESULT f_lseek(void *f,unsigned off){(void)f;assert(active>=0&&off<=sizeof(properties_t));pos=off;return FR_OK;}
static FRESULT f_read(void *f,void *dst,unsigned n,unsigned *got){(void)f;assert(active>=0&&pos+n<=sizeof(properties_t));++reads;bytes+=n;if(error_read)return FR_DISK_ERR;if(short_read)--n;memcpy(dst,(char *)&files[active]+pos,n);pos+=n;*got=n;return FR_OK;}
static unsigned si5351_get_harmonic_lvl(uint32_t f){return f>=harmonic_threshold;}
static bool breeze_measure_sd_s11(freq_t hz,float terms[CAL_TYPE_COUNT][2],float out[2],bool first){
    assert(active>=0&&mounted&&first==(points==0));
    // Coefficients are deliberately linear, distinct by term and band.
    for(unsigned t=0;t<3;++t)for(unsigned c=0;c<2;++c){
        double expected=active*10.0+t*2.0+c+hz*1e-8;
        assert(fabs(terms[t][c]-expected)<.00001);
    }
    ++points;if(abort_at&&points>=abort_at){operation_requested=1;return false;}
    if(matched){out[0]=out[1]=0;return true;}
    double q=-4*3.14159265358979323846*hz*length/(299792458.0*vf);
    double a=pow(10.,-loss*sqrt(hz/1e7)*length/100./10.)*(shorted?-1:1);
    double x=a*cos(q),y=a*sin(q),k=(z0-50)/(z0+50),den=(1+k*x)*(1+k*x)+k*k*y*y;
    out[0]=((k+x)*(1+k*x)+k*y*y)/den;out[1]=y*(1-k*k)/den;
    return true;
}
static void breeze_measure_sd_finish(void){++finishes;memset(measured,0,sizeof measured);}
static const char *const cable_sd_names[]={"CABLOW.CAL","CABHIGH.CAL"};
static bool cable_cal_recover(void){return true;} // transaction fault tests are separate
#include "cable_adaptive_sd.inc"
static void file_sum(unsigned b){files[b].checksum=caldata_checksum_update(0,&files[b],offsetof(properties_t,checksum));}
static void fixture(void){
    memset(files,0,sizeof files);
    for(unsigned b=0;b<2;++b){properties_t *p=&files[b];p->magic=PROPERTIES_MAGIC;
        p->_cal_frequency0=b?BR_CABLE_SD_HIGH_START:BR_CABLE_SD_START;
        p->_cal_frequency1=b?BR_CABLE_SD_STOP:BR_CABLE_SD_LOW_STOP;
        p->_cal_sweep_points=SWEEP_POINTS_MAX;p->_cal_power=current_props._power;p->_cal_load_r=50;
        p->_cal_status=CALSTAT_APPLY|CALSTAT_ED|CALSTAT_ES|CALSTAT_ER|CALSTAT_ET|CALSTAT_EX;
        for(unsigned t=0;t<CAL_TYPE_COUNT;++t)for(unsigned i=0;i<SWEEP_POINTS_MAX;++i)for(unsigned c=0;c<2;++c){
            double f=p->_cal_frequency0+(double)(p->_cal_frequency1-p->_cal_frequency0)*i/(SWEEP_POINTS_MAX-1);
            p->_cal_data[t][i][c]=b*10.0+t*2.0+c+f*1e-8;
        }
        file_sum(b);
        uint32_t check=0;const uint32_t *p32=(const uint32_t*)p;
        for(unsigned i=0;i<offsetof(properties_t,checksum)/4;++i)check=(check<<1|check>>31)+p32[i];
        assert(check==p->checksum);
    }
}
static unsigned run(bool measure_vf,float known,breeze_cable_result_t *r,uint16_t *n){
    points=opens=reads=bytes=finishes=operation_requested=0;
    unsigned s=breeze_sd_cable_search(measure_vf,known,r,n);
    assert(!mounted&&active<0);assert(!memcmp(&current_props,&snapshot,sizeof snapshot));
    assert(finishes==(s!=BR_SD_ABSENT&&!usb));
    return s;
}
int main(void){
    memset(&current_props,0xa5,sizeof current_props);current_props._power=2;snapshot=current_props;fixture();
    breeze_cable_result_t r;uint16_t n;unsigned successes=0;
    const double lengths[]={.4,.5,1,2,5,10,20,50,100,120};
    const double vfs[]={.5,.66,.695,.78,.85,.95};
    for(unsigned i=0;i<10;++i)for(unsigned j=0;j<6;++j)for(unsigned z=0;z<3;++z)for(unsigned t=0;t<2;++t){
        length=lengths[i];vf=vfs[j];z0=z==0?50:z==1?75:93;shorted=t;loss=0;
        assert(run(false,vf*100,&r,&n)==BR_SD_USED);if(r.valid!=15){fprintf(stderr,"fail L=%g VF=%g Z=%g short=%d valid=%u status=%u n=%u opens=%u\n",length,vf,z0,shorted,r.valid,r.status,n,opens);abort();}
        assert(r.termination==(shorted?BR_CABLE_TERM_SHORT:BR_CABLE_TERM_OPEN));
        assert(fabs(r.length_m/length-1)<.01);assert(n==points&&n<180);
        assert(opens<=4&&reads<48);++successes;
    }
    printf("Adaptive S11: %u lossless length/VF/Z0/OPEN/SHORT combinations, <1%% error: PASS\n",successes);
    unsigned accepted=0,rejected=0;
    for(unsigned i=0;i<10;++i)for(unsigned j=0;j<6;++j)for(unsigned z=0;z<3;++z)for(unsigned t=0;t<2;++t)for(unsigned a=0;a<2;++a){
        length=lengths[i];vf=vfs[j];z0=z==0?50:z==1?75:93;shorted=t;loss=a?20:5;
        assert(run(false,vf*100,&r,&n)==BR_SD_USED);
        if(r.valid&BR_CABLE_LENGTH){assert(fabs(r.length_m/length-1)<.01);++accepted;}
        else {assert(!r.valid);++rejected;}
    }
    printf("Adaptive lossy model: %u accepted (<1%% error), %u safely rejected\n",accepted,rejected);
    vf=.66;z0=50;shorted=false;loss=0;
    for(unsigned i=0;i<5;++i){double fq=4250000+i*125000;length=299792458.*vf/(4*fq);assert(run(false,66,&r,&n)==BR_SD_USED&&r.valid==15);assert(fabs(r.length_m/length-1)<.01);}
    length=120;assert(run(false,66,&r,&n)==BR_SD_USED&&r.valid==15&&opens==2);printf("120 m: %u RF points, %u file opens, %u bytes read\n",n,opens,bytes);
    length=.4;assert(run(false,66,&r,&n)==BR_SD_USED&&r.valid==15&&opens>=2);printf("0.4 m: %u RF points, %u file opens, %u bytes read\n",n,opens,bytes);
    assert(run(true,.4,&r,&n)==BR_SD_USED&&r.valid==15&&fabs(r.vf_percent-66)<.5);
    matched=true;assert(run(false,66,&r,&n)==BR_SD_USED&&!r.valid);matched=false;
    present[0]=present[1]=false;assert(run(false,66,&r,&n)==BR_SD_ABSENT&&!r.valid);present[0]=true;
    assert(run(false,66,&r,&n)==BR_SD_ERROR&&!r.valid);present[1]=true;
    mount_error=true;assert(run(false,66,&r,&n)==BR_SD_ABSENT);mount_error=false;
    files[0]._cal_data[4][300][1]+=1;assert(run(false,66,&r,&n)==BR_SD_ERROR&&!r.valid&&points==0);fixture();
    files[1]._cal_data[4][300][1]+=1;length=120;
    assert(!breeze_sd_cal_check());assert(run(false,66,&r,&n)==BR_SD_ERROR&&!r.valid&&points==0);fixture();
    assert(breeze_sd_cal_check());assert(!memcmp(&current_props,&snapshot,sizeof snapshot));length=.4;
    files[0]._cal_power=1;file_sum(0);assert(run(false,66,&r,&n)==BR_SD_ERROR&&!r.valid);fixture();
    files[0]._cal_status&=~CALSTAT_EX;file_sum(0);assert(run(false,66,&r,&n)==BR_SD_ERROR&&!r.valid);fixture();
    files[0]._cal_frequency0++;file_sum(0);assert(run(false,66,&r,&n)==BR_SD_ERROR&&!r.valid);fixture();
    files[0]._cal_sweep_points=201;file_sum(0);assert(run(false,66,&r,&n)==BR_SD_ERROR&&!r.valid);fixture();
    error_read=true;assert(run(false,66,&r,&n)==BR_SD_ERROR&&!r.valid);error_read=false;
    short_read=true;assert(run(false,66,&r,&n)==BR_SD_ERROR&&!r.valid);short_read=false;
    close_error=true;assert(run(false,66,&r,&n)==BR_SD_ERROR&&!r.valid);close_error=false;
    abort_at=20;assert(run(false,66,&r,&n)==BR_SD_ABORTED&&!r.valid);abort_at=0;
    harmonic_threshold=100000000;assert(run(false,66,&r,&n)==BR_SD_ERROR || r.valid==15);harmonic_threshold=300000000;
    usb=true;assert(run(false,66,&r,&n)==BR_SD_ERROR);usb=false;
    puts("SD adaptive: original checksum / block interpolation / boundary / missing, corrupt and wrong-power files / cancellation / read-only / unchanged active properties: PASS");
}
'''
with tempfile.TemporaryDirectory() as d:
    d=Path(d); (d/'test.c').write_text(header+test)
    cc=shlex.split(os.environ.get('CC','cc'))
    subprocess.run(cc+['-std=c11','-O2','-Wall','-Wextra','-ffast-math','-fno-strict-aliasing','-I'+str(root),str(d/'test.c'),str(root/'breeze_response.c'),'-lm','-o',str(d/'test')],check=True)
    subprocess.run([str(d/'test')],check=True)
