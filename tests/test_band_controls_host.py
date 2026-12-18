"""Exercise actual band-picker and range callbacks with the native bands module."""
from pathlib import Path
import os, shlex, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'ui.c').read_text()
def part(a,b):
 i=s.index(a); return s[i:s.index(b,i)]
head=r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "bands.h"
#define FREQUENCY_MIN 600u
#define FREQUENCY_MAX 2000000000u
#define UI_FUNCTION_CALLBACK(n) void n(uint16_t data)
#define UI_FUNCTION_ADV_CALLBACK(n) void n(uint16_t data,button_t *b)
#include <stdarg.h>
#define ARM_MATH_CM4 1
#define CHPRINTF_USE_FLOAT 0
#define S_MICRO "\x1d"
#define S_Hz "Hz"
#define _base_sequential_stream_methods void *write; void *read; int (*put)(void *,uint8_t); void *get;
typedef int msg_t;
#define MSG_OK 0
struct mock_vmt { _base_sequential_stream_methods };
typedef struct { const struct mock_vmt *vmt; } BaseSequentialStream;
#define streamPut(s,c) ((s)->vmt->put((s),(c)))
#define S_LARROW "<"
enum{MT_ADV_CALLBACK,MT_CALLBACK,MT_NEXT};
enum{BUTTON_ICON_NONE=-1,BUTTON_ICON_CHECK,BUTTON_ICON_NOCHECK};
enum{KM_BAND_EXPANSION,KM_BAND_START,KM_BAND_STOP};
typedef struct{char label[64];int icon;}button_t;
typedef struct{uint8_t type,data;const char *label;const void *reference;}menuitem_t;
static const h4_band_t *band_table;
static unsigned band_count,band_page,band_expansion=30;
static bool band_manual=true,band_quick=true,band_input_error;
static struct { bool draft, applied; } band_visibility={true,true};
static uint32_t band_mask;
static h4_range_t band_draft;
static menuitem_t band_picker[13];
static const menuitem_t menu_back[]={{MT_NEXT,0,NULL,NULL}};
static void menu_set_submenu(const menuitem_t *m){assert(m==band_picker);}
static char kp_buf[256];
'''
code=part('static bool band_auto_range(void)', 'static bool band_valid_range(void)')+part('static unsigned band_selected_count(', 'static void band_sync_plot(')+part('static void band_build_picker(void);','static void band_selection_label(')+part('static void input_band_range(', '\n#endif\n\nconst keypads_list keypads_mode_tbl')
main=r'''
static bool has(const char *label){
 for(unsigned i=0;i<13;i++){
  if(band_picker[i].type==MT_NEXT)return false;
  if(!strcmp(band_picker[i].label,label))return true;
 }
 assert(0);return false;
}
static void click(const char *label){
 for(unsigned i=0;i<13&&band_picker[i].type!=MT_NEXT;i++)if(!strcmp(band_picker[i].label,label)){
  assert(band_picker[i].type==MT_CALLBACK);menu_band_page_cb(band_picker[i].data);return;
 }
 assert(0);
}
static void expect(uint32_t a,uint32_t b){
 assert(band_draft.start==a&&band_draft.stop==b);
 button_t start={0},stop={0};char text[64];
 input_band_range(KM_BAND_START,&start);input_band_range(KM_BAND_STOP,&stop);
 plot_printf(text,sizeof(text),"Start\n%q" S_Hz,a);assert(!strcmp(start.label,text));
 plot_printf(text,sizeof(text),"Stop\n%q" S_Hz,b);assert(!strcmp(stop.label,text));
}
int main(void){
 band_table=h4_default_bands;band_count=h4_default_band_count;
 band_build_picker();assert(has("Clean")&&!has("All bands")&&has("Next page"));
 // The first visible band is selectable, but never draws a checkbox.
 menuitem_t first=band_picker[0];button_t tile={0};
 assert(band_tile_state(&first)==1);
 menu_band_item_acb(first.data,&tile);assert(tile.icon==BUTTON_ICON_NONE);
 assert(!strcmp(tile.label,band_table[first.data].name));
 menu_band_item_acb(first.data,NULL);assert(band_tile_state(&first)==2);
 menu_band_item_acb(first.data,&tile);assert(tile.icon==BUTTON_ICON_NONE);
 menu_band_item_acb(first.data,NULL);assert(band_tile_state(&first)==1);
 menuitem_t control={MT_CALLBACK,3,"Clean",menu_band_page_cb};
 assert(band_tile_state(&control)==0);
 first.data=band_count;assert(band_tile_state(&first)==0);
 menuitem_t show={MT_CALLBACK,0,"Show bands",menu_show_bands_cb};
 assert(band_tile_state(&show)==0 && band_visibility.draft);
 menu_show_bands_cb(0);assert(band_tile_state(&show)==0 && !band_visibility.draft && band_visibility.applied);
 menu_show_bands_cb(0);assert(band_tile_state(&show)==0 && band_visibility.draft);
 puts("Band tile states / no checkbox / Show bands draft: PASS");
 menu_band_item_acb(4,NULL);menu_band_item_acb(5,NULL);menu_band_item_acb(6,NULL);assert(band_selected_count()>0);
 expect(4900000,18655000);assert(!band_manual);
 button_t start={0},stop={0};
 input_band_range(KM_BAND_START,&start);input_band_range(KM_BAND_STOP,&stop);
 assert(!strcmp(start.label,"Start\n4.900 000 MHz"));
 assert(!strcmp(stop.label,"Stop\n18.655 000 MHz"));
 strcpy(kp_buf,"0");input_band_range(KM_BAND_EXPANSION,NULL);expect(7000000,14350000);
 strcpy(kp_buf,"30");input_band_range(KM_BAND_EXPANSION,NULL);expect(4900000,18655000);
 strcpy(kp_buf,"6000000");input_band_range(KM_BAND_START,NULL);assert(band_manual);expect(6000000,18655000);
 strcpy(kp_buf,"50");input_band_range(KM_BAND_EXPANSION,NULL);assert(!band_manual);expect(3500000,21525000);
 click("Next page");assert(has("All bands")&&!has("Clean")&&has("< Back"));
 click("< Back");assert(band_page==0&&has("Clean"));
 click("Next page");click("All bands");assert(!band_quick&&band_page==0&&has("Clean"));
 click("Clean");assert(!band_mask&&band_manual);expect(3500000,21525000);
 strcpy(kp_buf,"30");input_band_range(KM_BAND_EXPANSION,NULL);expect(3500000,21525000);
 click("Next page");assert(has("Quick bands"));click("Quick bands");assert(band_quick&&band_page==0);
 band_count=3;band_build_picker();assert(has("Clean")&&has("Next page"));
 click("Next page");assert(has("All bands"));click("All bands");assert(!band_quick&&band_page==0);
 band_count=h4_default_band_count;band_mask=0;band_expansion=30;menu_band_item_acb(6,NULL);assert(band_selected_count()==1);
 expect(9800000,18655000);
 strcpy(kp_buf,"0");input_band_range(KM_BAND_EXPANSION,NULL);expect(14000000,14350000);
 strcpy(kp_buf,"30");input_band_range(KM_BAND_EXPANSION,NULL);expect(9800000,18655000);
 band_count=2;
 strcpy(kp_buf,"50");input_band_range(KM_BAND_EXPANSION,NULL);assert(band_input_error&&band_expansion==30);expect(9800000,18655000);
 puts("Band controls: absolute expansion, zero, manual override, clean, pagination and invalid range OK.");
}
'''
launcher=part('const menuitem_t menu_top[] = {','#define MENU_STACK_DEPTH_MAX')
assert '{MT_CALLBACK,0,"Profi",menu_profi_open_cb}' in launcher
assert '{MT_SUBMENU,0,"Settings",menu_config}' not in launcher
assert 'SUB_PLOT_' not in s and 'sub_has_plot' not in s
fmt=(root/'chprintf.c').read_text()
formatter=fmt[fmt.index('// Enable [flags]'):]
with tempfile.TemporaryDirectory(prefix='breeze-band-controls-') as tmp:
 c=Path(tmp)/'test.c'; exe=Path(tmp)/'test'
 c.write_text(head+formatter+code+main)
 subprocess.run(shlex.split(os.environ.get('CC','cc'))+['-std=gnu11','-Wall','-Wextra','-Werror','-Wno-unused-const-variable','-no-pie','-fsanitize=address,undefined','-g','-I',str(root),str(c),str(root/'bands.c'),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
