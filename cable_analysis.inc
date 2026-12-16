/* Cable Analysis: completed S11 results only, no second acquisition buffer.
 * Included after antenna_tune.inc (shared bold digits) and response helpers. */
#define ca (breeze_plot_memory.cable)
enum { CABLE_CAL_BAD, CABLE_CAL_POWER, CABLE_CAL_OK, CABLE_CAL_INT };

// Use the shared status policy (OSL in Cable, SOLT in other modes).
static unsigned cable_cal(void) {
  static const uint8_t states[]={CABLE_CAL_BAD,CABLE_CAL_OK,CABLE_CAL_INT,CABLE_CAL_POWER};
  return states[breeze_cal_state()];
}
static float cable_reference(void) {
#ifdef __VNA_Z_RENORMALIZATION__
  return current_props._portz;
#else
  return 50.0f;
#endif
}
static void cable_field(unsigned slot,int x,int y,int w,const char *s,const aa_font_t *font,pixel_t fg,pixel_t bg) {
  if (!menu_tile_changed(slot,fg,s)) return;
  grid_fill(x,y,w,font->height+2,bg);
  grid_text(x+w/2,y+(font->height+2)/2,s,font,w-2,fg,bg);
}
// Numeric tiles follow Antenna Details: secondary caption, primary value,
// themed button background and a one-pixel border. Keep the hero digits bare.
static sub_rect_t cable_value_rect(unsigned i) {
  return (sub_rect_t){6+(i%2)*236,ca.details?39+(i/2)*43:166+(i/2)*44,
                      ca.details && i==8?468:232,40};
}
static void cable_value_label(unsigned i,const char *label) {
  sub_rect_t r=cable_value_rect(i);
  grid_tile_frame(r.x,r.y,r.w,r.h,GRID_TILE,false);
  grid_text(r.x+r.w/2,r.y+9,label,&aa_font_13,r.w-16,GRID_SECONDARY,GRID_TILE);
}
static void cable_value_draw(unsigned slot,unsigned i,const char *value) {
  sub_rect_t r=cable_value_rect(i);
  const aa_font_t *font=band_tile_font(value,r.w-16,22);
  if (!menu_tile_changed(slot,GRID_TEXT,value)) return;
  grid_fill(r.x+1,r.y+17,r.w-2,22,GRID_TILE);
  grid_text(r.x+r.w/2,r.y+28,value,font,r.w-16,GRID_TEXT,GRID_TILE);
}
static void cable_buttons(void) {
  static const char *const keys[]={"Back","Details","Save"};
  unsigned n=ca.details?1:3;
  for (unsigned i=0;i<n;++i) {
    unsigned w=ca.details?232:154,x=6+i*157;
    bool focused=i==ca.focus;
    if (!menu_tile_changed(12+i,focused,keys[i])) continue;
    pixel_t bg=focused?GRID_SELECTED:i?GRID_TILE:GRID_EXIT;
    grid_tile_frame(x,282,w,32,bg,focused);
    grid_text(x+w/2,298,keys[i],band_tile_font(keys[i],w-16,28),w-16,GRID_TEXT,bg);
  }
}
static const char *cable_status(void) {
  if (ca.cal==CABLE_CAL_BAD) return "Calibrate S11 (OPEN / SHORT / LOAD)";
  if (ca.cal==CABLE_CAL_POWER) return "Calibration power mismatch";
  if (!ca.ready) return "Waiting for completed sweep";
  switch(ca.result.status) {
    case BR_CABLE_BAD_INPUT: return "Check VF / known length";
    case BR_CABLE_CHECK_RANGE: return "Check frequency range / points";
    case BR_CABLE_CHECK_REFLECTION: return "Check cable / termination";
    case BR_CABLE_CHECK_VF: return "Check known length (VF)";
    default: return ca.cal==CABLE_CAL_INT?"S11 OSL interpolated":"S11 OSL calibrated";
  }
}
static const char *const cable_detail_names[]={"Physical length","Velocity factor","Electrical length",
  "Characteristic impedance (est.)","Propagation delay","Round-trip delay","Quarter-wave frequency",
  "Eighth-wave frequency","Termination"};
// All values have explicit validity; input values are labelled as such on main.
static void cable_format(char *s,unsigned i) {
  const breeze_cable_result_t *r=&ca.result;
  unsigned valid=ca.ready?r->valid:0;
  strcpy(s,"---");
  switch(i) {
    case 0: if(valid&BR_CABLE_LENGTH)plot_printf(s,32,r->length_m<100000.0f?"%.3f m":"%.4Fm",r->length_m);break;
    case 1: if(valid&BR_CABLE_VF)plot_printf(s,32,"%.1f %%",r->vf_percent);break;
    case 2: if(valid&BR_CABLE_QUARTER)plot_printf(s,32,"%.3f m",r->delay_ns*0.299792458f);break;
    case 3: if(valid&BR_CABLE_Z0)plot_printf(s,32,r->z0_ohm<10000.0f?"%.2f Ohm":"%.4FOhm",r->z0_ohm);break;
    case 4: case 5: if(valid&BR_CABLE_QUARTER)plot_printf(s,32,"%.2f ns",r->delay_ns*(i==5?2.0f:1.0f));break;
    case 6: case 7: if(valid&BR_CABLE_QUARTER)plot_printf(s,32,"%.4FHz",r->quarter_hz*(i==7?0.5f:1.0f));break;
    case 8: strcpy(s,ca.shorted?"SHORT":"OPEN");break;
  }
}
static void cable_update(void) {
  char s[32];
  if (ca.details) {
    for (unsigned i=0;i<9;++i) {
      cable_format(s,i);
      cable_value_draw(i,i,s);
    }
  } else {
    unsigned flag=ca.measure_vf?BR_CABLE_VF:BR_CABLE_LENGTH;
    bool valid=ca.ready && (ca.result.valid&flag);
    float v=ca.measure_vf?ca.result.vf_percent:ca.result.length_m;
    strcpy(s,"---");
    // The full supported RF range bounds measured physical length < 125 km.
    // Reduce decimals to fit six glyphs; allow mm for short cable lengths.
    const char *unit=ca.measure_vf?"%":"m";
    if (valid) {
      if (!ca.measure_vf && v<0.1f) {v*=1000.0f;unit="mm";}
      plot_printf(s,sizeof(s),ca.measure_vf?"%.1f":v<99.995f?"%.2f":v<999.95f?"%.1f":"%.0f",v);
    }
    pixel_t fg=valid?GRID_GREEN:GRID_SECONDARY;
    // The bold raster has only a dot; keep the native decimal setting out
    // of its digit encoding. Cache the number AND unit (m/mm may change).
    for (char *p=s;*p;++p) if (*p==',') *p='.';
    char key[12];plot_printf(key,sizeof(key),"%s%s",s,unit);
    if (menu_tile_changed(0,fg,key)) {
      int uw=aa_width(&aa_font_22,unit)+12;
      int right=at_digits_rect(s,fg,8,64,464-uw,100);
      grid_fill(472-uw,64,uw,100,AT_BG);
      at_text(right+8,137,unit,&aa_font_22,fg,AT_BG);
    }
    if (ca.measure_vf) {
      if (response_finite(ca.known) && ca.known>0.0f)plot_printf(s,sizeof(s),"%.4Fm",ca.known);
      else strcpy(s,"---");
    } else plot_printf(s,sizeof(s),"%.1f %%",ca.known);
    cable_value_draw(2,0,s);
    cable_format(s,3);cable_value_draw(3,1,s);
    cable_format(s,4);cable_value_draw(4,2,s);
    cable_format(s,5);cable_value_draw(5,3,s);
  }
  cable_field(10,4,ca.details?258:250,472,cable_status(),&aa_font_13,
              ca.ready && ca.result.status==BR_CABLE_OK?GRID_SECONDARY:AT_YELLOW,ca.details?GRID_BG:AT_BG);
}
static void cable_background(void) {
  menu_invalidate_display();
  grid_fill(0,0,LCD_WIDTH,LCD_HEIGHT,ca.details?GRID_BG:AT_BG);
  breeze_header_begin(ca.details?"Cable Details":"Cable Analysis",35);
  if (ca.details) {
    for (unsigned i=0;i<9;++i) cable_value_label(i,cable_detail_names[i]);
  } else {
    grid_text(240,51,ca.measure_vf?"Velocity factor":"Cable length",&aa_font_22,468,GRID_TEXT,AT_BG);
    cable_value_label(0,ca.measure_vf?"Known length":"Velocity factor");
    cable_value_label(1,"Impedance Z0 (est.)");
    cable_value_label(2,"Propagation delay");
    cable_value_label(3,"Round-trip delay");
    char s[48];plot_printf(s,sizeof(s),"%qHz - %qHz",ca.range.start,ca.range.stop);
    at_text(8,274,s,&aa_font_13,GRID_SECONDARY,AT_BG);
    plot_printf(s,sizeof(s),"%s / %u pts",ca.shorted?"SHORT":"OPEN",ca.points);
    at_text(472-aa_width(&aa_font_13,s),274,s,&aa_font_13,GRID_SECONDARY,AT_BG);
  }
  cable_buttons();cable_update();
}
static void cable_open(void) {
  plot_cache_set_cable();
  memset(&ca,0,sizeof(ca));ca.fresh=true;
  selection=-1;ui_mode=UI_CABLE;grid_menu_visible=false;
  menu_invalidate_display();set_area_size(0,0);
  props_mode&=~(TD_MARKER_TRACK|DOMAIN_MODE);
  sweep_mode|=SWEEP_ONCE;
}
static void cable_action(unsigned i) {
  if (i==0) {
    if (ca.details) {ca.details=false;cable_background();return;}
    ui_mode=UI_MENU;selection=-1;menu_invalidate_display();mode_open_actions();menu_draw(-1);
  } else if (i==1 && !ca.details) {ca.details=true;ca.focus=0;cable_background();}
  else if (i==2 && !ca.details) h4_capture_screen();
}
static void cable_touch(int x,int y) {
  if (!plot_cache_cable_owned() || ca.fresh) return;
  if (y<282 || y>=314 || x<6 || x>=474) return;
  if (ca.details && x>=238) return;
  if (!ca.details && (x-6)%157>=154) return;
  touch_wait_release();cable_action(ca.details?0:(x-6)/157);
}
static void cable_lever(uint16_t status) {
  if (!plot_cache_cable_owned() || ca.fresh) return;
  if (status&EVT_BUTTON_SINGLE_CLICK) {cable_action(ca.details?0:ca.focus);return;}
  if (ca.details || !(status&(EVT_UP|EVT_DOWN))) return;
  ca.focus=(ca.focus+(status&EVT_UP?1:2))%3;
  cable_buttons();
}
static bool cable_frame(bool completed) {
  if (!plot_cache_cable_owned()) {cable_open();return true;}
  const h4_mode_range *p=h4_mode_range_for(H4_MODE_CABLE);
  bool measure_vf=p->swr_scale!=0,shorted=p->swr_limit!=0;
  float known=measure_vf?real_cable_len:h4_cable_vf_percent(velocity_factor,p),ref=cable_reference();
  h4_range_t range={getFrequency(0),getFrequency(sweep_points-1)};
  unsigned cal=cable_cal();
  if (ca.fresh || ca.points!=sweep_points || ca.range.start!=range.start || ca.range.stop!=range.stop ||
      ca.measure_vf!=measure_vf || ca.shorted!=shorted || ca.known!=known || ca.reference!=ref || ca.cal!=cal) {
    ca.range=range;ca.points=sweep_points;ca.measure_vf=measure_vf;ca.shorted=shorted;
    ca.known=known;ca.reference=ref;ca.cal=cal;ca.ready=ca.fresh=false;ca.discard=!completed;ca.focus=0;
    memset(&ca.result,0,sizeof(ca.result));cable_background();
    sweep_mode|=SWEEP_ONCE;return true; // never consume the sweep from before entry/change
  }
  breeze_header_status(false);
  if (completed && ca.discard) {ca.discard=false;sweep_mode|=SWEEP_ONCE;return true;}
  if (completed) {
    if (cal>=CABLE_CAL_OK) {
      breeze_cable_analyze(range,sweep_points,measured[0],ref,shorted,measure_vf,known,&ca.result);
      ca.ready=true;
    } else {ca.ready=false;memset(&ca.result,0,sizeof(ca.result));}
    cable_update();
  }
  if (!ca.ready && cal>=CABLE_CAL_OK && !(sweep_mode&SWEEP_ENABLE)) sweep_mode|=SWEEP_ONCE;
  return true;
}
#undef ca
