#ifndef BREEZE_LC_H
#define BREEZE_LC_H
#include <stdint.h>
#include <stdbool.h>
// LC only. Adjacent 401-point grids share their boundary standard.
#define LC_BANDS 4u
#define LC_MID_HZ 1000000u
#define LC_HIGH_HZ 10000000u
#define LC_MAX_HZ 100000000u
typedef struct {float r,i;} lc_complex;
typedef struct {lc_complex open,shorted;} lc_pair;
typedef struct {float x,mag2,r;} lc_sample;
typedef struct {
  uint32_t hz;
  float terms[5][2];
  lc_pair fixture;
  lc_complex reference;
} lc_point;
typedef struct {
  uint32_t magic,base[LC_BANDS],valid,sum[LC_BANDS],check;
} lc_header;
typedef struct {
  // One frequency band at a time. Never alias measured[] (ED/ES/ER cache).
  lc_pair adapter[401];
  lc_header hdr;
  uint32_t base[LC_BANDS],pending[LC_BANDS],generation;
  // LC tracking completes before Z acquisition. Back reinitializes LC.
  union {lc_point point[7];float impedance[201];};
  lc_point scratch;
  uint32_t hz,srf,tick;
  float nominal,filtered;
  uint16_t cycles;
  uint8_t band,focus,mask,change,power,reuse;
  bool ready,zero,first,cal,checked,choice,q_full,residual;
  uint8_t errors;
  char notice[32];
  uint16_t q[201]; // Q tenths or Z log height + 1, 0 is a gap
  uint32_t qstart,qstep,q_target;
  uint8_t cursor,peak;
  bool plot,q_pending,q_rescan,z_plot;
} lc_workspace;
typedef bool (*lc_reader)(uint32_t hz,lc_sample *out);
#endif
