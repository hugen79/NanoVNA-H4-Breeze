/* H4 dedicated Frequency Response screen. Included only by ui.c or the
 * host renderer harness. Uses the existing sweep data and LCD tile buffer. */
#define FR_X 29
#define FR_Y 51
#define FR_W 422
#define FR_H 210
#define FR_TILE_W (SPI_BUFFER_SIZE/FR_H)
_Static_assert(FR_TILE_W>0, "Response tile must fit SPI buffer");
#define fr (breeze_plot_memory.response)

static bool response_finite(float value) {
  uint32_t bits; memcpy(&bits,&value,sizeof(bits));
  return (bits&0x7f800000u)!=0x7f800000u;
}
static int response_x(unsigned i) {
  return FR_X+(int)((i*(FR_W-1)+(fr.live.points-1)/2)/(fr.live.points-1));
}
static unsigned response_policy(unsigned c) {
  const h4_mode_range *r=h4_mode_range_for(H4_MODE_RESPONSE);
  unsigned policy=c?r->swr_limit:r->swr_scale;
  return policy<BR_SCALE_COUNT?policy:BR_SCALE_DEFAULT;
}
static int response_y(float value,unsigned channel) {
  const breeze_response_axis_t *a=&fr.axis[channel];
  if (!response_finite(value) || value<a->lo || value>a->hi || a->hi<=a->lo) return -1;
  return (int)((a->hi-value)/(a->hi-a->lo)*(FR_H-1)+0.5f);
}
static void response_pixel(int x,int y,int left,int w,pixel_t color) {
  if ((unsigned)(x-left)<(unsigned)w && (unsigned)y<FR_H)
    spi_buffer[y*w+x-left]=color;
}
static void response_line(int x0,int y0,int x1,int y1,int left,int w,pixel_t color) {
  int dx=x1-x0,dy=y1-y0,sy=1;
  if (dy<0) {dy=-dy;sy=-1;}
  int err=dx-dy;
  for (;;) {
    response_pixel(x0,y0,left,w,color);
    if (x0==x1 && y0==y1) break;
    int e=2*err;
    if (e>-dy) {err-=dy;++x0;}
    if (e<dx) {err+=dx;y0+=sy;}
  }
}
static void response_overlay_text(int left,int w,int x,int cy,const char *s,pixel_t fg) {
  const aa_font_t *font=&aa_font_13;
  int y=cy-font->height/2;
  for (;*s && x<left+w;++s) {
    const aa_glyph_t *g=aa_glyph(font,(unsigned char)*s);
    if (x+g->width>left) {
      const uint8_t *p=font->data+g->offset;
      unsigned n=0,count=g->width*font->height;
      while (n<count) {
        unsigned code=*p++,run=(code>>4)+1;
        if (run>count-n) break;
        while (run--) {
          int px=x+n%g->width-left,py=y+n/g->width;
          if ((unsigned)px<(unsigned)w && (unsigned)py<FR_H && (code&15)) {
            pixel_t *dst=&spi_buffer[py*w+px];
            *dst=aa_mix(fg,*dst,code&15);
          }
          ++n;
        }
      }
    }
    x+=g->width;
  }
}
static void response_marker(int left,int w,unsigned channel) {
  int x=response_x(fr.marker)-X_MARKER_OFFSET;
  if (x>=left+w || x+MARKER_WIDTH<=left) return;
  int y=response_y(fr.value[channel][fr.marker],channel);
  if (y<0) return;
  bool reverse=y<Y_MARKER_OFFSET;
  y+=reverse?1:-Y_MARKER_OFFSET;
  const uint8_t *plate=reverse?MARKER_RBITMAP(0):MARKER_BITMAP(0);
  const uint8_t *symbol=reverse?MARKER_RBITMAP(1):MARKER_BITMAP(1);
  const pixel_t color=breeze_theme.marker_manual,ink=breeze_theme_marker_ink(color);
  for (int r=0;r<MARKER_HEIGHT;++r) for (int c=0;c<MARKER_WIDTH;++c) {
    int k=r*((MARKER_WIDTH+7)/8)+c/8;
    unsigned mask=0x80u>>(c%8);
    if (plate[k]&mask) response_pixel(x+c,y+r,left,w,color);
    if (symbol[k]&mask) response_pixel(x+c,y+r,left,w,ink);
  }
}
static unsigned response_analysis(void) {
  unsigned a=h4_mode_view_for(H4_MODE_RESPONSE)->measure;
  return a<BR_ANALYSIS_COUNT?a:BR_ANALYSIS_OFF;
}
/* Same marker plate as M1, with compact L/H/C glyphs (5x7). Auto
 * markers belong to S21 only and never update the manual marker. */
static void response_cut_marker(int left,int w,uint32_t hz,unsigned letter) {
  int y=response_y(fr.filter.level_db,0);
  if (y<0 || hz<fr.live.range.start || hz>fr.live.range.stop) return;
  int x=FR_X+(int)(((float)(hz-fr.live.range.start)/(float)(fr.live.range.stop-fr.live.range.start))*(FR_W-1)+0.5f)-X_MARKER_OFFSET;
  if (x>=left+w || x+MARKER_WIDTH<=left) return;
  bool reverse=y<Y_MARKER_OFFSET;
  y+=reverse?1:-Y_MARKER_OFFSET;
  const uint8_t *plate=reverse?MARKER_RBITMAP(0):MARKER_BITMAP(0);
  const pixel_t color=breeze_theme.marker_auto,ink=breeze_theme_marker_ink(color);
  static const uint8_t letters[3][7]={
    {16,16,16,16,16,16,31}, // L
    {17,17,17,31,17,17,17}, // H
    {14,17,16,16,16,17,14}  // C
  };
  for (int r=0;r<MARKER_HEIGHT;++r) for (int c=0;c<MARKER_WIDTH;++c) {
    int k=r*((MARKER_WIDTH+7)/8)+c/8;
    if (plate[k]&(0x80u>>(c%8))) response_pixel(x+c,y+r,left,w,color);
  }
  int gx=x+(MARKER_WIDTH-5)/2,gy=y+(reverse?MARKER_HEIGHT-9:2);
  for(int r=0;r<7;++r) for(int c=0;c<5;++c)
    if(letters[letter][r]&(16u>>c)) response_pixel(gx+c,gy+r,left,w,ink);
}
static void response_cut_label(char *s,unsigned size,const char *name,bool valid,uint32_t hz) {
  if(valid) plot_printf(s,size,"%s: %qHz",name,hz);
  else plot_printf(s,size,"%s: ---",name);
}
/* Memory uses its own sweep frequencies, not the live sample indices.
 * Draw native saved segments so a narrow saved resonance is not lost
 * when the current sweep uses fewer points. */
static bool response_memory_matches(void) {
  return fr.memory_valid && fr.memory_visible && fr.stored.points>=2 &&
         fr.stored.points<=BR_POINTS_MAX && fr.stored_trace<2 &&
         (fr.stored_trace==0 || fr.stored.graph==fr.live.graph) &&
         fr.stored.range.start<fr.stored.range.stop &&
         fr.live.range.start<fr.live.range.stop &&
         fr.stored.range.start<=fr.live.range.stop && fr.stored.range.stop>=fr.live.range.start;
}
static const char *response_memory_name(void) {
  return fr.stored_trace==0?"S21 LogMag":response_second_names[fr.stored.graph];
}
static float response_memory_x(uint32_t hz) {
  float offset=hz>=fr.live.range.start?(float)(hz-fr.live.range.start):-(float)(fr.live.range.start-hz);
  return FR_X+offset*(FR_W-1)/(float)(fr.live.range.stop-fr.live.range.start);
}
static void response_memory_draw(int left,int w) {
  if(!response_memory_matches()) return;
  const breeze_response_sweep_t *s=&fr.stored;
  unsigned c=fr.stored_trace;
  // Binary search for the first segment intersecting this tile, with a
  // one-pixel guard for the rounded coordinates used by the rasterizer.
  unsigned lo=1,hi=s->points;
  while(lo<hi) {
    unsigned mid=(lo+hi)/2;
    if(response_memory_x(breeze_response_frequency(s,mid))<left-1)lo=mid+1;
    else hi=mid;
  }
  for(unsigned i=lo;i<s->points;++i) {
    uint32_t fa=breeze_response_frequency(s,i-1),fb=breeze_response_frequency(s,i);
    if(fb<fr.live.range.start)continue;
    if(fa>fr.live.range.stop)break;
    float xa=response_memory_x(fa),xb=response_memory_x(fb);
    if(xa>=left+w+1)break;
    float a=fr.memory[i-1],b=fr.memory[i];
    if(!response_finite(a)||!response_finite(b))continue;
    if(c && s->graph==BR_GRAPH_S21_SWR && (a<1.0f||b<1.0f))continue;
    // As with the live curve, do not draw a false line across the phase seam.
    if(c && s->graph==BR_GRAPH_S21_PHASE && (a-b>180.0f||b-a>180.0f))continue;
    if(fa<fr.live.range.start) {
      if(!breeze_response_memory_at(&fr,fr.live.range.start,&a))continue;
      xa=FR_X;
    }
    if(fb>fr.live.range.stop) {
      if(!breeze_response_memory_at(&fr,fr.live.range.stop,&b))continue;
      xb=FR_X+FR_W-1;
    }
    if(!breeze_response_clip(&fr.axis[c],&xa,&a,&xb,&b))continue;
    int y0=response_y(a,c),y1=response_y(b,c);
    if(y0>=0 && y1>=0)response_line((int)(xa+0.5f),y0,(int)(xb+0.5f),y1,left,w,breeze_theme.trace_memory);
  }
}
static void response_graph_draw(void) {
  char labels[3][28];
  int label_width=0;
  if (fr.ready) {
    plot_printf(labels[0],sizeof(labels[0]),"M1: %qHz",breeze_response_frequency(&fr.live,fr.marker));
    for (unsigned c=0;c<2;++c) {
      float v=fr.value[c][fr.marker];
      const char *unit=c==0 || fr.live.graph==BR_GRAPH_S21_S11?"dB":
                       fr.live.graph==BR_GRAPH_S21_PHASE?"deg":"SWR";
      if (response_finite(v)) plot_printf(labels[c+1],sizeof(labels[0]),"%.2f %s",v,unit);
      else strcpy(labels[c+1],"---");
    }
    for (unsigned i=0;i<3;++i) {
      int n=aa_width(&aa_font_13,labels[i]);if (n>label_width) label_width=n;
    }
  } else {
    strcpy(labels[0],"M1: ---");strcpy(labels[1],"---");strcpy(labels[2],"---");
    label_width=aa_width(&aa_font_13,labels[0]);
  }
  char analysis_labels[3][28];
  unsigned analysis=response_analysis(), analysis_rows=0;
  int analysis_width=0;
  unsigned cuts=fr.ready?fr.filter.valid:0;
  if(analysis==BR_ANALYSIS_BPF || analysis==BR_ANALYSIS_BSF) {
    response_cut_label(analysis_labels[0],sizeof(analysis_labels[0]),"FL",cuts&BR_CUT_LOW,fr.filter.low_hz);
    response_cut_label(analysis_labels[1],sizeof(analysis_labels[1]),"FH",cuts&BR_CUT_HIGH,fr.filter.high_hz);
    bool bw=cuts==(BR_CUT_LOW|BR_CUT_HIGH) && fr.filter.high_hz>fr.filter.low_hz;
    response_cut_label(analysis_labels[2],sizeof(analysis_labels[2]),"BW",bw,bw?fr.filter.high_hz-fr.filter.low_hz:0);
    analysis_rows=3;
  } else if(analysis==BR_ANALYSIS_LPF || analysis==BR_ANALYSIS_HPF) {
    bool low=analysis==BR_ANALYSIS_HPF;
    response_cut_label(analysis_labels[0],sizeof(analysis_labels[0]),"Fc",cuts&(low?BR_CUT_LOW:BR_CUT_HIGH),low?fr.filter.low_hz:fr.filter.high_hz);
    analysis_rows=1;
  }
  for(unsigned i=0;i<analysis_rows;++i) {
    int n=aa_width(&aa_font_13,analysis_labels[i]);if(n>analysis_width)analysis_width=n;
  }
  const int right=FR_X+FR_W-5,overlay_top=FR_H-53;
  const int analysis_left=FR_X+5,analysis_top=FR_H-5-16*analysis_rows;
  unsigned opacity=(breeze_theme.overlay_opacity*15u+50u)/100u;
  if (opacity>15) opacity=15;
  uint32_t visible=h4_band_visible_mask(band_table,band_count,fr.live.range,band_visibility.applied);
  lcd_bulk_finish();
  for (int left=FR_X;left<FR_X+FR_W;left+=FR_TILE_W) {
    int w=FR_X+FR_W-left;if (w>FR_TILE_W) w=FR_TILE_W;
    for (int x=0;x<w;++x) spi_buffer[x]=breeze_theme.graph_background;
    for (unsigned i=0;i<band_count;++i) {
      if (!(visible&(UINT32_C(1)<<i))) continue;
      int lo=h4_band_plot_x(fr.live.range,band_table[i].start,FR_X,FR_W)-left;
      int hi=h4_band_plot_x(fr.live.range,band_table[i].stop,FR_X,FR_W)-left;
      if (lo<0) lo=0;
      if (hi>=w) hi=w-1;
      for (int x=lo;x<=hi;++x) spi_buffer[x]=breeze_theme.band_fill;
    }
    for (int y=1;y<FR_H;++y) memcpy(spi_buffer+y*w,spi_buffer,w*sizeof(pixel_t));
    for (int i=0;i<=10;++i) {
      int x=FR_X+(FR_W-1)*i/10;
      if (x>=left && x<left+w) for (int y=0;y<FR_H;++y) response_pixel(x,y,left,w,breeze_theme.graph_grid);
    }
    for (int i=0;i<=6;++i) {
      int y=(FR_H-1)*i/6;
      for (int x=left;x<left+w;++x) response_pixel(x,y,left,w,breeze_theme.graph_grid);
    }
    for (unsigned i=0;i<band_count;++i) {
      if (!(visible&(UINT32_C(1)<<i))) continue;
      int lo=h4_band_plot_x(fr.live.range,band_table[i].start,FR_X,FR_W);
      int hi=h4_band_plot_x(fr.live.range,band_table[i].stop,FR_X,FR_W);
      if (lo>=left+w || hi<left) continue;
      if (lo+5+aa_width(&aa_font_13,band_table[i].name)<=hi)
        response_overlay_text(left,w,lo+5,11,band_table[i].name,breeze_theme.band_text);
    }
    if (fr.ready) {
      response_memory_draw(left,w);
      // Each segment is considered only in the tiles it intersects. The
      // input has at most 401 points; no additional framebuffer is needed.
      for (unsigned c=0;c<2;++c) {
        pixel_t color=c?breeze_theme.trace_2:breeze_theme.trace_1;
        // Start near the first intersecting segment instead of rescanning
        // all preceding points for every tile. Include one rounding guard.
        int first=(left-FR_X)*(fr.live.points-1)/(FR_W-1)-1;
        if(first<1) first=1;
        for (unsigned i=first;i<fr.live.points;++i) {
          int x0=response_x(i-1),x1=response_x(i);
          if (x1<left) continue;
          if (x0>=left+w) break;
          float a=fr.value[c][i-1],b=fr.value[c][i];
          if (!response_finite(a)||!response_finite(b)) continue;
          if (c && fr.live.graph==BR_GRAPH_S21_SWR && (a<1.0f || b<1.0f)) continue;
          if (c && fr.live.graph==BR_GRAPH_S21_PHASE && (a-b>180.0f || b-a>180.0f)) continue;
          float xa=x0,xb=x1;
          if (!breeze_response_clip(&fr.axis[c],&xa,&a,&xb,&b)) continue;
          int y0=response_y(a,c),y1=response_y(b,c);
          if (y0<0 || y1<0) continue;
          response_line((int)(xa+0.5f),y0,(int)(xb+0.5f),y1,left,w,color);
        }
      }
      if(analysis!=BR_ANALYSIS_OFF) {
        bool single=analysis==BR_ANALYSIS_LPF || analysis==BR_ANALYSIS_HPF;
        if(cuts&BR_CUT_LOW)response_cut_marker(left,w,fr.filter.low_hz,single?2:0);
        if(cuts&BR_CUT_HIGH)response_cut_marker(left,w,fr.filter.high_hz,single?2:1);
      }
      for(unsigned c=0;c<2;++c)response_marker(left,w,c);
    }
    // Blend only the small label rectangle; preserve the curves underneath.
    for (int x=left;x<left+w;++x) if (x>=right-label_width-4 && x<=right+2)
      for (int y=overlay_top;y<FR_H-2;++y) {
        pixel_t *dst=&spi_buffer[y*w+x-left];
        *dst=aa_mix(breeze_theme.graph_background,*dst,opacity);
      }
    for (unsigned i=0;i<3;++i)
      response_overlay_text(left,w,right-aa_width(&aa_font_13,labels[i]),overlay_top+9+16*i,labels[i],
                            i==0?breeze_theme.marker_manual:i==1?breeze_theme.trace_1:breeze_theme.trace_2);
    if(analysis_rows) {
      for(int x=left;x<left+w;++x) if(x>=analysis_left-3 && x<analysis_left+analysis_width+4)
        for(int y=analysis_top;y<FR_H-2;++y) {
          pixel_t *dst=&spi_buffer[y*w+x-left];
          *dst=aa_mix(breeze_theme.graph_background,*dst,opacity);
        }
      for(unsigned i=0;i<analysis_rows;++i)
        response_overlay_text(left,w,analysis_left,analysis_top+9+16*i,analysis_labels[i],breeze_theme.text);
    }
    lcd_bulk(left,FR_Y,w,FR_H);
  }
}
/* Only repaint the numeric gutters when an axis changes. Keep the existing
 * 422x210 plot and use the exact same row positions as the grid. */
static void response_axes_draw(void) {
  char text[24];
  grid_fill(0,FR_Y-7,FR_X,FR_H+14,breeze_theme.background);
  grid_fill(FR_X+FR_W,FR_Y-7,LCD_WIDTH-FR_X-FR_W,FR_H+14,breeze_theme.background);
  for(unsigned c=0;c<2;++c) {
    const breeze_response_axis_t *a=&fr.axis[c];
    float step=(a->hi-a->lo)/6.0f;
    int width=c?LCD_WIDTH-FR_X-FR_W:FR_X;
    for(int i=0;i<=6;++i) {
      float v=i==6?a->lo:a->hi-step*i;
      if(v>-0.0001f && v<0.0001f) v=0;
      // Compact labels: use decimal places only when needed; large values
      // use the firmware's SI float formatter (e.g. 10k) to fit the gutter.
      if(v>=10000.0f || v<=-10000.0f) plot_printf(text,sizeof(text),"%.1F",v);
      else if(step<1.0f) {
        float tenth=v*10.0f;
        int rounded=(int)(tenth+(tenth>=0?0.5f:-0.5f));
        plot_printf(text,sizeof(text),tenth-rounded>0.001f || tenth-rounded<-0.001f?"%.2f":"%.1f",v);
      }
      else if(v-(int)v>0.049f || v-(int)v<-0.049f) plot_printf(text,sizeof(text),"%.1f",v);
      else plot_printf(text,sizeof(text),"%d",(int)(v+(v>=0?0.001f:-0.001f)));
      if(aa_width(&aa_font_13,text)>width-3) plot_printf(text,sizeof(text),"%.1f",v);
      if(aa_width(&aa_font_13,text)>width-3) plot_printf(text,sizeof(text),"%.0f",v);
      if(aa_width(&aa_font_13,text)>width-3) plot_printf(text,sizeof(text),"%.0F",v);
      int n=aa_width(&aa_font_13,text);
      if(n>width-2) continue;
      at_text(c?LCD_WIDTH-1-n:FR_X-3-n,FR_Y+(FR_H-1)*i/6,text,&aa_font_13,
              c?breeze_theme.trace_2:breeze_theme.trace_1,breeze_theme.background);
    }
  }
}
static void response_background(void) {
  grid_fill(0,0,LCD_WIDTH,LCD_HEIGHT,breeze_theme.background);
  breeze_header_begin("Frequency response",31);
  at_text(FR_X,40,"S21 LogMag",&aa_font_13,breeze_theme.trace_1,breeze_theme.background);
  const char *name=response_second_names[fr.live.graph];
  at_text(FR_X+FR_W-aa_width(&aa_font_13,name),40,name,&aa_font_13,breeze_theme.trace_2,breeze_theme.background);
  char text[28];
  if(response_memory_matches()) {
    plot_printf(text,sizeof(text),"MEM %s",response_memory_name());
    grid_text(FR_X+FR_W/2,40,text,&aa_font_13,136,breeze_theme.trace_memory,breeze_theme.background);
  }
  response_axes_draw();
  plot_printf(text,sizeof(text),"%qHz",fr.live.range.start);
  at_text(FR_X,274,text,&aa_font_13,GRID_SECONDARY,breeze_theme.background);
  plot_printf(text,sizeof(text),"%qHz",fr.live.range.stop);
  at_text(FR_X+FR_W-aa_width(&aa_font_13,text),274,text,&aa_font_13,GRID_SECONDARY,breeze_theme.background);
  static const char *const keys[]={"Back","Zoom","Save","Memory"};
  for (int i=0;i<4;++i) {
    int x=6+118*i;
    bool active=i==3 && fr.memory_valid && fr.memory_visible;
    pixel_t bg=active?breeze_theme.band_selected_bg:i==0?GRID_EXIT:GRID_TILE;
    grid_fill(x,282,114,32,GRID_BORDER);grid_fill(x+1,283,112,30,bg);
    const char *key=keys[i];
    if (i==1) {plot_printf(text,sizeof(text),"Zoom x%u",fr.zoom);key=text;}
    grid_text(x+57,298,key,&aa_font_17,110,active?breeze_theme.band_selected_text:GRID_TEXT,bg);
  }
  response_graph_draw();
}
static h4_range_t response_range(void) {
  return (h4_range_t){getFrequency(0),getFrequency(sweep_points-1)};
}
static void response_open(void) {
  plot_cache_set_response();
  breeze_response_open(&fr,response_range(),sweep_points);
  selection=-1;ui_mode=UI_RESPONSE;grid_menu_visible=false;
  menu_invalidate_display();set_area_size(0,0);
  props_mode&=~(TD_MARKER_TRACK|DOMAIN_MODE);
  sweep_mode|=SWEEP_ONCE;
}
static void response_restore_range(void) {
  if (!plot_cache_response_owned() || fr.zoom<=1) return;
  set_sweep_range(fr.base.start,fr.base.stop);fr.zoom=1;
}
static void response_back(void) {
  response_restore_range();
  ui_mode=UI_MENU;selection=-1;menu_invalidate_display();mode_open_actions();menu_draw(-1);
}
static void response_zoom(void) {
  if (!fr.ready || fr.memory_menu || fr.scale_menu) return;
  uint32_t center=breeze_response_frequency(&fr.live,fr.marker);
  unsigned z=breeze_next_zoom(fr.zoom);h4_range_t range;
  if (!breeze_response_zoom_range(fr.base,center,z,&range)) return;
  set_sweep_range(range.start,range.stop);
  fr.zoom=z;fr.marker=tune_nearest(center);fr.live.points=0;fr.ready=false;
  sweep_mode|=SWEEP_ONCE;
}
static const char *const response_scale_names[]={"Default","Auto Max","Auto Min","Auto Min Max","Back","Apply"};
static void response_scale_draw(void) {
  unsigned c=fr.scale_menu-1;
  grid_fill(0,0,LCD_WIDTH,LCD_HEIGHT,GRID_BG);
  char title[32];
  plot_printf(title,sizeof(title),"%s scale",c?response_second_names[fr.live.graph]:"S21 LogMag");
  breeze_header_begin(title,35);
  for(unsigned i=0;i<6;++i) {
    int x=6+(i%2)*236,y=39+(i/2)*94,h=i>=4?87:90;
    pixel_t bg=i<4?(i==fr.scale_draft?breeze_theme.band_selected_bg:breeze_theme.band_unselected_bg):i==4?GRID_EXIT:GRID_TILE;
    pixel_t fg=i<4?(i==fr.scale_draft?breeze_theme.band_selected_text:breeze_theme.band_unselected_text):GRID_TEXT;
    pixel_t edge=i==fr.scale_focus?breeze_theme.accent:GRID_BORDER;
    int border=i==fr.scale_focus?2:1;
    grid_fill(x,y,232,h,edge);grid_fill(x+border,y+border,232-2*border,h-2*border,bg);
    grid_text(x+116,y+h/2,response_scale_names[i],&aa_font_22,216,fg,bg);
  }
}
static void response_scale_open(unsigned c) {
  fr.scale_menu=c+1;fr.scale_draft=response_policy(c);fr.scale_focus=fr.scale_draft;
  response_scale_draw();
}
static void response_scale_action(unsigned i) {
  if(i<BR_SCALE_COUNT){fr.scale_draft=i;fr.scale_focus=i;response_scale_draw();return;}
  if(i==5) {
    unsigned c=fr.scale_menu-1;
    if(fr.scale_draft!=response_policy(c)) {
      h4_mode_range *r=h4_mode_range_for(H4_MODE_RESPONSE);
      if(c)r->swr_limit=fr.scale_draft;else r->swr_scale=fr.scale_draft;
      // The base profile was captured by Plot. Persist only the selection,
      // never the active temporary zoom or marker position.
      mode_disk_write(true);
      breeze_response_scale_reset(&fr,c);
      breeze_response_scale_update(&fr,c,response_policy(c));
    }
  }
  fr.scale_menu=0;response_background();
}
/* Approved variant 3: two Store tiles, one full-width visibility tile,
 * Back and Clear. Keep the existing response workspace while in the menu. */
static void response_memory_menu_draw(void) {
  grid_fill(0,0,LCD_WIDTH,LCD_HEIGHT,GRID_BG);
  breeze_header_begin("Memory Trace",33);
  for(unsigned i=0;i<5;++i) {
    int x=i==1||i==4?242:6, y=i<2?36:i==2?131:226;
    int w=i==2?468:232,h=i<3?90:88;
    bool active=i==2 && fr.memory_valid && fr.memory_visible;
    bool enabled=i<2?fr.ready:i==2||i==4?fr.memory_valid:true;
    pixel_t bg=active?breeze_theme.band_selected_bg:i==2?breeze_theme.band_unselected_bg:i==3?GRID_EXIT:GRID_TILE;
    pixel_t fg=!enabled?GRID_SECONDARY:active?breeze_theme.band_selected_text:i==2?breeze_theme.band_unselected_text:GRID_TEXT;
    int border=i==fr.memory_focus?2:1;
    grid_fill(x,y,w,h,i==fr.memory_focus?breeze_theme.accent:GRID_BORDER);
    grid_fill(x+border,y+border,w-2*border,h-2*border,bg);
    const char *title=i==0?"S21 LogMag":i==1?response_second_names[fr.live.graph]:i==2?(!fr.memory_valid?"Memory: Empty":fr.memory_visible?"Memory: ON":"Memory: OFF"):i==3?"Back":"Clear Memory";
    const char *subtitle=i<2?"Store":i==2 && fr.memory_valid?response_memory_name():NULL;
    grid_text(x+w/2,y+h/2-(subtitle?10:0),title,&aa_font_22,w-16,fg,bg);
    if(subtitle)grid_text(x+w/2,y+h/2+15,subtitle,&aa_font_17,w-16,fg,bg);
  }
}
static void response_memory_menu_open(void) {
  fr.memory_menu=true;fr.memory_focus=0;
  response_memory_menu_draw();
}
static void response_memory_action(unsigned i) {
  if(i>=5)return;
  fr.memory_focus=i;
  if(i<2)breeze_response_store(&fr,i);
  else if(i==2 && fr.memory_valid)fr.memory_visible=!fr.memory_visible;
  else if(i==3){fr.memory_menu=false;response_background();return;}
  else if(i==4)breeze_response_clear(&fr);
  response_memory_menu_draw();
}
static void response_touch(int x,int y) {
  touch_wait_release();
  if(fr.memory_menu) {
    if(x>=6 && x<474) {
      if(y>=131 && y<221)response_memory_action(2);
      else if((x-6)%236<232) {
        if(y>=36 && y<126)response_memory_action((x-6)/236);
        else if(y>=226 && y<314)response_memory_action(3+(x-6)/236);
      }
    }
    return;
  }
  if(fr.scale_menu) {
    if(x>=6 && x<474 && (x-6)%236<232 && y>=39 && y<314) {
      unsigned row=(y-39)/94;
      if(row<3 && (y-39)%94<(row==2?87:90)) response_scale_action(row*2+(x-6)/236);
    }
    return;
  }
  if(y>=FR_Y-7 && y<FR_Y+FR_H+7 && (x<FR_X || x>=FR_X+FR_W)) {
    response_scale_open(x>=FR_X+FR_W);return;
  }
  if (y>=282 && y<314 && x>=6 && x<474 && (x-6)%118<114) {
    switch ((x-6)/118) {
      case 0:response_back();break;
      case 1:response_zoom();break;
      case 2:h4_capture_screen();break;
      case 3:response_memory_menu_open();break;
    }
  } else if (fr.ready && x>=FR_X && x<FR_X+FR_W && y>=FR_Y && y<FR_Y+FR_H) {
    fr.marker=((x-FR_X)*(fr.live.points-1)+(FR_W-1)/2)/(FR_W-1);
    response_graph_draw();
  }
}
static void response_lever(uint16_t status) {
  if(fr.memory_menu) {
    if(status&EVT_BUTTON_SINGLE_CLICK){response_memory_action(fr.memory_focus);return;}
    if(status&(EVT_UP|EVT_DOWN)){fr.memory_focus=(fr.memory_focus+((status&EVT_UP)?4:1))%5;response_memory_menu_draw();}
    return;
  }
  if(fr.scale_menu) {
    if(status&EVT_BUTTON_SINGLE_CLICK){response_scale_action(fr.scale_focus);return;}
    if(status&(EVT_UP|EVT_DOWN)){fr.scale_focus=(fr.scale_focus+((status&EVT_UP)?5:1))%6;response_scale_draw();}
    return;
  }
  if (status&EVT_BUTTON_SINGLE_CLICK) {response_back();return;}
  if (!fr.ready) return;
  unsigned repeat=0;
  do {
    if (!(status&(EVT_UP|EVT_DOWN))) break;
    int step=1+(repeat++>>MARKER_SPEEDUP),i=(int)fr.marker+((status&EVT_UP)?step:-step);
    fr.marker=i<0?0:i>=fr.live.points?fr.live.points-1:i;
    response_graph_draw();
  } while ((status=btn_wait_release())!=0);
}
static bool response_frame(bool completed) {
  if (!plot_cache_response_owned()) {response_open();return true;}
  if(fr.scale_menu){breeze_header_status(false);return true;}
  h4_range_t range=response_range();unsigned g=response_graph();
  if (fr.live.points!=sweep_points || fr.live.range.start!=range.start || fr.live.range.stop!=range.stop || fr.live.graph!=g) {
    // An unsolicited range change is a new base, not a saved zoom. A zoom
    // explicitly clears points before this dispatch and retains its base.
    if (fr.live.points) {fr.base=range;fr.zoom=1;fr.marker=sweep_points/2;}
    if (breeze_response_begin(&fr,range,sweep_points,g)) {
      for(unsigned c=0;c<2;++c){breeze_response_scale_reset(&fr,c);breeze_response_scale_update(&fr,c,response_policy(c));}
      // First completed sweep must immediately establish the auto range.
      for(unsigned c=0;c<2;++c)fr.axis[c].valid=false;
      if(fr.memory_menu)response_memory_menu_draw();else response_background();
    }
    sweep_mode|=SWEEP_ONCE;
    return true; // do not consume a completed sweep from the old UI/range
  }
  breeze_header_status(false);
  if (completed) {
    bool was_ready=fr.ready;
    if (breeze_response_begin(&fr,range,sweep_points,g)) {
      unsigned t=g==BR_GRAPH_S21_SWR?TRC_SWR:g==BR_GRAPH_S21_S11?TRC_LOGMAG:TRC_PHASE;
      for (int i=0;i<sweep_points;++i) {
        fr.value[0][i]=trace_info_list[TRC_LOGMAG].get_value_cb(i,measured[1][i]);
        fr.value[1][i]=trace_info_list[t].get_value_cb(i,measured[g==BR_GRAPH_S21_PHASE?1:0][i]);
      }
      breeze_response_commit(&fr);
      breeze_response_analyze(&fr,response_analysis());
      bool axes_changed=false;
      for(unsigned c=0;c<2;++c) axes_changed|=breeze_response_scale_update(&fr,c,response_policy(c));
      if(fr.memory_menu) {if(!was_ready)response_memory_menu_draw();}
      else {if(axes_changed)response_axes_draw();response_graph_draw();}
    }
  }
  if (!fr.ready && !(sweep_mode&SWEEP_ENABLE)) sweep_mode|=SWEEP_ONCE;
  return true;
}
#undef fr
