/* Called on the UI/sweep thread with the volume mounted, no open files.
 * Journal exists from BEFORE the first rename until all new CAL files are
 * verified. Rollback is idempotent, including interrupted rollback itself.
 * This is a FAT recovery protocol, not an atomic filesystem transaction. */
#include "breeze_cable_adaptive.h"
// The LC screen owns this selector only on the sweep thread. Never share
// rollback files between the two independent sets.
#ifdef BREEZE_LC
#include "breeze_lc.h"
#define SD_GRID_COUNT (lc_active?LC_BANDS:BR_CABLE_SD_BANDS)
#else
#define lc_active false
#define SD_GRID_COUNT BR_CABLE_SD_BANDS
#endif
static const char *const cab_sd[]={"/CalibrationAdv/CABLOW.CAL","/CalibrationAdv/CABHIGH.CAL","/CalibrationAdv/CABUHF.CAL"};
static const char *const cab_tmp[]={"/CalibrationAdv/CABLOW.TMP","/CalibrationAdv/CABHIGH.TMP","/CalibrationAdv/CABUHF.TMP"};
static const char *const cab_bak[]={"/CalibrationAdv/CABLOW.BAK","/CalibrationAdv/CABHIGH.BAK","/CalibrationAdv/CABUHF.BAK"};
#define CAB_TXN (lc_active?"/CalibrationAdv/LCSET.TXN":"/CalibrationAdv/CABPAIR.TXN")
#define CAB_TXN_NEW (lc_active?"/CalibrationAdv/LCSET.NEW":"/CalibrationAdv/CABPAIR.NEW")
static const char *const lc_sd[]={"/CalibrationAdv/LCLOW.CAL","/CalibrationAdv/LCHIGH.CAL","/CalibrationAdv/LCUHF.CAL","/CalibrationAdv/LCSRF.CAL"};
static const char *const lc_tmp[]={"/CalibrationAdv/LCLOW.TMP","/CalibrationAdv/LCHIGH.TMP","/CalibrationAdv/LCUHF.TMP","/CalibrationAdv/LCSRF.TMP"};
static const char *const lc_bak[]={"/CalibrationAdv/LCLOW.BAK","/CalibrationAdv/LCHIGH.BAK","/CalibrationAdv/LCUHF.BAK","/CalibrationAdv/LCSRF.BAK"};
#define cable_sd_names  (lc_active?lc_sd:cab_sd)
#define cable_tmp_names (lc_active?lc_tmp:cab_tmp)
#define cable_bak_names (lc_active?lc_bak:cab_bak)
static bool cable_file_exists(const char *name,bool *exists) {
  FRESULT r=f_stat(name,NULL);*exists=r==FR_OK;
  return r==FR_OK || r==FR_NO_FILE;
}
static bool cable_file_remove(const char *name) {
  FRESULT r=f_unlink(name);return r==FR_OK || r==FR_NO_FILE;
}
static bool cable_cal_read(void *dst,UINT bytes) {
  UINT n=0;return f_read(fs_file,dst,bytes,&n)==FR_OK && n==bytes;
}
static bool cable_cal_write(const void *src,UINT bytes) {
  UINT n=0;return f_write(fs_file,src,bytes,&n)==FR_OK && n==bytes;
}
static bool cable_cal_recover(void) {
  bool pending;
  if(!cable_file_exists(CAB_TXN,&pending))return false;
  if(!pending)return true; // an unfinished .NEW never authorizes renaming CAL
  if(f_open(fs_file,CAB_TXN,FA_READ)!=FR_OK)return false;
  uint8_t tag[2];
  bool ok=f_size(fs_file)==sizeof tag && cable_cal_read(tag,sizeof tag);
  if(f_close(fs_file)!=FR_OK)ok=false;
  // Invalid journal: fail closed; never guess which generation is active.
  if(!ok || tag[0]>((1u<<SD_GRID_COUNT)-1u) || tag[1]!=(uint8_t)(0xa0|tag[0]))return false;
  for(unsigned b=0;b<SD_GRID_COUNT;++b) {
    bool bak,cal;
    if(!cable_file_exists(cable_bak_names[b],&bak) || !cable_file_exists(cable_sd_names[b],&cal))return false;
    if(bak) {
      if(!(tag[0]&(1u<<b)) || !cable_file_remove(cable_sd_names[b]) ||
         f_rename(cable_bak_names[b],cable_sd_names[b])!=FR_OK)return false;
    } else if(tag[0]&(1u<<b)) {
      if(!cal)return false; // original must still exist, or already restored
    } else if(!cable_file_remove(cable_sd_names[b]))return false;
  }
  for(unsigned b=0;b<SD_GRID_COUNT;++b)if(!cable_file_remove(cable_tmp_names[b]))return false;
  return cable_file_remove(CAB_TXN);
}
static bool cable_cal_begin_commit(void) {
  // Caller first recovers any previous journal and validates all TMP files.
  uint8_t tag[2]={0,0};
  for(unsigned b=0;b<SD_GRID_COUNT;++b) {
    bool exists;
    if(!cable_file_remove(cable_bak_names[b]) || !cable_file_exists(cable_sd_names[b],&exists))return false;
    if(exists)tag[0]|=1u<<b;
  }
  tag[1]=0xa0|tag[0];
  if(!cable_file_remove(CAB_TXN_NEW) || f_open(fs_file,CAB_TXN_NEW,FA_CREATE_NEW|FA_WRITE)!=FR_OK)return false;
  bool ok=cable_cal_write(tag,sizeof tag);
  if(f_close(fs_file)!=FR_OK)ok=false; // flush before touching the old set
  if(!ok){(void)cable_file_remove(CAB_TXN_NEW);return false;}
  // Publish only a fully written, closed journal. If power fails while
  // writing .NEW, no CAL file has been touched.
  if(f_rename(CAB_TXN_NEW,CAB_TXN)!=FR_OK)return false;
  for(unsigned b=0;b<SD_GRID_COUNT;++b) {
    if((tag[0]&(1u<<b)) && f_rename(cable_sd_names[b],cable_bak_names[b])!=FR_OK)return false;
    if(f_rename(cable_tmp_names[b],cable_sd_names[b])!=FR_OK)return false;
  }
  return true; // keep journal until caller verifies new set
}
static bool cable_cal_commit_verified(void) {
  // Removing the journal is the commit point. Do NOT roll back afterwards.
  if(!cable_file_remove(CAB_TXN))return false;
  for(unsigned b=0;b<SD_GRID_COUNT;++b)(void)cable_file_remove(cable_bak_names[b]);
  return true;
}
