"""Check editor v1 palette schema and the actual compiled default RGB565 values.
Device-side parsing is tested separately by test_theme_io_host.py.
"""
from pathlib import Path
import configparser
import os
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
path = root / 'doc/themes.ini'
assert path.read_text().splitlines()[0] == '# Breeze themes v1'
ini = configparser.ConfigParser(interpolation=None)
ini.read(path, encoding='utf-8')
assert ini['settings']['active'] == 'Breeze'
with tempfile.TemporaryDirectory() as tmp:
    src = Path(tmp) / 'palette.c'
    exe = Path(tmp) / 'palette'
    src.write_text(r'''
#include <stdio.h>
#define RGB565(r,g,b) ((((g)&0x1c)<<11)|(((b)&0xf8)<<5)|((r)&0xf8)|(((g)&0xe0)>>5))
#include "breeze_theme.h"
int main(void) {
  const breeze_theme_t p = BREEZE_THEME_DEFAULT;
#define PRINT_FIELD(name,r,g,b) printf("%s=%04x\n", #name, (unsigned)p.name);
  BREEZE_THEME_COLORS(PRINT_FIELD)
#undef PRINT_FIELD
  printf("overlay_opacity=%u\n", (unsigned)p.overlay_opacity);
}
''')
    subprocess.run(shlex.split(os.environ.get('CC','cc')) + ['-std=c11','-Wall','-Wextra','-Werror','-I',str(root),str(src),'-o',str(exe)],check=True)
    compiled = dict(line.split('=') for line in subprocess.check_output([str(exe)],text=True).splitlines())

def lcd565(value):
    assert len(value) == 7 and value[0] == '#'
    r,g,b = bytes.fromhex(value[1:])
    word = ((r>>3)<<11) | ((g>>2)<<5) | (b>>3)
    return f'{((word&255)<<8)|(word>>8):04x}'

assert len(compiled) == 42
assert set(ini.sections()) == {'settings','Breeze','Night','Day','Phosphor','Amber'}
for section in ini.sections():
    if section == 'settings':
        continue
    assert set(ini[section]) == set(compiled), section
    for key,value in ini[section].items():
        if key == 'overlay_opacity':
            assert 0 <= int(value) <= 100
            if section == 'Breeze':
                assert value == compiled[key]
        else:
            actual = lcd565(value)
            if section == 'Breeze':
                assert actual == compiled[key], key
print('Theme v1 schema: 41 RGB565 colors + opacity, five SD palettes, built-in defaults: PASS (84 B)')
