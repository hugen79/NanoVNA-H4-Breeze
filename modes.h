/* CPU-only measurement UI profiles. No acquisition or calibration data. */
#ifndef H4_MODES_H
#define H4_MODES_H
#include "bands.h"
#include <stdint.h>
#include <stdbool.h>
typedef enum {
  H4_MODE_RESPONSE, H4_MODE_SWR, H4_MODE_BODE, H4_MODE_SMITH, H4_MODE_RX,
  H4_MODE_MULTI, H4_MODE_CABLE, H4_MODE_TDR, H4_MODE_COMPONENTS,
  H4_MODE_COUNT, H4_MODE_NONE=255
} h4_mode_id;
typedef enum { H4_GROUP_RESPONSE, H4_GROUP_ANTENNA, H4_GROUP_MULTI,
               H4_GROUP_CABLE, H4_GROUP_COMPONENTS, H4_GROUP_COUNT } h4_mode_group;
typedef struct {
  h4_range_t range;
  uint32_t mask;
  uint16_t points, bandwidth, expansion;
  uint8_t vf;
  bool valid, manual;
  bool per_band; // Legacy modes.ini field, no longer selects an algorithm.
} h4_mode_range;
typedef struct {
  uint8_t enabled, type, channel, smith;
  float scale, refpos;
} h4_mode_trace;
typedef struct {
  uint32_t frequency;
  uint16_t index;
  uint8_t enabled;
} h4_mode_marker;
typedef struct {
  h4_mode_trace tr[4];
  h4_mode_marker mk[8];
  uint16_t flags;
  int8_t active_trace, marker_active_idx, marker_previous_idx;
  uint8_t measure;
  bool valid;
} h4_mode_view;
h4_mode_group h4_mode_group_for(h4_mode_id id);
unsigned h4_mode_default_expansion(h4_mode_id id);
h4_mode_range *h4_mode_range_for(h4_mode_id id);
h4_mode_view *h4_mode_view_for(h4_mode_id id);
// Antenna SWR profile: indices into the existing scale/limit cycles.
#define H4_SWR_SCALE_COUNT 5u
#define H4_SWR_LIMIT_COUNT 4u
extern uint8_t h4_swr_settings[2]; // scale, limit; zero = Auto / 2.0
void h4_modes_forget_bands(void);
bool h4_mode_cal_outside(h4_range_t r, bool apply, uint32_t start, uint32_t stop);
#endif
