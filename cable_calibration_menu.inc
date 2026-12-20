#include "breeze_cal_steps.h"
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
    if(!cleared && !error)error="检查 microSD";
  }
#ifdef BREEZE_LC
  if(lc_active){
    if(error)ui_message_box("LC 校准",error,1500);
    lc_enter(0);
    return;
  }
#endif
  menu_move_back(false);
  if(error)ui_message_box("线缆校准",error,1500);
}
static UI_FUNCTION_CALLBACK(cable_cal_open_cb) {
  (void)data;
  if(!cable_cal_begin()) {
    cable_sd_header=2;sweep_mode|=SWEEP_ONCE;
    ui_message_box("线缆校准","检查 microSD",1500);
    return;
  }
  sweep_mode|=SWEEP_ONCE;
  menu_push_submenu(menu_cable_calibration);
  selection=0;
}
static UI_FUNCTION_ADV_CALLBACK(cable_cal_step_acb) {
  if(b)return;
  last_button=0;
  if(!cable_cal_collect(data)) {
    cable_cal_menu_finish(false,"测量 / SD 错误");return;
  }
  sweep_mode|=SWEEP_ONCE;
  selection=cal_next_index(menu_cable_calibration,cable_cal_progress(),OSL_COUNT);
}
static UI_FUNCTION_CALLBACK(cable_cal_done_cb) {
  (void)data;
  if(cable_cal_progress()!=((1u<<OSL_COUNT)-1u))return;
  bool ok=cable_cal_done();
  cable_cal_menu_finish(ok,ok?NULL:"校准 / SD 错误");
}
static UI_FUNCTION_CALLBACK(cable_cal_back_cb) {
  (void)data;
  cable_cal_menu_finish(false,NULL);
}
static const menuitem_t menu_cable_calibration[]={
  {MT_ADV_CALLBACK,CAL_OPEN,"开路",cable_cal_step_acb},
  {MT_ADV_CALLBACK,CAL_SHORT,"短路",cable_cal_step_acb},
  {MT_ADV_CALLBACK,CAL_LOAD,"负载",cable_cal_step_acb},
  {MT_ADV_CALLBACK,CAL_ISOLN,"隔离",cable_cal_step_acb},
  {MT_ADV_CALLBACK,CAL_THRU,"直通",cable_cal_step_acb},
  {MT_CALLBACK,0,"完成",cable_cal_done_cb},
  {MT_CALLBACK,0,"返回",cable_cal_back_cb},
  {MT_NEXT,0,NULL,NULL}
};
static bool cable_cal_menu_disabled(const menuitem_t *m) {
  return m && m->reference==(const void *)cable_cal_done_cb &&
         cable_cal_progress()!=((1u<<OSL_COUNT)-1u);
}
static inline unsigned cable_cal_tile_state(unsigned i) {
  return cal_tile_state(menu_cable_calibration,cable_cal_progress(),OSL_COUNT,i);
}
#undef OSL_COUNT
