/* Cable Analysis: completed S11 results only, no second acquisition buffer.
 * Included after antenna_tune.inc (shared bold digits) and response helpers. */
#define ca (breeze_plot_memory.cable)
enum { CABLE_CAL_BAD, CABLE_CAL_POWER, CABLE_CAL_OK, CABLE_CAL_INT };

// Use the shared full-calibration status policy.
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
  int h=slot==10?font->height+2:24;
  grid_fill(x,y,w,h,bg);
  grid_text(x+w/2,y+h/2,s,font,w-2,fg,bg);
}
static void cable_buttons(void) {
  static const char *const keys[]={"Back","Details","Save"};
  unsigned n=ca.details?2:3;
  for (unsigned i=0;i<n;++i) {
    unsigned w=ca.details?232:154,x=6+i*(ca.details?236:157);
    const char *key=keys[ca.details && i==1?2:i];
    bool focused=i==ca.focus;
    if (!menu_tile_changed(12+i,focused,key)) continue;
    pixel_t bg=focused?GRID_SELECTED:i?GRID_TILE:GRID_EXIT;
    grid_tile_frame(x,282,w,32,bg,focused);
    grid_text(x+w/2,298,key,band_tile_font(key,w-16,28),w-16,GRID_TEXT,bg);
  }
}
static const char *cable_status(void) {
#ifdef BREEZE_ADAPTIVE_SD
  if(ca.sd_search==BR_SD_ERROR)return "SD CAL error";
  if(ca.sd_search==BR_SD_ABORTED)return "Search cancelled";
  if(ca.sd_search==BR_SD_USED && ca.result.status==BR_CABLE_OK)return "SD CAL INT";
  if(ca.sd_search==BR_SD_USED && ca.result.status==BR_CABLE_BAD_INPUT)return "Check VF / known length";
#endif
  if (ca.cal==CABLE_CAL_BAD) return "Full calibration required";
  if (ca.cal==CABLE_CAL_POWER) return "Calibration power mismatch";
  if (!ca.ready) return "Waiting for completed sweep";
  switch(ca.result.status) {
    case BR_CABLE_BAD_INPUT: return "Check VF / known length";
    case BR_CABLE_CHECK_RANGE: return "Check frequency range / points";
    case BR_CABLE_CHECK_REFLECTION: return "Check cable / termination";
    case BR_CABLE_CHECK_VF: return "Check known length (VF)";
    default: return ca.cal==CABLE_CAL_INT?"SOLT interpolated":"SOLT calibrated";
  }
}
static void cable_range_text(char *s,unsigned size) {
#ifdef BREEZE_ADAPTIVE_SD
  if(ca.sd_search) {strcpy(s,"50 kHz - 250 MHz");return;}
#endif
  plot_printf(s,size,"%qHz - %qHz",ca.range.start,ca.range.stop);
}
static void cable_points_text(char *s,unsigned size) {
#ifdef BREEZE_ADAPTIVE_SD
  if(ca.sd_search) {plot_printf(s,size,"%u pts / %u ms",ca.points,ca.elapsed_ms);return;}
#endif
  plot_printf(s,size,"%u pts",ca.points);
}
// Keep the footer between the actual range and point-count labels. The
// full diagnostic remains available in Details if it does not fit here.
static void cable_footer_status(const char *status,pixel_t fg) {
  bool changed=menu_tile_changed(10,fg,status);
  char s[48];
  cable_points_text(s,sizeof(s));
  bool points_changed=menu_tile_changed(15,ca.sd_search,s);
  if (!changed && !points_changed) return;
  // The elapsed time and point count vary between live SD searches. Clear
  // the complete footer before recomputing its three non-overlapping fields.
  grid_fill(0,266,LCD_WIDTH,16,AT_BG);
  int right=472-aa_width(&aa_font_13,s)-6;
  at_text(right+6,274,s,&aa_font_13,GRID_SECONDARY,AT_BG);
  cable_range_text(s,sizeof(s));
  int left=8+aa_width(&aa_font_13,s)+6;
  at_text(8,274,s,&aa_font_13,GRID_SECONDARY,AT_BG);
  int width=right-left;
  if (width<=0) return;
  if (aa_width(&aa_font_13,status)>width) {
#ifdef BREEZE_ADAPTIVE_SD
    if(ca.sd_search==BR_SD_ERROR)status="SD CAL err";
    else if(ca.sd_search==BR_SD_ABORTED)status="Cancelled";
    else
#endif
    if (ca.cal==CABLE_CAL_BAD) status="Full calibration required";
    else if (ca.cal==CABLE_CAL_POWER) status="Power mismatch";
    else if (!ca.ready) status="Waiting...";
    else switch(ca.result.status) {
      case BR_CABLE_BAD_INPUT: status="Check VF / length";break;
      case BR_CABLE_CHECK_RANGE: status="Check range";break;
      case BR_CABLE_CHECK_REFLECTION: status="Check cable";break;
      case BR_CABLE_CHECK_VF: status="Check VF";break;
      default: status=ca.cal==CABLE_CAL_INT?"SOLT INT":"SOLT OK";break;
    }
  }
  if (aa_width(&aa_font_13,status)>width) status="...";
  if (aa_width(&aa_font_13,status)<=width)
    grid_text(left+width/2,274,status,&aa_font_13,width,fg,AT_BG);
}
static const char *const cable_detail_names[]={"Physical length","Velocity factor","Electrical length",
  "Characteristic impedance (est.)","Propagation delay","Round-trip delay","Quarter-wave frequency",
  "Eighth-wave frequency","Termination"};
static const char *cable_termination(void) {
  if (ca.ready) {
    if (ca.result.termination==BR_CABLE_TERM_OPEN) return "OPEN";
    if (ca.result.termination==BR_CABLE_TERM_SHORT) return "SHORT";
  }
  return "Unknown";
}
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
    case 8: strcpy(s,cable_termination());break;
  }
}
static void cable_update(void) {
  char s[32];
  if (ca.details) {
    for (unsigned i=0;i<9;++i) {
      cable_format(s,i);
      cable_field(i,267,37+i*27,207,s,&aa_font_17,GRID_TEXT,GRID_BG);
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
    bool number_changed=menu_tile_changed(0,fg,key);
    if (number_changed) {
      // The end label follows the actual unit, not the reserved digit box.
      // Erase its old position before drawing a wider number.
      if (ca.termination_x) grid_fill(ca.termination_x,100,100,28,AT_BG);
      int uw=aa_width(&aa_font_22,unit)+12;
      int right=at_digits_rect(s,fg,8,64,360-uw,100);
      grid_fill(368-uw,64,uw,100,AT_BG);
      at_text(right+8,137,unit,&aa_font_22,fg,AT_BG);
      int x=right+uw+14; // 18 px after the unit
      ca.termination_x=x<320?320:x>374?374:x;
    }
    if (ca.measure_vf) {
      if (response_finite(ca.known) && ca.known>0.0f)plot_printf(s,sizeof(s),"%.4Fm",ca.known);
      else strcpy(s,"---");
    } else plot_printf(s,sizeof(s),"%.1f %%",ca.known);
    cable_field(2,8,194,224,s,&aa_font_22,GRID_TEXT,AT_BG);
    cable_format(s,3);cable_field(3,248,194,224,s,&aa_font_22,GRID_TEXT,AT_BG);
    cable_format(s,4);cable_field(4,8,235,224,s,&aa_font_22,GRID_TEXT,AT_BG);
    cable_format(s,5);cable_field(5,248,235,224,s,&aa_font_22,GRID_TEXT,AT_BG);
    const char *end=cable_termination();
    // Use a muted mix of the theme trace accent and secondary text.
    // Unknown is neutral, and neither termination is a warning.
    pixel_t end_fg=ca.ready && ca.result.termination!=BR_CABLE_TERM_UNKNOWN
      ?aa_mix(AT_YELLOW,GRID_SECONDARY,7):GRID_SECONDARY;
    bool end_changed=menu_tile_changed(11,end_fg,end);
    if (number_changed || end_changed) {
      grid_fill(ca.termination_x,100,100,28,AT_BG);
      at_text(ca.termination_x,114,end,band_tile_font(end,96,26),end_fg,AT_BG);
    }
  }
  if (!ca.details) {
    pixel_t status_color=ca.ready && ca.result.status==BR_CABLE_OK?GRID_SECONDARY:AT_YELLOW;
    cable_footer_status(cable_status(),status_color);
  }
}
static void cable_background(void) {
  menu_invalidate_display();
  grid_fill(0,0,LCD_WIDTH,LCD_HEIGHT,ca.details?GRID_BG:AT_BG);
  breeze_header_begin(ca.details?"Cable Details":"Cable Analysis",35);
  if (ca.details) {
    for (unsigned i=0;i<9;++i) at_text(12,49+i*27,cable_detail_names[i],&aa_font_17,GRID_SECONDARY,GRID_BG);
  } else {
    grid_text(188,51,ca.measure_vf?"Velocity factor":"Cable length",&aa_font_22,360,GRID_TEXT,AT_BG);
    grid_text(120,183,ca.measure_vf?"Known length":"Velocity factor",&aa_font_17,224,GRID_SECONDARY,AT_BG);
    grid_text(360,183,"Impedance Z0 (est.)",&aa_font_17,224,GRID_SECONDARY,AT_BG);
    grid_text(120,225,"Propagation delay",&aa_font_17,224,GRID_SECONDARY,AT_BG);
    grid_text(360,225,"Round-trip delay",&aa_font_17,224,GRID_SECONDARY,AT_BG);
  }
  cable_buttons();cable_update();
}
static void cable_open(void) {
  plot_cache_set_cable();
  memset(&ca,0,sizeof(ca));ca.fresh=true;
#ifdef BREEZE_ADAPTIVE_SD
  cable_sd_header=0;
#endif
  selection=-1;ui_mode=UI_CABLE;grid_menu_visible=false;
  menu_invalidate_display();set_area_size(0,0);
  props_mode&=~(TD_MARKER_TRACK|DOMAIN_MODE);
  sweep_mode|=SWEEP_ONCE;
}
static void cable_action(unsigned i) {
  if (i==0) {
    if (ca.details) {ca.details=false;ca.focus=0;cable_background();return;}
#ifdef BREEZE_ADAPTIVE_SD
    if(ca.sd_search){cable_sd_header=0;sweep_mode|=SWEEP_ONCE;}
#endif
    ui_mode=UI_MENU;selection=-1;menu_invalidate_display();mode_open_actions();menu_draw(-1);
  } else if (i==1 && !ca.details) {ca.details=true;ca.focus=0;cable_background();}
  else if (i==(ca.details?1:2)) h4_capture_screen();
}
static void cable_touch(int x,int y) {
  if (!plot_cache_cable_owned() || ca.fresh) return;
  if (y<282 || y>=314 || x<6 || x>=474) return;
  unsigned pitch=ca.details?236:157;
  if ((x-6)%pitch>=(ca.details?232:154)) return;
  touch_wait_release();cable_action((x-6)/pitch);
}
static void cable_lever(uint16_t status) {
  if (!plot_cache_cable_owned() || ca.fresh) return;
  if (status&EVT_BUTTON_SINGLE_CLICK) {cable_action(ca.focus);return;}
  if (!(status&(EVT_UP|EVT_DOWN))) return;
  unsigned n=ca.details?2:3;
  ca.focus=(ca.focus+(status&EVT_UP?1:n-1))%n;
  cable_buttons();
}
static bool cable_frame(bool completed) {
  if (!plot_cache_cable_owned()) {cable_open();return true;}
  const h4_mode_range *p=h4_mode_range_for(H4_MODE_CABLE);
  bool measure_vf=p->swr_scale!=0;
  float known=measure_vf?real_cable_len:h4_cable_vf_percent(velocity_factor,p),ref=cable_reference();
  h4_range_t range={getFrequency(0),getFrequency(sweep_points-1)};
  unsigned cal=cable_cal();
#ifdef BREEZE_ADAPTIVE_SD
  // One search per UI loop, never an inner blocking repeat loop. The main
  // loop services touch/lever/USB before starting the next acquisition.
  if(ca.fresh || ca.sd_search) {
    uint32_t started=chVTGetSystemTimeX();
    // Avoid hammering the SD card after a persistent I/O/calibration error.
    if(ca.sd_search==BR_SD_ERROR &&
       (uint32_t)(started-ca.sd_finished)<MS2ST(250)) {
      breeze_header_status(false);return true;
    }
    uint16_t count=0;
    unsigned sd=breeze_sd_cable_search(measure_vf,known,&ca.sd_result,&count);
    if(sd!=BR_SD_ABSENT) {
      sweep_mode&=~SWEEP_ONCE;
      // A pending touch/lever event is processed by the next UI loop.
      // Keep the last complete report while that event is pending.
      if(sd==BR_SD_ABORTED && !ca.fresh)return true;
      bool first=ca.fresh;
      ca.sd_search=sd;ca.range=(h4_range_t){BR_CABLE_SD_START,BR_CABLE_SD_STOP};
      ca.sd_finished=chVTGetSystemTimeX();
      ca.elapsed_ms=(uint32_t)(ca.sd_finished-started)/(CH_CFG_ST_FREQUENCY/1000u);
      ca.result=ca.sd_result;
      ca.points=count;ca.measure_vf=measure_vf;ca.known=known;ca.reference=50.0f;
      ca.cal=sd==BR_SD_USED && count?CABLE_CAL_INT:CABLE_CAL_BAD;
      cable_sd_header=ca.cal==CABLE_CAL_INT?2:1;
      ca.ready=true;ca.fresh=false;ca.discard=false;
      if(first){ca.focus=0;cable_background();}
      else {breeze_header_status(false);cable_update();}
      return true;
    }
    if(ca.sd_search) {
      // Both files removed / SD unavailable: require a fresh ordinary sweep.
      ca.sd_search=BR_SD_ABSENT;cable_sd_header=0;ca.fresh=true;
      completed=false;
    }
  }
#endif
  if (ca.fresh || ca.points!=sweep_points || ca.range.start!=range.start || ca.range.stop!=range.stop ||
      ca.measure_vf!=measure_vf || ca.known!=known || ca.reference!=ref || ca.cal!=cal) {
    ca.range=range;ca.points=sweep_points;ca.measure_vf=measure_vf;
    ca.known=known;ca.reference=ref;ca.cal=cal;ca.ready=ca.fresh=false;ca.discard=!completed;ca.focus=0;
    memset(&ca.result,0,sizeof(ca.result));cable_background();
    sweep_mode|=SWEEP_ONCE;return true; // never consume the sweep from before entry/change
  }
  breeze_header_status(false);
  if (completed && ca.discard) {ca.discard=false;sweep_mode|=SWEEP_ONCE;return true;}
  if (completed) {
    if (cal>=CABLE_CAL_OK) {
      breeze_cable_analyze(range,sweep_points,measured[0],ref,measure_vf,known,&ca.result);
      ca.ready=true;
    } else {ca.ready=false;memset(&ca.result,0,sizeof(ca.result));}
    cable_update();
  }
  if (!ca.ready && cal>=CABLE_CAL_OK && !(sweep_mode&SWEEP_ENABLE)) sweep_mode|=SWEEP_ONCE;
  return true;
}
#ifdef BREEZE_ADAPTIVE_SD
bool ui_cable_adaptive_idle(void) {
  return ui_mode==UI_CABLE && plot_cache_cable_owned() && ca.sd_search!=BR_SD_ABSENT;
}
#endif
#undef ca
