#ifndef BREEZE_CAL_PATH_H
#define BREEZE_CAL_PATH_H
#define BREEZE_CAL_DIR "/Calibration"
#define BREEZE_CAL_PATH_SIZE (sizeof(BREEZE_CAL_DIR "/")+FF_LFN_BUF)
// Keep the basename separate for display. Never accept a path from the keypad.
static bool breeze_cal_path(char *path,const char *name) {
  unsigned n=0;
  while(name[n]) {
    if(n>=FF_LFN_BUF || name[n]=='/' || name[n]=='\\' || name[n]==':')return false;
    ++n;
  }
  if(!n || !strcmp(name,".") || !strcmp(name,".."))return false;
  memcpy(path,BREEZE_CAL_DIR "/",sizeof(BREEZE_CAL_DIR));
  memcpy(path+sizeof(BREEZE_CAL_DIR),name,n+1);
  return true;
}
#endif
