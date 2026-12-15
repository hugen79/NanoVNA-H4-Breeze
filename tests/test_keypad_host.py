"""Host checks of H4 keypad functions with real raster fonts and stubbed LCD/firmware.
Run: python3 tests/test_keypad_host.py (requires a C compiler).
Not a substitute for building/testing the complete firmware.
"""
from pathlib import Path
import os
import shlex
import subprocess
import tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'ui.c').read_text()
def part(a,b):
 return s[s.index(a):s.index(b,s.index(a))]
head=r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define H4_GRID_MENU 1
#define LCD_WIDTH 480
#define LCD_HEIGHT 320
#define SPI_BUFFER_SIZE 2048
#define LCD_LINK_COLOR 25
#define LCD_FG_COLOR 0
#define LCD_BG_COLOR 1
#define NUMINPUT_LEN 12
#define TXTINPUT_LEN 255
#define S_ENTER "\x16"
#define S_LARROW "\x1A"
#define S_MICRO "\x1D"
#define SWEEP_ENABLE 1
#define __USE_RTC__ 1
#define RGB565(r,g,b) ((((g)&0x1c)<<11)|(((b)&0xf8)<<5)|((r)&0xf8)|(((g)&0xe0)>>5))
typedef uint16_t pixel_t;
static pixel_t background_color,spi_buffer[SPI_BUFFER_SIZE];
static int transfers, menu_redraws, normal_calls, callbacks, invalidations, touch_releases, outside_field;
static bool restrict_field, callback_closes;
static void region(int x,int y,int w,int h) {assert(x>=0&&y>=0&&w>0&&h>0&&x+w<=480&&y+h<=320);transfers++; if(restrict_field && (y<42||y+h>90)) outside_field++;}
static void lcd_fill(int x,int y,int w,int h){region(x,y,w,h);}
static void lcd_bulk(int x,int y,int w,int h){region(x,y,w,h);assert(w*h<=SPI_BUFFER_SIZE);}
static void lcd_bulk_finish(void){}
static void lcd_set_colors(int f,int b){(void)f;(void)b;}
/* Native branches must compile, but this harness tests only Breeze. */
#define LCD_MENU_TEXT_COLOR 1
#define LCD_MENU_ACTIVE_COLOR 2
#define LCD_MENU_COLOR 3
#define LCD_INPUT_TEXT_COLOR 4
#define LCD_INPUT_BG_COLOR 5
#define KEYBOARD_BUTTON_BORDER 1
#define BUTTON_BORDER_FALLING 2
#define BUTTON_BORDER_RISE 4
#define NUM_FONT_GET_WIDTH 20
#define NUM_FONT_GET_HEIGHT 22
#define FONT_WIDTH 7
#define FONT_GET_HEIGHT 11
#define FONT_STR_HEIGHT 13
#define FONT_STR_WIDTH(n) ((n)*FONT_WIDTH)
typedef struct{int fg,bg,border;}button_t;
static void ui_draw_button(int x,int y,int w,int h,button_t*b){(void)x;(void)y;(void)w;(void)h;(void)b;assert(!"unexpected native keypad");}
static void lcd_drawfont(int c,int x,int y){(void)c;(void)x;(void)y;assert(!"unexpected native keypad");}
static void lcd_drawchar_size(int c,int x,int y,int n){(void)c;(void)x;(void)y;(void)n;assert(!"unexpected native keypad");}
static void lcd_drawstring(int x,int y,const char*s){(void)x;(void)y;(void)s;assert(!"unexpected native keypad");}
static void lcd_drawstring_size(const char*s,int x,int y,int n){(void)s;(void)x;(void)y;(void)n;assert(!"unexpected native keypad");}
static int get_lines_count(const char*s){int n=1;while(*s)if(*s++=='\n')++n;return n;}

static void set_area_size(int w,int h){assert(w==0&&h==0);}
static void touch_wait_release(void){touch_releases++;}
static void menu_invalidate_display(void){invalidations++;}
static void breeze_header_begin(const char *title,int h){assert(title&&h==36);}
static void menu_draw(uint32_t mask){assert(mask==UINT32_MAX);menu_redraws++;}
static void ensure_selection(void){}
enum{UI_NORMAL,UI_MENU,UI_KEYPAD};
static int ui_mode,selection,keypad_mode,keyboard_temp,sweep_mode;
static bool keypad_from_menu, profi_active;
static int8_t keypad_menu_focus;
static char kp_buf[256];
static void ui_mode_normal(void){ui_mode=UI_NORMAL;normal_calls++;}
static void toggle_sweep(void){sweep_mode^=SWEEP_ENABLE;}
static void ui_keyboard_cb(uint16_t mode,void *b){assert(mode==keypad_mode&&b==NULL);callbacks++;if(callback_closes)ui_mode_normal();}
enum{KP_0,KP_1,KP_2,KP_3,KP_4,KP_5,KP_6,KP_7,KP_8,KP_9,KP_PERIOD,KP_MINUS,KP_BS,KP_k,KP_M,KP_G,KP_m,KP_u,KP_n,KP_p,KP_X1,KP_ENTER,KP_PERCENT,KP_EMPTY=255};
typedef struct{uint16_t x_offs,y_offs,width,height;} keypad_pos_t;
typedef struct{uint8_t size,type;struct{uint8_t pos,c;}buttons[];}keypads_t;
static const keypads_t *keypads;
'''
native_header=(root/'nanovna.h').read_text()
start=native_header.index('#define NUM_INPUT_HEIGHT')
geometry=native_header[start:native_header.index('\n#if _USE_FONT_',start)]
font='#define H4_UI_CCM_INIT\n'+part('#include "breeze_theme.h"','\nstatic bool menu_is_grid')+part('static void grid_fill(', '// Shared H4 status header:')
pretty=part('static bool sub_keep_word(', '// Choose a font for each line independently.')
keydata=part('enum {NUM_KEYBOARD, TXT_KEYBOARD};','// Get value from keyboard functions')
table=r'''
enum {KM_START, KM_STOP, KM_BAND_EXPANSION, KM_BAND_START, KM_BAND_STOP, KM_RTC_DATE, KM_RTC_TIME, KM_S1P_NAME, KM_FLOAT, KM_NFLOAT, KM_MKUFLOAT, KM_MFLOAT};
static const struct {int keypad_type; const char *name;} keypads_mode_tbl[]={
 {KEYPAD_FREQ,"START"},{KEYPAD_FREQ,"STOP"},{KEYPAD_PERCENT,"EXPANSION"},{KEYPAD_FREQ,"BAND START"},{KEYPAD_FREQ,"BAND STOP"},
 {KEYPAD_UFLOAT,"SET DATE\nYY MM DD"},{KEYPAD_UFLOAT,"SET TIME\nHH MM SS"},{KEYPAD_TEXT,"S1P"},{KEYPAD_FLOAT,"S21 OFFSET"},
 {KEYPAD_NFLOAT,"E-DELAY"},{KEYPAD_MKUFLOAT,"CABLE LENGTH"},{KEYPAD_MFLOAT,"TOP"}};
'''
funcs=part('#ifdef H4_GRID_MENU\n// Keep the existing key codes','static void ui_keypad_lever(')
tests=r'''
static void click_code(int c){for(int i=0;i<keypads->size;i++){if(keypads->buttons[i].c==c){keypad_click(i);return;}}assert(0);}
static void open(int origin,int mode){ui_mode=origin;selection=3;ui_mode_keypad(mode);assert(ui_mode==UI_KEYPAD&&kp_buf[0]==0);}
int main(void){
 // Every keyboard and focus state uses valid screen rectangles.
 for(unsigned m=0;m<sizeof(keypads_mode_tbl)/sizeof(keypads_mode_tbl[0]);m++){
  open(UI_MENU,m);for(int i=0;i<keypads->size;i++){selection=i;keypad_draw_button(i);}keypad_finish(K_CANCEL);assert(ui_mode==UI_MENU&&selection==3);
 }
 int n=callbacks; open(UI_MENU,KM_START);click_code(KP_1);click_code(KP_4);click_code(KP_PERIOD);click_code(KP_2);click_code(KP_M);assert(ui_mode==UI_MENU&&selection==3&&callbacks==n+1);assert(strtoul(kp_buf,NULL,10)==14200000);
 open(UI_NORMAL,KM_STOP);click_code(KP_7);click_code(KP_M);assert(ui_mode==UI_NORMAL);
 open(UI_MENU,KM_BAND_START);click_code(KP_7);click_code(KP_M);assert(ui_mode==UI_MENU);
 open(UI_MENU,KM_BAND_EXPANSION);click_code(KP_3);click_code(KP_0);click_code(KP_PERCENT);assert(ui_mode==UI_MENU&&!strcmp(kp_buf,"30"));
 open(UI_MENU,KM_START);n=callbacks;ui_keypad_touch(60,125);assert(!strcmp(kp_buf,"7"));ui_keypad_touch(1,125);assert(!strcmp(kp_buf,"7"));ui_keypad_touch(60,319);assert(!strcmp(kp_buf,"7"));ui_keypad_touch(330,66);assert(!*kp_buf&&ui_mode==UI_KEYPAD);ui_keypad_touch(420,66);assert(ui_mode==UI_MENU&&n==callbacks);
 open(UI_MENU,KM_START);restrict_field=true;draw_numeric_input("123456789012");restrict_field=false;assert(!outside_field);
 open(UI_MENU,KM_START);strcpy(kp_buf,"123456789012");click_code(KP_M);assert(ui_mode==UI_KEYPAD&&!strcmp(kp_buf,"123456789012"));keypad_finish(K_CANCEL); // no truncation or endless loop
 open(UI_MENU,KM_S1P_NAME);keyboard_temp=1;sweep_mode=0;ui_keypad_touch(420,66);assert(ui_mode==UI_MENU&&sweep_mode==SWEEP_ENABLE&&keyboard_temp==0);
 open(UI_MENU,KM_S1P_NAME);callback_closes=true;click_code('A');click_code(S_ENTER[0]);assert(ui_mode==UI_NORMAL);callback_closes=false;
 open(UI_MENU,KM_S1P_NAME);memset(kp_buf,'W',255);kp_buf[255]=0;draw_text_input(kp_buf);keypad_finish(K_CANCEL);
 printf("Keyboard navigation, geometry, clear/cancel, frequency units and filename tests passed; %d LCD transfers.\n",transfers);
}
'''
with tempfile.TemporaryDirectory(prefix="h4-keypad-") as temp:
    source=Path(temp)/"test.c"
    binary=Path(temp)/"test"
    source.write_text('#include <stdlib.h>\n'+head+geometry+font+pretty+keydata+table+funcs+tests)
    subprocess.run(shlex.split(os.environ.get("CC","cc"))+["-std=gnu11","-Wall","-Wextra","-Werror","-Wno-missing-braces","-Wno-unused-function","-no-pie","-fsanitize=address,undefined","-g","-I",str(root),str(source),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
