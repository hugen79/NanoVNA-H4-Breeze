/* Experimental adaptive S11 cable search. No ownership of calibration or RF state. */
#ifndef BREEZE_CABLE_ADAPTIVE_H
#define BREEZE_CABLE_ADAPTIVE_H
#include "breeze_response.h"
#define BR_CABLE_SD_START 50000u
#define BR_CABLE_SD_STOP 250000000u
#define BR_CABLE_SD_SWITCH 4500000u
#define BR_CABLE_SD_LOW_STOP 5000000u
#define BR_CABLE_SD_HIGH_START 4000000u
/* band 0/1 is explicit: all refinement points must use a single calibration. */
typedef bool (*breeze_cable_read_fn)(void *ctx, unsigned band, uint32_t hz, float s11[2]);
bool breeze_cable_adaptive(breeze_cable_read_fn read, void *ctx, bool measure_vf,
                           float known, breeze_cable_result_t *out, uint16_t *samples);
enum { BR_SD_ABSENT, BR_SD_USED, BR_SD_ERROR, BR_SD_ABORTED };
#endif
