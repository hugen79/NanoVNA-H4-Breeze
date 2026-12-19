#!/usr/bin/env python3
"""Generate private build-time 4-bit AA glyph tables from locally supplied fonts.
No external UI code is used. Keep the upstream font licenses with generated data.
"""
import argparse
from collections import Counter
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

SPECIAL = '↵Δ▼∞←→πµΩ°'
SIZES = (13, 17, 22)

def encode(values):
    out = []
    i = 0
    while i < len(values):
        n = 1
        while n < 16 and i + n < len(values) and values[i+n] == values[i]:
            n += 1
        out.append(((n-1)<<4) | values[i])
        i += n
    return out

def subset(records, data):
    # Preserve code points, baseline and direct lookup. Omitted entries
    # share both the width and the RLE stream of the existing question mark.
    chars = SPECIAL + ''.join(map(chr, range(32, 127)))
    assert len(records) == len(chars)
    kept, packed = {}, []
    for c, (offset, width), (end, _) in zip(chars, records, records[1:] + [(len(data), 0)]):
        if c in 'Δ▼π°@~$&':
            continue
        kept[c] = (len(packed), width)
        packed.extend(data[offset:end])
    return [kept.get(c, kept['?']) for c in chars], packed

def make_font(primary, symbols, size):
    fonts = [ImageFont.truetype(str(p), size) for p in (primary, symbols)]
    chars = [(fonts[0], chr(c)) if c >= 32 else (fonts[1], SPECIAL[c-22]) for c in range(22,127)]
    boxes = [f.getbbox(c, anchor='ls') for f,c in chars]
    top = min(b[1] for b in boxes)
    bottom = max(b[3] for b in boxes)
    height = bottom-top
    records, data = [], []
    for (f,c), (x0,_,x1,_) in zip(chars,boxes):
        left = min(0,x0)
        width = max(1, max(round(f.getlength(c)),x1)-left)
        assert width*height <= 2048 and width < 256 and height < 256
        im = Image.new('L',(width,height))
        ImageDraw.Draw(im).text((-left,-top),c,font=f,fill=255,anchor='ls')
        vals = [(v*15+127)//255 for v in im.getdata()]
        encoded = encode(vals)
        assert [v&15 for v in encoded for _ in range((v>>4)+1)] == vals
        records.append((len(data),width))
        data.extend(encoded)
    assert len(data) < 65536
    records,data=subset(records,data)
    return height,records,data

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--font',type=Path,required=True)
    ap.add_argument('--symbols',type=Path,default=Path('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'))
    ap.add_argument('--output',type=Path,default=Path('fonts/h4_smooth_generated.h'))
    args=ap.parse_args()
    name=ImageFont.truetype(str(args.font),17).getname()
    print('Primary font:',name)
    fonts = [make_font(args.font, args.symbols, s) for s in SIZES]
    write_fonts(fonts, args.output)

def pack_fonts(fonts):
    # Split by physical offsets, not character order (aliases share '?').
    groups = []
    for _, records, data in fonts:
        starts = sorted({o for o, _ in records})
        groups.append({a: bytes(data[a:b]) for a,b in zip(starts, starts[1:]+[len(data)])})
    runs = [r for group in groups for r in group.values()]
    singles = sorted(set(b''.join(runs)))
    if len(singles) == 256:
        raise ValueError('No spare RLE code for the single-run sentinel')
    empty = next(i for i in range(256) if i not in singles)
    pairs = Counter(pair for r in runs for pair in zip(r, r[1:]))
    entries = [(x,) for x in singles] + [p for p,_ in pairs.most_common(256-len(singles))]
    ids = {p:i for i,p in enumerate(entries)}
    table = [p[0] | ((p[1] if len(p)==2 else empty)<<8) for p in entries]
    packed = []
    for (height, records, _), group in zip(fonts, groups):
        offsets, data = {}, []
        for offset, r in group.items():
            offsets[offset] = len(data)
            i = 0
            while i < len(r):
                token = ids.get(tuple(r[i:i+2]), ids[(r[i],)])
                data.append(token)
                i += len(entries[token])
            assert bytes(x for t in data[offsets[offset]:] for x in entries[t]) == r
        packed.append((height, [(offsets[o], w) for o,w in records], data))
    return empty, table, packed

def write_fonts(fonts, output):
    empty, table, fonts = pack_fonts(fonts)
    out=['/* Generated raster resources. Do not edit. */',
         '/* Source font: Atkinson Hyperlegible, Copyright 2020 Braille Institute of America, Inc.; SIL OFL 1.1. */',
         '/* Special glyphs: DejaVu Sans; see the DejaVu font license. */',
         '#ifndef H4_SMOOTH_GENERATED_H', '#define H4_SMOOTH_GENERATED_H',
         'typedef struct { uint16_t offset; uint8_t width; } aa_glyph_t;',
         'typedef struct { const aa_glyph_t *glyph; const uint8_t *data; uint8_t height; } aa_font_t;']
    out.append(f'#define AA_NO_RUN {empty}u')
    out.append('static const uint16_t aa_pairs[] = {')
    out.extend('  '+', '.join(f'0x{x:04x}' for x in table[i:i+8])+',' for i in range(0,len(table),8))
    out.append('};')
    total=2*len(table)
    for s,(h,records,data) in zip(SIZES,fonts):
        out.append(f'static const aa_glyph_t aa_glyph_{s}[] = {{')
        out.extend(f'  {{{offset}, {width}}},' for offset,width in records)
        out.append('};')
        out.append(f'static const uint8_t aa_data_{s}[] = {{')
        out.extend('  '+', '.join(f'0x{x:02x}' for x in data[i:i+16])+',' for i in range(0,len(data),16))
        out.append('};')
        out.append(f'static const aa_font_t aa_font_{s} = {{aa_glyph_{s}, aa_data_{s}, {h}}};')
        n=len(data)+4*len(records)
        total+=n
        print(f'{s}px: height={h}, glyph resources={n} bytes')
    out.append('#endif')
    output.parent.mkdir(parents=True,exist_ok=True)
    output.write_text('\n'.join(out)+'\n')
    print(f'Total glyph resources: {total} bytes (plus renderer code)')

if __name__=='__main__':
    main()
