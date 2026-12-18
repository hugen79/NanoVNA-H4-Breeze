/* Independent H4 low-pass impulse TDR. No persistent or RF state ownership. */
#ifndef BREEZE_TDR_H
#define BREEZE_TDR_H
#include <stdbool.h>
#include <stdint.h>
#include "breeze_cable_adaptive.h"
#define BR_TDR_BINS 201u           /* positive bins, excluding DC */
#define BR_TDR_FFT 512u
#define BR_TDR_SAMPLES (BR_TDR_FFT/2+1)
#define BR_TDR_DC1 50000u
#define BR_TDR_DC2 100000u

typedef enum { BR_TDR_MINIMUM, BR_TDR_NORMAL, BR_TDR_MAXIMUM } breeze_tdr_window_t;
typedef struct {
  uint32_t step_hz;
  float spacing_m;                 /* FFT sample spacing, NOT resolution */
  uint16_t range_m, vf_tenth;      /* 695 = 69.5% */
  uint16_t last;                   /* last sample needed to cover range_m */
  bool uhf, reduced;
} breeze_tdr_plan_t;
typedef struct {
  breeze_tdr_plan_t plan;
  float spectrum[BR_TDR_BINS][2];  /* retained across SD coefficient reads */
  float impulse[BR_TDR_SAMPLES];
  float dc;
  bool collected, ready;
} breeze_tdr_workspace_t;
/* Prefer full bandwidth; a missing UHF file caps bandwidth at 250 MHz. */
bool breeze_tdr_plan(breeze_tdr_plan_t *p, unsigned range_m, unsigned vf_tenth, bool uhf);
unsigned breeze_tdr_band(const breeze_tdr_plan_t *p, uint32_t hz);
/* Collect 2 low-frequency DC probes and 201 uniformly spaced positive bins. */
bool breeze_tdr_collect(breeze_tdr_workspace_t *w, breeze_cable_read_fn read, void *ctx);
/* Caller supplies 4096 bytes AFTER releasing FatFs/LCD; no FFT while SD open. */
bool breeze_tdr_transform(breeze_tdr_workspace_t *w, float fft_buffer[BR_TDR_FFT][2], unsigned window);
/* Native unnormalized Kaiser weight; implemented next to existing VNA window. */
float breeze_tdr_window_weight(uint32_t k, uint32_t n, uint16_t beta);
#endif
