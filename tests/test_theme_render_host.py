"""Compile actual shared service-screen color dispatch with a tiny LCD stub.
This checks palette isolation and colors, not target LCD timing or font rendering.
"""
from pathlib import Path
import os, shlex, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
ui=(root/'ui.c').read_text()
a=ui.index('// Shared service screens retain'); b=ui.index('static uint32_t menu_selection_mask',a)
helpers=ui[a:b]
source=r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#define RGB565(r,g,b) ((((g)&0x1c)<<11)|(((b)&0xf8)<<5)|((r)&0xf8)|(((g)&0xe0)>>5))
#include "breeze_theme.h"
typedef uint16_t pixel_t;
static breeze_theme_t breeze_theme=BREEZE_THEME_DEFAULT;
static bool profi_active;
static pixel_t foreground_color,background_color;
#define LCD_WIDTH 480
#define LCD_HEIGHT 320
#define MESSAGE_BOX_WIDTH 180
#define FONT_STR_HEIGHT 11
#define REDRAW_AREA 1
 enum {LCD_FG_COLOR,LCD_BG_COLOR,LCD_MENU_TEXT_COLOR,LCD_MENU_COLOR,LCD_TRACE_2_COLOR,LCD_INTERP_CAL_COLOR,LCD_GRID_COLOR,LCD_SWEEP_LINE_COLOR};
static pixel_t native[]={11,22,33,44,55,66,77,88};
#define GET_PALTETTE_COLOR(i) native[i]
static unsigned fills,strings,redraws;
static pixel_t fill_colors[8],text_colors[2];
static void lcd_set_colors(uint16_t fg,uint16_t bg){foreground_color=native[fg];background_color=native[bg];}
static void lcd_fill(int x,int y,int w,int h){assert(x>=0&&y>=0&&w>0&&h>0&&x+w<=480&&y+h<=320&&fills<8);fill_colors[fills++]=background_color;}
static void lcd_drawstring(int x,int y,const char *text){assert(x>=0&&y>=0&&text&&strings<2);text_colors[strings++]=foreground_color;}
static void request_to_redraw(unsigned f){assert(f==REDRAW_AREA);++redraws;}
'''+helpers+r'''
int main(void){
  breeze_theme.text=101;breeze_theme.menu_background=102;breeze_theme.accent=103;
  breeze_theme.button=104;breeze_theme.border=105;breeze_theme.header=106;
  breeze_theme.cal_int=107;breeze_theme.swr_good=108;breeze_theme.swr_bad=109;
  breeze_legacy_colors(LCD_FG_COLOR,LCD_BG_COLOR);assert(foreground_color==101&&background_color==102);
  breeze_legacy_colors(LCD_TRACE_2_COLOR,LCD_BG_COLOR);assert(foreground_color==103&&background_color==102);
  breeze_legacy_colors(LCD_MENU_TEXT_COLOR,LCD_MENU_COLOR);assert(foreground_color==101&&background_color==104);
  assert(breeze_message_draw("Header","Body")&&fills==3&&strings==2&&redraws==1);
  assert(fill_colors[0]==105&&fill_colors[1]==104&&fill_colors[2]==102&&text_colors[0]==101&&text_colors[1]==101);
  assert(breeze_tile_stripe(LCD_INTERP_CAL_COLOR)==107);
  assert(breeze_capture_feedback(true)==108&&breeze_capture_feedback(false)==109);
  assert(ui_sweep_progress_color(false)==103&&ui_sweep_progress_color(true)==106);
  fills=0;
  assert(breeze_browser_button(0,40,120,30,1,true,false,true)&&fills==5);
  assert(fill_colors[0]==103&&fill_colors[4]==breeze_theme.button_selected&&foreground_color==101);
  fills=0;
  assert(breeze_browser_button(0,40,120,30,1,false,true,false)&&fills==4);
  assert(fill_colors[0]==105&&background_color==breeze_theme.cal_off&&foreground_color==breeze_theme_marker_ink(breeze_theme.cal_off));
  fills=3;
  profi_active=true;
  assert(!breeze_browser_button(0,40,120,30,1,true,false,true)&&fills==3);
  breeze_legacy_colors(LCD_FG_COLOR,LCD_BG_COLOR);assert(foreground_color==11&&background_color==22);
  assert(!breeze_message_draw("Header","Body")&&fills==3&&strings==2&&redraws==1);
  assert(breeze_capture_feedback(true)==RGB565(70,210,110));
  assert(breeze_capture_feedback(false)==RGB565(240,55,55));
  assert(ui_sweep_progress_color(false)==88&&ui_sweep_progress_color(true)==77);
  assert(native[LCD_INTERP_CAL_COLOR]==66);
  puts("Service screens / browser / dialogs / calibration stripe / sweep progress / native isolation: PASS");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    c=Path(tmp)/'test.c'; exe=Path(tmp)/'test'; c.write_text(source)
    subprocess.run(shlex.split(os.environ.get('CC','cc'))+['-std=c11','-Wall','-Wextra','-Werror','-I',str(root),str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
