"""Compile the actual new UI adapter with mock native APIs; no LCD or DSP emulation."""
from pathlib import Path
import subprocess, tempfile, os, shlex
root=Path(__file__).resolve().parents[1]
s=(root/'ui.c').read_text()
h=(root/'nanovna.h').read_text()
def part(t,a,b):
 i=t.index(a); return t[i:t.index(b,i)]
head=r'''
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "modes.h"
#define H4_UI_CCM_ZERO
#define H4_UI_CCM_INIT
#define TRACES_MAX 4
#define MARKERS_MAX 8
#define FREQUENCY_MIN 600u
#define FREQUENCY_MAX 2000000000u
#define CALSTAT_APPLY (1<<8)
#define MARKER_INVALID -1
#define LM_MARKER 0
#define SWEEP_ONCE 2
#define ST_START 0
#define ST_STOP 1
#define REDRAW_ALL 1
#define REDRAW_PLOT 2
#define REDRAW_MARKER 4
#define REDRAW_BACKUP 8
#define DOMAIN_MODE 1
#define DOMAIN_TIME 1
#define TD_FUNC 6
#define TD_WINDOW 24
#define TD_MARKER_TRACK 128
#define TD_MARKER_DELTA 256
#define TD_FUNC_BANDPASS 0
#define TD_WINDOW_NORMAL 0
#define MS_LOG 1
#define MS_RX 3
#define MEASURE_FILTER 4
#define MEASURE_S11_CABLE 5
#define MEASURE_S11_RESONANCE 6
#define UI_FUNCTION_CALLBACK(n) void n(uint16_t data)
typedef uint32_t freq_t;
typedef int menuitem_t;
static const menuitem_t menu_swr[]={7},menu_mode_actions[]={1},menu_mode_cable_actions[]={2},menu_mode_tdr_actions[]={3},menu_mode_confirm[]={4},menu_advanced[]={5};
const menuitem_t menu_top[]={6};
static int menu_current_level;
static const menuitem_t *menu_now=menu_top;
static void menu_set_submenu(const menuitem_t *m){menu_now=m;}
static void menu_push_submenu(const menuitem_t *m){menu_now=m;++menu_current_level;}
static struct {unsigned _bandwidth;} config={79};
static struct {uint8_t _measure;} current_props;
static freq_t start=100000,stop=900000000,cal_frequency0=100000,cal_frequency1=900000000;
static uint16_t cal_status=CALSTAT_APPLY,sweep_points=401,props_mode;
static uint8_t velocity_factor=66,sweep_mode;
static int8_t current_trace=0,active_marker=0,previous_marker=-1;
static struct {uint8_t enabled,type,channel,smith_format;float scale,refpos;} trace[4];
static struct {uint32_t frequency;uint16_t index;uint8_t enabled;} markers[8];
static bool band_applied,band_last_manual=true;
static h4_range_t band_last;
static unsigned band_last_expansion=30,band_count;
static uint32_t band_last_mask;
static const h4_band_t *band_table;
static bool band_matches_plot(void){return band_applied&&band_last.start==start&&band_last.stop==stop;}
static freq_t get_sweep_frequency(int t){return t==ST_START?start:stop;}
static void set_sweep_range(freq_t a,freq_t b){assert(a<b);start=a;stop=b;}
static void set_sweep_points(uint16_t n){assert(n>=21&&n<=401);sweep_points=n;}
static void set_bandwidth(uint16_t b){config._bandwidth=b;}
static void set_trace_type(int i,int t,int c){trace[i].type=t;trace[i].channel=c;}
static void set_trace_scale(int i,float v){trace[i].scale=v;}
static void set_trace_refpos(int i,float v){trace[i].refpos=v;}
static void set_trace_enable(int i,bool v){trace[i].enabled=v;current_trace=v?i:-1;}
static void set_active_trace(int i){current_trace=i;}
static void set_marker_index(int i,unsigned v){assert(v<sweep_points);markers[i].index=v;markers[i].frequency=start+(uint64_t)(stop-start)*v/(sweep_points-1);}
static void plot_set_measure_mode(uint8_t m){current_props._measure=m;}
static void select_lever_mode(int m){(void)m;}
static void request_to_redraw(unsigned f){(void)f;}
'''
enums=part(h,'enum trace_type {','// Mask for define rectangular plot')
head+=enums+'\nstatic const struct {float scale_unit,refpos;} trace_info_list[30]={[TRC_LOGMAG]={10,7},[TRC_SWR]={0.25,0},[TRC_PHASE]={90,4},[TRC_LINEAR]={0.125,0},[TRC_SMITH]={1,0},[TRC_R]={100,0},[TRC_X]={100,4},[TRC_Ls]={1e-8,4},[TRC_Cs]={1e-8,4},[TRC_Q]={10,0}};\n'
# Exclude menu definitions (the test provides stand-ins), but compile the actual callbacks.
adapter=part(s,'static H4_UI_CCM_INIT h4_mode_id mode_active','static const menuitem_t menu_mode_confirm[]={')
adapter=adapter.replace('static const menuitem_t menu_swr[], menu_mode_actions[], menu_mode_cable_actions[], menu_mode_tdr_actions[], menu_mode_confirm[], menu_advanced[];','')
# Fake a small FAT volume, while running the production SD adapter and codec.
head+=r'''
#include "mode_store.h"
#define SWEEP_POINTS_MIN 21
#define SWEEP_POINTS_MAX 401
#define MAX_TRACE_TYPE 30
#define MS_END 13
#define MEASURE_END 8
#define FA_OPEN_EXISTING 0
#define FA_READ 1
#define FA_WRITE 2
#define FA_CREATE_ALWAYS 4
typedef enum {FR_OK,FR_DISK_ERR,FR_NO_FILE,FR_NO_PATH,FR_INVALID_OBJECT,FR_EXIST} FRESULT;
typedef unsigned UINT;
typedef struct {int dummy;} FATFS;
typedef struct {int dummy;} FIL;
static FATFS fat; static FIL fil;
#define fs_volume (&fat)
#define fs_file (&fil)
static uint16_t spi_buffer[2048];
static struct {char data[8192]; unsigned len; bool present;} files[3];
static const char *names[]={"modes.ini","modes.bak","modes.new"};
static int opened=-1; static unsigned fp,write_count;
static bool card=true,fail_write,fail_promote,mounted;
static int fi(const char *n){for(int i=0;i<3;i++)if(!strcmp(n,names[i]))return i;assert(0);return -1;}
static void lcd_bulk_finish(void){}
static FRESULT f_mount(FATFS *f,const char *path,int opt){(void)path;(void)opt;assert(opened==-1);mounted=f&&card;return !f||card?FR_OK:FR_DISK_ERR;}
static FRESULT f_open(FIL *f,const char*n,int mode){(void)f;assert(mounted&&opened==-1);int i=fi(n);if(mode&FA_CREATE_ALWAYS){files[i].len=0;files[i].present=true;}else if(!files[i].present)return FR_NO_FILE;opened=i;fp=0;return FR_OK;}
static FRESULT f_close(FIL*f){(void)f;assert(opened>=0);opened=-1;return FR_OK;}
static FRESULT f_read(FIL*f,void*b,UINT n,UINT*out){(void)f;assert(opened>=0);unsigned left=files[opened].len-fp;if(n>left)n=left;memcpy(b,files[opened].data+fp,n);fp+=n;*out=n;return FR_OK;}
static FRESULT f_write(FIL*f,const void*b,UINT n,UINT*out){(void)f;assert(opened>=0);++write_count;if(fail_write){*out=0;return FR_DISK_ERR;}assert(fp+n<=sizeof(files[0].data));memcpy(files[opened].data+fp,b,n);fp+=n;files[opened].len=fp;*out=n;return FR_OK;}
static FRESULT f_unlink(const char*n){assert(opened==-1);int i=fi(n);if(!files[i].present)return FR_NO_FILE;files[i].present=false;return FR_OK;}
static FRESULT f_rename(const char*a,const char*b){assert(opened==-1);int i=fi(a),j=fi(b);if(fail_promote&&i==2&&j==0)return FR_DISK_ERR;if(!files[i].present)return FR_NO_FILE;if(files[j].present)return FR_EXIST;files[j]=files[i];files[i].present=false;return FR_OK;}
'''
storage=part(s,'// Storage is used only in the sweep/UI thread','static UI_FUNCTION_ADV_CALLBACK(menu_mode_disk_acb)')
geom=part(s,'typedef struct {int x,y,w,h;} grid_rect_t;','static bool launcher_active(')
geom+='\nstatic bool menu_is_launcher(void){return menu_now==menu_top;}\n'+part(s,'static int grid_hit_test(int x, int y) {','// UI 0.2: adaptive')
head+='\n#define GRID_X 7\n#define GRID_Y 42\n#define GRID_DX 157\n#define GRID_DY 91\n#define GRID_W 152\n#define GRID_H 85\n#define GRID_COUNT 9\n'
main=r'''
static void storage_check(void){
 // Reset profiles; create a known live SWR configuration.
 for(unsigned i=0;i<H4_MODE_COUNT;++i){memset(h4_mode_range_for(i),0,sizeof(h4_mode_range));memset(h4_mode_view_for(i),0,sizeof(h4_mode_view));}
 mode_active=H4_MODE_NONE;cal_status=0;band_applied=false;
 menu_mode_open_cb(H4_MODE_SWR);assert(mode_active==H4_MODE_SWR);
 set_sweep_range(7000000,7200000);band_applied=false;
 h4_swr_settings[0]=3; h4_swr_settings[1]=2;
 mode_disk_save(true);assert(files[0].present&&!files[1].present&&!files[2].present&&mode_disk_known);
 unsigned w=write_count;mode_disk_save(false);assert(write_count==w);
 set_sweep_range(14000000,14350000);mode_disk_save(false);
 assert(files[0].present&&files[1].present&&!files[2].present&&write_count>w);
 // Re-open with a narrow incompatible calibration: preserve correction and plot.
 set_sweep_range(3500000,3800000);cal_frequency0=start;cal_frequency1=stop;cal_status=CALSTAT_APPLY;
 mode_disk_load();assert(mode_active==H4_MODE_NONE&&start==3500000&&(cal_status&CALSTAT_APPLY));
 assert(!strcmp(mode_disk_status,"Cal range differs"));
 cal_status=0;h4_swr_settings[0]=h4_swr_settings[1]=0;
 mode_disk_load();assert(mode_active==H4_MODE_SWR&&start==14000000);
 assert(h4_swr_settings[0]==3&&h4_swr_settings[1]==2);
 // Failed write must leave the previous primary untouched.
 fail_write=true;set_sweep_range(1800000,2000000);mode_disk_save(false);fail_write=false;
 assert(files[0].present&&files[1].present);mode_disk_load();assert(start==14000000);
 // Corrupt primary; load the previous verified backup and restore it on save.
 files[0].data[0]='!';mode_disk_load();assert(start==7000000&&!strcmp(mode_disk_status,"Backup loaded"));
 mode_disk_save(true);assert(files[0].present&&files[1].present);
 // Failed final promotion simulates interruption after rotation; backup survives.
 fail_promote=true;set_sweep_range(10000000,10150000);mode_disk_save(false);fail_promote=false;
 assert(!files[0].present&&files[1].present&&files[2].present);mode_disk_load();assert(start==7000000);
 card=false;mode_disk_load();assert(!mode_disk_auto&&!strcmp(mode_disk_status,"No microSD"));
 w=write_count;mode_disk_save(false);assert(w==write_count);card=true;
 puts("Profile SD adapter: autosave, no redundant write, backup, failed write/rename, no card, calibration guard OK.");
}
static void geometry_check(bool launcher){
 menu_now=launcher?menu_top:menu_advanced;
 for(int i=0;i<9;++i){
  grid_rect_t a=grid_rect(i,launcher);
  assert(a.x>=0&&a.y>=36&&a.x+a.w<=480&&a.y+a.h<=320);
  assert(grid_hit_test(a.x,a.y)==i&&grid_hit_test(a.x+a.w-1,a.y+a.h-1)==i);
  for(int j=0;j<i;++j){grid_rect_t b=grid_rect(j,launcher);assert(a.x>=b.x+b.w||b.x>=a.x+a.w||a.y>=b.y+b.h||b.y>=a.y+a.h);}
 }
 assert(grid_hit_test(425,18)==-1&&grid_hit_test(240,15)==-1);
}
int main(void){
 band_table=h4_default_bands;band_count=h4_default_band_count;
 assert(h4_mode_range_for(H4_MODE_NONE)==NULL);
 assert(h4_mode_range_for(H4_MODE_SWR)==h4_mode_range_for(H4_MODE_BODE));
 assert(h4_mode_range_for(H4_MODE_RX)==h4_mode_range_for(H4_MODE_SMITH));
 assert(h4_mode_range_for(H4_MODE_RESPONSE)!=h4_mode_range_for(H4_MODE_SWR));
 assert(h4_mode_view_for(H4_MODE_SWR)!=h4_mode_view_for(H4_MODE_BODE));
 geometry_check(true);geometry_check(false);
 menu_launcher_open_cb(0);assert(menu_now==menu_top&&menu_current_level==0);
 menu_advanced_open_cb(0);assert(menu_now==menu_advanced&&menu_current_level==0);
 menu_launcher_open_cb(0);
 menu_mode_open_cb(H4_MODE_RESPONSE);
 assert(mode_active==H4_MODE_RESPONSE&&menu_now==menu_mode_actions&&menu_current_level==1&&sweep_mode==SWEEP_ONCE);
 assert(start==9800000&&stop==18655000&&band_last_expansion==30);
 assert(trace[0].channel==1&&trace[0].type==TRC_LOGMAG&&trace[1].enabled&&trace[1].channel==0);
 assert(current_props._measure==MEASURE_FILTER);
 trace[0].scale=5; sweep_points=201; config._bandwidth=19;set_marker_index(0,30);
 menu_mode_open_cb(H4_MODE_SWR);
 assert(mode_active==H4_MODE_SWR&&start==12600000&&stop==15785000&&band_last_expansion==10);
 assert(trace[0].channel==0&&trace[0].type==TRC_SWR&&!trace[1].enabled);
 set_sweep_range(7000000,7200000);band_applied=false;set_marker_index(0,25);trace[0].scale=0.5;
 menu_mode_open_cb(H4_MODE_BODE);
 assert(start==7000000&&stop==7200000&&trace[0].type==TRC_LOGMAG&&trace[1].type==TRC_PHASE);
 menu_mode_open_cb(H4_MODE_SMITH);assert(trace[0].type==TRC_SMITH&&!trace[1].enabled);
 menu_mode_open_cb(H4_MODE_RX);assert(trace[0].type==TRC_R&&trace[1].type==TRC_X);
 menu_mode_open_cb(H4_MODE_SWR);assert(trace[0].scale==0.5&&markers[0].index==25&&start==7000000);
 menu_mode_open_cb(H4_MODE_RESPONSE);assert(start==9800000&&stop==18655000&&trace[0].scale==5&&sweep_points==201&&config._bandwidth==19&&markers[0].index==30);
 // No implicit calibration disable. Confirmation can retain the current range.
 cal_frequency0=start;cal_frequency1=stop;
 menu_mode_open_cb(H4_MODE_SWR);assert(menu_now==menu_mode_confirm&&mode_active==H4_MODE_RESPONSE&&(cal_status&CALSTAT_APPLY));
 menu_mode_confirm_cb(1);assert(mode_active==H4_MODE_SWR&&start==9800000&&(cal_status&CALSTAT_APPLY));
 menu_mode_open_cb(H4_MODE_CABLE);assert(menu_now==menu_mode_confirm&&mode_active==H4_MODE_SWR);
 menu_mode_confirm_cb(0);assert(mode_active==H4_MODE_CABLE&&!(cal_status&CALSTAT_APPLY)&&menu_now==menu_mode_cable_actions&&current_props._measure==MEASURE_S11_CABLE);
 velocity_factor=75;menu_mode_open_cb(H4_MODE_TDR);
 assert(mode_active==H4_MODE_TDR&&menu_now==menu_mode_tdr_actions&&props_mode&DOMAIN_TIME&&velocity_factor==75&&trace[0].type==TRC_LINEAR);
 menu_mode_open_cb(H4_MODE_COMPONENTS);assert(!(props_mode&DOMAIN_TIME)&&trace[0].type==TRC_Ls&&trace[1].type==TRC_Cs&&trace[2].type==TRC_Q);
 menu_mode_open_cb(H4_MODE_MULTI);assert(mode_active==H4_MODE_MULTI&&trace[0].type==TRC_SWR);
 h4_modes_forget_bands();assert(!h4_mode_range_for(H4_MODE_RESPONSE)->mask&&h4_mode_range_for(H4_MODE_RESPONSE)->manual);
 storage_check();
 printf("Mode UI, shared antenna range, separate views, calibration guard, native preset selection, menu geometry: OK. State: %zu bytes + %zu bytes IDs.\n", sizeof(h4_mode_range)*H4_GROUP_COUNT+sizeof(h4_mode_view)*H4_MODE_COUNT,2*sizeof(h4_mode_id));
 return 0;
}
'''
with tempfile.TemporaryDirectory(prefix='h4-modes-') as tmp:
 c=Path(tmp)/'test.c'; exe=Path(tmp)/'test'
 c.write_text(head+adapter+storage+geom+main)
 subprocess.run(shlex.split(os.environ.get('CC','cc'))+['-std=gnu11','-Wall','-Wextra','-Werror','-Wno-unused-const-variable','-fsanitize=address,undefined','-g','-I',str(root),str(c),str(root/'modes.c'),str(root/'bands.c'),str(root/'mode_store.c'),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
