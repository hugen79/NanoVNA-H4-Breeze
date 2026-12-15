/* H4 band manager, independent of display and storage drivers. */
#ifndef H4_BANDS_H
#define H4_BANDS_H
#include <stdbool.h>
#include <stdint.h>
#define H4_BAND_MAX 32u
#define H4_BAND_NAME 16u
#define H4_BAND_EXP_MAX 1000u
#define H4_BAND_LINE 80u
#define H4_BAND_HEADER "# Breeze bands v1"
bool h4_band_header(const char *line);

typedef struct {
  uint32_t start, stop;
  char name[H4_BAND_NAME];
  bool quick;
} h4_band_t;
typedef struct { uint32_t start, stop; } h4_range_t;
/* 1 = row, 0 = empty/comment, -1 = invalid. */
int h4_band_parse(const char *line, h4_band_t *out);
bool h4_band_append(h4_band_t *table, unsigned *count, const h4_band_t *row);
bool h4_band_range(const h4_band_t *table, unsigned count, uint32_t mask,
                   unsigned expansion, uint32_t min, uint32_t max,
                   h4_range_t *out);
/* Strict decimal integer, bounded without overflow. */
bool h4_band_uint(const char *s, uint32_t max, uint32_t *out);
/* Automatic amateur-band graph overlays, independent of the selected mask. */
uint32_t h4_band_visible_mask(const h4_band_t *table, unsigned count, h4_range_t range, bool show);
/* Inclusive, rounded pixel coordinate, clipped to the visible span. */
static inline int h4_band_plot_x(h4_range_t range, uint32_t hz, int x, int width) {
  if (range.stop<=range.start) return x+width/2;
  if (hz<=range.start) return x;
  if (hz>=range.stop) return x+width-1;
  return x+(int)(((uint64_t)(hz-range.start)*(width-1)+(range.stop-range.start)/2)/(range.stop-range.start));
}
extern const h4_band_t h4_default_bands[];
extern const unsigned h4_default_band_count;
#endif
