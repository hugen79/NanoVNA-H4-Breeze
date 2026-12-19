/* Modal picker from the Cable VF keypad. Read a page, close/unmount SD,
 * then draw: LCD and FatFs share spi_buffer. No persistent cable database. */
#include "breeze_plot_memory.h"
#define cp (breeze_plot_memory.cable_picker)
static bool cable_picker_row(const char *line,unsigned *skip) {
  if (!cable_preset_parse(line,&cp.scratch)) return false;
  if (*skip) {--*skip;return false;}
  if (cp.count==H4_CABLE_PAGE) return cp.more=true;
  cp.row[cp.count++]=cp.scratch;
  return false;
}
static void cable_picker_read(void) {
  cp.count=0;cp.more=cp.error=false;
  unsigned skip=cp.page*H4_CABLE_PAGE,len=0;
  bool overflow=false,done=false;
  char *line=cp.line;
  lcd_bulk_finish();
  if (f_mount(fs_volume,"",1)!=FR_OK) {cp.error=true;goto unmount;}
  if (f_open(fs_file,"/Settings/cables.ini",FA_OPEN_EXISTING|FA_READ)!=FR_OK) {cp.error=true;goto unmount;}
  while (!done) {
    UINT nr=0;
    char *buf=(char *)spi_buffer;
    if (f_read(fs_file,buf,128,&nr)!=FR_OK) {cp.error=true;break;}
    for (unsigned i=0;i<nr && !done;++i) {
      char c=buf[i];
      if (c=='\n') {
        if (!overflow) {line[len]=0;done=cable_picker_row(line,&skip);}
        len=0;overflow=false;
      } else if (!c || len>=H4_CABLE_LINE-1) overflow=true;
      else if (!overflow) line[len++]=c;
    }
    if (!nr) {if (len && !overflow) {line[len]=0;cable_picker_row(line,&skip);}break;}
  }
  if (f_close(fs_file)!=FR_OK) cp.error=true;
unmount:
  f_mount(NULL,"",0);
  if (cp.error) {cp.count=0;cp.more=false;}
}
// The same margins, gap, focus border and adaptive font as Breeze menus.
// A wide row retains full cable names; Band Manager's compact columns do not fit.
static sub_rect_t cable_picker_rect(unsigned i) {
  if (i<H4_CABLE_PAGE) return (sub_rect_t){SUB_X,SUB_Y+i*40,LCD_WIDTH-2*SUB_X,34};
  unsigned j=i-H4_CABLE_PAGE;
  return (sub_rect_t){j?243+(j-1)*118:SUB_X,282,j?113:231,33};
}
// Paint one row or footer control; focus movement must not erase the screen.
static void cable_picker_draw_item(unsigned i) {
  sub_rect_t r=cable_picker_rect(i);
  if (i<H4_CABLE_PAGE) {
    if (i>=cp.count) {grid_fill(r.x,r.y,r.w,r.h,GRID_BG);return;}
    bool focused=cp.focus==i;
    pixel_t bg=focused?GRID_SELECTED:GRID_TILE;
    menu_tile_paint(r.x,r.y,r.w,r.h,focused?2:1,focused?GRID_HIGHLIGHT:GRID_BORDER,bg);
    char v[12];unsigned n=cp.row[i].tenth;
    plot_printf(v,sizeof(v),"%u.%u%%",n/10,n%10);
    int name_w=r.w-106;
    const aa_font_t *font=band_tile_font(cp.row[i].name,name_w,r.h-4);
    int w=aa_width(font,cp.row[i].name);if(w>name_w)w=name_w;
    grid_text(r.x+8+w/2,r.y+r.h/2,cp.row[i].name,font,name_w,GRID_TEXT,bg);
    grid_text(r.x+r.w-49,r.y+r.h/2,v,&aa_font_22,82,GRID_GREEN,bg);
    return;
  }
  static const char *const labels[]={S_LARROW " Back","Prev","Next"};
  unsigned j=i-H4_CABLE_PAGE;
  bool active=j==0 || (j==1?cp.page!=0:cp.more);
  bool focused=cp.focus==i;
  pixel_t bg=focused && active?GRID_SELECTED:j==0?GRID_EXIT:GRID_TILE;
  menu_tile_paint(r.x,r.y,r.w,r.h,focused?2:1,focused?GRID_HIGHLIGHT:GRID_BORDER,bg);
  grid_text(r.x+r.w/2,r.y+r.h/2,labels[j],&aa_font_22,r.w-16,active?GRID_TEXT:GRID_SECONDARY,bg);
}
static void cable_picker_message(void) {
  grid_text(240,150,cp.error?"Cannot read cables.ini":"No valid cables",&aa_font_17,464,GRID_SECONDARY,GRID_BG);
}
static void cable_picker_open(void) {
  plot_cache_set_cable();memset(&cp,0,sizeof(cp));
  ui_mode=UI_CABLE_PICKER;menu_invalidate_display();
  cable_picker_read();cp.focus=cp.count?0:H4_CABLE_PAGE;
  menu_clear_gaps(false,H4_CABLE_PAGE+3,cable_picker_rect);
  breeze_header_begin("Select cable",36);
  for (unsigned i=0;i<H4_CABLE_PAGE;++i) cable_picker_draw_item(i);
  if (!cp.count) cable_picker_message();
  for (unsigned i=H4_CABLE_PAGE;i<H4_CABLE_PAGE+3;++i) cable_picker_draw_item(i);
}
static void cable_picker_action(unsigned item, bool keep_focus) {
  if (item<cp.count || item==H4_CABLE_PAGE) {
    bool chosen=item<cp.count;
    if (chosen) {
      unsigned n=cp.row[item].tenth;
      plot_printf(kp_buf,sizeof(kp_buf),"%u.%u",n/10,n%10);
    }
    plot_cache_set_native(false);ui_mode=UI_KEYPAD;selection=-1;
    // Use the ordinary VF confirmation callback and restore the menu focus.
    if (chosen) {keypad_finish(K_DONE);return;}
    menu_invalidate_display();grid_fill(0,0,LCD_WIDTH,LCD_HEIGHT,GRID_BG);
    draw_keypad();draw_numeric_area_frame();draw_numeric_input(kp_buf);return;
  }
  unsigned old_count=cp.count,old_focus=cp.focus;
  bool old_prev=cp.page!=0,old_more=cp.more;
  if (item==H4_CABLE_PAGE+1 && cp.page) --cp.page;
  else if (item==H4_CABLE_PAGE+2 && cp.more) ++cp.page;
  else return;
  cable_picker_read();
  // A lever click keeps its page control, even at the boundary. An inactive
  // control is a no-op until the lever moves; never select a cable by accident.
  cp.focus=keep_focus?item:cp.count?0:H4_CABLE_PAGE;
  // The header remains intact. Clear a previous empty-list message only if needed.
  if (!old_count) grid_fill(SUB_X,130,LCD_WIDTH-2*SUB_X,40,GRID_BG);
  unsigned rows=old_count>cp.count?old_count:cp.count;
  for (unsigned i=0;i<rows;++i) cable_picker_draw_item(i);
  if (!cp.count) cable_picker_message();
  for (unsigned i=H4_CABLE_PAGE;i<H4_CABLE_PAGE+3;++i)
    if ((old_focus!=cp.focus && (i==old_focus || i==cp.focus)) ||
        (i==H4_CABLE_PAGE+1 && old_prev!=(cp.page!=0)) ||
        (i==H4_CABLE_PAGE+2 && old_more!=cp.more)) cable_picker_draw_item(i);
}
static void cable_picker_touch(int x,int y) {
  if (!plot_cache_cable_owned()) return;
  for (unsigned i=0;i<H4_CABLE_PAGE+3;++i) {
    if (i>=cp.count && i<H4_CABLE_PAGE) continue;
    sub_rect_t r=cable_picker_rect(i);
    if (x>=r.x && x<r.x+r.w && y>=r.y && y<r.y+r.h) {
      touch_wait_release();cable_picker_action(i,false);return;
    }
  }
}
static void cable_picker_lever(uint16_t status) {
  if (!plot_cache_cable_owned()) return;
  if (status&EVT_BUTTON_SINGLE_CLICK) {cable_picker_action(cp.focus,true);return;}
  if (!(status&(EVT_UP|EVT_DOWN))) return;
  unsigned old_focus=cp.focus;
  do {
    cp.focus=(cp.focus+(status&EVT_UP?1:8))%9;
  } while ((cp.focus>=cp.count && cp.focus<H4_CABLE_PAGE) ||
           (cp.focus==H4_CABLE_PAGE+1 && !cp.page) ||
           (cp.focus==H4_CABLE_PAGE+2 && !cp.more));
  if (old_focus!=cp.focus) {
    cable_picker_draw_item(old_focus);
    cable_picker_draw_item(cp.focus);
  }
}
#undef cp
