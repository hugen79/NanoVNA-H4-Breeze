/* 0058f: signed low-pass impulse screen. No ordinary sweep, framebuffer,
 * or extra SRAM allocation. Included after Frequency Response for its
 * existing antialiased tile-label renderer. */
#define TDR_X 46
#define TDR_Y 51
#define TDR_W 422
#define TDR_H 210
#define TDR_TILE (SPI_BUFFER_SIZE/TDR_H)
#define td (breeze_plot_memory.tdr)

static float tdr_span(void) {return (float)td.plan.range_m/td.zoom;}
static unsigned tdr_last_marker(void) {
  unsigned n=(unsigned)(td.plan.range_m/td.plan.spacing_m);
  return n<td.plan.last?n:td.plan.last;
}
static float tdr_distance(void) {return td.marker*td.plan.spacing_m;}
static void tdr_center(void) {
  float span=tdr_span(),start=tdr_distance()-span*.5f;
  td.start=fmaxf(0,fminf(start,td.plan.range_m-span));
}
static bool tdr_same_grid(const breeze_tdr_plan_t *a,const breeze_tdr_plan_t *b) {
  return a->step_hz==b->step_hz && a->range_m==b->range_m && a->vf_tenth==b->vf_tenth;
}
static bool tdr_memory_matches(void) {
  return td.ready && td.memory_valid && td.memory_visible && tdr_same_grid(&td.plan,&td.stored);
}
static int tdr_y(float v) {
  return (int)((1-fmaxf(-1,fminf(1,v)))*(TDR_H-1)*.5f+.5f);
}
static void tdr_axes(void) {
  char s[20];
  for(int i=0;i<5;++i) {
    plot_printf(s,sizeof s,i<2?"+%.2f":"%.2f",1-i*.5f);
    at_text(TDR_X-3-aa_width(&aa_font_13,s),TDR_Y+(TDR_H-1)*i/4,s,&aa_font_13,breeze_theme.trace_1,breeze_theme.background);
  }
  grid_fill(TDR_X,264,TDR_W,17,breeze_theme.background);
  for(int i=0;i<5;++i) {
    plot_printf(s,sizeof s,"%.2f%s",td.start+tdr_span()*i*.25f,(i==0||i==4)?" m":"");
    int w=aa_width(&aa_font_13,s),x=TDR_X+(TDR_W-1)*i/4;
    at_text(i==0?x:i==4?x-w+1:x-w/2,274,s,&aa_font_13,GRID_SECONDARY,breeze_theme.background);
  }
}
static void tdr_info(void) {
  char s[32];
  static const char *const windows[]={"Minimum","Normal","Maximum"};
  grid_fill(0,32,LCD_WIDTH,15,breeze_theme.background);
  at_text(TDR_X,40,"S11 Impulse",&aa_font_13,breeze_theme.trace_1,breeze_theme.background);
  if(td.stale)strcpy(s,"Stale / SD error");
  else if(td.failed)strcpy(s,"SD / sweep error");
  else if(!td.ready)strcpy(s,"Measuring...");
  else plot_printf(s,sizeof s,"%s / %.3qHz%s",windows[td.window],td.plan.step_hz*BR_TDR_BINS,td.plan.reduced?"*":"");
  grid_text(TDR_X+TDR_W/2,40,s,&aa_font_13,170,td.failed?GRID_SECONDARY:GRID_TEXT,breeze_theme.background);
  plot_printf(s,sizeof s,"VF: %.1f%%",td.plan.vf_tenth*.1f);
  at_text(TDR_X+TDR_W-aa_width(&aa_font_13,s),40,s,&aa_font_13,GRID_SECONDARY,breeze_theme.background);
}
static void tdr_buttons(void) {
  static const char *const keys[]={S_LARROW " Back","Zoom","Save","Memory"};
  char s[16];
  for(unsigned i=0;i<4;++i) {
    int x=7+118*i,border=td.controls && td.focus==i?2:1;
    bool active=i==3 && tdr_memory_matches();
    pixel_t bg=active?breeze_theme.band_selected_bg:i==0?GRID_EXIT:GRID_TILE;
    grid_fill(x,282,113,32,border==2?breeze_theme.accent:GRID_BORDER);
    grid_fill(x+border,282+border,113-2*border,32-2*border,bg);
    const char *key=keys[i];
    if(i==1){plot_printf(s,sizeof s,"Zoom x%u",td.zoom);key=s;}
    grid_text(x+57,298,key,band_tile_font(key,110,28),110,active?breeze_theme.band_selected_text:GRID_TEXT,bg);
  }
}
/* Local windowed sinc (Lanczos-4): eight neighboring FFT samples.
 * A 1/16-sample lookup table avoids trigonometry per LCD pixel. Use the
 * entire retained positive-distance FFT buffer, even beyond the display
 * limit; truncate and normalize at the actual buffer boundaries. */
static const float tdr_sinc_kernel[65]={
  1.000000000f, 0.993187879f, 0.972930702f, 0.939760079f, 0.894542454f,
  0.838450511f, 0.772924669f, 0.699626098f, 0.620383013f, 0.537132235f,
  0.451858160f, 0.366531365f, 0.283049042f, 0.203179351f, 0.128511614f,
  0.060413996f, 0.000000000f, -0.051895256f, -0.094728406f, -0.128250702f,
  -0.152500618f, -0.167786842f, -0.174662636f, -0.173892866f, -0.166415232f,
  -0.153297398f, -0.135691837f, -0.114790194f, -0.091778951f, -0.067798015f,
  -0.043903694f, -0.021037257f, 0.000000000f, 0.018564558f, 0.034181077f,
  0.046545413f, 0.055520600f, 0.061126407f, 0.063523325f, 0.062992027f,
  0.059909483f, 0.054722978f, 0.047923308f, 0.040018387f, 0.031508392f,
  0.022863458f, 0.014504728f, 0.006789375f, 0.000000000f, -0.005661453f,
  -0.010075311f, -0.013201580f, -0.015073618f, -0.015788642f, -0.015495822f,
  -0.014382714f, -0.012660878f, -0.010551455f, -0.008271489f, -0.006021621f,
  -0.003975744f, -0.002273002f, -0.001012415f, -0.000250236f, 0.000000000f,
};
static float tdr_sinc(const float *v,unsigned n,float t) {
  if(t==0 || n>=BR_TDR_SAMPLES-1)return v[n];
  int first=(int)n-3,last=(int)n+4;
  if(first<0)first=0;
  if(last>=(int)BR_TDR_SAMPLES)last=BR_TDR_SAMPLES-1;
  float sum=0,norm=0;
  for(int i=first;i<=last;++i) {
    float z=16*fabsf((int)n-i+t);
    unsigned j=(unsigned)z;
    if(j>=64)continue;
    float w=tdr_sinc_kernel[j]+(z-j)*(tdr_sinc_kernel[j+1]-tdr_sinc_kernel[j]);
    sum+=w*v[i];norm+=w;
  }
  return sum/norm;
}
/* Largest signed reflection by magnitude in the configured distance range.
 * Skip only the zero-distance bin, not an arbitrary physical dead zone.
 * Return zero (no marker) for an exactly zero response. */
static unsigned tdr_peak(void) {
  unsigned best=0;
  float peak=0;
  for(unsigned i=1,last=tdr_last_marker();i<=last;++i) {
    float mag=fabsf(td.live[i]);
    if(mag>peak){peak=mag;best=i;}
  }
  return best;
}
static int tdr_visible_x(unsigned i) {
  float d=i*td.plan.spacing_m-td.start,span=tdr_span();
  return d>=0 && d<=span?TDR_X+(int)(d*(TDR_W-1)/span+.5f):-1;
}
/* Interpolate the actual FFT samples on the distance axis, not the RF
 * frequencies. Each tile includes its preceding pixel to avoid seams.
 * At x2/x4, use local windowed sinc; x1 stays linear. */
static void tdr_trace(const float *v,int left,int w,pixel_t color) {
  float dx=tdr_span()/((TDR_W-1)*td.plan.spacing_m),first=td.start/td.plan.spacing_m;
  int x=left>TDR_X?left-1:left,y=0;
  unsigned last=td.plan.last;
  for(;x<left+w;++x) {
    float k=first+(x-TDR_X)*dx;
    if(k>last)k=last;
    unsigned n=(unsigned)k;
    float value=v[n];
    if(n<last) {
      float t=k-n;
      if(td.zoom>1)value=tdr_sinc(v,n,t);
      else value+=(v[n+1]-value)*t;
    }
    int next=tdr_y(value);
    if(x>left || (x==left && left>TDR_X))breeze_graph_line(x-1,y,x,next,left,w,TDR_H,color,false);
    else if(x==left)breeze_graph_pixel(x,next,left,w,TDR_H,color);
    y=next;
  }
  if(td.zoom==1)return;
  // Three-pixel sample dots use the trace color and existing clipped raster.
  // Include adjacent tiles so a point on a tile boundary is never cut in half.
  int n=(int)(first+(left-TDR_X-2)*dx);
  if(n<0)n=0;
  for(;n<=(int)last;++n) {
    float px=(n-first)/dx;
    if(px>left+w-TDR_X+1 || px>TDR_W-1)break;
    if(px<0)continue;
    int sx=TDR_X+(int)(px+.5f),sy=tdr_y(v[n]);
    for(int row=-1;row<=1;++row)
      breeze_graph_line(sx-1,sy+row,sx+1,sy+row,left,w,TDR_H,color,false);
  }
}
static int tdr_marker_labels(unsigned slot,unsigned index,bool valid) {
  char (*labels)[24]=td.marker_labels[slot];
  if(valid) {
    plot_printf(labels[0],sizeof labels[0],"M%u: %.2f m",slot+1,index*td.plan.spacing_m);
    plot_printf(labels[1],sizeof labels[1],"%.1f ns",index*(1e9f/BR_TDR_FFT)/td.plan.step_hz);
    float v=td.live[index];
    plot_printf(labels[2],sizeof labels[2],v>=0?"+%.3f":"%.3f",v);
  } else {
    strcpy(labels[0],slot?"M2: ---":"M1: ---");
    labels[1][0]=labels[2][0]=0;
  }
  int width=0;
  for(unsigned i=0;i<3;++i){int n=aa_width(&aa_font_13,labels[i]);if(n>width)width=n;}
  return width;
}
static void tdr_graph(void) {
  unsigned peak=td.ready?tdr_peak():0;
  int widths[]={tdr_marker_labels(0,td.marker,td.ready),tdr_marker_labels(1,peak,peak!=0)};
  int mx=td.ready?tdr_visible_x(td.marker):-1,ax=peak?tdr_visible_x(peak):-1;
  int my=td.ready?tdr_y(td.live[td.marker]):0,ay=peak?tdr_y(td.live[peak]):0;
  bool mr=my<2*MARKER_HEIGHT,ar=ay<2*MARKER_HEIGHT;
  // Same nearby-marker separation policy as Antenna Tune.
  if(mx>=0 && ax>=0 && mr==ar && abs(mx-ax)<MARKER_WIDTH && abs(my-ay)<MARKER_HEIGHT &&
     (ar?ay>=Y_MARKER_OFFSET:ay+MARKER_HEIGHT<TDR_H))ar=!ar;
  int right=TDR_X+TDR_W-5,top=TDR_H-53;
  unsigned opacity=(breeze_theme.overlay_opacity*15u+50u)/100u;
  if(opacity>15)opacity=15;
  lcd_bulk_finish();
  for(int left=TDR_X;left<TDR_X+TDR_W;left+=TDR_TILE) {
    int w=TDR_X+TDR_W-left;if(w>TDR_TILE)w=TDR_TILE;
    breeze_graph_background(left,w,TDR_H,TDR_X,TDR_W,(h4_range_t){0,0},0);
    for(int i=0;i<=10;++i) {
      int x=TDR_X+(TDR_W-1)*i/10;
      if(x>=left && x<left+w)for(int y=0;y<TDR_H;++y)breeze_graph_pixel(x,y,left,w,TDR_H,breeze_theme.graph_grid);
    }
    for(int i=0;i<=8;++i) {
      int y=((TDR_H-1)*i+4)/8;
      for(int x=left;x<left+w;++x)breeze_graph_pixel(x,y,left,w,TDR_H,i==4?GRID_SECONDARY:breeze_theme.graph_grid);
    }
    if(tdr_memory_matches())tdr_trace(td.memory,left,w,breeze_theme.trace_memory);
    if(td.ready) {
      tdr_trace(td.live,left,w,td.stale?GRID_SECONDARY:breeze_theme.trace_1);
      if(ax>=0)breeze_graph_marker(left,w,TDR_H,ax-X_MARKER_OFFSET,ay,2,breeze_theme.marker_auto,ar);
      if(mx>=0)breeze_graph_marker(left,w,TDR_H,mx-X_MARKER_OFFSET,my,1,breeze_theme.marker_manual,mr);
    }
    // Same themed translucent marker overlays as Frequency Response.
    // Auto (M2) at lower left, manual (M1) retains its original lower right.
    for(unsigned m=0;m<2;++m) {
      int lo=m?TDR_X+2:right-widths[m]-4,hi=m?TDR_X+9+widths[m]:right+2;
      for(int x=left;x<left+w;++x)if(x>=lo && x<=hi)
        for(int y=top;y<TDR_H-2;++y)spi_buffer[y*w+x-left]=aa_mix(breeze_theme.graph_background,spi_buffer[y*w+x-left],opacity);
      for(unsigned i=0;i<3;++i) {
        const char *label=td.marker_labels[m][i];
        response_overlay_text(left,w,TDR_H,m?TDR_X+5:right-aa_width(&aa_font_13,label),top+9+16*i,label,m?breeze_theme.marker_auto:breeze_theme.marker_manual);
      }
    }
    lcd_bulk(left,TDR_Y,w,TDR_H);
  }
}
static void tdr_background(void) {
  menu_invalidate_display();grid_fill(0,0,LCD_WIDTH,LCD_HEIGHT,breeze_theme.background);
  breeze_header_begin("Cable TDR",31);tdr_info();tdr_axes();tdr_buttons();tdr_graph();
}
static bool tdr_memory_enabled(unsigned i) {
  return i==0?(td.ready && !td.stale):i==2||td.memory_valid;
}
static void tdr_memory_tiles(unsigned mask) {
  for(unsigned i=0;i<4;++i) {
    if(!(mask&(1u<<i)))continue;
    int x=i==3?243:7,y=i==0?36:i==1?131:226,w=i<2?467:231,h=i<2?89:88;
    bool active=i==1 && tdr_memory_matches(),enabled=tdr_memory_enabled(i);
    pixel_t bg=active?breeze_theme.band_selected_bg:i==1?breeze_theme.band_unselected_bg:i==2?GRID_EXIT:GRID_TILE;
    pixel_t fg=!enabled?GRID_SECONDARY:active?breeze_theme.band_selected_text:i==1?breeze_theme.band_unselected_text:GRID_TEXT;
    int border=td.focus==i?2:1;
    grid_fill(x,y,w,h,border==2?breeze_theme.accent:GRID_BORDER);grid_fill(x+border,y+border,w-2*border,h-2*border,bg);
    const char *title=i==0?"S11 Impulse":i==1?(!td.memory_valid?"Memory: Empty":!tdr_same_grid(&td.plan,&td.stored)?"Memory: Incompatible":td.memory_visible?"Memory: ON":"Memory: OFF"):i==2?S_LARROW " Back":"Clear Memory";
    grid_text(x+w/2,y+h/2-(i==0?10:0),title,&aa_font_22,w-16,fg,bg);
    if(i==0)grid_text(x+w/2,y+h/2+15,"Store",&aa_font_22,w-16,fg,bg);
  }
}
static void tdr_memory_draw(void) {
  grid_fill(0,0,LCD_WIDTH,LCD_HEIGHT,GRID_BG);breeze_header_begin("Memory Trace",33);tdr_memory_tiles(15);
}
static void tdr_memory_action(unsigned i) {
  if(!tdr_memory_enabled(i))return;
  unsigned old=td.focus;td.focus=i;
  if(i==0) {memcpy(td.memory,td.live,sizeof td.memory);td.stored=td.plan;td.memory_valid=td.memory_visible=true;}
  else if(i==1)td.memory_visible=!td.memory_visible;
  else if(i==2){td.memory_menu=false;td.focus=3;tdr_background();return;}
  else {td.memory_valid=td.memory_visible=false;td.focus=2;}
  // Store/Clear also change the enabled/active states of the other tiles.
  tdr_memory_tiles(i==0 || i==3?15:(1u<<old)|(1u<<td.focus));
}
static void tdr_action(unsigned i) {
  if(i==0) {
    sweep_mode|=SWEEP_ONCE;ui_mode=UI_MENU;selection=-1;menu_invalidate_display();mode_open_actions();menu_draw(-1);return;
  }
  if(i==1){td.zoom=td.zoom==4?1:td.zoom*2;tdr_center();tdr_axes();tdr_buttons();tdr_graph();}
  else if(i==2)h4_capture_screen();
  else if(i==3){td.memory_menu=true;td.focus=tdr_memory_enabled(0)?0:2;tdr_memory_draw();}
}
static void tdr_move(int i) {
  if(!td.ready)return;
  unsigned last=tdr_last_marker();
  unsigned next=i<0?0:(unsigned)i>last?last:(unsigned)i;
  if(next==td.marker)return;
  td.marker=next;
  float d=tdr_distance();
  if(d<td.start || d>td.start+tdr_span()){tdr_center();tdr_axes();}
  tdr_graph();
}
static void tdr_touch(int x,int y) {
  if(!plot_cache_tdr_owned())return;
  touch_wait_release();
  if(td.memory_menu) {
    if(x>=7 && x<474) {
      if(y>=36 && y<125)tdr_memory_action(0);
      else if(y>=131 && y<220)tdr_memory_action(1);
      else if(y>=226 && y<314 && (x<238 || x>=243))tdr_memory_action(x<238?2:3);
    }
  } else if(y>=282 && y<314 && x>=7 && x<474 && (x-7)%118<113)tdr_action((x-7)/118);
  else if(td.ready && x>=TDR_X && x<TDR_X+TDR_W && y>=TDR_Y && y<TDR_Y+TDR_H)
    tdr_move((int)((td.start+tdr_span()*(x-TDR_X)/(TDR_W-1))/td.plan.spacing_m+.5f));
}
/* Wait for the initiating push to be released, including a long push.
 * btn_wait_release reports a push release without updating last_button. */
static bool tdr_long_push(void) {
  bool long_press=btn_wait_release()==EVT_BUTTON_DOWN_LONG;
  while(get_buttons()&BUTTON_PUSH)chThdSleepMilliseconds(10);
  last_button=get_buttons();return long_press;
}
static void tdr_lever(uint16_t status) {
  if(!plot_cache_tdr_owned())return;
  if(status&EVT_BUTTON_SINGLE_CLICK) {
    bool held=tdr_long_push();
    if(td.memory_menu){if(held)tdr_memory_action(2);else tdr_memory_action(td.focus);}
    else if(held){td.controls=!td.controls;td.focus=0;tdr_buttons();}
    else tdr_action(td.controls?td.focus:0);
    return;
  }
  unsigned repeat=0;
  do {
    if(!(status&(EVT_UP|EVT_DOWN)))break;
    if(td.memory_menu || td.controls) {
      unsigned old=td.focus;
      do{td.focus=(td.focus+((status&EVT_UP)?1:3))%4;}while(td.memory_menu && !tdr_memory_enabled(td.focus));
      if(td.memory_menu)tdr_memory_tiles((1u<<old)|(1u<<td.focus));else tdr_buttons();
    } else {int step=1+(repeat++>>MARKER_SPEEDUP);tdr_move((int)td.marker+((status&EVT_UP)?step:-step));}
  }while((status=btn_wait_release())!=0);
}
static void tdr_open(uint16_t data) {
  (void)data;
  const h4_mode_range *p=h4_mode_range_for(H4_MODE_TDR);
  breeze_tdr_plan_t plan;
  if(p->swr_scale>BR_TDR_MAXIMUM || !breeze_tdr_plan(&plan,(unsigned)p->cable_len,velocity_factor*10u+p->expansion,true)) {
    ui_message_box("Cable TDR","Range / VF error",1500);return;
  }
  mode_disk_save(true);plot_cache_set_tdr();memset(&td,0,sizeof td);
  td.plan=plan;td.window=p->swr_scale;td.zoom=1;
  selection=-1;ui_mode=UI_TDR;grid_menu_visible=false;set_area_size(0,0);
  props_mode&=~(TD_MARKER_TRACK|DOMAIN_MODE);sweep_mode&=~SWEEP_ONCE;
  while(get_buttons()&BUTTON_PUSH)chThdSleepMilliseconds(10);
  last_button=get_buttons();tdr_background();
}
static bool tdr_frame(bool completed) {
  (void)completed;
  if(!plot_cache_tdr_owned())return false;
  sweep_mode&=~SWEEP_ONCE;
  breeze_header_status(false);
  if(td.memory_menu || operation_requested)return true;
  if(td.failed && (uint32_t)(chVTGetSystemTimeX()-td.retry_at)<MS2ST(250))return true;
  unsigned result=breeze_sd_tdr_scan(&td.scan,td.plan.range_m,td.plan.vf_tenth,td.window);
  if(result==BR_SD_ABORTED)return true; // input will be dispatched next loop
  if(result!=BR_SD_USED || !td.scan.ready) {
    bool changed=!td.failed;td.failed=true;td.stale=td.ready;td.retry_at=chVTGetSystemTimeX();cable_sd_header=0;
    breeze_header_status(false);if(changed){tdr_info();tdr_graph();}return true;
  }
  bool grid_changed=!td.ready || !tdr_same_grid(&td.plan,&td.scan.plan);
  bool info_changed=grid_changed || td.failed || td.plan.reduced!=td.scan.plan.reduced;
  bool changed=info_changed || memcmp(td.live,td.scan.impulse,sizeof td.live)!=0;
  float distance=td.ready?tdr_distance():td.plan.range_m*.5f;
  td.plan=td.scan.plan;td.ready=true;td.failed=td.stale=false;cable_sd_header=1;
  if(grid_changed) {
    unsigned i=(unsigned)(distance/td.plan.spacing_m+.5f),last=tdr_last_marker();td.marker=i>last?last:i;tdr_center();tdr_axes();tdr_buttons();
  }
  memcpy(td.live,td.scan.impulse,sizeof td.live);
  breeze_header_status(false);if(info_changed)tdr_info();if(changed)tdr_graph();
  return true;
}
#undef td
#undef TDR_X
#undef TDR_Y
#undef TDR_W
#undef TDR_H
#undef TDR_TILE
