/* Included by the H4 UI and the headless renderer. */
#include "breeze_version.h"
#include "breeze_logo.h"

// Same strip discipline as launcher_icon, with 4 run bits and 3 coverage
// bits. A run can span both scan lines and DMA transfers.
static void about_art(int x,int y,int w,int h,const uint8_t *src,pixel_t ink){
  // About marks use plain RLE. Preserve both decoder states across strips.
  bool logo=src==about_logo;
  unsigned pending=AA_NO_RUN;
  int rows=SPI_BUFFER_SIZE/w,left=0;
  pixel_t color=GRID_BG;
  while(h){
    if(rows>h)rows=h;
    lcd_bulk_finish();
    for(int i=0;i<w*rows;i++){
      if(!left){
        unsigned c=logo?pair_next_run(&src,&pending,about_logo_pairs):*src++;
        left=(c>>4)+1;
        color=aa_mix(c&8?GRID_TEXT:ink,GRID_BG,((c&7)*15+3)/7);
      }
      spi_buffer[i]=color;
      left--;
    }
    lcd_bulk(x,y,w,rows);
    y+=rows;h-=rows;
  }
}

// Private marks keep the small font's fallback unchanged in all other menus.
static void about_line(int anchor,int cy,const char *s,pixel_t fg){
  int w=0;
  for(const unsigned char *p=(const unsigned char *)s;*p;){
    if (*p<=5) { w+=about_width[*p-1]; ++p; }
    else if (*p<0x80) { w+=aa_glyph(&aa_font_13,*p)->width; ++p; }
    else {
      const char *q=(const char *)p;
      uint16_t code;
      cjk_utf8_next(&q,&code);
      p=(const unsigned char *)q;
      w+=cjk_font_lookup(code)?CJK_GLYPH_WIDTH:aa_glyph(&aa_font_13,'?')->width;
    }
  }
  int x=anchor==32?32:anchor==240?240-w/2:anchor-w;
  pixel_t palette[16];aa_palette(palette,fg,GRID_BG);
  for(const unsigned char *p=(const unsigned char *)s;*p;){
    if(*p<=5){
      int j=*p-1;
      about_art(x,cy-7,about_width[j],15,about_marks+about_offset[j],fg);
      x+=about_width[j]; ++p;
    }else if(*p<0x80){
      x+=aa_draw_glyph(&aa_font_13,*p++,x,cy-7,palette);
    }else{
      const char *q=(const char *)p;
      uint16_t code;
      cjk_utf8_next(&q,&code);
      p=(const unsigned char *)q;
      if(cjk_font_lookup(code)){
        aa_draw_cjk(&aa_font_13,code,x,cy-7,fg,GRID_BG);
        x+=CJK_GLYPH_WIDTH;
      }else x+=aa_draw_glyph(&aa_font_13,'?',x,cy-7,palette);
    }
  }
}
static void about_static(void){
  static const char *const labels[]={"Breeze 固件","基础固件","平台",
    "扫描点数","显示","时间","电池"};
  grid_fill(0,36,LCD_WIDTH,LCD_HEIGHT-36,GRID_BG);
  about_art(84,39,312,58,about_logo,GRID_HIGHLIGHT);
  grid_text(240,106,"NanoVNA-H4",&aa_font_17,240,GRID_SECONDARY,GRID_BG);
  grid_fill(30,119,420,1,GRID_BORDER);
  grid_fill(30,266,420,1,GRID_BORDER);
  for(int i=0;i<7;i++)about_line(32,133+i*19,labels[i],GRID_SECONDARY);
#ifdef BREEZE_PATCH
  about_line(448,133,BREEZE_VERSION "  \003  " BREEZE_PATCH,GRID_HIGHLIGHT);
#else
  about_line(448,133,BREEZE_VERSION,GRID_HIGHLIGHT);
#endif
  about_line(448,152,"NanoVNA-H " BREEZE_BASE_VERSION,GRID_TEXT);
  about_line(448,171,"STM32F303  \003  Cortex-M4",GRID_TEXT);
  char buf[12];plot_printf(buf,sizeof buf,"%u",(unsigned)sweep_points);
  about_line(448,190,buf,GRID_TEXT);
  about_line(448,209,"480 \005 320",GRID_TEXT);
  about_line(240,282,"\002 2019\0042026 NanoVNA.com  \003  GPL",GRID_SECONDARY);
  about_line(240,302,"基于 \001DiSlord 和 \001edy555 的工作",GRID_SECONDARY);
}
static void about_live(const char *time,int mv,int *previous){
  if(time){
    grid_fill(190,221,258,15,GRID_BG);
    about_line(448,228,time,GRID_TEXT);
  }
  if(mv!=*previous){
    *previous=mv;
    char buf[16]="---";
    if(mv>0)plot_printf(buf,sizeof buf,"%u.%03u V",mv/1000,mv%1000);
    grid_fill(340,240,108,15,GRID_BG);
    about_line(448,247,buf,GRID_TEXT);
  }
}
