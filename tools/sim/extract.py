#!/usr/bin/env python3
"""Compile selected shared UI functions directly from the current firmware."""
from pathlib import Path
import sys
root = Path(__file__).resolve().parents[2]
ui = (root / 'ui.c').read_text()
fmt = (root / 'chprintf.c').read_text()
plot = (root / 'plot.c').read_text()
def part(s, a, b):
    start = s.index(a)
    return s[start:s.index(b, start)]
chunks = [part(ui, '#define H4_TILE_CACHE_MAX', '\n#endif\nstatic int8_t'),
          part(ui, 'static const uint8_t tune_scales[]', '\nstatic UI_FUNCTION'),
          part(ui, '#define GRID_BG ', '\nstatic const uint8_t grid_icons'),
          part(ui, 'static void grid_fill(', '// Shared H4 status header:'),
          fmt[fmt.index('// Enable [flags]'):],
          part(plot, 'static float linear(', '\n//***'),
          part(plot, 'static float swr(', '\n//***')]
Path(sys.argv[1]).write_text('\n'.join(chunks))
# Band Manager state machine and adaptive tile geometry, compiled unchanged.
band = [part(ui, 'static H4_UI_CCM_ZERO h4_band_t band_sd', '// Use the original FatFs workspace'),
        part(ui, 'static bool band_auto_range(void)', 'static UI_FUNCTION_ADV_CALLBACK(menu_band_reload_acb)'),
        part(ui, 'static const menuitem_t menu_band_range[]={', '\n#endif'),
        part(ui, 'static void input_band_range(', '\n#endif'),
        part(ui, 'static UI_FUNCTION_ADV_CALLBACK(tune_setting)', 'static const menuitem_t menu_mode_actions[]='),
        part(ui, 'static int get_lines_count(', 'static void ensure_selection'),
        part(ui, '#define SUB_X 7', 'static const char *sub_title'),
        part(ui, 'static void sub_label(', 'static void sub_draw')]
Path(sys.argv[1]).with_name('band_shared.inc').write_text('\n'.join(band))

Path(sys.argv[1]).with_name('header_shared.inc').write_text(part(ui, '// Shared H4 status header:', '// End shared H4 status header.'))
