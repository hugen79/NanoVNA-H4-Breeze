/* Versioned, checked text profiles for Breeze. CPU-only state. */
#ifndef BREEZE_MODE_STORE_H
#define BREEZE_MODE_STORE_H
#include "modes.h"
#define H4_STORE_LINE 128u
/* Reading returns 1 for a line, 0 for EOF, -1 for error. Writing returns 1 on success. */
typedef int (*h4_store_io)(void *ctx, char *line, unsigned size, bool write);
typedef struct {
  uint32_t min_freq, max_freq;
  uint16_t min_points, max_points, flags;
  uint8_t trace_types, smith_types, measure_types;
} h4_store_limits;
uint32_t h4_store_band_hash(const h4_band_t *table, unsigned count);
bool h4_store_write(h4_mode_id active, uint32_t bands, h4_store_io io, void *ctx, uint32_t *checksum);
void h4_store_install(void);
bool h4_store_read(const h4_store_limits *limits, uint32_t bands, h4_store_io io, void *ctx,
                   bool install, h4_mode_id *active, uint32_t *checksum);
#endif
