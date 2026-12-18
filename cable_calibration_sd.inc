/* Independent three-range calibration. No ordinary properties/calibration
 * buffer, C0, profile or calibration source is ever overwritten. The only
 * large scratch is measured[][], already owned by the cable UI. Close and
 * unmount before any LCD drawing or RF sweep (shared SPI workspace). */
#include "breeze_solt_terms.h"
#define CAB_CAL_ALL ((1u<<CAL_TYPE_COUNT)-1u)
#define CAB_CAL_BLOCK 128u
_Static_assert(CAL_TYPE_COUNT*CAB_CAL_BLOCK*2*sizeof(float)<=sizeof measured,"SD SOLT scratch fits");
static H4_UI_CCM_ZERO struct {
  uint16_t bandwidth;
  uint8_t power,mask;
  bool active;
} cable_cal_session;
static bool cable_cal_mount(void) {
  if(breeze_usb_storage_active())return false;
  lcd_bulk_finish();
  if(f_mount(fs_volume,"",1)==FR_OK)return true;
  f_mount(NULL,"",0);return false;
}
static void cable_cal_unmount(void){f_mount(NULL,"",0);}
static bool cable_cal_discard(void) {
  cable_cal_session.active=false;cable_cal_session.mask=0;
  if(!cable_cal_mount())return false;
  bool ok=cable_cal_recover();
  if(ok) {
    for(unsigned b=0;b<BR_CABLE_SD_BANDS;++b)if(!cable_file_remove(cable_tmp_names[b]))ok=false;
    if(!cable_file_remove(CAB_TXN_NEW))ok=false;
  }
  cable_cal_unmount();breeze_measure_sd_finish();return ok;
}
/* IEEE-754 check by bits: isfinite() is not reliable with -ffast-math. */
static bool cable_cal_finite(float v) {
  uint32_t bits;memcpy(&bits,&v,sizeof bits);return (bits&0x7f800000u)!=0x7f800000u;
}
static bool cable_cal_values(const float *v,unsigned count) {
  for(unsigned i=0;i<count;++i)if(!cable_cal_finite(v[i]))return false;
  return true;
}
static bool cable_cal_create(unsigned b) {
  if(f_open(fs_file,cable_tmp_names[b],FA_CREATE_NEW|FA_WRITE)!=FR_OK)return false;
  // Clone only the ordinary header. Override the independent grid, load,
  // power and status; write no ordinary coefficient into the cable files.
  unsigned char *h=(unsigned char *)measured;
  memcpy(h,&current_props,CAB_SD_HEADER);
#define CAB_PUT(field,value) do { __typeof__(current_props.field) v=(value); memcpy(h+offsetof(properties_t,field),&v,sizeof v); } while(0)
  CAB_PUT(magic,PROPERTIES_MAGIC);CAB_PUT(_frequency0,cable_cal_start(b));CAB_PUT(_frequency1,cable_cal_stop(b));
  CAB_PUT(_cal_frequency0,cable_cal_start(b));CAB_PUT(_cal_frequency1,cable_cal_stop(b));
  CAB_PUT(_sweep_points,SWEEP_POINTS_MAX);CAB_PUT(_cal_sweep_points,SWEEP_POINTS_MAX);
  CAB_PUT(_power,cable_cal_session.power);CAB_PUT(_cal_power,cable_cal_session.power);
  CAB_PUT(_cal_status,0);CAB_PUT(_cal_load_r,50.0f);
#undef CAB_PUT
  bool ok=cable_cal_write(h,CAB_SD_HEADER);
  // Preallocate only; every raw term must be written before finalization.
  if(ok)ok=f_lseek(fs_file,sizeof(properties_t)-1)==FR_OK && cable_cal_write("",1);
  if(f_close(fs_file)!=FR_OK)ok=false;
  return ok;
}
static bool cable_cal_begin(void) {
  cable_cal_session.active=false;cable_cal_session.mask=0;
  if(!cable_cal_mount())return false;
  FRESULT dir=f_mkdir("/CalibrationAdv");
  bool recovered=(dir==FR_OK || dir==FR_EXIST) && cable_cal_recover(),ok=recovered;
  if(ok) {
    for(unsigned b=0;b<BR_CABLE_SD_BANDS;++b)if(!cable_file_remove(cable_tmp_names[b]))ok=false;
    if(!cable_file_remove(CAB_TXN_NEW))ok=false;
  }
  cable_cal_session.power=current_props._power;cable_cal_session.bandwidth=config._bandwidth;
  for(unsigned b=0;ok && b<BR_CABLE_SD_BANDS;++b)ok=cable_cal_create(b);
  if(!ok && recovered)for(unsigned b=0;b<BR_CABLE_SD_BANDS;++b)(void)cable_file_remove(cable_tmp_names[b]);
  cable_cal_unmount();breeze_measure_sd_finish();
  cable_cal_session.active=ok;return ok;
}
static unsigned cable_cal_progress(void) {
  return cable_cal_session.active?cable_cal_session.mask:0;
}
static bool cable_cal_unchanged(void) {
  return cable_cal_session.active && current_props._power==cable_cal_session.power && config._bandwidth==cable_cal_session.bandwidth;
}
static uint32_t cable_cal_offset(unsigned term,unsigned point) {
  return CAB_SD_HEADER+((term*SWEEP_POINTS_MAX+point)*2u)*sizeof(float);
}
static bool cable_cal_collect(unsigned term) {
  if(term>=CAL_TYPE_COUNT || !cable_cal_unchanged())return false;
  cable_cal_session.mask&=~(1u<<term);
  unsigned channel=term==CAL_THRU || term==CAL_ISOLN;
  for(unsigned b=0;b<BR_CABLE_SD_BANDS;++b) {
    if(!breeze_measure_sd_standard(cable_cal_start(b),cable_cal_stop(b),channel) ||
       !cable_cal_values(&measured[channel][0][0],SWEEP_POINTS_MAX*2u) || !cable_cal_mount()){
      breeze_measure_sd_finish();return false;
    }
    bool ok=f_open(fs_file,cable_tmp_names[b],FA_READ|FA_WRITE)==FR_OK;
    if(ok) {
      ok=f_size(fs_file)==sizeof(properties_t) && f_lseek(fs_file,cable_cal_offset(term,0))==FR_OK &&
         cable_cal_write(measured[channel],sizeof measured[channel]);
      if(f_close(fs_file)!=FR_OK)ok=false;
    }
    cable_cal_unmount();breeze_measure_sd_finish();
    if(!ok)return false;
  }
  cable_cal_session.mask|=1u<<term;return true;
}
static bool cable_cal_finalize(unsigned b) {
  if(f_open(fs_file,cable_tmp_names[b],FA_READ|FA_WRITE)!=FR_OK)return false;
  bool ok=f_size(fs_file)==sizeof(properties_t);
  float (*v)[CAB_CAL_BLOCK][2]=(void *)measured;
  for(unsigned base=0;ok && base<SWEEP_POINTS_MAX;base+=CAB_CAL_BLOCK) {
    unsigned n=SWEEP_POINTS_MAX-base;if(n>CAB_CAL_BLOCK)n=CAB_CAL_BLOCK;
    for(unsigned t=0;ok && t<CAL_TYPE_COUNT;++t)
      ok=f_lseek(fs_file,cable_cal_offset(t,base))==FR_OK && cable_cal_read(v[t],n*2*sizeof(float)) && cable_cal_values(&v[t][0][0],n*2);
    if(!ok)break;
    for(unsigned i=0;i<n;++i) {
      // Reject degenerate standard pairs instead of writing NaNs/Infs.
      float dr=v[CAL_OPEN][i][0]-v[CAL_SHORT][i][0],di=v[CAL_OPEN][i][1]-v[CAL_SHORT][i][1];
      float tr=v[CAL_THRU][i][0]-v[CAL_ISOLN][i][0],ti=v[CAL_THRU][i][1]-v[CAL_ISOLN][i][1];
      if(!(dr*dr+di*di>0.0f) || !(tr*tr+ti*ti>0.0f)){ok=false;break;}
      solt_es(v[CAL_OPEN][i],v[CAL_SHORT][i],v[CAL_LOAD][i],v[ETERM_ES][i]);
      solt_er(v[CAL_SHORT][i],v[CAL_LOAD][i],v[ETERM_ES][i],-1,v[ETERM_ER][i]);
      solt_et(v[CAL_THRU][i],v[CAL_ISOLN][i],v[ETERM_ET][i]);
    }
    for(unsigned t=0;ok && t<CAL_TYPE_COUNT;++t)
      ok=cable_cal_values(&v[t][0][0],n*2) && f_lseek(fs_file,cable_cal_offset(t,base))==FR_OK && cable_cal_write(v[t],n*2*sizeof(float));
  }
  const uint16_t status=CALSTAT_APPLY|CALSTAT_ED|CALSTAT_ES|CALSTAT_ER|CALSTAT_ET|CALSTAT_EX;
  if(ok)ok=f_lseek(fs_file,offsetof(properties_t,_cal_status))==FR_OK && cable_cal_write(&status,sizeof status) && f_lseek(fs_file,0)==FR_OK;
  uint32_t sum=0;size_t left=offsetof(properties_t,checksum);
  while(ok && left) {
    UINT n=left>sizeof measured?sizeof measured:left;
    ok=cable_cal_read(measured,n);if(ok)sum=caldata_checksum_update(sum,measured,n);left-=n;
  }
  if(ok)ok=cable_cal_write(&sum,sizeof sum);
  if(f_close(fs_file)!=FR_OK)ok=false;
  return ok;
}
static bool cable_cal_verify_set(const char *const names[BR_CABLE_SD_BANDS]) {
  cable_sd_reader_t r={.transactional=true};
  bool ok=true;
  for(unsigned b=0;ok && b<BR_CABLE_SD_BANDS;++b)ok=cable_sd_open_named(&r,b,names[b]);
  if(!cable_sd_close(&r))ok=false;
  return ok;
}
static bool cable_cal_done(void) {
  if(!cable_cal_unchanged() || cable_cal_session.mask!=CAB_CAL_ALL || !cable_cal_mount())return false;
  // Finalization overwrites raw data in TMP; a failed Done ends the session.
  cable_cal_session.active=false;cable_cal_session.mask=0;
  bool ok=true;
  for(unsigned b=0;ok && b<BR_CABLE_SD_BANDS;++b)ok=cable_cal_finalize(b);
  if(ok)ok=cable_cal_verify_set(cable_tmp_names);
  if(ok)ok=cable_cal_begin_commit() && cable_cal_verify_set(cable_sd_names) && cable_cal_commit_verified();
  if(!ok && cable_cal_recover()){
    for(unsigned b=0;b<BR_CABLE_SD_BANDS;++b)(void)cable_file_remove(cable_tmp_names[b]);
    (void)cable_file_remove(CAB_TXN_NEW);
  }
  cable_cal_unmount();breeze_measure_sd_finish();return ok;
}
