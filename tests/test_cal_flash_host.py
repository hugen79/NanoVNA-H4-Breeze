"""Test real storage functions on a simulated 256 KiB Flash, and linker boundaries.
Requires a Linux host C compiler and GNU ld. No hardware erase is performed.
"""
from pathlib import Path
import os, re, shlex, subprocess, tempfile

root = Path(__file__).resolve().parents[1]
hw = (root/'hardware.h').read_text()
h = (root/'nanovna.h').read_text()
ui = (root/'ui.c').read_text()
ldscript = root/'NANOVNA_STM32_F303/STM32F303xC.ld'
def part(s,a,b):
    start=s.index(a); return s[start:s.index(b,start)]

# Extract the exact production constants and structures; emulate only the hardware.
header = '#include <stdint.h>\n#include <stddef.h>\n#include <stdbool.h>\n'
header += part(hw,'#if defined(NANOVNA_F303)\n// For STM32F303xC CPU setting','/*\n * gpio.c')
for name in ['SWEEP_POINTS_MAX','CAL_TYPE_COUNT','MAX_PALETTE']:
    header += re.search(r'^#define '+name+r'\s+\d+.*$',h,re.M).group()+'\n'
header += 'typedef uint32_t freq_t;\n'
header += part(h,'#define STORED_TRACES','void set_trace_type(')
header += part(h,'#define CONFIG_MAGIC','extern uint16_t lastsaveid;')
header += '\nstatic inline uint32_t __ROR(uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));}\n'
# Preprocess actual menu arrays with the same SAVEAREA_MAX used by storage.
menus = part(ui,'const menuitem_t menu_save[] = {','const menuitem_t menu_power[] = {')
# Test uses actual data_storage.c; all memory writes are confined by simulated flash driver.
test = r'''
#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include "data_storage.c"
config_t config;
properties_t current_props;
static uint8_t *flash;
static unsigned erases,writes;
void flash_erase_pages(uint32_t addr,uint32_t size){
    assert(addr>=SAVE_PROP_CONFIG_ADDR && addr%FLASH_PAGESIZE==0);
    uint32_t n=(size+FLASH_PAGESIZE-1)/FLASH_PAGESIZE*FLASH_PAGESIZE;
    assert((uint64_t)addr+n<=FLASH_START_ADDRESS+FLASH_TOTAL_SIZE);
    memset((void *)(uintptr_t)addr,0xff,n); erases++;
}
void flash_program_half_word_buffer(uint16_t *dst,uint16_t *src,uint16_t size){
    flash_erase_pages((uint32_t)(uintptr_t)dst,size); memcpy(dst,src,size); writes++;
}
int main(void){
    flash=mmap((void*)(uintptr_t)FLASH_START_ADDRESS,FLASH_TOTAL_SIZE,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    assert(flash==(void*)(uintptr_t)FLASH_START_ADDRESS);
    assert(SAVEAREA_MAX==4 && SAVE_PROP_CONFIG_ADDR==0x0802F800 && SAVE_CONFIG_ADDR==0x0803F800);
    assert(SAVE_FULL_AREA_SIZE==66*1024 && SAVE_PROP_CONFIG_ADDR-FLASH_START_ADDRESS==190*1024);
    memset(flash,0xa5,SAVE_PROP_CONFIG_ADDR-FLASH_START_ADDRESS);
    memset(flash+(SAVE_PROP_CONFIG_ADDR-FLASH_START_ADDRESS),0xff,SAVE_FULL_AREA_SIZE);
    // Simulate intact old slots 3..6: same physical addresses, old checksum convention.
    for(unsigned i=0;i<4;i++){
        properties_t *p=(properties_t*)(uintptr_t)(SAVE_PROP_CONFIG_ADDR+i*SAVE_PROP_CONFIG_SIZE);
        memset(p,0,sizeof(*p));p->magic=PROPERTIES_MAGIC;p->_frequency0=1000000+i;
        p->checksum=checksum(p,sizeof(*p)-sizeof(p->checksum));
        assert(!get_properties(i)); assert(caldata_recall(i)==1);
    }
    config._brightness=77;assert(config_save()==0);
    for(unsigned i=0;i<4;i++){
        memset(&current_props,0,sizeof(current_props));current_props._frequency0=7000000+i;
        assert(caldata_save(i)==0);assert(lastsaveid==i);
        assert(current_props.checksum==checksum(&current_props,sizeof(current_props)-sizeof(current_props.checksum)));
        assert(get_properties(i)!=NULL);
        assert(get_properties(i)->checksum==(current_props.checksum^CAL_FLASH_CHECKSUM_TAG));
    }
    checksum_ok=0; // simulate reboot of checksum cache
    for(unsigned i=0;i<4;i++){
        assert(caldata_recall(i)==0 && lastsaveid==i && current_props._frequency0==7000000+i);
        assert(current_props.checksum==checksum(&current_props,sizeof(current_props)-sizeof(current_props.checksum)));
    }
    unsigned n=writes,e=erases;
    for(unsigned i=4;i<8;i++){assert(caldata_save(i)==-1 && !get_properties(i));assert(caldata_recall(i)==1);}
    assert(caldata_save(UINT32_MAX)==-1 && !get_properties(UINT32_MAX));
    assert(n==writes && e==erases);
    memset(&config,0,sizeof(config));assert(config_recall()==0 && config._brightness==77);
    clear_all_config_prop_data();
    for(unsigned i=0;i<FLASH_TOTAL_SIZE;i++)assert(flash[i]==(i<190*1024?0xa5:0xff));
    for(unsigned i=0;i<4;i++)assert(!get_properties(i));
    assert(config_recall()==-1);
    printf("Flash storage passed: properties %zu bytes, config %zu bytes; old slots rejected; no write/erase below 0x0802F800.\n",sizeof(properties_t),sizeof(config_t));
}
'''
cc=shlex.split(os.environ.get('CC','cc'))
with tempfile.TemporaryDirectory() as d:
    d=Path(d)
    (d/'ch.h').write_text('');(d/'hal.h').write_text('');(d/'nanovna.h').write_text(header)
    (d/'data_storage.c').write_text((root/'data_storage.c').read_text())
    (d/'test.c').write_text(test)
    subprocess.run(cc+['-std=c11','-DNANOVNA_F303','-Wno-int-to-pointer-cast','-o',str(d/'test'),str(d/'test.c')],check=True)
    subprocess.run([str(d/'test')],check=True)
    for name in ['save','recall']:
        m=part(menus,f'const menuitem_t menu_{name}[] = {{','};')
        processed=subprocess.check_output(cc+['-E','-P','-x','c','-DNANOVNA_F303','-I'+str(d),'-'],input='#include "nanovna.h"\n'+m,text=True,cwd=d)
        ids=re.findall(r'MT_ADV_CALLBACK,\s*(\d+),',processed)
        assert ids==['0','1','2','3'],ids
    # GNU ld accepts the real MEMORY and assertions with a minimal stand-in
    # for ChibiOS rules; intentionally overflow flash0 to verify enforcement.
    (d/'rules.ld').write_text('SECTIONS { .text : { *(.text) } > flash0 }\n')
    for length in (190*1024,190*1024+4):
        (d/'size.s').write_text(f'.section .text\n.space {length}\n')
        subprocess.run(cc+['-c',str(d/'size.s'),'-o',str(d/'size.o')],check=True)
        result=subprocess.run(['ld','-T',str(ldscript),'-o',str(d/'test.elf'),str(d/'size.o')],cwd=d,capture_output=True,text=True)
        assert (result.returncode==0)==(length==190*1024),result.stderr
    print('Save/Recall menus: 4 slots. Linker allows 190 KiB and rejects overflow.')
