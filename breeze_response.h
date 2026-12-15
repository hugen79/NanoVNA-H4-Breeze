/* CPU-only working state for the dedicated H4 Frequency Response display.
 * No acquisition, calibration or persistent profile data is stored here. */
#ifndef BREEZE_RESPONSE_H
#define BREEZE_RESPONSE_H
#include <stdbool.h>
#include <stdint.h>
#include "bands.h"
#define BR_POINTS_MAX 401u

typedef enum {
  BR_GRAPH_S21_SWR, BR_GRAPH_S21_S11, BR_GRAPH_S21_PHASE, BR_GRAPH_COUNT
} breeze_response_graph_t;
typedef enum {
  BR_ANALYSIS_OFF, BR_ANALYSIS_BPF, BR_ANALYSIS_LPF, BR_ANALYSIS_HPF,
  BR_ANALYSIS_BSF, BR_ANALYSIS_COUNT
} breeze_response_analysis_t;

typedef struct {
  h4_range_t range;
  uint16_t points;
  uint8_t graph; /* breeze_response_graph_t */
} breeze_response_sweep_t;

typedef enum {
  BR_SCALE_DEFAULT, BR_SCALE_AUTO_MAX, BR_SCALE_AUTO_MIN, BR_SCALE_AUTO_BOTH, BR_SCALE_COUNT
} breeze_response_scale_mode_t;
typedef struct { float lo, hi; uint8_t shrink; bool valid; } breeze_response_axis_t;

/* Each cutoff is independent: a truncated sweep may contain only one.
 * Frequencies are rounded to Hz after interpolation in S21 dB. */
enum { BR_CUT_LOW=1, BR_CUT_HIGH=2 };
typedef struct {
  uint32_t low_hz, high_hz;
  float level_db;
  uint8_t valid;
} breeze_response_filter_t;

typedef struct {
  float value[2][BR_POINTS_MAX];
  float memory[BR_POINTS_MAX];
  breeze_response_sweep_t live, stored;
  h4_range_t base;
  uint16_t marker;
  uint8_t zoom, stored_trace;
  bool ready, memory_valid, memory_visible;
  breeze_response_axis_t axis[2];
  uint8_t scale_menu, scale_draft, scale_focus;
  breeze_response_filter_t filter;
  bool memory_menu;
  uint8_t memory_focus;
} breeze_response_workspace_t;

/* Start with an empty workspace on entry, not on internal menu changes. */
void breeze_response_open(breeze_response_workspace_t *w, h4_range_t base,
                          uint16_t points);
/* Called by the sweep/UI thread before copying values from a completed sweep.
 * The caller must discard sweeps collected before a range or graph change. */
bool breeze_response_begin(breeze_response_workspace_t *w, h4_range_t range,
                           uint16_t points, breeze_response_graph_t graph);
void breeze_response_commit(breeze_response_workspace_t *w);
/* Analyze the completed live S21 LogMag curve only, at peak - 3 dB.
 * BPF uses the peak, BSF the deepest notch; LPF/HPF use one peak-side edge. */
void breeze_response_analyze(breeze_response_workspace_t *w, unsigned analysis);
bool breeze_response_store(breeze_response_workspace_t *w, unsigned trace_id);
void breeze_response_clear(breeze_response_workspace_t *w);
/* Reconstruct the same rounded linear frequencies as main.c getFrequency(). */
uint32_t breeze_response_frequency(const breeze_response_sweep_t *s, unsigned i);
/* Never extrapolate, and interpolate phase across its +/-180 degree seam. */
bool breeze_response_memory_at(const breeze_response_workspace_t *w,
                               uint32_t f, float *value);
/* Independent Y axes; six shared grid divisions. Invalid samples ignored. */
void breeze_response_scale_reset(breeze_response_workspace_t *w, unsigned channel);
bool breeze_response_scale_update(breeze_response_workspace_t *w, unsigned channel, unsigned policy);
/* Clip a segment to the vertical range before converting to pixels. */
bool breeze_response_clip(const breeze_response_axis_t *axis, float *x0, float *a, float *x1, float *b);
/* A zoom step returns a range clamped within the original scan. */
bool breeze_response_zoom_range(h4_range_t base, uint32_t center,
                                unsigned zoom, h4_range_t *out);
static inline unsigned breeze_next_zoom(unsigned zoom) {
  return zoom==1 ? 2 : zoom==2 ? 4 : 1;
}
#endif
