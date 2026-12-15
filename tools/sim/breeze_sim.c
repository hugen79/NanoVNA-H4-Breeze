/* Host-only Antenna Tune harness for Breeze, GPL-3.0-or-later.
 * Firmware rendering code is included, not reimplemented. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <time.h>
#include "bands.h"
#include "modes.h"
#include "sim_rf.h"
#ifndef HEADLESS
#include <SDL.h>
#endif
#define LCD_WIDTH 480
#define LCD_HEIGHT 320
#define SWEEP_POINTS_MAX 401
#define SPI_BUFFER_SIZE 2048
#define H4_UI_CCM_ZERO
#define H4_UI_CCM_INIT
#define _USE_MARKER_SET_ 2
#define _BMP8(d) ((d)&255)
#define _BMP16(d) (((d)>>8)&255),((d)&255)
#define _BMP24(d) (((d)>>16)&255),_BMP16(d)
#define _BMP32(d) (((d)>>24)&255),_BMP24(d)
#define RGB565(r,g,b) ((((g)&0x1c)<<11)|(((b)&0xf8)<<5)|((r)&0xf8)|(((g)&0xe0)>>5))
typedef uint16_t pixel_t;
static pixel_t frame[LCD_HEIGHT][LCD_WIDTH], reference[LCD_HEIGHT][LCD_WIDTH];
static pixel_t spi_buffer[SPI_BUFFER_SIZE],background_color;
static unsigned bulk_calls, pixels_written;
static void lcd_bulk_finish(void) {}
static void lcd_bulk(int x,int y,int w,int h) {
  assert(x>=0 && y>=0 && w>0 && h>0 && x+w<=LCD_WIDTH && y+h<=LCD_HEIGHT && w*h<=SPI_BUFFER_SIZE);
  for(int j=0;j<h;++j) memcpy(&frame[y+j][x],spi_buffer+j*w,w*sizeof(pixel_t));
  ++bulk_calls; pixels_written+=w*h;
}
static void lcd_fill(int x,int y,int w,int h) {
  assert(x>=0 && y>=0 && w>=0 && h>=0 && x+w<=LCD_WIDTH && y+h<=LCD_HEIGHT);
  for(int j=y;j<y+h;++j) for(int i=x;i<x+w;++i) frame[j][i]=background_color;
  if(w && h) {++bulk_calls; pixels_written+=w*h;}
}
#define LCD_LINK_COLOR 0
#define LCD_TXT_SHADOW_COLOR 0
#define LCD_FG_COLOR 0
#define LCD_BG_COLOR 0
#define GET_PALTETTE_COLOR(i) ((pixel_t)0)
static void lcd_set_colors(int f,int b){(void)f;(void)b;}
#define ARM_MATH_CM4 1
#define CHPRINTF_USE_FLOAT 1
#define S_MICRO "\x1d"
#define S_INFINITY "\x1e"
#define DIGIT_SEPARATOR '.'
#define _base_sequential_stream_methods void *write; void *read; int (*put)(void *,uint8_t); void *get;
typedef int msg_t;
#define MSG_OK 0
struct mock_vmt { _base_sequential_stream_methods };
typedef struct { const struct mock_vmt *vmt; } BaseSequentialStream;
#define streamPut(s,c) ((s)->vmt->put((s),(c)))
#define vna_isinff isinf
#define vna_sqrtf sqrtf
#define get_l(x,y) ((x)*(x)+(y)*(y))
static bool grid_menu_visible;
static int menu_drawn_layout;
static const char *menu_drawn_title;
#include "shared.inc"
enum { UI_MENU, UI_TUNE, UI_MULTI, UI_RESPONSE };
#define EVT_UP 1
#define EVT_DOWN 2
#define EVT_BUTTON_SINGLE_CLICK 4
#define MARKER_SPEEDUP 3
#define TD_MARKER_TRACK 1
#define DOMAIN_MODE 2
#define CALSTAT_ED (1u<<0)
#define CALSTAT_EX (1u<<4)
#define CALSTAT_ES (1u<<5)
#define CALSTAT_ER (1u<<6)
#define CALSTAT_ET (1u<<7)
#define CALSTAT_APPLY (1u<<8)
#define CALSTAT_INTERPOLATED (1u<<9)
#define SIM_FULL_CAL (CALSTAT_APPLY|CALSTAT_ED|CALSTAT_ES|CALSTAT_ER|CALSTAT_ET|CALSTAT_EX)
#define SWEEP_ENABLE 1
#define SWEEP_ONCE 2
static int ui_mode, selection, props_mode, active_marker, sweep_mode;
static int cal_status=SIM_FULL_CAL, cal_power;
static struct {int _power;} current_props;
static struct {int index;bool enabled;} markers[1];
static int sweep_points=SWEEP_POINTS_MAX;
static uint32_t sweep_start,sweep_stop;
static float measured[2][SWEEP_POINTS_MAX][2];
static float host_logmag(int i,const float *v){(void)i;return 20.0f*log10f(hypotf(v[0],v[1]));}
static float host_phase(int i,const float *v){(void)i;return atan2f(v[1],v[0])*180.0f/3.14159265358979323846f;}
enum {TRC_SWR,TRC_LOGMAG,TRC_PHASE};
static const struct {float (*get_value_cb)(int,const float *);} trace_info_list[]={{swr},{host_logmag},{host_phase}};
static struct {unsigned type,channel;bool enabled;} trace[2];
static void set_trace_type(int t,int type,int ch){trace[t].type=type;trace[t].channel=ch;}
static void set_trace_enable(int t,bool enabled){trace[t].enabled=enabled;}

static int band_index=6;
static double detune=0.035, resistance=55.0;
typedef uint32_t freq_t;
#define FREQUENCY_MIN 600u
#define FREQUENCY_MAX 2000000000u
#define ST_START 0
#define ST_STOP 1
#define S_Hz "Hz"
#define S_LARROW "\x1a"
#define BUTTON_ICON_CHECK 1
#define BUTTON_ICON_NOCHECK 0
#define BUTTON_ICON_NONE -1
#define UI_FUNCTION_ADV_CALLBACK(name) void name(uint16_t data, button_t *b)
#define UI_FUNCTION_CALLBACK(name) void name(uint16_t data)
typedef struct {char label[64];int icon;} button_t;
enum { MT_ADV_CALLBACK, MT_CALLBACK, MT_SUBMENU, MT_NEXT };
typedef struct {int type;uint16_t data;const char *label;const void *reference;} menuitem_t;
enum { KM_BAND_EXPANSION, KM_BAND_START, KM_BAND_STOP };
static unsigned menu_current_level;
static const menuitem_t menu_swr[], menu_response[], menu_band_range[];
static const menuitem_t menu_theme[]={{MT_NEXT,0,NULL,NULL}}, menu_config[]={{MT_NEXT,0,NULL,NULL}};
// The host UI does not expose destructive resets; these identities let it
// compile the shared geometry without any simulated Flash erase actions.
static const menuitem_t menu_reset_settings[]={{MT_NEXT,0,"settings",NULL}},
  menu_reset_cal[]={{MT_NEXT,0,"calibration",NULL}},
  menu_reset_profiles[]={{MT_NEXT,0,"profiles",NULL}},
  menu_reset_factory[]={{MT_NEXT,0,"factory",NULL}};
static const menuitem_t *menu_stack[4];
static const menuitem_t menu_cal[]={{MT_NEXT,0,NULL,NULL}};
static const menuitem_t menu_grid_sweep[]={{MT_NEXT,0,NULL,NULL}}, menu_sweep_points[2]={{MT_NEXT,0,NULL,NULL},{MT_NEXT,0,NULL,NULL}}, menu_bandwidth[]={{MT_NEXT,0,NULL,NULL}}, menu_power[]={{MT_NEXT,0,NULL,NULL}};
static void menu_back(void){}
static char kp_buf[32];
static int editing=-1;
static uint32_t cal_frequency0=FREQUENCY_MIN,cal_frequency1=FREQUENCY_MAX;
static int cal_sweep_points=SWEEP_POINTS_MAX;
static rf_model_t rf_model=RF_ANTENNA;
static rf_file_t rf_file;
static const char *bands_path;
static bool host_cal=false, host_trace=false, host_launcher=false;
static h4_mode_id mode_active=H4_MODE_SWR;
static void tune_open(uint16_t data);
static void response_open(void);
static bool response_frame(bool completed);
static bool tune_band_return(void);
static void band_reload(void);
static void input_band_range(uint16_t data,button_t *b);
static void menu_keyboard_acb(uint16_t data,button_t *b);
static void menu_back_cb(uint16_t data);
static void ui_mode_normal(void);
static void menu_push_submenu(const menuitem_t *m){assert(menu_current_level+1<4);menu_stack[++menu_current_level]=m;menu_invalidate_display();}
static void menu_set_submenu(const menuitem_t *m){menu_stack[menu_current_level]=m;menu_invalidate_display();}
static uint32_t getFrequency(int i){assert(i>=0 && i<sweep_points);return sweep_start+(uint32_t)(((uint64_t)(sweep_stop-sweep_start)*i)/(sweep_points-1));}
static void set_marker_index(int m,int i){assert(m==0 && i>=0 && i<sweep_points);markers[m].index=i;}
static void set_sweep_range(uint32_t a,uint32_t b){assert(a<b);sweep_start=a;sweep_stop=b;}
static void set_area_size(int w,int h){(void)w;(void)h;}
#include "breeze_plot_memory.h"
breeze_plot_memory_t breeze_plot_memory;
static bool host_native_owned,host_response_owned;
static bool plot_cache_response_owned(void){return host_response_owned;}
static bool plot_cache_breeze_owned(void){return !host_native_owned && !host_response_owned;}
static void plot_cache_set_response(void){if(!host_response_owned){memset(&breeze_plot_memory,0,sizeof(breeze_plot_memory));host_response_owned=true;host_native_owned=false;}}
static void plot_cache_set_native(bool native){
  if(host_native_owned==native && !host_response_owned)return;
  host_response_owned=false;host_native_owned=native;
  memset(&breeze_plot_memory,0,sizeof(breeze_plot_memory));
}
static unsigned host_flash_requests;
static uint32_t host_flash_start,host_flash_stop;
static void mode_disk_write(bool force){
  if(force){++host_flash_requests;host_flash_start=breeze_plot_memory.response.base.start;host_flash_stop=breeze_plot_memory.response.base.stop;}
}
static void mode_disk_save(bool force){
  if(force){++host_flash_requests;host_flash_start=sweep_start;host_flash_stop=sweep_stop;}
}
static uint32_t get_sweep_frequency(int type){return type==ST_START?sweep_start:sweep_stop;}
static void menu_move_back(bool draw){(void)draw;if(menu_current_level)--menu_current_level;menu_invalidate_display();}
static void mode_open_actions(void){menu_current_level=0;plot_cache_set_native(false);menu_stack[0]=mode_active==H4_MODE_RESPONSE?menu_response:menu_swr;host_cal=false;host_launcher=false;editing=-1;}
static void menu_draw(int mask);
static void touch_wait_release(void){}
static uint16_t btn_wait_release(void){return 0;}
static int simulated_mv=3980;
static int adc_vbat_read(void){return simulated_mv;}
#include "header_shared.inc"
static bool save_ppm(const char *path){
  FILE *fp=fopen(path,"wb"); if(!fp){perror(path);return false;}
  fprintf(fp,"P6\n%d %d\n255\n",LCD_WIDTH,LCD_HEIGHT);
  for(int y=0;y<LCD_HEIGHT;++y)for(int x=0;x<LCD_WIDTH;++x){
    unsigned v=frame[y][x];v=((v&255)<<8)|(v>>8);
    unsigned char rgb[3]={(unsigned char)((v>>11)*255/31),(unsigned char)(((v>>5)&63)*255/63),(unsigned char)((v&31)*255/31)};
    if(fwrite(rgb,1,3,fp)!=3){fclose(fp);return false;}
  }
  return fclose(fp)==0;
}
static void h4_capture_screen(void){if(save_ppm("breeze-screenshot.ppm"))puts("Saved breeze-screenshot.ppm");}
#include "band_shared.inc"
#define BREEZE_RESPONSE_UI 1
#include "antenna_tune.inc"
#include "frequency_response.inc"
/* Host storage and input adapters. Band logic and tile geometry above come from ui.c. */
static void band_reload(void){
  band_table=h4_default_bands;band_count=h4_default_band_count;band_source=BAND_DEFAULT;
  if(!bands_path)return;
  FILE *fp=fopen(bands_path,"r");if(!fp){perror(bands_path);band_source=BAND_INVALID;return;}
  char line[H4_BAND_LINE+2];unsigned count=0;bool ok=true,header=false;
  while(fgets(line,sizeof(line),fp)){
    size_t n=strlen(line);if(n && line[n-1]=='\n')line[--n]=0;
    if(n>=H4_BAND_LINE){ok=false;break;}
    if(!header){header=h4_band_header(line);if(!header){ok=false;break;}continue;}
    h4_band_t row;int r=h4_band_parse(line,&row);
    if(r<0 || (r>0 && (row.start<FREQUENCY_MIN || row.stop>FREQUENCY_MAX || !h4_band_append(band_sd,&count,&row)))){ok=false;break;}
  }
  if(ferror(fp))ok=false;
  fclose(fp);
  if(ok && header && count){band_table=band_sd;band_count=count;band_source=BAND_SD;}
  else {band_source=BAND_INVALID;fprintf(stderr,"Invalid bands file; using defaults\n");}
}
static void menu_keyboard_acb(uint16_t data,button_t *b){
  if(b){input_band_range(data,b);return;}
  editing=data;kp_buf[0]=0;menu_invalidate_display();
}
static void ui_mode_normal(void){mode_open_actions();tune_open(0);}
static void host_show_launcher(void){
  host_launcher=true;ui_mode=UI_MENU;menu_invalidate_display();
}
static void host_open_mode(h4_mode_id id){
  mode_active=id;mode_open_actions();ui_mode=UI_MENU;
}
static void menu_back_cb(uint16_t data){(void)data;
  if(menu_stack[menu_current_level]==menu_band_range){if(!band_commit(false))return; if(tune_band_return())return;}
  if(menu_current_level)menu_move_back(false);else host_show_launcher();
}
static int menu_count(const menuitem_t *m){int n=0;while(m[n].type!=MT_NEXT)++n;return n+(m[n].reference!=NULL);}
static void menu_draw(int mask){
  (void)mask;
  const menuitem_t *m=menu_stack[menu_current_level];
  grid_fill(0,0,480,320,GRID_BG);
  if(host_launcher){
    breeze_header_begin("Measurements",36);
    const char *names[]={"Antenna SWR","Multi Band SWR","Frequency response"};
    for(int i=0;i<3;++i){int y=42+i*86;grid_fill(7,y,466,80,GRID_BORDER);grid_fill(8,y+1,464,78,GRID_TILE);grid_text(240,y+40,names[i],&aa_font_22,450,GRID_TEXT,GRID_TILE);}
    return;
  }
  if(editing>=0){
    const char *label=editing==KM_BAND_EXPANSION?"Expansion (%)":editing==KM_BAND_START?"Start (Hz)":"Stop (Hz)";
    breeze_header_begin(label,36);
    grid_text(240,57,kp_buf[0]?kp_buf:"Enter value",&aa_font_22,455,GRID_TEXT,GRID_BG);
    const char *keys[]={"7","8","9","4","5","6","1","2","3","Cancel","0","OK"};
    for(int i=0;i<12;++i){int x=7+(i%3)*157,y=83+(i/3)*58;grid_fill(x,y,152,53,GRID_TILE);grid_text(x+76,y+26,keys[i],&aa_font_22,148,GRID_TEXT,GRID_TILE);}return;
  }
  if(host_cal){breeze_header_begin("Calibration (simulated)",36);grid_text(240,95,(cal_status&CALSTAT_APPLY)?"Correction enabled":"Correction disabled",&aa_font_22,460,GRID_TEXT,GRID_BG);grid_text(240,145,"Click to toggle simulated CAL",&aa_font_17,460,GRID_TEXT,GRID_BG);grid_text(240,280,"Back",&aa_font_22,460,GRID_TEXT,GRID_BG);return;}
  const char *title=m==menu_response?"Frequency response":m==menu_swr?(mode_active==H4_MODE_MULTI?"Multi Band SWR":"Antenna SWR"):m==menu_band_range?"Band range":"Select bands";
  if(m==band_picker){
    breeze_header_begin("",36);breeze_header_title(title,10,320);
    char range[48];plot_printf(range,sizeof(range),"%qHz - %qHz",band_draft.start,band_draft.stop);
    int w=aa_width(&aa_font_13,range);if(w>320)w=320;
    grid_text(10+w/2,27,range,&aa_font_13,w,GRID_SECONDARY,BREEZE_HEADER_BG);
  }else breeze_header_begin(title,36);
  int count=menu_count(m);
  for(int i=0;i<count;++i){sub_rect_t r=sub_rect(i,count);button_t b={.icon=BUTTON_ICON_NONE};
    const menuitem_t *item=m+i;
    if(item->type==MT_ADV_CALLBACK)((void(*)(uint16_t,button_t*))item->reference)(item->data,&b);
    else snprintf(b.label,sizeof(b.label),"%s",item->type==MT_NEXT?"Back":item->label);
    if((m==menu_swr || m==menu_response) && i==0)sub_sweep_label(b.label,sizeof(b.label),r.w-16);
    if((m==menu_swr || m==menu_response) && i==5)strcpy(b.label,"Calibration\nSimulated");
    bool back=item->type==MT_NEXT || item->reference==(const void*)menu_back_cb || (item->reference==(const void*)menu_band_page_cb && item->data==0);
    pixel_t bg=back?GRID_EXIT:GRID_TILE,fg=GRID_TEXT;
    unsigned band_state=band_tile_state(item);
    if(band_state){
      bg=band_state==2?GRID_BAND_SELECTED_BG:GRID_BAND_UNSELECTED_BG;
      fg=band_state==2?GRID_BAND_SELECTED_TEXT:GRID_BAND_UNSELECTED_TEXT;
    }
    grid_fill(r.x,r.y,r.w,r.h,GRID_BORDER);grid_fill(r.x+1,r.y+1,r.w-2,r.h-2,bg);
    if(b.icon>=0){grid_fill(r.x+8,r.y+r.h/2-7,14,14,GRID_GREEN);if(!b.icon)grid_fill(r.x+10,r.y+r.h/2-5,10,10,bg);}
    if((m==menu_swr || m==menu_response) && i==3)grid_text(240,r.y+r.h/2,"Plot",&aa_font_22,440,GRID_TEXT,bg);
    else if(band_state)
      grid_text(r.x+r.w/2,r.y+r.h/2,b.label,band_tile_font(b.label,r.w-16,r.h-4),r.w-16,fg,bg);
    else sub_label(r,b.label,r.x+(b.icon>=0?27:8),r.x+r.w-8,bg,fg);
  }
}
static void select_band(int i){
  multi_leave();mode_active=H4_MODE_SWR;
  band_index=i;band_last_mask=UINT32_C(1)<<i;
  bool ok=h4_band_range(band_table,band_count,band_last_mask,band_last_expansion,FREQUENCY_MIN,FREQUENCY_MAX,&band_last);assert(ok);
  band_last_manual=false;band_applied=true;set_sweep_range(band_last.start,band_last.stop);mode_open_actions();tune_open(0);
}
static void simulate_measurements(void){
  double center=((double)band_table[band_index].start+band_table[band_index].stop)/2;
  if(band_applied && band_last_mask){for(unsigned j=0;j<band_count;++j)if(band_last_mask&(UINT32_C(1)<<j)){center=((double)band_table[j].start+band_table[j].stop)/2;break;}}
  for(int i=0;i<sweep_points;++i){
    float out[4];rf_sample(rf_model,&rf_file,getFrequency(i),center*(1.0+detune),resistance,out);
    memcpy(measured[0][i],out,2*sizeof(float));memcpy(measured[1][i],out+2,2*sizeof(float));
  }
}
static void tick(void){
  if(ui_mode==UI_MULTI){simulate_measurements();ui_tune_frame(true);}
  else if(ui_mode==UI_TUNE){simulate_measurements();ui_tune_frame(true);if(!at.ready)ui_tune_frame(true);}
  else if(ui_mode==UI_RESPONSE){simulate_measurements();ui_tune_frame(true);if(!breeze_plot_memory.response.ready){simulate_measurements();ui_tune_frame(true);}}
}
static bool file_range(void){
  double lo=fmax(FREQUENCY_MIN,ceil(rf_file.points[0].f)),hi=fmin(FREQUENCY_MAX,floor(rf_file.points[rf_file.count-1].f));
  if(lo>=hi){fprintf(stderr,"Touchstone has no usable range within instrument limits\n");return false;}
  multi_leave();mode_active=H4_MODE_SWR;band_applied=false;band_last_mask=0;set_sweep_range((uint32_t)lo,(uint32_t)hi);mode_open_actions();tune_open(0);return true;
}
static bool init(void){band_reload();band_index=0;for(unsigned i=0;i<band_count;++i)if(!strcmp(band_table[i].name,"20m")){band_index=i;break;}
  select_band(band_index);if(rf_model==RF_FILE&&!file_range())return false;tick();return true;}
static void change_setting(bool limit){
  tune_setting(limit,NULL);menu_invalidate_display();if(ui_mode==UI_TUNE){at.fresh=true;tick();}else if(ui_mode==UI_MULTI){mb.full=true;multi_draw();}else menu_draw(-1);
}
static void edit_key(int k){
  if(k==10){editing=-1;}else if(k==11){input_band_range(editing,NULL);editing=-1;}
  else if(k==-1){size_t n=strlen(kp_buf);if(n)kp_buf[n-1]=0;}
  else if(k>=0 && k<=9 && strlen(kp_buf)<10){size_t n=strlen(kp_buf);kp_buf[n]='0'+k;kp_buf[n+1]=0;}
  menu_draw(-1);
}
static void click(int x,int y){
  if(ui_mode==UI_RESPONSE){response_touch(x,y);tick();return;}
  if(ui_mode==UI_TUNE){tune_touch(x,y);tick();return;}
  if(ui_mode==UI_MULTI){multi_touch(x,y);tick();return;}
  if(host_launcher){
    if(x>=7 && x<473){if(y>=42 && y<122)host_open_mode(H4_MODE_SWR);else if(y>=128 && y<208)host_open_mode(H4_MODE_MULTI);else if(y>=214 && y<294)host_open_mode(H4_MODE_RESPONSE);}
    menu_draw(-1);return;
  }
  if(editing>=0){if(x>=7 && x<478 && y>=83 && y<315){const int keys[]={7,8,9,4,5,6,1,2,3,10,0,11};edit_key(keys[(y-83)/58*3+(x-7)/157]);}return;}
  if(host_cal){if(y>240)host_cal=false;else cal_status^=CALSTAT_APPLY;menu_draw(-1);return;}
  const menuitem_t *m=menu_stack[menu_current_level];int i=sub_hit_test(x,y,menu_count(m));if(i<0)return;
  const menuitem_t *item=m+i;
  if(item->type==MT_ADV_CALLBACK)((void(*)(uint16_t,button_t*))item->reference)(item->data,NULL);
  else if(item->type==MT_CALLBACK)((void(*)(uint16_t))item->reference)(item->data);
  else if(item->type==MT_NEXT)menu_move_back(false);
  else if(item->type==MT_SUBMENU)host_cal=true;
  if(ui_mode==UI_MENU)menu_draw(-1);else tick();
}
/* Host-only diagnostic view for both channels; not the Breeze plot.c UI. */
static void trace_dot(int x,int y,pixel_t color){if(x>=35&&x<=469&&y>=48&&y<=272)frame[y][x]=color;}
static void trace_segment(int x,int y,int x1,int y1,pixel_t color){
  int dx=abs(x1-x),sx=x<x1?1:-1,dy=-abs(y1-y),sy=y<y1?1:-1,err=dx+dy;
  for(;;){trace_dot(x,y,color);if(x==x1&&y==y1)break;int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}
}
static void trace_preview(void){
  simulate_measurements();grid_fill(0,0,480,320,GRID_BG);
  grid_text(240,18,"Host diagnostic: S11 / S21",&aa_font_22,470,GRID_TEXT,GRID_BG);
  for(int j=0;j<=6;++j){int y=48+j*224/6;grid_fill(35,y,435,1,AT_RULE);char b[12];snprintf(b,sizeof(b),"%d",-10*j);at_text(2,y,b,&aa_font_13,GRID_SECONDARY,GRID_BG);}
  for(int j=0;j<=10;++j)grid_fill(35+j*434/10,48,1,225,AT_RULE);
  for(int ch=0;ch<2;++ch){int px=-1,py=0;pixel_t color=ch?GRID_GREEN:AT_YELLOW;
    if(ch && (rf_model==RF_ANTENNA||rf_model==RF_CABLE||rf_model==RF_OPEN||rf_model==RF_SHORT||rf_model==RF_LOAD))continue;
    for(int i=0;i<sweep_points;++i){double m=hypot(measured[ch][i][0],measured[ch][i][1]);if(!isfinite(m)){px=-1;continue;}
      double db=m>0?20*log10(m):-60;int y=48+(int)(fmin(60,fmax(0,-db))*224/60);int x=35+i*434/(sweep_points-1);if(px>=0)trace_segment(px,py,x,y,color);px=x;py=y;}
  }
  char b[48];plot_printf(b,sizeof(b),"%qHz",sweep_start);at_text(35,283,b,&aa_font_13,GRID_SECONDARY,GRID_BG);plot_printf(b,sizeof(b),"%qHz",sweep_stop);at_text(469-aa_width(&aa_font_13,b),283,b,&aa_font_13,GRID_SECONDARY,GRID_BG);
  at_text(35,305,"S11 dB",&aa_font_13,AT_YELLOW,GRID_BG);at_text(130,305,"S21 dB",&aa_font_13,GRID_GREEN,GRID_BG);grid_text(370,305,"T / Esc: return",&aa_font_13,200,GRID_TEXT,GRID_BG);
}
static bool compare_full(void){
  memcpy(reference,frame,sizeof(frame));menu_invalidate_display();at.dirty=true;tune_background();tune_status();char s[28];plot_printf(s,sizeof(s),"%qHz",at.start);at_text(7,280,s,&aa_font_13,GRID_SECONDARY,AT_BG);plot_printf(s,sizeof(s),"%qHz",at.stop);at_text(473-aa_width(&aa_font_13,s),280,s,&aa_font_13,GRID_SECONDARY,AT_BG);tune_update();
  if(memcmp(reference,frame,sizeof(frame))){unsigned n=0;for(int y=0;y<LCD_HEIGHT;++y)for(int x=0;x<LCD_WIDTH;++x)n+=reference[y][x]!=frame[y][x];fprintf(stderr,"Redraw mismatch: %u pixels (M1=%d, zoom=%u)\n",n,markers[0].index,at.zoom);return false;}return true;
}
/* Verify the shared renderer, not merely agreement between two redraws. */
static bool test_band_overlays(void){
  static const h4_band_t custom[]={
    {6000000u,16000000u,"Wide sweep",false},
    {6900000u,7200000u,"40m EU",true},
    {10100000u,10150000u,"30m",false},
    {14000000u,14350000u,"20m",true},
  };
  band_table=h4_default_bands;band_count=h4_default_band_count;band_index=6;
  band_applied=false;band_last_mask=0;rf_model=RF_LOAD;
  set_sweep_range(6000000u,16000000u);tune_open(0);tick();
  assert(at.band<0);
  assert(frame[AT_GY+1][tune_x(7100000u)]==AT_BAND);
  assert(frame[AT_GY+1][tune_x(10125000u)]==AT_BAND);
  assert(frame[AT_GY+1][tune_x(14200000u)]==AT_BAND);
  assert(frame[AT_GY+1][tune_x(12000000u)]==AT_GRAPH);
  bool ok=compare_full();
  band_visibility.applied=false;tune_graph(markers[0].index,tune_limits[tune_limit]/10.0f);
  assert(frame[AT_GY+1][tune_x(7100000u)]==AT_GRAPH);
  band_visibility.applied=true;tune_graph(markers[0].index,tune_limits[tune_limit]/10.0f);
  assert(frame[AT_GY+1][tune_x(7100000u)]==AT_BAND);
  // Custom names, Quick=false, no selection, and a clipped Zoom view.
  band_table=custom;band_count=sizeof(custom)/sizeof(custom[0]);band_index=3;
  set_sweep_range(6000000u,16000000u);tune_open(0);tick();
  assert(frame[AT_GY+1][tune_x(6950000u)]==AT_BAND);
  assert(frame[AT_GY+1][tune_x(10125000u)]==AT_BAND);
  assert(frame[AT_GY+1][tune_x(12000000u)]==AT_GRAPH);
  tune_move(tune_nearest(14000000u));tick();
  for(int z=0;z<2;++z){tune_zoom();tick();ok=compare_full()&&ok;}
  assert(at.zoom==4 && frame[AT_GY+1][tune_x(14200000u)]==AT_BAND);
  // A range beginning inside a band must shade from the first graph column.
  set_sweep_range(14100000u,15000000u);tune_open(0);tick();
  assert(frame[AT_GY+1][AT_GX]==AT_BAND);
  assert(frame[AT_GY+1][tune_x(14500000u)]==AT_GRAPH);
  ok=compare_full()&&ok;
  printf("Automatic band overlays / clipping: %s\n",ok?"PASS":"FAIL");return ok;
}
static void test_header(void){
  int flags=cal_status,power=cal_power,oldmv=simulated_mv,points=cal_sweep_points;
  uint32_t f0=cal_frequency0,f1=cal_frequency1;
  cal_frequency0=sweep_start;cal_frequency1=sweep_stop;cal_sweep_points=sweep_points;
  cal_power=current_props._power;cal_status=SIM_FULL_CAL;
  assert(breeze_cal_state()==BREEZE_CAL_OK);
  for(unsigned bit=1;bit<=CALSTAT_APPLY;bit<<=1) if(SIM_FULL_CAL&bit){
    cal_status=SIM_FULL_CAL&~bit;assert(breeze_cal_state()==BREEZE_CAL_OFF);
  }
  cal_status=SIM_FULL_CAL;cal_sweep_points--;
  assert(breeze_cal_state()==BREEZE_CAL_INT);cal_sweep_points++;
  cal_frequency0--;cal_frequency1++;assert(breeze_cal_state()==BREEZE_CAL_INT);
  cal_frequency0++;cal_frequency1--;
  breeze_header_begin("Test",36);assert(frame[4][337]==BREEZE_HEADER_BG);
  unsigned n=pixels_written;breeze_header_status(false);assert(n==pixels_written);
  cal_status|=CALSTAT_INTERPOLATED;assert(breeze_cal_state()==BREEZE_CAL_INT);
  breeze_header_status(false);assert(frame[4][337]==BREEZE_HEADER_BG);
  cal_power++;assert(breeze_cal_state()==BREEZE_CAL_PWR);
  breeze_header_status(false);assert(frame[4][337]==BREEZE_STATUS_ORANGE);
  cal_status&=~CALSTAT_EX;assert(breeze_cal_state()==BREEZE_CAL_OFF);
  breeze_header_status(false);assert(frame[4][337]==BREEZE_STATUS_RED);
  cal_status=SIM_FULL_CAL;cal_power=current_props._power;
  cal_frequency0++;assert(breeze_cal_state()==BREEZE_CAL_OFF);cal_frequency0--;
  cal_status&=~CALSTAT_APPLY;assert(breeze_cal_state()==BREEZE_CAL_OFF);
  simulated_mv=4100;breeze_header_status(false);assert(frame[11][466]==BREEZE_BAT_GREEN);
  simulated_mv=3300;breeze_header_status(false);assert(frame[11][466]==BREEZE_HEADER_BG);
  cal_status=flags;cal_power=power;cal_frequency0=f0;cal_frequency1=f1;cal_sweep_points=points;simulated_mv=oldmv;
  at.fresh=true;tick();
  // Runtime palette roles must be read by the shared header, not captured
  // as compile-time constants. A full repaint is required after a change.
  pixel_t old_off=breeze_theme.cal_off;
  int old_flags=cal_status;
  breeze_theme.cal_off=RGB565(180,20,50);
  cal_status=0;
  breeze_header_status(true);
  assert(frame[4][337]==RGB565(180,20,50));
  breeze_theme.cal_off=old_off;cal_status=old_flags;
  breeze_header_status(true);
  puts("Shared status header / calibration states / battery: PASS");
}
// Keep the full existing SWR format, including the two-dash placeholder.
static void test_swr_digits(void) {
  static const char *const values[]={"1.00","1.25","1.99","8.88","9.99","10.0","99.9","100.0","999.9","--","1.11"};
  const pixel_t sentinel=RGB565(45,67,89);
  for(int y=0;y<LCD_HEIGHT;++y) for(int x=0;x<LCD_WIDTH;++x) frame[y][x]=sentinel;
  menu_invalidate_display();
  for(unsigned i=0;i<sizeof(values)/sizeof(values[0]);++i) {
    at_digits(values[i],GRID_TEXT);
    bool visible=false;
    for(int y=0;y<LCD_HEIGHT;++y) for(int x=0;x<LCD_WIDTH;++x) {
      if(x>=AT_DIGIT_X && x<AT_DIGIT_X+AT_DIGIT_W && y>=AT_DIGIT_Y && y<AT_DIGIT_Y+AT_DIGIT_H)
        visible|=frame[y][x]==GRID_TEXT;
      else assert(frame[y][x]==sentinel);
    }
    assert(visible);
    memcpy(reference,frame,sizeof(frame));
    unsigned n=pixels_written;
    at_digits(values[i],GRID_TEXT);
    assert(n==pixels_written);
    menu_invalidate_display();
    at_digits(values[i],GRID_TEXT);
    assert(!memcmp(reference,frame,sizeof(frame)));
  }
  menu_invalidate_display();
  at.fresh=true;tick();tick();
  puts("SWR single raster / fit / redraw: PASS");
}
static bool compare_multi_full(void){
  memcpy(reference,frame,sizeof(frame));mb.full=true;multi_draw();
  return memcmp(reference,frame,sizeof(frame))==0;
}
static void test_multi(void){
  assert(multi_segments(100)==5 && multi_segments(120)==5 && multi_segments(121)==4);
  assert(multi_segments(150)==4 && multi_segments(151)==3 && multi_segments(200)==3);
  assert(multi_segments(201)==2 && multi_segments(250)==2 && multi_segments(251)==1);
  assert(multi_segments(300)==1 && multi_segments(301)==0 && multi_segments(499)==0 && multi_segments(500)==0);
  if(band_count<2)return;
  uint32_t mask=0;unsigned n=0;
  for(unsigned i=0;i<band_count && n<10;++i)if(band_table[i].quick){mask|=UINT32_C(1)<<i;++n;}
  if(n<2){mask=3;n=2;}
  band_last_mask=mask;band_last_manual=false;band_applied=true;
  assert(h4_band_range(band_table,band_count,mask,band_last_expansion,FREQUENCY_MIN,FREQUENCY_MAX,&band_last));
  h4_range_t original=band_last;set_sweep_range(original.start,original.stop);
  // The same band selection must not select the screen: the active mode does.
  unsigned writes=host_flash_requests;
  host_open_mode(H4_MODE_SWR);click(240,205);assert(ui_mode==UI_TUNE && !mb.active);
  assert(host_flash_requests==writes+1&&host_flash_start==original.start&&host_flash_stop==original.stop);
  assert(sweep_start==original.start && sweep_stop==original.stop);
  tune_menu(false);click(100,280);assert(host_launcher);
  click(240,168);assert(mode_active==H4_MODE_MULTI && !host_launcher);
  rf_model=RF_LOAD;
  click(240,205);assert(ui_mode==UI_MULTI && mb.count==n);
  assert(host_flash_requests==writes+2&&host_flash_start==original.start&&host_flash_stop==original.stop);
  unsigned first=mb.list[0];
  // The host click consumes the first (discarded) frame after changing range.
  assert(mb.scan==0 && !mb.result[first].swr);
  tick();assert(mb.scan==1 && mb.result[first].swr==100);
  assert(compare_multi_full());
  rf_model=RF_OPEN;unsigned second=mb.list[1];tick();
  assert(mb.result[second].swr==MB_HIGH && compare_multi_full());
  // 4.99 is still numeric; 5.0 and above are HIGH. Missing samples are not HIGH.
  for(int i=0;i<sweep_points;++i){measured[0][i][0]=0.666f;measured[0][i][1]=0;}
  multi_collect();assert(mb.result[mb.list[mb.scan]].swr<MB_HIGH);
  for(int i=0;i<sweep_points;++i){measured[0][i][0]=0.668f;measured[0][i][1]=0;}
  multi_collect();assert(mb.result[mb.list[mb.scan]].swr==MB_HIGH);
  for(int i=0;i<sweep_points;++i){measured[0][i][0]=NAN;measured[0][i][1]=NAN;}
  multi_collect();assert(!mb.result[mb.list[mb.scan]].swr);
  multi_draw();
  // The scanning marker follows the selected range and wraps back to zero.
  for(unsigned k=0;k<n*2;++k){tick();assert(compare_multi_full());}
  if(n>MB_ROWS){while(mb.scan<MB_ROWS)tick();assert(mb.top>0);}
  // H4 lever direction matches the other firmware menus.
  multi_select(0);
  multi_lever(EVT_UP);assert(mb.selected==1);
  multi_lever(EVT_DOWN);assert(mb.selected==0);
  // The touchscreen arrows still navigate in their labelled direction.
  multi_touch(260,300);assert(mb.selected==1);
  multi_touch(143,300);assert(mb.selected==0);
  multi_select(n-1);unsigned top=mb.top,scan=mb.scan;
  for(unsigned k=0;k<n;++k){tick();assert(mb.top==top && compare_multi_full());}
  assert(mb.scan==scan && mb.selected==n-1);
  unsigned id=mb.list[mb.selected];
  breeze_multi_state_t saved_multi=mb;
  multi_lever(EVT_BUTTON_SINGLE_CLICK);tick();
  assert(!memcmp(saved_multi.result,mb.result,sizeof(mb.result)));
  assert(ui_mode==UI_TUNE && mb.detail && at.band==(int)id && at.zoom==1);
  assert(band_last_mask==mask && band_last.start==original.start && band_last.stop==original.stop);
  tune_zoom();tick();tune_menu(false);tick();
  assert(ui_mode==UI_MULTI && !mb.detail && mb.selected==n-1 && mb.scan==scan);
  assert(!memcmp(saved_multi.result,mb.result,sizeof(mb.result)));
  assert(compare_multi_full());
  assert(host_flash_requests==writes+2); // scans, zoom, detail and Back never persist
  multi_back();assert(ui_mode==UI_MENU && !mb.active && sweep_start==original.start && sweep_stop==original.stop && band_last_mask==mask);
  // One selected band stays in the overview and scans repeatedly.
  band_last_mask=1;band_last_manual=false;band_applied=true;
  assert(h4_band_range(band_table,band_count,1,band_last_expansion,FREQUENCY_MIN,FREQUENCY_MAX,&band_last));
  set_sweep_range(band_last.start,band_last.stop);
  tune_open(0);assert(ui_mode==UI_MULTI && mb.count==1);rf_model=RF_LOAD;
  tick();tick();tick();assert(mb.scan==0 && mb.result[0].swr==100 && compare_multi_full());
  multi_open();assert(ui_mode==UI_TUNE && mb.detail);tune_menu(false);assert(ui_mode==UI_MULTI && mb.count==1);
  multi_back();assert(ui_mode==UI_MENU);
  // No selected bands: show an empty overview, never index a nonexistent row.
  band_last_mask=0;band_last_manual=true;
  tune_open(0);assert(ui_mode==UI_MULTI && mb.count==0);
  tick();multi_lever(EVT_UP);multi_lever(EVT_DOWN);multi_lever(EVT_BUTTON_SINGLE_CLICK);multi_touch(420,302);
  assert(ui_mode==UI_MULTI && compare_multi_full());multi_back();assert(ui_mode==UI_MENU);
  host_open_mode(H4_MODE_SWR);click(240,205);assert(ui_mode==UI_TUNE && !mb.active);
  puts("Mode-specific Plot dispatch / single band / empty selection: PASS");
  rf_model=RF_ANTENNA;select_band(band_count>6?6:0);tick();
  printf("Multi Band SWR: thresholds / cyclic scan / selection / resume / redraw: PASS (state %zu B)\n",sizeof(mb));
}
static void test_shared_workspace(void){
  // Native bytes can look like active SWR state. Cleanup must not interpret them.
  plot_cache_set_native(true);
  memset(&breeze_plot_memory,0x01,sizeof(breeze_plot_memory));
  uint32_t lo=sweep_start,hi=sweep_stop;
  multi_leave();tune_restore_range();
  assert(sweep_start==lo && sweep_stop==hi);
  for(size_t i=0;i<sizeof(breeze_plot_memory);++i)
    assert(((const unsigned char *)&breeze_plot_memory)[i]==1);
  plot_cache_set_native(false);
  assert(!mb.active && !mb.detail && !at.zoom && !at.ready);
  // Restore the active host Tune screen after the synthetic owner round trip.
  tune_open_single();tick();tick();
  printf("Shared SWR workspace: %zu + %zu = %zu B, reserve %zu B: PASS\n",
         sizeof(at),sizeof(mb),sizeof(breeze_plot_memory.swr),
         sizeof(breeze_plot_memory)-sizeof(breeze_plot_memory.swr));
}
static void test_theme_marker_ink(void){
  const pixel_t dark=RGB565(21,62,176), light=RGB565(248,211,72);
  assert(breeze_theme_marker_ink(dark)==0xffffu);
  assert(breeze_theme_marker_ink(light)==0);
  const uint8_t *symbol=MARKER_BITMAP(1),*plate=MARKER_BITMAP(0);
  for(unsigned k=0;k<2;++k){
    pixel_t color=k?dark:light, ink=k?0xffffu:0;
    int x=5,y=100;
    tune_row_marker(x,y+MARKER_HEIGHT/2,1,color);
    unsigned seen=0;
    for(int r=0;r<MARKER_HEIGHT;++r)for(int c=0;c<MARKER_WIDTH;++c){
      unsigned mask=0x80u>>(c%8),pos=r*((MARKER_WIDTH+7)/8)+c/8;
      if(symbol[pos]&mask){assert(frame[y+r][x+c]==ink);++seen;}
      else assert(frame[y+r][x+c]==((plate[pos]&mask)?color:AT_BG));
    }
    assert(seen);
  }
  pixel_t old=breeze_theme.header;
  breeze_theme.header=RGB565(220,230,240);
  breeze_header_begin("Test",36);
  assert(frame[0][0]==breeze_theme.header);
  breeze_theme.header=old;
  at.fresh=true;tick();
  puts("Theme header / marker ink on light and dark fills: PASS");
}
static unsigned memory_plot_pixels(void) {
  unsigned n=0;
  for(int y=FR_Y;y<FR_Y+FR_H;++y)for(int x=FR_X;x<FR_X+FR_W;++x)
    if(frame[y][x]==breeze_theme.trace_memory)++n;
  return n;
}
static void memory_sample(float db,float reflection,float phase) {
  for(int i=0;i<sweep_points;++i){
    measured[1][i][0]=powf(10.0f,db/20.0f)*cosf(phase);
    measured[1][i][1]=powf(10.0f,db/20.0f)*sinf(phase);
    measured[0][i][0]=reflection;measured[0][i][1]=0;
  }
  ui_tune_frame(true);
}
static void test_response_memory(void) {
  host_open_mode(H4_MODE_RESPONSE);
  h4_mode_range *r=h4_mode_range_for(H4_MODE_RESPONSE);
  r->swr_scale=r->swr_limit=BR_SCALE_DEFAULT;
  h4_mode_view_for(H4_MODE_RESPONSE)->measure=BR_ANALYSIS_OFF;
  int previous_points=sweep_points;sweep_points=5;
  pixel_t old_mem=breeze_theme.trace_memory;
  breeze_theme.trace_memory=RGB565(255,0,255);
  for(unsigned g=0;g<BR_GRAPH_COUNT;++g) {
    while(response_graph()!=g)response_graph_acb(0,NULL);
    set_sweep_range(10000000,30000000);
    response_plot_cb(0);ui_tune_frame(true);
    memory_sample(-20,0.2f,0.7f);
    breeze_response_workspace_t *w=&breeze_plot_memory.response;
    unsigned writes=host_flash_requests,marker=w->marker;
    assert(w->ready && !w->memory_valid);
    response_touch(414,298);assert(w->memory_menu);
    response_touch(240,175);assert(!w->memory_valid); // Empty has no action
    response_touch(122,81);assert(w->memory_valid && w->memory_visible && w->stored_trace==0);
    float saved=w->memory[2];assert(fabsf(saved+20)<0.001f);
    memory_sample(-10,0.4f,-0.7f); // acquisition continues inside menu
    assert(w->memory_menu && w->memory[2]==saved && fabsf(w->value[0][2]+10)<0.001f);
    assert(frame[140][16]==breeze_theme.band_selected_bg);
    response_touch(122,270);assert(!w->memory_menu && w->marker==marker);
    assert(memory_plot_pixels()>100 && frame[288][365]==breeze_theme.band_selected_bg);
    // Visibility toggles without touching samples, marker, range or storage.
    response_touch(414,298);response_touch(240,175);response_touch(122,270);
    assert(w->memory_valid && !w->memory_visible && w->memory[2]==saved && !memory_plot_pixels());
    response_touch(414,298);response_touch(240,175);response_touch(122,270);
    assert(memory_plot_pixels()>100);
    // Zoom and new point counts retain native stored frequency coordinates.
    response_touch(180,298);ui_tune_frame(false);memory_sample(-10,0.4f,-0.7f);
    assert(w->zoom==2 && w->stored.range.start==10000000 && w->stored.range.stop==30000000);
    assert(memory_plot_pixels()>100 && w->axis[0].lo==-60 && w->axis[0].hi==0);
    // Save the second curve, replacing the first. Use joystick to return.
    response_touch(414,298);response_touch(358,81);
    assert(w->stored_trace==1 && w->stored.graph==g && w->memory_visible);
    assert(!strcmp(response_memory_name(),response_second_names[g]));
    response_lever(EVT_DOWN);response_lever(EVT_DOWN);assert(w->memory_focus==3);
    response_lever(EVT_BUTTON_SINGLE_CLICK);assert(!w->memory_menu);
    memory_sample(-5,0.1f,0.2f);assert(memory_plot_pixels()>100);
    response_touch(414,298);response_touch(358,270);assert(!w->memory_valid && !w->memory_visible);
    response_touch(122,270);assert(!memory_plot_pixels());
    // Leaving the plot releases the buffer; no settings/Flash writes.
    response_touch(414,298);response_touch(122,81);response_touch(122,270);
    assert(w->memory_valid && host_flash_requests==writes);
    response_back();assert(plot_cache_breeze_owned());
    response_plot_cb(0);assert(!w->memory_valid);response_back();
  }
  // Use distinct saved and live frequency grids. No extrapolation beyond
  // the saved range, and keep the exact saved peak even with two live points.
  while(response_graph()!=BR_GRAPH_S21_SWR)response_graph_acb(0,NULL);
  set_sweep_range(10000000,30000000);response_plot_cb(0);ui_tune_frame(true);
  breeze_response_workspace_t *w=&breeze_plot_memory.response;
  assert(breeze_response_begin(w,(h4_range_t){15000000,25000000},3,BR_GRAPH_S21_SWR));
  w->value[0][0]=-30;w->value[0][1]=-10;w->value[0][2]=-30;
  breeze_response_commit(w);assert(breeze_response_store(w,0));
  assert(breeze_response_begin(w,(h4_range_t){10000000,30000000},2,BR_GRAPH_S21_SWR));
  w->value[0][0]=w->value[0][1]=-50;w->value[1][0]=w->value[1][1]=2;
  breeze_response_commit(w);w->marker=0;
  for(unsigned c=0;c<2;++c)breeze_response_scale_update(w,c,BR_SCALE_DEFAULT);
  response_background();
  assert(frame[FR_Y+35][FR_X+211]==breeze_theme.trace_memory || frame[FR_Y+35][FR_X+210]==breeze_theme.trace_memory);
  for(int y=FR_Y;y<FR_Y+FR_H;++y)for(int x=FR_X;x<FR_X+100;++x)assert(frame[y][x]!=breeze_theme.trace_memory);
  response_back();sweep_points=previous_points;breeze_theme.trace_memory=old_mem;
  puts("Memory Trace UI: 3 graphs / saved sample positions / Zoom / menu / Hide / Clear / joystick / no persistence: PASS");
}
static int selftest(void){
  test_theme_marker_ink();
  test_shared_workspace();
  test_header();
  test_swr_digits();
  bool ok=true;assert(markers[0].index==200 && at.zoom==1);uint32_t base0=at.base_start,base1=at.base_stop;
  for(int z=0;z<3;++z){
    for(int i=0;i<401;i+=20){bulk_calls=pixels_written=0;tune_move(i);tick();ok=compare_full()&&ok;}
    tune_move(200);tick();click(300,302);assert(at.zoom==(z==2?1:2<<z));ok=compare_full()&&ok;
  }
  assert(sweep_start==base0&&sweep_stop==base1);click(300,302);click(185,302);assert(ui_mode==UI_MENU&&sweep_start==base0&&sweep_stop==base1);select_band(band_count>6?6:0);tick();assert(at.zoom==1&&markers[0].index==200);ok=compare_full()&&ok;
  /* Exercise real band draft/apply callbacks, and host numeric input. */
  click(185,302);assert(menu_stack[menu_current_level]==menu_band_range);
  assert(band_visibility.applied && band_visibility.draft);
  assert(frame[140][250]==GRID_BAND_SELECTED_BG);
  click(350,155);assert(!band_visibility.draft && band_visibility.applied);
  assert(frame[140][250]==GRID_BAND_UNSELECTED_BG);
  click(220,280);assert(!band_visibility.draft && band_visibility.applied); // Cancel
  menu_band_open_cb(0,NULL);menu_draw(-1);assert(band_visibility.draft);
  click(240,80);assert(menu_stack[menu_current_level]==band_picker);
  menu_band_page_cb(3);
  // Inspect the actual RGB565 tile fill before/after a touch and after Clean.
  int count=menu_count(band_picker);
  sub_rect_t tile=sub_rect(0,count);
  // Every standard band name must retain its spelling and fit the 22 font
  // even in the three-column layout. Exercise both smaller-font fallbacks.
  for(unsigned i=0;i<band_count;++i){
    button_t b={.icon=BUTTON_ICON_NONE};
    menu_band_item_acb(i,&b);
    assert(!strcmp(b.label,band_table[i].name));
    assert(band_tile_font(b.label,136,tile.h-4)==&aa_font_22);
  }
  const char *long_name="WWWWWWWWWWWWWWW";
  assert(band_tile_font(long_name,aa_width(&aa_font_17,long_name),tile.h-4)==&aa_font_17);
  assert(band_tile_font(long_name,aa_width(&aa_font_13,long_name),tile.h-4)==&aa_font_13);
  assert(band_tile_font("AM",136,aa_font_17.height)==&aa_font_17);
  puts("Select bands: original names / AA22 / font fallback: PASS");
  int x=tile.x+12,y=tile.y+12;
  menu_draw(-1);assert(frame[y][x]==GRID_BAND_UNSELECTED_BG);
  click(tile.x+tile.w/2,tile.y+tile.h/2);
  assert(band_tile_state(&band_picker[0])==2 && frame[y][x]==GRID_BAND_SELECTED_BG);
  click(tile.x+tile.w/2,tile.y+tile.h/2);
  assert(band_tile_state(&band_picker[0])==1 && frame[y][x]==GRID_BAND_UNSELECTED_BG);
  click(tile.x+tile.w/2,tile.y+tile.h/2);
  menu_band_page_cb(3);menu_draw(-1);
  assert(!band_mask && frame[y][x]==GRID_BAND_UNSELECTED_BG);
  pixel_t old_selected=breeze_theme.band_selected_bg,old_unselected=breeze_theme.band_unselected_bg;
  breeze_theme.band_selected_bg=RGB565(10,130,70);
  breeze_theme.band_unselected_bg=RGB565(70,80,90);
  menu_invalidate_display();menu_draw(-1);
  assert(frame[y][x]==RGB565(70,80,90));
  click(tile.x+tile.w/2,tile.y+tile.h/2);
  assert(frame[y][x]==RGB565(10,130,70));
  menu_band_page_cb(3);
  breeze_theme.band_selected_bg=old_selected;breeze_theme.band_unselected_bg=old_unselected;
  menu_invalidate_display();menu_draw(-1);
  assert(frame[y][x]==old_unselected);
  puts("Live palette roles / band colors / header: PASS");
  puts("Select bands: RGB565 fills / touch toggle / Clean: PASS");
  menu_band_item_acb(0,NULL);if(band_count>1)menu_band_item_acb(1,NULL);
  menu_move_back(false);assert(menu_stack[menu_current_level]==menu_band_range);
  menu_keyboard_acb(KM_BAND_EXPANSION,NULL);strcpy(kp_buf,"10");edit_key(11);assert(band_expansion==10);
  click(350,155);assert(!band_visibility.draft && band_visibility.applied);
  h4_range_t expected=band_draft;unsigned saves_before=host_flash_requests;
  band_input_error=true;click(400,280);assert(host_flash_requests==saves_before&&ui_mode==UI_MENU);
  band_input_error=false;click(400,280);
  assert(host_flash_requests==saves_before+1&&host_flash_start==expected.start&&host_flash_stop==expected.stop);
  assert(ui_mode==UI_TUNE && !mb.active && !band_visibility.applied);
  assert(sweep_start==expected.start && sweep_stop==expected.stop);
  tune_menu(true);assert(!band_visibility.draft);
  click(350,155);click(400,280);assert(ui_mode==UI_TUNE && band_visibility.applied);
  puts("Show bands: themed toggle / Cancel / Apply / reopen: PASS");
  tune_menu(false);assert(ui_mode==UI_MENU && sweep_start==expected.start && sweep_stop==expected.stop);
  select_band(band_count>6?6:0);tick();ok=compare_full()&&ok;
  for(int m=RF_ANTENNA;m<RF_FILE;++m){rf_model=m;at.fresh=true;tick();ok=compare_full()&&ok;}
  ok=test_band_overlays()&&ok;
  test_multi();
  host_open_mode(H4_MODE_RESPONSE);
  rf_model=RF_FILTER;
  set_sweep_range(10000000,30000000);
  for(unsigned g=0;g<BR_GRAPH_COUNT;++g){
    assert(response_graph()==g);
    response_plot_cb(0);assert(ui_mode==UI_RESPONSE && plot_cache_response_owned());
    breeze_response_workspace_t *w=&breeze_plot_memory.response;
    assert(!w->ready);ui_tune_frame(true);assert(!w->ready); // reject previous sweep
    simulate_measurements();ui_tune_frame(true);
    assert(w->ready && w->marker==sweep_points/2 && w->live.graph==g);
    // The full 20m band projects into the current span. Find a background
    // pixel in that stripe, away from grid/markers/labels.
    int bx=h4_band_plot_x(w->live.range,14200000,FR_X,FR_W);
    unsigned shaded=0;for(int y=FR_Y+20;y<FR_Y+130;++y)shaded+=frame[y][bx]==breeze_theme.band_fill;
    assert(shaded>50);
    band_visibility.applied=false;response_graph_draw();
    for(int y=FR_Y+20;y<FR_Y+130;++y)assert(frame[y][bx]!=breeze_theme.band_fill);
    band_visibility.applied=true;response_graph_draw();
    assert(frame[FR_Y][FR_X]==breeze_theme.graph_grid || frame[FR_Y][FR_X]==breeze_theme.trace_1 || frame[FR_Y][FR_X]==breeze_theme.trace_2);
    click(FR_X+100,FR_Y+100);assert(w->marker<sweep_points/2);
    click(180,298);assert(w->zoom==2 && w->ready && sweep_stop-sweep_start==10000000);
    click(180,298);assert(w->zoom==4 && w->ready && sweep_stop-sweep_start==5000000);
    assert(w->live.range.start<14200000 && w->live.range.stop>14200000);
    bx=h4_band_plot_x(w->live.range,14200000,FR_X,FR_W);
    shaded=0;for(int y=FR_Y+20;y<FR_Y+130;++y)shaded+=frame[y][bx]==breeze_theme.band_fill;
    assert(shaded>50);
    click(180,298);assert(w->zoom==1 && w->ready && sweep_start==10000000 && sweep_stop==30000000);
    click(180,298);assert(w->zoom==2);
    unsigned writes=host_flash_requests, old_marker=w->marker;
    uint32_t zoom_start=sweep_start,zoom_stop=sweep_stop;
    if(g==0) {
      click(10,110);assert(w->scale_menu==1 && w->scale_draft==BR_SCALE_DEFAULT);
      click(358,175);assert(w->scale_draft==BR_SCALE_AUTO_BOTH);
      click(122,270);assert(!w->scale_menu && response_policy(0)==BR_SCALE_DEFAULT && host_flash_requests==writes);
      click(10,110);click(358,175);click(358,270);
      assert(!w->scale_menu && response_policy(0)==BR_SCALE_AUTO_BOTH && host_flash_requests==++writes);
      click(470,110);assert(w->scale_menu==2 && w->scale_draft==BR_SCALE_DEFAULT);
      click(122,175);click(358,270);
      assert(response_policy(1)==BR_SCALE_AUTO_MIN && host_flash_requests==++writes);
    } else assert(response_policy(0)==BR_SCALE_AUTO_BOTH && response_policy(1)==BR_SCALE_AUTO_MIN);
    click(470,110);assert(w->scale_menu==2);click(358,270);
    assert(!w->scale_menu && host_flash_requests==writes);
    assert(host_flash_start==10000000 && host_flash_stop==30000000);
    assert(sweep_start==zoom_start && sweep_stop==zoom_stop && w->marker==old_marker && w->ready);
    click(60,298);assert(ui_mode==UI_MENU && plot_cache_breeze_owned());
    assert(sweep_start==10000000 && sweep_stop==30000000);
    click(100,135);
  }
  puts("Response band overlays: ON / OFF / Zoom / all three graphs: PASS");
  button_t analysis_label={0};
  static const char *const analyses[]={"OFF","BPF","LPF","HPF","BSF"};
  for(unsigned a=0;a<BR_ANALYSIS_COUNT;++a){
    response_analysis_acb(0,&analysis_label);assert(strstr(analysis_label.label,analyses[a]));
    response_analysis_acb(0,NULL);
  }
  assert(h4_mode_view_for(H4_MODE_RESPONSE)->measure==BR_ANALYSIS_OFF);
  // Feed deterministic complex S21 measurements through the real UI
  // dispatch, then compare the left overlay and marker pixels with OFF.
  int previous_points=sweep_points;
  sweep_points=5;set_sweep_range(10000000,30000000);
  pixel_t old_auto=breeze_theme.marker_auto;
  breeze_theme.marker_auto=RGB565(255,0,255);
  h4_mode_view_for(H4_MODE_RESPONSE)->measure=BR_ANALYSIS_BPF;
  response_plot_cb(0);ui_tune_frame(true);
  const float test_db[]={-12,-4,-1,-5,-12};
  for(int i=0;i<sweep_points;++i){
    measured[1][i][0]=powf(10.0f,test_db[i]/20.0f);measured[1][i][1]=0;
    measured[0][i][0]=0.1f;measured[0][i][1]=0;
  }
  ui_tune_frame(true);
  breeze_response_workspace_t *rw=&breeze_plot_memory.response;
  assert(rw->filter.valid==3 && abs((int)rw->filter.low_hz-15000000)<=2 && abs((int)rw->filter.high_hz-23750000)<=2);
  assert(rw->marker==2);
  unsigned auto_pixels=0;
  for(int y=FR_Y;y<FR_Y+FR_H;++y)for(int x=FR_X;x<FR_X+FR_W;++x)
    if(frame[y][x]==breeze_theme.marker_auto)++auto_pixels;
  assert(auto_pixels>0);
  memcpy(reference,frame,sizeof(frame));
  h4_mode_view_for(H4_MODE_RESPONSE)->measure=BR_ANALYSIS_OFF;
  ui_tune_frame(true);assert(!rw->filter.valid && rw->marker==2);
  unsigned diff_left=0;
  for(int y=FR_Y+FR_H-53;y<FR_Y+FR_H-2;++y)for(int x=FR_X+2;x<FR_X+170;++x)
    if(frame[y][x]!=reference[y][x])++diff_left;
  assert(diff_left>0);
  for(int y=FR_Y;y<FR_Y+FR_H;++y)for(int x=FR_X;x<FR_X+FR_W;++x)
    assert(frame[y][x]!=breeze_theme.marker_auto);
  response_back();sweep_points=previous_points;breeze_theme.marker_auto=old_auto;
  puts("Frequency Response filter UI: live S21 / interpolated markers / overlay / OFF / independent M1: PASS");
  test_response_memory();
  puts("Frequency Response: 3 graphs / center M1 / touch / zoom / owner / scale menu / shared policies / Apply and Back: PASS");
  printf("UI redraw / Band Manager / RF models: %s\n",ok?"PASS":"FAIL");return ok?0:1;
}
#ifndef HEADLESS
static void title(SDL_Window *w){char t[160];snprintf(t,sizeof(t),"Breeze simulator | %s | offset %+0.1f%% | R %.0f ohm",rf_name(rf_model),detune*100,resistance);SDL_SetWindowTitle(w,t);}
static int interactive(void){
  if(SDL_Init(SDL_INIT_VIDEO)){fprintf(stderr,"SDL: %s\n",SDL_GetError());return 1;}
  SDL_Window *w=SDL_CreateWindow("Breeze simulator",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,960,640,SDL_WINDOW_RESIZABLE);
  SDL_Renderer *r=w?SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE):NULL;
  SDL_Texture *t=r?SDL_CreateTexture(r,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,LCD_WIDTH,LCD_HEIGHT):NULL;
  if(!t){fprintf(stderr,"SDL: %s\n",SDL_GetError());if(r)SDL_DestroyRenderer(r);if(w)SDL_DestroyWindow(w);SDL_Quit();return 1;}
  SDL_RenderSetLogicalSize(r,LCD_WIDTH,LCD_HEIGHT);title(w);bool run=true;static uint16_t native[LCD_HEIGHT][LCD_WIDTH];
  uint32_t next_band_tick=0;
  while(run){SDL_Event e;while(SDL_PollEvent(&e)){
    if(e.type==SDL_QUIT)run=false;
    else if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT&&!host_trace)click(e.button.x,e.button.y);
    else if(e.type==SDL_DROPFILE){if(rf_load(&rf_file,e.drop.file)){rf_model=RF_FILE;if(!file_range())rf_model=RF_ANTENNA;host_trace=false;at.fresh=true;}SDL_free(e.drop.file);title(w);}
    else if(e.type==SDL_KEYDOWN){SDL_Keycode key=e.key.keysym.sym;
      if(editing>=0){if(key>=SDLK_0 && key<=SDLK_9)edit_key(key-SDLK_0);else if(key==SDLK_RETURN)edit_key(11);else if(key==SDLK_ESCAPE)edit_key(10);else if(key==SDLK_BACKSPACE)edit_key(-1);continue;}
      if(host_trace && key!=SDLK_t && key!=SDLK_ESCAPE && key!=SDLK_F12)continue;
      switch(key){
      case SDLK_LEFT:case SDLK_DOWN:if(ui_mode==UI_TUNE)tune_lever(EVT_DOWN);else if(ui_mode==UI_MULTI)multi_lever(EVT_UP);else if(ui_mode==UI_RESPONSE)response_lever(EVT_DOWN);break;
      case SDLK_RIGHT:case SDLK_UP:if(ui_mode==UI_TUNE)tune_lever(EVT_UP);else if(ui_mode==UI_MULTI)multi_lever(EVT_DOWN);else if(ui_mode==UI_RESPONSE)response_lever(EVT_UP);break;
      case SDLK_RETURN:case SDLK_KP_ENTER:if(ui_mode==UI_MULTI)multi_lever(EVT_BUTTON_SINGLE_CLICK);else if(ui_mode==UI_RESPONSE)response_lever(EVT_BUTTON_SINGLE_CLICK);break;
      case SDLK_z:if(ui_mode==UI_TUNE)tune_zoom();else if(ui_mode==UI_RESPONSE)response_zoom();break;
      case SDLK_b:if(ui_mode==UI_TUNE)tune_menu(true);break;
      case SDLK_ESCAPE:if(host_trace){host_trace=false;at.fresh=true;break;}if(ui_mode==UI_TUNE)tune_menu(false);else if(ui_mode==UI_MULTI)multi_back();else if(ui_mode==UI_RESPONSE){if(breeze_plot_memory.response.memory_menu)response_memory_action(3);else if(breeze_plot_memory.response.scale_menu)response_scale_action(4);else response_back();}else if(host_cal){host_cal=false;menu_draw(-1);}else if(menu_current_level){menu_move_back(false);menu_draw(-1);}else if(host_launcher){host_open_mode(H4_MODE_SWR);menu_draw(-1);}else {host_show_launcher();menu_draw(-1);}break;
      case SDLK_t:if(ui_mode==UI_TUNE){host_trace=!host_trace;if(!host_trace)at.fresh=true;}break;
      case SDLK_f:if(rf_file.count){rf_model=RF_FILE;if(!file_range())rf_model=RF_ANTENNA;host_trace=false;}break;
      case SDLK_m:rf_model=(rf_model+1)%RF_FILE;if(ui_mode==UI_TUNE)at.fresh=true;break;
      case SDLK_s:change_setting(false);break;case SDLK_l:change_setting(true);break;
      case SDLK_LEFTBRACKET:detune=fmax(-0.2,detune-0.002);break;
      case SDLK_RIGHTBRACKET:detune=fmin(0.2,detune+0.002);break;
      case SDLK_MINUS:resistance=fmax(10,resistance-5);break;
      case SDLK_EQUALS:resistance=fmin(200,resistance+5);break;
      case SDLK_F12:h4_capture_screen();break;
      case SDLK_F5:if(ui_mode==UI_TUNE&&!host_trace)printf("Redraw: %s\n",compare_full()?"PASS":"FAIL");else if(ui_mode==UI_MULTI)printf("Redraw: %s\n",compare_multi_full()?"PASS":"FAIL");break;
      default:break;}title(w);}
  }if(host_trace)trace_preview();else if(ui_mode!=UI_MULTI || (int32_t)(SDL_GetTicks()-next_band_tick)>=0){tick();next_band_tick=SDL_GetTicks()+400;}for(int y=0;y<LCD_HEIGHT;++y)for(int x=0;x<LCD_WIDTH;++x){unsigned v=frame[y][x];native[y][x]=(uint16_t)((v<<8)|(v>>8));}
  SDL_UpdateTexture(t,NULL,native,LCD_WIDTH*2);SDL_RenderClear(r);SDL_RenderCopy(r,t,NULL,NULL);SDL_RenderPresent(r);SDL_Delay(33);}
  SDL_DestroyTexture(t);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return 0;
}
#endif
int main(int argc,char **argv){
  bool test=false;const char *shot=NULL;
  for(int i=1;i<argc;++i){
    if(!strcmp(argv[i],"--selftest"))test=true;
    else if(!strcmp(argv[i],"--screenshot") && i+1<argc)shot=argv[++i];
    else if(!strcmp(argv[i],"--bands") && i+1<argc)bands_path=argv[++i];
    else if(!strcmp(argv[i],"--touchstone") && i+1<argc){if(!rf_load(&rf_file,argv[++i]))return 2;rf_model=RF_FILE;}
    else {fprintf(stderr,"Unknown or incomplete option: %s\n",argv[i]);return 2;}
  }
  if(!init())return 2;
  if(test)return selftest();
  if(shot)return save_ppm(shot)?0:1;
#ifdef HEADLESS
  fprintf(stderr,"Use --selftest or --screenshot FILE.ppm\n");return 2;
#else
  return interactive();
#endif
}
