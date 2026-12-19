/* Breeze H4 UI palette. Keys match Theme Editor themes.ini v1.
 * RGB565 is the LCD driver's byte-swapped pixel representation.
 * CPU-only state: never supply a palette address to DMA. */
#ifndef BREEZE_THEME_H
#define BREEZE_THEME_H
#include <stdint.h>

/* Single source of truth for the color roles and compiled defaults. */
#define BREEZE_THEME_COLORS(X) \
  X(background, 12, 19, 29) \
  X(menu_background, 13, 19, 27) \
  X(header, 28, 38, 51) \
  X(button, 28, 43, 58) \
  X(button_action, 36, 92, 137) \
  X(button_selected, 38, 88, 124) \
  X(border, 53, 70, 88) \
  X(accent, 123, 198, 255) \
  X(text, 240, 245, 249) \
  X(text_secondary, 159, 180, 199) \
  X(active, 100, 220, 163) \
  X(rule, 67, 87, 105) \
  X(graph_background, 16, 27, 37) \
  X(graph_grid, 67, 87, 105) \
  X(trace_1, 248, 211, 72) \
  X(trace_2, 0, 217, 255) \
  X(trace_memory, 211, 107, 239) \
  X(marker_manual, 248, 211, 72) \
  X(marker_auto, 240, 245, 249) \
  X(band_fill, 40, 72, 61) \
  X(band_text, 124, 228, 166) \
  X(limit_line, 107, 155, 142) \
  X(advice_background, 51, 48, 33) \
  X(band_selected_bg, 32, 88, 60) \
  X(band_selected_text, 166, 245, 196) \
  X(band_unselected_bg, 48, 56, 64) \
  X(band_unselected_text, 224, 229, 234) \
  X(scan_background, 32, 75, 112) \
  X(selection, 255, 255, 0) \
  X(cal_next_bg, 80, 69, 24) \
  X(cal_next_text, 255, 228, 119) \
  X(cal_ok, 0, 255, 0) \
  X(cal_int, 255, 255, 0) \
  X(cal_pwr, 255, 165, 0) \
  X(cal_off, 255, 0, 0) \
  X(swr_good, 0, 255, 0) \
  X(swr_mid, 255, 255, 0) \
  X(swr_bad, 255, 32, 32) \
  X(swr_segments, 0, 255, 0) \
  X(battery_good, 124, 228, 166) \
  X(battery_low, 255, 60, 55)

typedef struct {
#define BREEZE_THEME_FIELD(name,r,g,b) uint16_t name;
  BREEZE_THEME_COLORS(BREEZE_THEME_FIELD)
#undef BREEZE_THEME_FIELD
  uint8_t overlay_opacity; // percent; reserved for Frequency Response
} breeze_theme_t;

#define BREEZE_THEME_COLOR_INIT(name,r,g,b) .name = RGB565(r,g,b),
#define BREEZE_THEME_DEFAULT { BREEZE_THEME_COLORS(BREEZE_THEME_COLOR_INIT) .overlay_opacity = 70 }

// Choose readable black/white glyph ink from the actual quantized marker fill.
// Approximate linear luminance using squared RGB components (gamma ~2).
// No new theme key or persistent memory; maximum weighted sum fits uint32_t.
static inline uint16_t breeze_theme_marker_ink(uint16_t color) {
  unsigned v=((color&255u)<<8)|(color>>8);
  unsigned r=v>>11, g=(v>>5)&63u, b=v&31u;
  r=(r<<3)|(r>>2); g=(g<<2)|(g>>4); b=(b<<3)|(b>>2);
  uint32_t light=2126u*r*r+7152u*g*g+722u*b*b;
  return light>=116400000u?0x0000u:0xffffu;
}

_Static_assert(sizeof(breeze_theme_t)==84, "H4 palette storage budget");
#endif
