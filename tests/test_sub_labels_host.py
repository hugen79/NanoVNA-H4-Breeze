"""Exercise the production frequency formatter and per-line layout with real fonts.
No physical LCD or ARM firmware build is implied by these host tests.
"""
from pathlib import Path
import os, shlex, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
ui=(root/'ui.c').read_text()
fmt=(root/'chprintf.c').read_text()
def part(s,a,b):
    start=s.index(a); return s[start:s.index(b,start)]
head=r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "cjk_font.h"
#include "fonts/h4_smooth_generated.h"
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
typedef uint16_t pixel_t;
typedef uint32_t freq_t;
typedef struct {int x,y,w,h;} sub_rect_t;
enum {ST_START,ST_STOP};
static freq_t sweep[2];
static freq_t get_sweep_frequency(int i){return sweep[i];}
'''
formatter=fmt[fmt.index('// Enable [flags]'):]
metrics=part(ui,'static const aa_glyph_t *aa_glyph(', 'static pixel_t aa_mix(')+part(ui,'static unsigned aa_cjk_scale(', 'static unsigned aa_cjk_advance(')+part(ui,'static unsigned aa_cjk_advance(', 'static void aa_draw_cjk(')+part(ui,'static int aa_line_width(', 'static void aa_line(')+part(ui,'static int get_lines_count(', 'static void ensure_selection(')
stub=r'''
static int rendered, heights[16], ys[16], widths[16], colors[16], clipped;
static void aa_line(const aa_font_t *font,const unsigned char *p,const unsigned char *end,int x,int y,int right,pixel_t *fg,pixel_t bg){
 (void)fg;(void)bg;assert(rendered<16);int w=aa_line_width(font,p,end);
 colors[rendered]=*fg;heights[rendered]=font->height;ys[rendered]=y;widths[rendered]=w;rendered++;
 if(x+w>right)clipped++;
}
static void reset(void){rendered=clipped=0;}
'''
layout=part(ui,'// One font policy for all Breeze menu buttons:', 'static void sub_draw(')
main=r'''
static void check(uint32_t a,uint32_t b,int width){
 char label[64], native[64];sweep[0]=a;sweep[1]=b;
 sub_sweep_label(label,sizeof(label),width);
 plot_printf(native,sizeof(native),"频段/范围\n%q" S_Hz " - %q" S_Hz,a,b);
 if(aa_width(&aa_font_13,strchr(native,'\n')+1)<=width)assert(!strcmp(label,native));
 assert(strlen(label)<sizeof(label));
 assert(aa_width(&aa_font_13,strchr(label,'\n')+1)<=width);
 reset();sub_label((sub_rect_t){0,0,width+16,64},label,8,width+8,0,1,1);
 assert(rendered==2&&!clipped&&heights[0]==22&&ys[0]>=2&&ys[1]>=ys[0]+heights[0]&&ys[1]+heights[1]<=62);
 printf("%s (%d px at 13; rendered %d/%d)\n",label,aa_width(&aa_font_13,strchr(label,'\n')+1),heights[0],heights[1]);
}
int main(void){
 const int w=214;
 char cal_label[64];
 const char *suffix=": 401p\nStart 50 kHz\nStop 900 MHz";
 sub_cal_file_label(cal_label,sizeof cal_label,w,"CABHIGH.CAL",suffix);
 assert(!strcmp(cal_label,"CABHIGH.CAL: 401p\nStart 50 kHz\nStop 900 MHz"));
 reset();sub_label((sub_rect_t){0,0,230,100},cal_label,8,222,0,1,1);assert(rendered==3&&!clipped);
 sub_cal_file_label(cal_label,sizeof cal_label,w,"WWWWWWWWWWWWWWWWWWWWWWWWWWWW.CAL",suffix);
 assert(strstr(cal_label,"...: 401p\nStart 50 kHz\nStop 900 MHz"));
 reset();sub_label((sub_rect_t){0,0,230,100},cal_label,8,222,0,1,1);assert(rendered==3&&!clipped);
 check(4900000,18655000,w);check(7000000,19500000,w);
 check(600,999,w);check(1000,999999,w);check(999999999,1000000000,w);
 check(1999999999,2000000000,w);check(1888888888,1999999999,w);
 // The exact Hz fallback fits for every possible sweep up to 2 GHz.
 int digit=0;for(int c='0';c<='9';c++)if(aa_glyph(&aa_font_13,c)->width>digit)digit=aa_glyph(&aa_font_13,c)->width;
 int worst=20*digit+aa_width(&aa_font_13," -  Hz");assert(worst<=w);printf("Exact Hz worst-case upper bound: %d / %d px\n",worst,w);
 char label[64];sweep[0]=1999999999;sweep[1]=2000000000;
 sub_sweep_label(label,sizeof(label),w);
 assert(strstr(label,"1.999999999-2.000000000GHz")||strstr(label,"1999999999 - 2000000000 Hz"));
 // Mixed units preserve every digit, even when the compact representation is needed.
 sweep[0]=999999999;sweep[1]=1000000000;
 sub_sweep_label(label,sizeof(label),w);
 assert(strstr(label,"999.999999MHz-1.000000000GHz")||strstr(label,"999999999 - 1000000000 Hz"));
 reset();sub_label((sub_rect_t){0,0,230,64},"Bands / range\nWWWWWWWWWWWWWWWWWW",8,222,0,1,1);
 assert(rendered==2&&!clipped&&heights[0]==22&&heights[1]==15);
 reset();sub_label((sub_rect_t){0,0,230,50},"C0: 101p\nStart 50kHz\nStop 900MHz",8,222,0,1,1);
 assert(rendered==3&&!clipped&&ys[2]+heights[2]<=48);
 reset();sub_label((sub_rect_t){0,0,466,82},"Bands\n40m + 30m + 20m\n7.000 000 MHz - 14.350 000 MHz",8,458,0,1,1);
 assert(rendered==3&&!clipped&&heights[0]==22&&heights[1]==22&&heights[2]==22);
 // Band range uses the same maximum-fit policy; preserve exact frequencies.
 // Bound every possible native representation through 2 GHz by the
 // largest digit width and the GHz format (10 digits per endpoint).
 int worst13=20*digit+aa_width(&aa_font_13,".   GHz - .   GHz");
 int digit17=0;for(int c='0';c<='9';c++)if(aa_glyph(&aa_font_17,c)->width>digit17)digit17=aa_glyph(&aa_font_17,c)->width;
 int worst17=20*digit17+aa_width(&aa_font_17,".   GHz - .   GHz");
 assert(worst13<=256&&worst17<=450);
 char full[40],tile[64];
 plot_printf(full,sizeof(full),"%q" S_Hz " - %q" S_Hz,1999999999u,2000000000u);
 assert(strlen(full)==37&&aa_width(&aa_font_13,full)<=256);
 plot_printf(tile,sizeof(tile),"Bands\nTest\n%s",full);
 reset();sub_label((sub_rect_t){0,0,466,82},tile,8,458,0,1,1);
 assert(rendered==3&&!clipped&&heights[0]==22&&heights[1]==22&&heights[2]==22);
 plot_printf(tile,sizeof(tile),"Stop\n%q" S_Hz,1999999999u);
 reset();sub_label((sub_rect_t){0,0,231,60},tile,8,223,0,1,1);
 assert(rendered==2&&!clipped&&heights[0]==22&&heights[1]==22);
 printf("Native range worst-case width: %d / 256 px (13), %d / 450 px (17)\n",worst13,worst17);
 reset();sub_label((sub_rect_t){6,107,233,65},"Measure\nVelocity factor",14,231,0,1,1);
 assert(rendered==2&&!clipped&&heights[0]==22&&heights[1]==22&&ys[1]+heights[1]<=170&&colors[0]==1&&colors[1]==1);
 reset();sub_label((sub_rect_t){241,177,233,65},"Measure cable\nCH0 - Cable - SHORT",249,466,0,1,2);
 assert(rendered==2&&!clipped&&heights[0]==22&&ys[1]+heights[1]<=240&&colors[0]==1&&colors[1]==2);
 reset();sub_label((sub_rect_t){6,247,233,65},"Back",14,231,0,1,2);
 assert(rendered==1&&!clipped&&heights[0]==22);
 // Width and height force the same 22 -> 17 -> 13 policy, with no overflow.
 reset();sub_label((sub_rect_t){0,0,231,23},"Back",8,223,0,1,1);
 assert(rendered==1&&!clipped&&heights[0]==18&&ys[0]>=2&&ys[0]+heights[0]<=21);
 reset();sub_label((sub_rect_t){0,0,231,19},"Back",8,223,0,1,1);
 assert(rendered==1&&!clipped&&heights[0]==15&&ys[0]==2);
 reset();sub_label((sub_rect_t){0,0,231,40},"Measure\nCable length",8,223,0,1,1);
 assert(rendered==2&&!clipped&&heights[0]==18&&heights[1]==15&&ys[1]+heights[1]<=38);
 reset();sub_label((sub_rect_t){0,0,468,65},"Frequency range\n100 kHz - 100 MHz",8,460,0,1,1);
 assert(rendered==2&&!clipped&&colors[0]==1&&colors[1]==1&&heights[0]==22&&heights[1]==22);
 reset();sub_label((sub_rect_t){0,0,233,65},"Velocity factor\n69.5%",8,225,0,1,1);
 assert(rendered==2&&!clipped&&colors[0]==1&&colors[1]==1&&heights[0]==22&&heights[1]==22);
 const char *tiles[]={"Sweep Points\n401","Bandwidth\n1000 Hz","Output power\nAuto","Enhanced Response\nOFF","Enhanced Response\nON","Calibration\nNot set","C0: 401p\nStart 999.999 MHz\nStop 2.000 GHz"};
 for(unsigned i=0;i<sizeof(tiles)/sizeof(tiles[0]);++i){
   reset();sub_label((sub_rect_t){6,37,233,100},tiles[i],14,231,0,1,1);
   assert(!clipped&&rendered==get_lines_count(tiles[i])&&ys[rendered-1]+heights[rendered-1]<=135);
 }
 puts("Per-line font and original frequency formatting tests passed.");
}
'''
# The production stimulus menu must be identical to its original item list.
menu=part(ui,'const menuitem_t menu_stimulus[] = {','const menuitem_t menu_marker_sel[]')
assert 'Bands / range' not in menu and menu.count('MT_ADV_CALLBACK')==8
assert 'menu_band_open_cb' in part(ui,'static const menuitem_t menu_mode_actions[]={','static const menuitem_t menu_mode_cable[]')
with tempfile.TemporaryDirectory(prefix='breeze-sub-labels-') as td:
    source=Path(td)/'test.c';binary=Path(td)/'test'
    source.write_text(head+formatter+metrics+stub+layout+main)
    subprocess.run(shlex.split(os.environ.get('CC','cc'))+['-std=gnu11','-Wall','-Wextra','-Werror','-Wno-unused-const-variable','-fsanitize=address,undefined','-g','-no-pie','-I',str(root),str(source),str(root/'cjk_font.c'),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
