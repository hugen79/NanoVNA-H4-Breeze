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
header += part(h,'typedef enum {\n  BREEZE_RESET_SETTINGS','\n#endif\n\n/*\n * ui.c')+'\n'
header += '\nvoid set_backup_data32(uint16_t id,uint32_t data);\n'
header += '\nvoid ui_native_config_for_save(config_t *saved);\nvoid ui_calibration_source_clear(void);\nvoid load_default_properties(void);\n'
header += '\n'.join(re.findall(r'^#define CALSTAT_.*$',h,re.M))+'\n'
header += '#define FREQUENCY_MIN 1600u\n#define FREQUENCY_MAX 2000000000u\n'
header += '#define TRUE 1\n#define FALSE 0\n#define NGRIDY 8\n#define POINTS_COUNT_DEFAULT SWEEP_POINTS_MAX\n#define MARKER_INVALID -1\n'
header += part(h,'enum trace_type {','// Mask for define rectangular plot')
header += re.search(r'^enum \{MS_LIN.*$',h,re.M).group()+'\n'
header += re.search(r'^#define SI5351_CLK_DRIVE_STRENGTH_AUTO.*$',(root/'si5351.h').read_text(),re.M).group()+'\n'
defaults=part((root/'main.c').read_text(),'static const trace_t def_trace','//\n// Backup registers support')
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
static properties_t before, expected;
#define FULL_CAL (CALSTAT_APPLY|CALSTAT_ES|CALSTAT_ER|CALSTAT_ET|CALSTAT_ED|CALSTAT_EX)
static void make_cal(uint32_t start,uint32_t stop,uint16_t points,uint8_t power,float v){
    current_props._cal_frequency0=start;current_props._cal_frequency1=stop;
    current_props._cal_sweep_points=points;current_props._cal_power=power;
    current_props._cal_load_r=49.75f;current_props._cal_status=FULL_CAL;
    for(unsigned i=0;i<CAL_TYPE_COUNT;i++)for(unsigned j=0;j<SWEEP_POINTS_MAX;j++){
        current_props._cal_data[i][j][0]=v+i+j;current_props._cal_data[i][j][1]=-v-i-j;
    }
}
static void check_equal_except_cal(const properties_t *a,const properties_t *b){
    // Byte-level comparison of every non-calibration header field, including padding.
    uint8_t x[CAL_HEADER_BYTES],y[CAL_HEADER_BYTES];
    memcpy(x,a,sizeof x);memcpy(y,b,sizeof y);
#define CLEAR(f) memset(x+offsetof(properties_t,f),0,sizeof(a->f));memset(y+offsetof(properties_t,f),0,sizeof(b->f));
    CLEAR(_cal_frequency0);CLEAR(_cal_frequency1);CLEAR(_cal_sweep_points);CLEAR(_cal_power);CLEAR(_cal_status);CLEAR(_cal_load_r);
#undef CLEAR
    assert(!memcmp(x,y,sizeof x));
}

static unsigned erases,writes;
static bool fail_program,fail_erase;
static uint32_t rtc[5];
void set_backup_data32(uint16_t id,uint32_t data){assert(id<5);rtc[id]=data;}
void ui_native_config_for_save(config_t *saved){saved->_bandwidth=79;}
void ui_calibration_source_clear(void){}
void flash_erase_pages(uint32_t addr,uint32_t size){
    assert(addr>=BREEZE_PROFILE_FLASH_ADDR && addr%FLASH_PAGESIZE==0);
    uint32_t n=(size+FLASH_PAGESIZE-1)/FLASH_PAGESIZE*FLASH_PAGESIZE;
    assert((uint64_t)addr+n<=FLASH_START_ADDRESS+FLASH_TOTAL_SIZE);
    memset((void *)(uintptr_t)addr,0xff,n); erases++;
    if(fail_erase) *(uint32_t *)(uintptr_t)addr=0;
}
void flash_program_half_word_buffer(uint16_t *dst,uint16_t *src,uint16_t size){
    flash_erase_pages((uint32_t)(uintptr_t)dst,size); memcpy(dst,src,size); writes++;
    if (fail_program) dst[0]^=1;
}
// Exercise the actual reset menu callbacks with hardware/UI stand-ins.
#define UI_FUNCTION_CALLBACK(n) void n(uint16_t data)
#define S_LARROW ""
enum {MT_CALLBACK,MT_NEXT};
typedef struct {int type; uint16_t data; const char *label; const void *reference;} menuitem_t;
static const menuitem_t menu_back[]={{MT_NEXT,0,NULL,NULL}};
static unsigned resets,errors,backs;
static int selection=4;
static const menuitem_t *opened;
static void lcd_bulk_finish(void){}
static unsigned sd_resets;
static bool mode_sd_reset(void){++sd_resets;return true;}
static void NVIC_SystemReset(void){resets++;}
static void ui_message_box(const char *h,const char *t,unsigned delay){(void)h;(void)t;(void)delay;errors++;}
static void menu_back_cb(uint16_t data){(void)data;backs++;}
static void menu_push_submenu(const menuitem_t *m){opened=m;}
/* RESET_MENU_SOURCE */
static void verify_reset_partitions(void){
    const uint32_t lo[]={SAVE_CONFIG_ADDR,SAVE_PROP_CONFIG_ADDR,BREEZE_PROFILE_FLASH_ADDR,BREEZE_PROFILE_FLASH_ADDR};
    const uint32_t hi[]={FLASH_START_ADDRESS+FLASH_TOTAL_SIZE,SAVE_CONFIG_ADDR,SAVE_PROP_CONFIG_ADDR,FLASH_START_ADDRESS+FLASH_TOTAL_SIZE};
    for(unsigned scope=0;scope<4;scope++){
        memset(flash,0xa5,FLASH_TOTAL_SIZE);
        for(unsigned i=0;i<5;i++)rtc[i]=0x100+i;
        checksum_ok=3;lastsaveid=1;
        unsigned e=erases,r=resets,b=backs,w=writes,sd=sd_resets;
        // Opening and cancelling the confirmation must not erase or reboot.
        assert(menu_clear[scope].data==scope);
        ((void(*)(uint16_t))menu_clear[scope].reference)(menu_clear[scope].data);
        assert(opened&&selection==0&&opened[0].reference==(const void*)menu_back_cb);
        ((void(*)(uint16_t))opened[0].reference)(opened[0].data);
        assert(backs==b+1&&erases==e&&resets==r);
        assert(opened[1].data==scope);
        ((void(*)(uint16_t))opened[1].reference)(opened[1].data);
        assert(erases==e+1&&resets==r+1&&writes==w&&errors==0);
        assert(sd_resets==sd+(scope==BREEZE_RESET_PROFILES||scope==BREEZE_RESET_FACTORY));
        for(unsigned i=0;i<FLASH_TOTAL_SIZE;i++){
            uint32_t addr=FLASH_START_ADDRESS+i;
            assert(flash[i]==(addr>=lo[scope]&&addr<hi[scope]?0xff:0xa5));
        }
        bool clears_cal=scope==BREEZE_RESET_CALIBRATION||scope==BREEZE_RESET_FACTORY;
        assert(checksum_ok==(clears_cal?0:3)&&lastsaveid==(clears_cal?NO_SAVE_SLOT:1));
        for(unsigned i=0;i<5;i++)assert(rtc[i]==(scope==BREEZE_RESET_FACTORY?0:0x100+i));
    }
    unsigned e=erases,r=resets;
    assert(!breeze_reset_storage((breeze_reset_scope_t)99)&&erases==e&&resets==r);
    fail_erase=true;rtc[0]=123;
    menu_reset_execute_cb(BREEZE_RESET_FACTORY);
    assert(erases==e+1&&errors==1&&resets==r+1&&rtc[0]==123);
    fail_erase=false;
    printf("Reset scopes: exact Flash boundaries, RTC isolation, confirmation/cancel and erase failure: PASS.\n");
}
int main(void){
    flash=mmap((void*)(uintptr_t)FLASH_START_ADDRESS,FLASH_TOTAL_SIZE,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    assert(flash==(void*)(uintptr_t)FLASH_START_ADDRESS);
    assert(SAVEAREA_MAX==1 && SAVE_PROP_CONFIG_ADDR==0x0803B800 && SAVE_CONFIG_ADDR==0x0803F800);
    assert(SAVE_FULL_AREA_SIZE==18*1024 && BREEZE_PROFILE_FLASH_ADDR-FLASH_START_ADDRESS==234*1024 && BREEZE_PROFILE_FLASH_SIZE==4096);
    memset(flash,0xa5,SAVE_PROP_CONFIG_ADDR-FLASH_START_ADDRESS);
    memset(flash+(SAVE_PROP_CONFIG_ADDR-FLASH_START_ADDRESS),0xff,SAVE_FULL_AREA_SIZE);
    // Simulate intact old 2-slot layout: reject old checksum tag at new physical addresses.
    for(unsigned i=0;i<SAVEAREA_MAX;i++){
        properties_t *p=(properties_t*)(uintptr_t)(SAVE_PROP_CONFIG_ADDR+i*SAVE_PROP_CONFIG_SIZE);
        memset(p,0,sizeof(*p));p->magic=PROPERTIES_MAGIC;p->_frequency0=1000000+i;
        p->checksum=checksum(p,sizeof(*p)-sizeof(p->checksum))^0x42344632u;
        assert(!get_properties(i)); assert(caldata_recall(i)==1);
    }
    config._brightness=77;config._bandwidth=19;
    config._reserved[0]=0x91;config._reserved[1]=0xff;config._reserved[2]=0xb3;
    assert(config_save()==0);
    assert(config._bandwidth==19);
    assert(((const config_t *)(uintptr_t)SAVE_CONFIG_ADDR)->_bandwidth==79);
    for(unsigned i=0;i<SAVEAREA_MAX;i++){
        memset(&current_props,0,sizeof(current_props));current_props._frequency0=7000000+i;
        assert(caldata_save(i)==0);assert(lastsaveid==i);
        assert(current_props.checksum==checksum(&current_props,sizeof(current_props)-sizeof(current_props.checksum)));
        assert(get_properties(i)!=NULL);
        assert(get_properties(i)->checksum==(current_props.checksum^CAL_FLASH_CHECKSUM_TAG));
    }
    checksum_ok=0; // simulate reboot of checksum cache
    for(unsigned i=0;i<SAVEAREA_MAX;i++){
        assert(caldata_recall(i)==0 && lastsaveid==i && current_props._frequency0==7000000+i);
        assert(current_props.checksum==checksum(&current_props,sizeof(current_props)-sizeof(current_props.checksum)));
    }
    // Native slot with non-default traces, markers, frequencies, power and flags.
    memset(&current_props,0,sizeof current_props);load_default_properties();
    current_props._frequency0=7100000;current_props._frequency1=7200000;
    current_props._power=1;current_props._sweep_points=201;current_props._mode=0x65;
    current_props._trace[0].enabled=0;current_props._trace[2].scale=2.5f;
    current_props._markers[3].enabled=1;current_props._markers[3].index=42;
    current_props._electrical_delay[1]=0.001f;current_props._s21_offset=2.5f;
    current_props._portz=75.0f;current_props._reserved1[2]=0x12345678;
    make_cal(7000000,7300000,401,1,1.0f);current_props._cal_status|=CALSTAT_ENHANCED_RESPONSE;
    assert(!caldata_save(0));expected=current_props;
    // Breeze writes different settings and new coefficients, without copying its header.
    memset(&current_props,0,sizeof current_props);load_default_properties();
    current_props._frequency0=7000000;current_props._frequency1=7300000;
    current_props._power=1;current_props._sweep_points=401;current_props._trace[0].scale=4;
    make_cal(7000000,7300000,401,1,100.0f);before=current_props;
    assert(!caldata_save_only(0));assert(lastsaveid==0);
    check_equal_except_cal(&current_props,&before);
    assert(!memcmp(&current_props,&before,offsetof(properties_t,checksum)));
    const properties_t *p=get_properties(0);assert(p);
    check_equal_except_cal(p,&expected);
    assert(p->_cal_status==(FULL_CAL|CALSTAT_ENHANCED_RESPONSE|CALSTAT_INTERPOLATED));
    assert(p->_cal_frequency0==7000000 && p->_cal_frequency1==7300000 && p->_cal_sweep_points==401 && p->_cal_power==1 && p->_cal_load_r==49.75f);
    assert(!memcmp(p->_cal_data,before._cal_data,sizeof before._cal_data));
    // Breeze recall preserves all its settings; native recall restores native header.
    current_props._cal_data[0][0][0]=0;current_props._cal_status=0;
    assert(!caldata_recall_only(0));check_equal_except_cal(&current_props,&before);
    assert(current_props._cal_status==FULL_CAL && current_props._cal_data[0][0][0]==100.0f);
    assert(!caldata_recall(0));check_equal_except_cal(&current_props,&expected);
    // A previous Apply-off preference is not carried into a fresh full save.
    current_props._cal_status&=~CALSTAT_APPLY;assert(!caldata_save(0));
    make_cal(7000000,7300000,401,1,100.0f);
    assert(!caldata_save_only(0));assert(get_properties(0)->_cal_status&CALSTAT_APPLY);
    // Incompatible native sweep must not apply new cal, but data remains reusable in Breeze.
    make_cal(14000000,14350000,101,2,200.0f);before=current_props;
    assert(!caldata_save_only(0));p=get_properties(0);check_equal_except_cal(p,&expected);
    assert(!(p->_cal_status&CALSTAT_APPLY) && (p->_cal_status&CALSTAT_ENHANCED_RESPONSE));
    assert(!memcmp(&current_props,&before,offsetof(properties_t,checksum)));
    assert(!caldata_recall_only(0));assert(!(current_props._cal_status&CALSTAT_APPLY));
    current_props._frequency0=14000000;current_props._frequency1=14350000;current_props._sweep_points=101;current_props._power=2;
    before=current_props;assert(!caldata_recall_only(0));check_equal_except_cal(&current_props,&before);
    assert((current_props._cal_status&CALSTAT_APPLY)&&!(current_props._cal_status&CALSTAT_INTERPOLATED));
    // Empty slot: actual production defaults, not Breeze header, and exact new cal.
    flash_erase_pages(SAVE_PROP_CONFIG_ADDR,SAVE_PROP_CONFIG_SIZE);checksum_ok&=~(1u<<0);
    before=current_props;assert(!caldata_save_only(0));p=get_properties(0);assert(p);
    assert(!memcmp(&current_props,&before,offsetof(properties_t,checksum)));
    memset(&current_props,0,sizeof current_props);load_default_properties();
    current_props._frequency0=before._cal_frequency0;current_props._frequency1=before._cal_frequency1;
    current_props._sweep_points=before._cal_sweep_points;current_props._power=before._cal_power;
    check_equal_except_cal(p,&current_props);assert(p->_cal_status&CALSTAT_APPLY);
    assert(!(p->_cal_status&CALSTAT_INTERPOLATED));assert(p->_trace[0].enabled&&p->_trace[1].enabled&&p->_trace[2].enabled&&p->_trace[3].enabled);
    assert(!memcmp(p->_cal_data,before._cal_data,sizeof before._cal_data));
    // Invalid ID or damaged slot cannot change active Breeze or erase flash.
    before=current_props;unsigned old_writes=writes,old_erases=erases;
    assert(caldata_save_only(1)==-1 && caldata_recall_only(1)==1);
    assert(!memcmp(&current_props,&before,sizeof before));assert(writes==old_writes&&erases==old_erases);
    current_props._cal_sweep_points=0;before=current_props;
    assert(caldata_save_only(0)==-1);assert(!memcmp(&current_props,&before,sizeof before));
    assert(writes==old_writes&&erases==old_erases);
    current_props=before;make_cal(7000000,7300000,401,1,300.0f);before=current_props;
    fail_program=true;assert(caldata_save_only(0)==-1 && lastsaveid==NO_SAVE_SLOT);fail_program=false;
    assert(!get_properties(0));assert(!memcmp(&current_props,&before,offsetof(properties_t,checksum)));
    before=current_props;assert(caldata_recall_only(0)==1);assert(!memcmp(&current_props,&before,sizeof before));
    printf("Calibration-only Save/Recall passed: %zu byte temporary header; native header preserved; native defaults; incompatible correction disabled.\n",(size_t)CAL_HEADER_BYTES);
    unsigned n=writes,e=erases;
    for(unsigned i=SAVEAREA_MAX;i<8;i++){assert(caldata_save(i)==-1 && !get_properties(i));assert(caldata_recall(i)==1);}
    assert(caldata_save(UINT32_MAX)==-1 && !get_properties(UINT32_MAX));
    assert(n==writes && e==erases);
    memset(&config,0,sizeof(config));assert(config_recall()==0 && config._brightness==77 && config._bandwidth==79);
    assert(config._reserved[0]==0x91&&config._reserved[1]==0xff&&config._reserved[2]==0xb3);
    clear_all_config_prop_data();
    for(unsigned i=0;i<FLASH_TOTAL_SIZE;i++)assert(flash[i]==(i<238*1024?0xa5:0xff));
    for(unsigned i=0;i<SAVEAREA_MAX;i++)assert(!get_properties(i));
    assert(config_recall()==-1);
    verify_reset_partitions();
    printf("Flash storage passed: properties %zu bytes, config %zu bytes; old slots rejected; no write/erase in firmware partition.\n",sizeof(properties_t),sizeof(config_t));
}
'''
cc=shlex.split(os.environ.get('CC','cc'))
with tempfile.TemporaryDirectory() as d:
    d=Path(d)
    (d/'ch.h').write_text('');(d/'hal.h').write_text('');(d/'nanovna.h').write_text(header)
    (d/'data_storage.c').write_text((root/'data_storage.c').read_text())
    reset_ui=part(ui,'static UI_FUNCTION_CALLBACK(menu_reset_execute_cb)', '#else\nconst menuitem_t menu_clear[]')
    (d/'test.c').write_text(test.replace('static uint8_t *flash;',defaults+'\nstatic uint8_t *flash;').replace('/* RESET_MENU_SOURCE */',reset_ui))
    subprocess.run(cc+['-std=c11','-DNANOVNA_F303','-DLCD_480x320','-D__VNA_MEASURE_MODULE__','-D__USE_SD_CARD__','-D__USE_BACKUP__','-Wno-int-to-pointer-cast','-o',str(d/'test'),str(d/'test.c')],check=True)
    subprocess.run([str(d/'test')],check=True)
    for name in ['save','recall']:
        m=part(menus,f'const menuitem_t menu_{name}[] = {{','};')
        processed=subprocess.check_output(cc+['-E','-P','-x','c','-DNANOVNA_F303','-I'+str(d),'-'],input='#include "nanovna.h"\n'+m,text=True,cwd=d)
        ids=re.findall(r'MT_ADV_CALLBACK,\s*(\d+),',processed)
        assert ids==['0'],ids
    # GNU ld accepts the real MEMORY and assertions with a minimal stand-in
    # for ChibiOS rules; intentionally overflow flash0 to verify enforcement.
    (d/'rules.ld').write_text('SECTIONS { .text : { *(.text) } > flash0 }\n')
    for length in (234*1024,234*1024+4):
        (d/'size.s').write_text(f'.section .text\n.space {length}\n')
        subprocess.run(cc+['-c',str(d/'size.s'),'-o',str(d/'size.o')],check=True)
        result=subprocess.run(['ld','-T',str(ldscript),'-o',str(d/'test.elf'),str(d/'size.o')],cwd=d,capture_output=True,text=True)
        assert (result.returncode==0)==(length==234*1024),result.stderr
    print('Save/Recall menus: 1 slot. Linker allows 234 KiB and rejects overflow.')
