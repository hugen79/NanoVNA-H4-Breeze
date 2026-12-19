/* Independent three-range Cable SOLT menu. The backend owns all session state.
 * Rendering only reads the mask; no SD access or acquisition from draw code. */
static const menuitem_t menu_cable_calibration[];
#ifdef BREEZE_LC
#define OSL_COUNT (lc_active?3:CAL_TYPE_COUNT)
#else
#define OSL_COUNT CAL_TYPE_COUNT
#endif
static void cable_cal_menu_abandon(void) {
  (void)cable_cal_discard();
  cable_sd_header=2;
  sweep_mode|=SWEEP_ONCE;
}
static void cable_cal_menu_finish(bool saved,const char *error) {
  if(saved) {
    cable_sd_header=1; // All published files were verified by Done.
    sweep_mode|=SWEEP_ONCE;
  } else {
    bool cleared=cable_cal_discard();
    cable_sd_header=2;
    sweep_mode|=SWEEP_ONCE;
    if(!cleared && !error)error="Check microSD";
  }
#ifdef BREEZE_LC
  if(lc_active){
    if(error)ui_message_box("LC Calibration",error,1500);
    lc_enter(0);
    return;
  }
#endif
  menu_move_back(false);
  if(error)ui_message_box("Cable calibration",error,1500);
}
static UI_FUNCTION_CALLBACK(cable_cal_open_cb) {
  (void)data;
  if(!cable_cal_begin()) {
    cable_sd_header=2;sweep_mode|=SWEEP_ONCE;
    ui_message_box("Cable calibration","Check microSD",1500);
    return;
  }
  sweep_mode|=SWEEP_ONCE;
  menu_push_submenu(menu_cable_calibration);
  selection=0;
}
static UI_FUNCTION_ADV_CALLBACK(cable_cal_step_acb) {
  if(b) {
    if(cable_cal_progress()&(1u<<data))b->icon=BUTTON_ICON_CHECK;
    return;
  }
  last_button=0;
  if(!cable_cal_collect(data)) {
    cable_cal_menu_finish(false,"Measurement / SD error");return;
  }
  sweep_mode|=SWEEP_ONCE;
  // Focus the first unmeasured standard, or Done when all five are ready.
  unsigned mask=cable_cal_progress();
  for(selection=0;selection<OSL_COUNT;++selection)
    if(!(mask&(1u<<menu_cable_calibration[selection].data)))break;
}
static UI_FUNCTION_CALLBACK(cable_cal_done_cb) {
  (void)data;
  if(cable_cal_progress()!=((1u<<OSL_COUNT)-1u))return;
  bool ok=cable_cal_done();
  cable_cal_menu_finish(ok,ok?NULL:"Calibration / SD error");
}
static UI_FUNCTION_CALLBACK(cable_cal_back_cb) {
  (void)data;
  cable_cal_menu_finish(false,NULL);
}
static const menuitem_t menu_cable_calibration[]={
  {MT_ADV_CALLBACK,CAL_OPEN,"Open",cable_cal_step_acb},
  {MT_ADV_CALLBACK,CAL_SHORT,"Short",cable_cal_step_acb},
  {MT_ADV_CALLBACK,CAL_LOAD,"Load",cable_cal_step_acb},
  {MT_ADV_CALLBACK,CAL_ISOLN,"Isoln",cable_cal_step_acb},
  {MT_ADV_CALLBACK,CAL_THRU,"Thru",cable_cal_step_acb},
  {MT_CALLBACK,0,"Done",cable_cal_done_cb},
  {MT_CALLBACK,0,"Back",cable_cal_back_cb},
  {MT_NEXT,0,NULL,NULL}
};
static bool cable_cal_menu_disabled(const menuitem_t *m) {
  return m && m->reference==(const void *)cable_cal_done_cb &&
         cable_cal_progress()!=((1u<<OSL_COUNT)-1u);
}
#undef OSL_COUNT
