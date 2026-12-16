/* cables.ini: quoted name, dimensionless VF (0.01..1). No dynamic memory. */
#ifndef BREEZE_CABLE_PRESETS_H
#define BREEZE_CABLE_PRESETS_H
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define H4_CABLE_PAGE 6
#define H4_CABLE_NAME 64
#define H4_CABLE_LINE 128
typedef struct { char name[H4_CABLE_NAME]; uint16_t tenth; } h4_cable_preset_t;
typedef struct {
  h4_cable_preset_t row[H4_CABLE_PAGE];
  h4_cable_preset_t scratch;
  char line[H4_CABLE_LINE];
  unsigned page;
  uint8_t count, focus;
  bool more,error;
} h4_cable_picker_t;
// Manual percent entry: one fractional digit, no overflow or native integer conversion.
static inline unsigned cable_vf_input_tenth(const char *s) {
  unsigned whole=0,frac=0;
  while (*s>='0' && *s<='9') {
    whole=whole*10+(*s++-'0');if(whole>100)return 0;
  }
  if (*s=='.' || *s==',') {++s;if(*s>='0' && *s<='9')frac=*s++-'0';}
  unsigned n=whole*10+frac;
  return !*s && n>=10 && n<=1000?n:0;
}
static inline const char *cable_skip_space(const char *s) {
  while (*s==' ' || *s=='\t' || *s=='\r') ++s;
  return s;
}
static inline bool cable_preset_parse(const char *s,h4_cable_preset_t *out) {
  s=cable_skip_space(s);
  if (*s++!='"') return false;
  const char *name=s;
  while (*s && *s!='"') ++s;
  unsigned len=s-name;
  if (*s!='"' || !len || len>=H4_CABLE_NAME) return false;
  s=cable_skip_space(s+1);
  if (*s++!=',') return false;
  s=cable_skip_space(s);
  unsigned whole=0, frac=0, digits=0, round=0;
  if (*s=='0' || *s=='1') whole=*s++-'0';
  else if (*s!='.') return false;
  if (*s=='.') {
    ++s;
    while (*s>='0' && *s<='9') {
      unsigned d=*s++-'0';
      if (whole==1 && d) return false;
      if (digits<3) frac=frac*10+d;
      else if (digits==3) round=d>=5;
      ++digits;
    }
    if (!digits) return false;
  }
  s=cable_skip_space(s);
  if (*s && *s!='#' && *s!=';') return false;
  while (digits<3) {frac*=10;++digits;}
  unsigned tenth=whole*1000+frac+round;
  if (tenth<10 || tenth>1000) return false;
  memcpy(out->name,name,len);out->name[len]=0;out->tenth=tenth;
  return true;
}
#endif
