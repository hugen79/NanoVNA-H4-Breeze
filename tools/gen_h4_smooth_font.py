#!/usr/bin/env python3
"""Generate private build-time 4-bit AA glyph tables from locally supplied fonts.
No external UI code is used. Keep the upstream font licenses with generated data.
"""
import argparse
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
    return height,records,data

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--font',type=Path,required=True)
    ap.add_argument('--symbols',type=Path,default=Path('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'))
    ap.add_argument('--output',type=Path,default=Path('fonts/h4_smooth_generated.h'))
    args=ap.parse_args()
    name=ImageFont.truetype(str(args.font),17).getname()
    print('Primary font:',name)
    out=['/* Generated raster resources. Do not edit. */',
         '/* Source font: Atkinson Hyperlegible, Copyright 2020 Braille Institute of America, Inc.; SIL OFL 1.1. */',
         '/* Special glyphs: DejaVu Sans; see the DejaVu font license. */',
         '#ifndef H4_SMOOTH_GENERATED_H', '#define H4_SMOOTH_GENERATED_H',
         'typedef struct { uint16_t offset; uint8_t width; } aa_glyph_t;',
         'typedef struct { const aa_glyph_t *glyph; const uint8_t *data; uint8_t height; } aa_font_t;']
    total=0
    for s in SIZES:
        h,records,data=make_font(args.font,args.symbols,s)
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
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_text('\n'.join(out)+'\n')
    print(f'Total glyph resources: {total} bytes (plus renderer code)')

if __name__=='__main__':
    main()
