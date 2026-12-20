#!/usr/bin/env python3
"""Build tools/fusion-pixel-12px-subset.ttf from the full Fusion Pixel font.

Usage:
    python3 tools/subset_fusion_font.py /path/to/fusion-pixel-12px-proportional-zh_hans.ttf

The firmware only embeds the characters used by its own UI.  Keeping a matching
subset font makes `tools/gen_cjk_font.py` reproducible without shipping the
7 MB upstream TTF.  Re-run this script if you add a Chinese character that the
current subset does not contain.
"""
import os
import sys

from fontTools import subset

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_cjk_font import collect_chars  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'tools', 'fusion-pixel-12px-subset.ttf')


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    characters = set(collect_chars()) | {chr(i) for i in range(0x20, 0x7f)}
    options = subset.Options()
    options.name_IDs = ['*']
    options.name_legacy = True
    options.name_languages = ['*']
    options.notdef_outline = True
    options.recalc_bounds = True
    options.layout_features = ['*']
    font = subset.load_font(sys.argv[1], options)
    subsetter = subset.Subsetter(options)
    subsetter.populate(text=''.join(sorted(characters)))
    subsetter.subset(font)
    subset.save_font(font, OUT, options)
    print('%s: %d characters' % (OUT, len(characters)))


if __name__ == '__main__':
    main()
