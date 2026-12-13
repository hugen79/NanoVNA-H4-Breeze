#!/usr/bin/env python3
from pathlib import Path
import subprocess, tempfile, os, shlex
root=Path(__file__).resolve().parents[1]
s=(root/'lcd.c').read_text()
a=s.index('uint32_t breeze_sd_sector_count(void) {')
b=s.index('\n}\n#endif',a)+2
src=r'''
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#define CT_POWER_ON 0x80
#define SD_SPI_RX_SPEED 0
#define CMD9 9
#define SD_TOKEN_START_BLOCK 0xfe
static unsigned CardStatus=CT_POWER_ON;
static uint16_t spi_buffer[2048];
static uint8_t test_csd[16];
static bool read_ok=true;
static void SD_Select_SPI(unsigned s){(void)s;}
static void SD_Unselect_SPI(void){}
static unsigned SD_SendCmd(unsigned c,unsigned a){assert(c==9&&!a);return 0;}
static bool SD_RxDataBlock(uint8_t*p,unsigned n,unsigned t){assert(n==16&&t==0xfe&&p==(uint8_t*)spi_buffer);memcpy(p,test_csd,n);return read_ok;}
'''+s[a:b]+r'''
int main(void){
 // CSD v2: 32 GiB (32 * 2^30 / 512 sectors).
 test_csd[0]=0x40; test_csd[7]=0;test_csd[8]=0xff;test_csd[9]=0xff;
 assert(breeze_sd_sector_count()==67108864u);
 // CSD v1: C_SIZE=4095, C_SIZE_MULT=7, READ_BL_LEN=9 -> 1 GiB.
 memset(test_csd,0,16);test_csd[5]=9;test_csd[6]=3;test_csd[7]=255;test_csd[8]=0xc0;test_csd[9]=3;test_csd[10]=0x80;
 assert(breeze_sd_sector_count()==2097152u);
 // 2^32 sectors cannot be represented by this driver.
 memset(test_csd,0,16);test_csd[0]=0x40;test_csd[7]=0x3f;test_csd[8]=255;test_csd[9]=255;
 assert(breeze_sd_sector_count()==0);
 test_csd[0]=0x80;assert(breeze_sd_sector_count()==0);
 read_ok=false;assert(breeze_sd_sector_count()==0);read_ok=true;
 CardStatus=0;assert(breeze_sd_sector_count()==0);
 puts("Breeze CSD: v1/v2 capacities, overflow, unknown format, no-card and I/O failure passed");
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'test.c'; p.write_text(src)
 subprocess.run(shlex.split(os.environ.get('CC','cc'))+['-std=c11','-O2','-Wall','-Wextra','-Werror',str(p),'-o',str(p.with_suffix(''))],check=True)
 subprocess.run([str(p.with_suffix(''))],check=True)
