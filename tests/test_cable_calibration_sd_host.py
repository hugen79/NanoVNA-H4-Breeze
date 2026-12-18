"""Exercise the production three-range calibration and journal on a mock volume."""
from pathlib import Path
import os, re, shlex, subprocess, tempfile

root = Path(__file__).resolve().parents[1]
h = (root/'nanovna.h').read_text()
storage = (root/'data_storage.c').read_text()
def part(s,a,b):
    start=s.index(a); return s[start:s.index(b,start)]
header = '#include <stdint.h>\n#include <stddef.h>\n#include <stdbool.h>\n#include <string.h>\n#include <math.h>\n#include <assert.h>\n#include <stdio.h>\n#include <stdlib.h>\n'
header += 'typedef uint32_t freq_t;\n'
for name in ['SWEEP_POINTS_MAX','CAL_TYPE_COUNT','MAX_PALETTE','PROPERTIES_MAGIC','CAL_LOAD','CAL_OPEN','CAL_SHORT','CAL_THRU','CAL_ISOLN','ETERM_ED','ETERM_ES','ETERM_ER','ETERM_ET','ETERM_EX']:
    header += re.search(r'^#define '+name+r'\s+.*$',h,re.M).group()+'\n'
header += '\n'.join(re.findall(r'^#define CALSTAT_.*$',h,re.M))+'\n'
header += part(h,'#define STORED_TRACES','void set_trace_type(')
header += 'static inline uint32_t __ROR(uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));}\n'
header += part(storage,'uint32_t caldata_checksum_update(', '\nstatic uint32_t checksum(')
test=r'''
#include "breeze_cable_adaptive.h"
properties_t current_props,snapshot;
config_t config;
float measured[2][SWEEP_POINTS_MAX][2];
#define H4_UI_CCM_ZERO
static unsigned operation_requested;
typedef unsigned UINT;
typedef enum {FR_OK,FR_NO_FILE,FR_DISK_ERR,FR_EXIST,FR_NOT_READY} FRESULT;
#define FA_OPEN_EXISTING 0
#define FA_READ 1
#define FA_WRITE 2
#define FA_CREATE_NEW 4
#define fs_volume (&mounted)
#define fs_file (&active)
#define NAMES 11
static const char *names[]={"/CalibrationAdv/CABLOW.CAL","/CalibrationAdv/CABHIGH.CAL","/CalibrationAdv/CABUHF.CAL","/CalibrationAdv/CABLOW.TMP","/CalibrationAdv/CABHIGH.TMP","/CalibrationAdv/CABUHF.TMP","/CalibrationAdv/CABLOW.BAK","/CalibrationAdv/CABHIGH.BAK","/CalibrationAdv/CABUHF.BAK","/CalibrationAdv/CABPAIR.TXN","/CalibrationAdv/CABPAIR.NEW"};
static struct file {unsigned char data[sizeof(properties_t)];unsigned len;bool exists;} files[NAMES];
static bool mounted,usb;
static int active=-1,flags;
static unsigned pos,mutations,fail_at,sweeps,standard,finishes;
static bool fail_sweep,degenerate,short_write,fail_read,fail_close;
static bool fault(void){return ++mutations==fail_at;}
static unsigned index_of(const char *n){for(unsigned i=0;i<NAMES;++i)if(!strcmp(n,names[i]))return i;abort();}
static bool breeze_usb_storage_active(void){return usb;}
static void lcd_bulk_finish(void){assert(!mounted);}
static FRESULT f_mount(void *obj,const char *path,int now){(void)path;(void)now;assert(active<0);mounted=obj!=NULL;return FR_OK;}
static FRESULT f_mkdir(const char *p){assert(mounted&&!strcmp(p,"/CalibrationAdv"));return FR_EXIST;}
static FRESULT f_stat(const char *n,void *inf){(void)inf;assert(mounted&&active<0);return files[index_of(n)].exists?FR_OK:FR_NO_FILE;}
static FRESULT f_unlink(const char *n){assert(mounted&&active<0);unsigned i=index_of(n);if(!files[i].exists)return FR_NO_FILE;if(fault())return FR_DISK_ERR;files[i].exists=false;return FR_OK;}
static FRESULT f_rename(const char *n,const char *to){assert(mounted&&active<0);unsigned i=index_of(n),j=index_of(to);if(!files[i].exists)return FR_NO_FILE;if(files[j].exists)return FR_EXIST;if(fault())return FR_DISK_ERR;files[j]=files[i];files[i].exists=false;return FR_OK;}
static FRESULT f_open(void *f,const char *n,int mode){(void)f;assert(mounted&&active<0);unsigned i=index_of(n);if(mode&FA_CREATE_NEW){if(files[i].exists)return FR_EXIST;if(fault())return FR_DISK_ERR;memset(&files[i],0,sizeof files[i]);files[i].exists=true;}else if(!files[i].exists)return FR_NO_FILE;active=i;flags=mode;pos=0;return FR_OK;}
static FRESULT f_close(void *f){(void)f;assert(active>=0);active=-1;return fail_close?FR_DISK_ERR:FR_OK;}
static unsigned f_size(void *f){(void)f;assert(active>=0);return files[active].len;}
static FRESULT f_lseek(void *f,unsigned off){(void)f;assert(active>=0&&off<=sizeof(properties_t));if(off>files[active].len){assert(flags&FA_WRITE);files[active].len=off;}pos=off;return FR_OK;}
static FRESULT f_read(void *f,void *dst,unsigned n,unsigned *got){(void)f;assert(active>=0&&(flags&FA_READ));if(fail_read)return FR_DISK_ERR;if(n>files[active].len-pos)n=files[active].len-pos;memcpy(dst,files[active].data+pos,n);pos+=n;*got=n;return FR_OK;}
static FRESULT f_write(void *f,const void *src,unsigned n,unsigned *got){(void)f;assert(active>=0&&(flags&FA_WRITE)&&pos+n<=sizeof(properties_t));if(fault())return FR_DISK_ERR;if(short_write&&n)--n;memcpy(files[active].data+pos,src,n);pos+=n;if(pos>files[active].len)files[active].len=pos;*got=n;return FR_OK;}
static unsigned si5351_get_harmonic_lvl(uint32_t f){(void)f;return 0;}
static bool breeze_measure_sd_s11(freq_t hz,float terms[CAL_TYPE_COUNT][2],float out[2],bool first){(void)hz;(void)terms;(void)out;(void)first;return false;}
static void breeze_measure_sd_finish(void){++finishes;memset(measured,0,sizeof measured);}
// Deliberately nonideal complex standards, varying with band and point.
static void raw(unsigned term,unsigned b,unsigned i,float out[2]){
  float x=(float)i*.0001f+b*.01f;
  static const float r[]={.02f,.86f,-.79f,.76f,.001f};
  static const float im[]={.01f,.09f,-.05f,.12f,-.002f};
  out[0]=r[term]+x;out[1]=im[term]+x*.3f;
  if(degenerate&&term==CAL_SHORT){out[0]=r[CAL_OPEN]+x;out[1]=im[CAL_OPEN]+x*.3f;}
}
static bool breeze_measure_sd_standard(freq_t start,freq_t stop,unsigned channel){
  assert(!mounted&&active<0);unsigned b=start==BR_CABLE_SD_START?0:start==BR_CABLE_SD_HIGH_START?1:2;
  assert(start==cable_cal_start(b)&&stop==cable_cal_stop(b));
  assert(channel==(standard==CAL_THRU||standard==CAL_ISOLN));++sweeps;
  if(fail_sweep)return false;
  for(unsigned i=0;i<SWEEP_POINTS_MAX;++i)raw(standard,b,i,measured[channel][i]);
  return true;
}
#include "cable_cal_transaction.inc"
#include "cable_adaptive_sd.inc"
#include "cable_calibration_sd.inc"
#define SWEEP_ONCE 2
#define BUTTON_ICON_CHECK 1
#define UI_FUNCTION_CALLBACK(name) void name(uint16_t data)
#define UI_FUNCTION_ADV_CALLBACK(name) void name(uint16_t data,button_t *b)
static unsigned cable_sd_header,sweep_mode,selection,last_button,menu_level,errors;
typedef struct {int icon;} button_t;
enum {MT_CALLBACK,MT_ADV_CALLBACK,MT_NEXT};
typedef struct {unsigned type,data;const char *label;const void *reference;} menuitem_t;
static const menuitem_t *opened;
static void menu_push_submenu(const menuitem_t *m){assert(!menu_level);opened=m;++menu_level;}
static void menu_move_back(bool draw){(void)draw;assert(menu_level==1);--menu_level;opened=NULL;}
static void ui_message_box(const char *h,const char *t,unsigned delay){assert(h&&t&&delay);++errors;}
#include "cable_calibration_menu.inc"
static void check_idle(void){assert(!mounted&&active<0);assert(!memcmp(&current_props,&snapshot,sizeof snapshot));assert(config._bandwidth==99);}
static void collect_all(void){for(standard=0;standard<CAL_TYPE_COUNT;++standard)assert(cable_cal_collect(standard));}
static void expect_set(void){
  for(unsigned b=0;b<BR_CABLE_SD_BANDS;++b){properties_t p;assert(files[b].exists&&files[b].len==sizeof p);memcpy(&p,files[b].data,sizeof p);
    assert(p.magic==PROPERTIES_MAGIC&&p._cal_frequency0==cable_cal_start(b)&&p._cal_frequency1==cable_cal_stop(b));
    assert(p._cal_sweep_points==SWEEP_POINTS_MAX&&p._cal_power==current_props._power&&p._cal_load_r==50);
    assert(p.checksum==caldata_checksum_update(0,&p,offsetof(properties_t,checksum)));
    assert(p._cal_status==(CALSTAT_APPLY|CALSTAT_ED|CALSTAT_ES|CALSTAT_ER|CALSTAT_ET|CALSTAT_EX));
    for(unsigned i=0;i<SWEEP_POINTS_MAX;++i){
      // Independent complex reference: Es=(O+S-2Ed)/(O-S), Er=-(1+Es)(S-Ed), Et=1/(T-Ex).
      float a[5][2];for(unsigned t=0;t<5;++t)raw(t,b,i,a[t]);
      double complex ed=a[0][0]+I*a[0][1],o=a[1][0]+I*a[1][1],s=a[2][0]+I*a[2][1],t=a[3][0]+I*a[3][1],ex=a[4][0]+I*a[4][1];
      double complex es=(o+s-2*ed)/(o-s),er=-(1+es)*(s-ed),et=1/(t-ex),want[]={ed,es,er,et,ex};
      for(unsigned k=0;k<5;++k){assert(fabs(p._cal_data[k][i][0]-creal(want[k]))<2e-6);assert(fabs(p._cal_data[k][i][1]-cimag(want[k]))<2e-6);}
    }
  }check_idle();
}
int main(void){
  memset(&current_props,0xa5,sizeof current_props);current_props._power=2;snapshot=current_props;config._bandwidth=99;
  assert(cable_cal_begin());assert(!cable_cal_done());collect_all();assert(sweeps==15);operation_requested=1;assert(cable_cal_done());operation_requested=0;expect_set();assert(!files[3].exists&&!files[4].exists&&!files[5].exists&&!files[9].exists);assert(breeze_sd_cal_check());
  struct file old[3]={files[0],files[1],files[2]};
  assert(cable_cal_begin());standard=CAL_OPEN;assert(cable_cal_collect(standard));assert(cable_cal_discard());assert(!files[3].exists&&!files[4].exists&&!files[5].exists);assert(!memcmp(old,files,sizeof old));check_idle();
  assert(cable_cal_begin());standard=CAL_SHORT;fail_sweep=true;assert(!cable_cal_collect(standard)&&!cable_cal_session.mask);fail_sweep=false;assert(cable_cal_discard());
  assert(cable_cal_begin());standard=CAL_LOAD;short_write=true;assert(!cable_cal_collect(standard)&&!cable_cal_session.mask);short_write=false;assert(cable_cal_discard());
  assert(cable_cal_begin());standard=CAL_LOAD;fail_close=true;assert(!cable_cal_collect(standard)&&!cable_cal_session.mask);fail_close=false;assert(cable_cal_discard());
  assert(cable_cal_begin());config._bandwidth=100;assert(!cable_cal_collect(CAL_LOAD)&&!cable_cal_done());config._bandwidth=99;assert(cable_cal_discard());
  assert(cable_cal_begin());collect_all();fail_read=true;assert(!cable_cal_done());fail_read=false;assert(!memcmp(old,files,sizeof old));
  assert(cable_cal_begin());usb=true;assert(!cable_cal_collect(CAL_LOAD));usb=false;assert(cable_cal_discard());
  assert(cable_cal_begin());standard=CAL_LOAD;assert(cable_cal_collect(standard));assert(cable_cal_begin()&&!cable_cal_session.mask);assert(cable_cal_discard());
  assert(cable_cal_begin());degenerate=true;collect_all();assert(!cable_cal_done());degenerate=false;assert(!memcmp(old,files,sizeof old));check_idle();
  assert(cable_cal_begin());collect_all();assert(cable_cal_mount());assert(cable_cal_finalize(0)&&cable_cal_finalize(1)&&cable_cal_finalize(2));assert(cable_cal_verify_set(cable_tmp_names));
  struct file pre[NAMES];memcpy(pre,files,sizeof pre);
  // Distinguish the new generation without changing the existing format.
  for(unsigned b=0;b<BR_CABLE_SD_BANDS;++b){properties_t p;memcpy(&p,pre[3+b].data,sizeof p);p._reserved1[0]=1234+b;p.checksum=caldata_checksum_update(0,&p,offsetof(properties_t,checksum));memcpy(pre[3+b].data,&p,sizeof p);}
  for(unsigned fail=1;fail<=15;++fail){memcpy(files,pre,sizeof files);mutations=0;fail_at=fail;
    bool ok=cable_cal_begin_commit();if(ok)ok=cable_cal_commit_verified();fail_at=0;
    assert(cable_cal_recover());
    if(ok){for(unsigned b=0;b<3;++b)assert(!memcmp(&files[b],&pre[3+b],sizeof files[b]));}
    else{assert(!memcmp(old,files,sizeof old));}
    assert(!files[9].exists);
  }
  // Simulated interruption after each individual rename: recover previous pair.
  for(unsigned fail=4;fail<=9;++fail){memcpy(files,pre,sizeof files);mutations=0;fail_at=fail;assert(!cable_cal_begin_commit());fail_at=0;assert(cable_cal_recover());assert(!memcmp(old,files,sizeof old));}
  // Interrupted rollback itself must remain recoverable.
  for(unsigned fail=1;fail<=10;++fail){memcpy(files,pre,sizeof files);mutations=0;assert(cable_cal_begin_commit());mutations=0;fail_at=fail;(void)cable_cal_recover();fail_at=0;assert(cable_cal_recover());assert(!memcmp(old,files,sizeof old));}
  // No previous files: interruption must not leave a half-installed pair.
  memcpy(files,pre,sizeof files);files[0].exists=files[1].exists=files[2].exists=false;mutations=0;fail_at=5;assert(!cable_cal_begin_commit());fail_at=0;assert(cable_cal_recover());assert(!files[0].exists&&!files[1].exists&&!files[2].exists);
  // Upgrade from the actual two-file Alpha 5 layout. Old LOW/HIGH survive
  // every failed commit, and a new UHF is never left behind on rollback.
  for(unsigned fail=1;fail<=13;++fail){memcpy(files,pre,sizeof files);files[2].exists=false;
    mutations=0;fail_at=fail;bool ok=cable_cal_begin_commit();if(ok)ok=cable_cal_commit_verified();fail_at=0;
    assert(cable_cal_recover());
    if(ok){for(unsigned b=0;b<3;++b)assert(!memcmp(&files[b],&pre[3+b],sizeof files[b]));}
    else{assert(!memcmp(old,files,2*sizeof files[0]));assert(!files[2].exists);}
  }
  // UHF is optional for existing cable tools, including a corrupt file.
  memcpy(files,pre,sizeof files);files[2].exists=false;cable_cal_unmount();assert(breeze_sd_cal_check());
  files[2].exists=true;files[2].data[1000]^=1;assert(breeze_sd_cal_check());check_idle();
  assert(cable_cal_mount());
  cable_cal_unmount();check_idle();
  // Drive the real menu callbacks against the same production backend.
  cable_cal_open_cb(0);assert(menu_level==1 && opened==menu_cable_calibration && !cable_cal_progress());
  assert(cable_cal_menu_disabled(&menu_cable_calibration[5]));cable_cal_done_cb(0);assert(menu_level==1);
  for(unsigned i=0;i<5;++i){standard=menu_cable_calibration[i].data;button_t b={0};cable_cal_step_acb(standard,&b);assert(!b.icon);cable_cal_step_acb(standard,NULL);cable_cal_step_acb(standard,&b);assert(b.icon==BUTTON_ICON_CHECK);}
  assert(selection==5&&!cable_cal_menu_disabled(&menu_cable_calibration[5]));cable_cal_done_cb(0);assert(!menu_level&&cable_sd_header==1);expect_set();
  memcpy(old,files,sizeof old);cable_cal_open_cb(0);standard=CAL_OPEN;cable_cal_step_acb(standard,NULL);cable_cal_back_cb(0);assert(!menu_level&&cable_sd_header==2&&!files[3].exists&&!files[4].exists&&!files[5].exists&&!memcmp(old,files,sizeof old));
  cable_cal_open_cb(0);standard=CAL_LOAD;fail_sweep=true;cable_cal_step_acb(standard,NULL);fail_sweep=false;assert(!menu_level&&errors==1&&!memcmp(old,files,sizeof old));
  cable_cal_open_cb(0);cable_cal_menu_abandon();assert(!cable_cal_progress()&&!files[3].exists&&!files[4].exists&&!files[5].exists);menu_move_back(false);
  usb=true;cable_cal_open_cb(0);usb=false;assert(!menu_level&&errors==2);check_idle();
  puts("Independent SOLT UI callbacks: disabled Done / checks / commit / Back / error / abandon: PASS");
  puts("Triple SOLT: 15 raw sweeps, all 401 points/5 terms against independent complex reference; original properties, checksum, cancellation, short-write, degenerate standards, journal fault recovery: PASS");
}
'''
# Compile the actual raw-sweep wrapper as well, with only acquisition/grid mocked.
# This validates the production wrapper's state restoration independently of the
# file workflow test; ADC/DSP and the hardware sweep are not simulated here.
wrapper = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t freq_t;
#define SWEEP_POINTS_MAX 401
#define SWEEP_CH0_MEASURE 1
#define SWEEP_CH1_MEASURE 2
#define BANDWIDTH_100 79
#define RESET_SWEEP (++resets)
static struct {uint16_t _bandwidth;} config;
static uint16_t sweep_points=101;
static freq_t a=123456,b=789012;
static unsigned resets,expected_channel;
static bool result;
static void calculate_gamma(float *x){(void)x;}
static void old_sample_func(float *x){(void)x;}
static void (*sample_func)(float *)=old_sample_func;
static freq_t getFrequency(uint16_t i){return i?b:a;}
static void set_frequencies(freq_t start,freq_t stop,uint16_t points){assert(points==sweep_points);a=start;b=stop;}
static bool sweep(bool abortable,uint16_t mask){assert(!abortable && mask==(expected_channel?2:1));assert(a==50000&&b==5000000);assert(sweep_points==401&&config._bandwidth>=79&&sample_func==calculate_gamma);return result;}
'''
wrapper += part((root/'main.c').read_text(),'bool breeze_measure_sd_standard(', 'void breeze_measure_sd_finish(')
wrapper += r'''
int main(void){
  for(unsigned i=0;i<2;++i){config._bandwidth=i?511:0;expected_channel=i;result=i;
    assert(breeze_measure_sd_standard(50000,5000000,i)==result);
    assert(config._bandwidth==(i?511:0)&&a==123456&&b==789012&&sweep_points==101&&sample_func==old_sample_func);
  }
  assert(resets==2&&!breeze_measure_sd_standard(1,2,2));
  puts("Production raw sweep wrapper: native channel/mask, 9-bit bandwidth, sample function, grid and point restoration on success/failure: PASS");
}
'''
with tempfile.TemporaryDirectory() as d:
    d=Path(d); (d/'test.c').write_text(header+'\n#include <complex.h>\n'+test)
    cc=shlex.split(os.environ.get('CC','cc'))
    subprocess.run(cc+['-std=gnu11','-O2','-Wall','-Wextra','-Wno-unused-function','-ffast-math','-fno-strict-aliasing','-I'+str(root),str(d/'test.c'),str(root/'breeze_response.c'),'-lm','-o',str(d/'test')],check=True)
    subprocess.run([str(d/'test')],check=True)
    (d/'wrapper.c').write_text(wrapper)
    subprocess.run(cc+['-std=c11','-O2','-Wall','-Wextra',str(d/'wrapper.c'),'-o',str(d/'wrapper')],check=True)
    subprocess.run([str(d/'wrapper')],check=True)
