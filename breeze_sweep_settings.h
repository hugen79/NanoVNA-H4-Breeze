/* Breeze global Sweep settings in the three formerly reserved CONFIG bytes.
 * Native Profi CONFIG/RTC fields remain independent. No disk layout change. */
#ifndef BREEZE_SWEEP_SETTINGS_H
#define BREEZE_SWEEP_SETTINGS_H
#include <stdint.h>
typedef struct {
  uint16_t points, bandwidth;
  uint8_t power, enhanced;
} breeze_sweep_settings;
static inline breeze_sweep_settings breeze_sweep_read(const uint8_t b[3]) {
  uint32_t v=(uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16;
  uint16_t points=v&511u;
  unsigned power=(v>>18)&7u;
  if ((v&0xa00000u)!=0xa00000u || points<SWEEP_POINTS_MIN || points>SWEEP_POINTS_MAX || power>4)
    return (breeze_sweep_settings){SWEEP_POINTS_MAX,BANDWIDTH_1000,255,0};
  return (breeze_sweep_settings){points,(v>>9)&511u,power==4?255:power,!!(v&0x400000u)};
}
static inline void breeze_sweep_write(uint8_t b[3],breeze_sweep_settings s) {
  // Bit 22 is the enable flag; existing CONFIG values default to OFF.
  uint32_t v=0xa00000u|(s.enhanced?0x400000u:0u)|(uint32_t)s.points|((uint32_t)s.bandwidth<<9)|((uint32_t)(s.power>3?4:s.power)<<18);
  b[0]=v;b[1]=v>>8;b[2]=v>>16;
}
#endif
