/* Native plot cache access tests: the real ownership and redraw dispatch
 * from plot.c, with a stub coordinate generator and LCD. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define NANOVNA_F303 1
#define __USE_BACKUP__ 1
#define BREEZE_USB 1
#define TRACES_MAX 4
#define STORED_TRACES 1
#define SWEEP_POINTS_MAX 401
#define TRACE_INVALID -1
#define MARKER_INVALID -1
#define X_MARKER_OFFSET 3
#define Y_MARKER_OFFSET 5
#define MARKER_HEIGHT 10
#define MARKER_WIDTH 7
#define MARKER_PICKUP_DISTANCE 10
#define CELLOFFSETX 5
#define WIDTH 450
#define LCD_BG_COLOR 0
#define VNA_MODE(x) false
#define TD_MARKER_TRACK 1
#define REDRAW_PLOT 1
#define REDRAW_AREA 2
#define REDRAW_MARKER 4
#define REDRAW_CELLS 8
#define REDRAW_BACKUP 16
#define REDRAW_CLRSCR 32
#define REDRAW_REFERENCE 64
#define REDRAW_GRID_VALUE 128
#define REDRAW_FREQUENCY 256
#define REDRAW_CAL_STATUS 512
#define REDRAW_BATTERY 1024
#define REDRAW_ALL (REDRAW_AREA|REDRAW_CLRSCR|REDRAW_FREQUENCY|REDRAW_CAL_STATUS|REDRAW_BATTERY)
static struct {bool enabled;} trace[TRACES_MAX]={{true},{true},{true},{true}};
static struct {bool enabled;uint16_t index;} markers[1]={{true,0}};
static int current_trace=0,active_marker=0,sweep_points=SWEEP_POINTS_MAX;
static unsigned props_mode, redraw_request,area_width=480;
static unsigned writes,draws,invalidations,backups,moves;
static bool usb;
static void request_to_redraw(uint16_t mask){redraw_request|=mask;}
static void invalidate_rect(int x,int y,int x1,int y1){(void)x;(void)y;(void)x1;(void)y1;++invalidations;}
static void set_marker_index(int m,int i){markers[m].index=i;++moves;}
static void markmap_all_markers(void);
static void trace_into_index(int t);
static void draw_all(void);
static void markmap_marker_area(void){}
static void markmap_all_refpos(void){}
static void force_set_markmap(void){}
static void lcd_set_background(int c){(void)c;}
static void lcd_clear_screen(void){}
static void draw_all_cells(void){++draws;}
static void draw_frequencies(void){}
static void draw_cal_status(void){}
static void draw_battery_status(void){}
static void update_backup_data(void){++backups;}
static bool breeze_usb_dialog_active(void){return usb;}
#include "cache_shared.inc"
static void markmap_all_markers(void){request_to_draw_marker(markers[0].index);}
static void trace_into_index(int t){
  ++writes;
  for(int i=0;i<SWEEP_POINTS_MAX;++i) trace_index[t][i]=(index_t){i,i+1};
}
static void expect_scratch_untouched(void){
  unsigned char *p=(unsigned char *)trace_index;
  for(size_t i=0;i<sizeof(trace_index);i++) assert(p[i]==0xa5);
}
static void test_blocked(void){
  unsigned old_w=writes,old_d=draws,old_i=invalidations,old_m=moves;
  request_to_redraw(REDRAW_ALL|REDRAW_PLOT|REDRAW_BACKUP);
  draw_all();plot_into_index();request_to_draw_marker(0);
  marker_search();marker_search_dir(0,1);redraw_marker(0);
  toogleStoredTrace(0);plot_debug_data(0,1,7);
  assert(distance_to_index(0,0,0,0)==0x7fffffff);
  assert(search_nearest_index(0,0,0)==-1 && getStoredTraces()==0);
  assert(writes==old_w && draws==old_d && invalidations==old_i && moves==old_m);
  expect_scratch_untouched();
}
int main(void){
  assert(sizeof(trace_index)==8020 && !plot_cache_readable());
  memset(trace_index,0xa5,sizeof(trace_index));test_blocked();assert(backups==0);
  plot_cache_set_native(true);assert(!plot_cache_readable());
  for(size_t i=0;i<sizeof(trace_index);++i)assert(((unsigned char *)trace_index)[i]==0);
  usb=true;draw_all();assert(!plot_cache_readable() && writes==0);
  request_to_redraw(REDRAW_BACKUP);
  draw_all();assert(backups==1);
  usb=false;draw_all();assert(plot_cache_readable() && writes==4 && draws==1);
  assert(distance_to_index(0,0,0,1)==0);
  toogleStoredTrace(0);assert(getStoredTraces()==1);
  assert(!memcmp(trace_index[0],trace_index[4],sizeof(trace_index[0])));
  plot_cache_set_native(true);assert(getStoredTraces()==1);
  plot_cache_set_native(false);assert(!plot_cache_readable() && !getStoredTraces());
  assert(plot_cache_breeze_owned());
  for(size_t i=0;i<sizeof(breeze_plot_memory);++i)
    assert(((const unsigned char *)&breeze_plot_memory)[i]==0);
  breeze_plot_memory.swr.tune.value[200]=1.25f;
  breeze_plot_memory.swr.multi.result[31].swr=125;
  plot_cache_set_native(false);
  assert(breeze_plot_memory.swr.tune.value[200]==1.25f);
  assert(breeze_plot_memory.swr.multi.result[31].swr==125);
  plot_cache_set_response();assert(plot_cache_response_owned() && !plot_cache_breeze_owned());
  for(size_t i=0;i<sizeof(breeze_plot_memory);++i)
    assert(((const unsigned char *)&breeze_plot_memory)[i]==0);
  breeze_plot_memory.response.memory[0]=42.0f;
  plot_cache_set_response();assert(breeze_plot_memory.response.memory[0]==42.0f);
  memset(trace_index,0xa5,sizeof(trace_index));test_blocked();
  plot_cache_set_antenna();assert(plot_cache_antenna_owned() && !plot_cache_response_owned() && !plot_cache_breeze_owned());
  for(size_t i=0;i<sizeof(breeze_plot_memory);++i)
    assert(((const unsigned char *)&breeze_plot_memory)[i]==0);
  memset(trace_index,0xa5,sizeof(trace_index));plot_cache_set_antenna();test_blocked();
  plot_cache_set_cable();assert(plot_cache_cable_owned() && !plot_cache_breeze_owned() && !plot_cache_antenna_owned());
  for(size_t i=0;i<sizeof(breeze_plot_memory);++i)assert(((const unsigned char *)&breeze_plot_memory)[i]==0);
  memset(trace_index,0xa5,sizeof(trace_index));plot_cache_set_cable();test_blocked();
  plot_cache_set_tdr();assert(plot_cache_tdr_owned() && !plot_cache_cable_owned() && !plot_cache_breeze_owned());
  memset(trace_index,0xa5,sizeof(trace_index));plot_cache_set_tdr();test_blocked();
  plot_cache_set_native(false);assert(!plot_cache_tdr_owned() && !plot_cache_antenna_owned() && !plot_cache_cable_owned());assert(plot_cache_breeze_owned() && !plot_cache_response_owned());
  for(size_t i=0;i<sizeof(breeze_plot_memory);++i)
    assert(((const unsigned char *)&breeze_plot_memory)[i]==0);
  memset(trace_index,0xa5,sizeof(trace_index));plot_cache_set_native(false);
  unsigned old_backups=backups;
  test_blocked();assert(backups==old_backups);plot_cache_set_native(true);draw_all();
  assert(plot_cache_readable() && writes==8 && getStoredTraces()==0);
  puts("Native cache: 8020-byte canary / background redraw / Stored Trace / rebuild: PASS");
  return 0;
}
