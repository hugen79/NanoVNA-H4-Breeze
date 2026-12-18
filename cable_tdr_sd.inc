/* Backend only; TDR UI owns breeze_plot_memory.tdr before entry.
 * No LCD/progress redraw while mounted, and no FFT until FatFs is released. */
#include "breeze_tdr.h"
_Static_assert(FFT_SIZE==BR_TDR_FFT && sizeof(spi_buffer)>=BR_TDR_FFT*2*sizeof(float),"TDR FFT workspace fits");
static unsigned breeze_sd_tdr_scan(breeze_tdr_workspace_t *w,unsigned range_m,unsigned vf_tenth,unsigned window) {
  w->collected=w->ready=false;
  if(window>BR_TDR_MAXIMUM || !breeze_tdr_plan(&w->plan,range_m,vf_tenth,true))return BR_SD_ERROR;
  if(operation_requested)return BR_SD_ABORTED;
  if(breeze_usb_storage_active())return BR_SD_ERROR;
  lcd_bulk_finish();
  if(f_mount(fs_volume,"",1)!=FR_OK){f_mount(NULL,"",0);return BR_SD_ABSENT;}
  cable_sd_reader_t r={.first=true};
  bool ok=cable_cal_recover() && cable_sd_pair(&r);
  // The LOW/HIGH pair is mandatory; the third file is needed only if
  // the planned sweep crosses the HIGH/UHF boundary. Invalid UHF can
  // reduce resolution, never silently leave a gap in the spectrum.
  if(ok && w->plan.step_hz*BR_TDR_BINS>=BR_CABLE_SD_UHF_SWITCH) {
    ok=cable_sd_close(&r);
    if(ok && !cable_sd_open(&r,2)) {
      ok=cable_sd_close(&r) && !operation_requested && breeze_tdr_plan(&w->plan,range_m,vf_tenth,false);
    }
  }
  if(ok)ok=breeze_tdr_collect(w,cable_sd_sample,&r);
  if(!cable_sd_close(&r))ok=false;
  if(f_mount(NULL,"",0)!=FR_OK)ok=false;
  breeze_measure_sd_finish();
  if(operation_requested || !ok){w->collected=false;return operation_requested?BR_SD_ABORTED:BR_SD_ERROR;}
  ok=breeze_tdr_transform(w,(float(*)[2])spi_buffer,window);
  if(operation_requested){w->ready=false;return BR_SD_ABORTED;}
  return ok?BR_SD_USED:BR_SD_ERROR;
}
