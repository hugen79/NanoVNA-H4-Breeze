#!/usr/bin/env python3
"""Compile the actual USB adapter with a fake USB HAL and SD card.
This verifies sequencing, not the ABI or timing of the real ChibiOS driver.
"""
from pathlib import Path
import os, shlex, shutil, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
HAL=r'''
#ifndef HAL_H
#define HAL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <assert.h>
typedef uint32_t systime_t;
typedef uint8_t usbep_t;
typedef enum {USB_EVENT_RESET,USB_EVENT_ADDRESS,USB_EVENT_CONFIGURED,USB_EVENT_SUSPEND,USB_EVENT_WAKEUP,USB_EVENT_STALLED} usbevent_t;
enum {USB_STOP,USB_READY,USB_ACTIVE,USB_SUSPENDED};
enum {USB_DESCRIPTOR_DEVICE=1,USB_DESCRIPTOR_CONFIGURATION=2,USB_DESCRIPTOR_STRING=3,USB_EP_MODE_TYPE_BULK=2};
typedef struct USBDriver USBDriver;
typedef struct {size_t ud_size; const uint8_t *ud_string;} USBDescriptor;
typedef struct {unsigned dummy;} USBInEndpointState;
typedef struct {unsigned dummy;} USBOutEndpointState;
typedef void (*epcb)(USBDriver*,usbep_t);
typedef struct {unsigned mode;epcb setup,tx,rx;unsigned in_size,out_size;USBInEndpointState*in;USBOutEndpointState*out;} USBEndpointConfig;
typedef struct {void(*event)(USBDriver*,usbevent_t);const USBDescriptor*(*desc)(USBDriver*,uint8_t,uint8_t,uint16_t);bool(*request)(USBDriver*);void(*sof)(USBDriver*);} USBConfig;
/* Match NanoVNA ChibiOS: the setup member is a structure, not an array. */
typedef struct {uint8_t bmRequestType,bRequest;uint16_t wValue,wIndex,wLength;} setup_pack_t;
struct USBDriver {int state;setup_pack_t setup;const USBConfig*cfg;};
typedef struct {int unused;} SerialUSBDriver;
typedef struct {int unused;} SerialUSBConfig;
extern USBDriver USBD1;
extern uint32_t fake_time;
extern unsigned fake_actual, fake_len, fake_direction, fake_stops, fake_starts, fake_sdu_stops, fake_sdu_starts, fake_sdu_disconnects, fake_sdu_configs;
extern bool fake_attached;
extern uint8_t *fake_buf;
extern const USBEndpointConfig *fake_ep;
extern void(*fake_ep0_done)(USBDriver*);
#define MS2ST(x) (x)
static inline systime_t chVTGetSystemTimeX(void){return fake_time;}
static inline void chSysLock(void){}
static inline void chSysUnlock(void){}
static inline void chSysLockFromISR(void){}
static inline void chSysUnlockFromISR(void){}
static inline void chThdSleepMilliseconds(unsigned t){fake_time+=t;}
static inline int usbGetDriverStateI(USBDriver*u){return u->state;}
static inline void usbDisconnectBus(USBDriver*u){(void)u;fake_attached=false;}
static inline void usbConnectBus(USBDriver*u){assert(u->state==USB_READY);fake_attached=true;}
static inline void usbStop(USBDriver*u){u->state=USB_STOP;fake_stops++;fake_direction=0;}
static inline void usbStart(USBDriver*u,const USBConfig*c){u->cfg=c;u->state=USB_READY;fake_starts++;}
static inline void sduDisconnectI(SerialUSBDriver*s){(void)s;fake_sdu_disconnects++;}
static inline void sduConfigureHookI(SerialUSBDriver*s){(void)s;fake_sdu_configs++;}
static inline void sduStop(SerialUSBDriver*s){(void)s;fake_sdu_stops++;}
static inline void sduStart(SerialUSBDriver*s,const SerialUSBConfig*c){(void)s;(void)c;fake_sdu_starts++;}
static inline unsigned usbGetReceiveTransactionSizeX(USBDriver*u,usbep_t e){(void)u;(void)e;return fake_actual;}
static inline void usbInitEndpointI(USBDriver*u,usbep_t e,const USBEndpointConfig*c){(void)u;assert(e==1);fake_ep=c;}
static inline void usbStartReceiveI(USBDriver*u,usbep_t e,uint8_t*p,size_t n){assert(u->state==USB_ACTIVE&&e==1&&fake_direction==0);fake_direction=1;fake_buf=p;fake_len=n;}
static inline void usbStartTransmitI(USBDriver*u,usbep_t e,const uint8_t*p,size_t n){assert(u->state==USB_ACTIVE&&e==1&&fake_direction==0);fake_direction=2;fake_buf=(uint8_t*)p;fake_len=n;}
static inline bool usbStallReceiveI(USBDriver*u,usbep_t e){(void)u;(void)e;return false;}
static inline bool usbStallTransmitI(USBDriver*u,usbep_t e){(void)u;(void)e;return false;}
static inline void usbSetupTransfer(USBDriver*u,uint8_t*p,size_t n,void(*done)(USBDriver*)){(void)u;fake_buf=p;fake_len=n;fake_ep0_done=done;}
#endif
'''
NANO=r'''
#ifndef NANO_H
#define NANO_H
#include <stdint.h>
#include <stdbool.h>
#define NANOVNA_F303 1
#define __USE_SD_CARD__ 1
#define __USE_SERIAL_CONSOLE__ 1
#define VNA_MODE_CONNECTION 0
#define VNA_MODE(x) 0
#define SWEEP_ENABLE 1
#define SWEEP_ONCE 2
#define SWEEP_REMOTE 64
#define RES_OK 0
#define CTRL_SYNC 0
extern uint16_t spi_buffer[2048];
extern uint8_t sweep_mode;
int disk_initialize(unsigned p);
int disk_read(unsigned p,uint8_t*b,uint32_t lba,unsigned n);
int disk_write(unsigned p,const uint8_t*b,uint32_t lba,unsigned n);
int disk_ioctl(unsigned p,unsigned c,void*b);
void lcd_bulk_finish(void);
#endif
'''
TEST=r'''
#include <stdio.h>
#include <string.h>
#include "breeze_usb.c"
USBDriver USBD1;
SerialUSBDriver SDU1;
const SerialUSBConfig serusbcfg={0};
const USBConfig usbcfg={0};
uint32_t fake_time;
bool fake_attached=true;
unsigned fake_actual,fake_len,fake_direction,fake_stops,fake_starts,fake_sdu_stops,fake_sdu_starts,fake_sdu_disconnects,fake_sdu_configs;
uint8_t *fake_buf;
const USBEndpointConfig *fake_ep;
void(*fake_ep0_done)(USBDriver*);
uint16_t spi_buffer[2048];uint8_t sweep_mode=SWEEP_ENABLE;
static unsigned show,hide,prepare,release,reads,writes,syncs;
static bool card=true, sync_ok=true;
static char last_status[64];
static uint8_t written_sector[512];
int disk_initialize(unsigned p){assert(!p);return !card;}
int disk_read(unsigned p,uint8_t*b,uint32_t lba,unsigned n){assert(phase==BUSB_STORAGE&&!p&&n==1&&lba<4096);reads++;if(lba==7 && writes)memcpy(b,written_sector,512);else memset(b,0x55,512);return 0;}
int disk_write(unsigned p,const uint8_t*b,uint32_t lba,unsigned n){assert(phase==BUSB_STORAGE&&!p&&n==1&&lba<4096&&b);writes++;memcpy(written_sector,b,512);return 0;}
int disk_ioctl(unsigned p,unsigned c,void*b){(void)p;(void)c;(void)b;syncs++;return !sync_ok;}
void lcd_bulk_finish(void){}
uint32_t breeze_sd_sector_count(void){return card?4096:0;}
void breeze_ui_usb_show(bool storage,bool available,const char*status){(void)available;snprintf(last_status,sizeof(last_status),"%s",status);assert(phase!=BUSB_STORAGE || (msc_exit_failed && USBD1.state==USB_STOP));if(storage)assert(prepare);show++;}
void breeze_ui_usb_hide(void){hide++;}
void breeze_ui_usb_prepare_sd(void){assert(shell_idle&&phase==BUSB_TO_STORAGE);prepare++;}
void breeze_ui_usb_release_sd(void){assert(USBD1.state==USB_STOP);release++;}
void breeze_ui_usb_input(bool storage){(void)storage;}
static void cdc(usbevent_t e,int state){USBD1.state=state;breeze_usb_cdc_event_i(e);breeze_usb_poll();}
static void msc(usbevent_t e,int state){USBD1.state=state;if(e!=USB_EVENT_CONFIGURED)fake_direction=0;USBD1.cfg->event(&USBD1,e);breeze_usb_poll();}
static void command(unsigned op,unsigned bytes,bool in,unsigned len){assert(fake_direction==1&&fake_len==31);memset(fake_buf,0,31);fake_buf[0]=0x55;fake_buf[1]=0x53;fake_buf[2]=0x42;fake_buf[3]=0x43;fake_buf[8]=bytes;fake_buf[9]=bytes>>8;fake_buf[12]=in?0x80:0;fake_buf[14]=len;fake_buf[15]=op;}
static void rx(unsigned n){assert(fake_direction==1);fake_direction=0;fake_actual=n;fake_ep->rx(&USBD1,1);breeze_usb_poll();}
static void tx(unsigned n){assert(fake_direction==2&&fake_len==n);fake_direction=0;fake_ep->tx(&USBD1,1);breeze_usb_poll();}
int main(void){
 breeze_usb_shell_idle(true);breeze_usb_poll();assert(!show&&!breeze_usb_shell_allowed());
 cdc(USB_EVENT_CONFIGURED,USB_ACTIVE);assert(show==1&&breeze_usb_shell_allowed()&&(sweep_mode&SWEEP_ENABLE));
 /* Unplug/suspend must hide the modal, but never stop the USB bus. */
 cdc(USB_EVENT_SUSPEND,USB_SUSPENDED);
 assert(hide==1&&!breeze_usb_dialog_active()&&!breeze_usb_shell_allowed()&&breeze_usb_cdc_hooks_allowed_i()&&fake_attached&&!fake_stops&&!fake_sdu_stops);
 fake_time+=5000;breeze_usb_poll();assert(fake_attached&&show==1);
 cdc(USB_EVENT_RESET,USB_READY);assert(fake_attached&&!breeze_usb_shell_allowed());
 cdc(USB_EVENT_CONFIGURED,USB_ACTIVE);assert(show==2&&breeze_usb_shell_allowed());
 /* Repeat a physical replug and a suspend/wake without manual rearm. */
 cdc(USB_EVENT_SUSPEND,USB_SUSPENDED);cdc(USB_EVENT_RESET,USB_READY);cdc(USB_EVENT_CONFIGURED,USB_ACTIVE);
 assert(show==3&&hide==2&&fake_attached&&!fake_stops&&!fake_sdu_stops&&breeze_usb_shell_allowed());
 cdc(USB_EVENT_SUSPEND,USB_SUSPENDED);cdc(USB_EVENT_WAKEUP,USB_ACTIVE);
 assert(show==4&&hide==3&&fake_attached&&!fake_stops&&!fake_sdu_stops&&breeze_usb_shell_allowed());
 breeze_usb_shell_idle(false);breeze_usb_request_storage();breeze_usb_poll();assert(phase==BUSB_TO_STORAGE&&!prepare&&!breeze_usb_shell_allowed());
 breeze_usb_shell_idle(true);breeze_usb_poll();assert(phase==BUSB_STORAGE&&prepare==1&&!(sweep_mode&SWEEP_ENABLE)&&USBD1.cfg==&msc_cfg&&fake_sdu_stops==1);
 assert(USBD1.cfg->desc(&USBD1,1,0,0)->ud_size==18);assert(USBD1.cfg->desc(&USBD1,2,0,0)->ud_size==32);
 /* Class-specific EP0 requests using a structured setup packet. */
 USBD1.setup=(setup_pack_t){0xa1,0xfe,0,0,1};
 assert(USBD1.cfg->request(&USBD1)&&fake_len==1&&fake_buf[0]==0&&fake_ep0_done==NULL);
 USBD1.setup.wValue=1;assert(!USBD1.cfg->request(&USBD1));
 USBD1.setup=(setup_pack_t){0xa1,0xfe,0,1,1};assert(!USBD1.cfg->request(&USBD1));
 USBD1.setup=(setup_pack_t){0xa1,0xfe,0,0,2};assert(!USBD1.cfg->request(&USBD1));
 USBD1.setup=(setup_pack_t){0x21,0xff,0,0,0};
 assert(USBD1.cfg->request(&USBD1)&&fake_len==0&&fake_ep0_done==msc_reset_done);
 fake_ep0_done(&USBD1);assert(msc_restart);breeze_usb_poll();assert(!msc_restart&&phase==BUSB_STORAGE);
 msc(USB_EVENT_CONFIGURED,USB_ACTIVE);assert(fake_direction==1&&fake_len==31);
 command(0x12,36,true,6);fake_buf[19]=36;rx(31);assert(fake_direction==2&&fake_len==36);tx(36);assert(fake_buf[12]==0);tx(13);
 command(0x28,512,true,10);fake_buf[23]=1;rx(31);assert(fake_direction==2&&fake_len==512&&reads==1&&fake_buf[0]==0x55);tx(512);tx(13);
 command(0x2a,512,false,10);fake_buf[23]=1;rx(31);assert(fake_direction==1&&fake_len==512);memset(fake_buf,0xa5,512);rx(512);assert(fake_buf[12]==(BREEZE_MSC_WRITE?0:1));tx(13);assert(writes==(BREEZE_MSC_WRITE?1:0));
 if (BREEZE_MSC_WRITE) {
   /* Keep SD exclusive while a multi-sector WRITE is active. */
   command(0x2a,1024,false,10);fake_buf[23]=2;fake_buf[20]=6;rx(31);
   breeze_usb_request_return();breeze_usb_poll();assert(phase==BUSB_STORAGE&&!release&&fake_len==512);
   memset(fake_buf,0x11,512);unsigned before=syncs;rx(512);assert(syncs==before+1&&fake_len==512);
   memset(fake_buf,0x77,512);rx(512);assert(syncs==before+2&&fake_len==13&&fake_buf[12]==0);
   breeze_usb_request_return();breeze_usb_poll();assert(phase==BUSB_STORAGE&&!release);
   tx(13);
   command(0x28,512,true,10);fake_buf[20]=7;fake_buf[23]=1;rx(31);assert(fake_buf[0]==0x77&&fake_buf[511]==0x77);tx(512);tx(13);
   /* A sector accepted by USB but not synced must fail, not ACK success. */
   command(0x2a,512,false,10);fake_buf[23]=1;rx(31);memset(fake_buf,0x99,512);
   sync_ok=false;rx(512);assert(fake_len==13&&fake_buf[12]==1);tx(13);sync_ok=true;
   command(0x35,0,false,10);rx(31);assert(fake_buf[12]==0);tx(13);
   /* STOP is not EJECT on writable media. */
   command(0x1b,0,false,6);rx(31);assert(fake_buf[12]==0);tx(13);assert(phase==BUSB_STORAGE&&!release);
 }
 msc(USB_EVENT_SUSPEND,USB_SUSPENDED);assert(phase==BUSB_STORAGE&&!release&&!breeze_usb_shell_allowed());
 fake_time+=300;breeze_usb_poll();assert(phase==BUSB_STORAGE);
 msc(USB_EVENT_WAKEUP,USB_ACTIVE);assert(phase==BUSB_STORAGE&&!release&&USBD1.cfg==&msc_cfg);msc(USB_EVENT_CONFIGURED,USB_ACTIVE);
 command(0x1b,0,false,6);fake_buf[19]=2;rx(31);assert(fake_buf[12]==0);
 /* The host may suspend immediately after accepting the final CSW, before
  * the sweep thread observes the endpoint completion. */
 assert(fake_direction==2&&fake_len==13);fake_direction=0;fake_ep->tx(&USBD1,1);
 assert(msc_eject_acked&&msc_done);USBD1.state=USB_SUSPENDED;
 USBD1.cfg->event(&USBD1,USB_EVENT_SUSPEND);assert(!msc_done&&msc_eject_acked);
 breeze_usb_poll();assert(phase==BUSB_IDLE&&release==1&&fake_sdu_starts==1&&(sweep_mode&SWEEP_ENABLE)&&USBD1.cfg==&usbcfg);
 cdc(USB_EVENT_CONFIGURED,USB_ACTIVE);assert(breeze_usb_shell_allowed());
 assert(!strcmp(last_status,"PC control - measuring"));
 cdc(USB_EVENT_SUSPEND,USB_SUSPENDED);assert(!breeze_usb_dialog_active()&&(sweep_mode&SWEEP_ENABLE));
 /* Windows can remove the device without sending START STOP UNIT/EJECT.
  * A full second of continuous SUSPEND triggers exit in both builds. */
 cdc(USB_EVENT_RESET,USB_READY);cdc(USB_EVENT_CONFIGURED,USB_ACTIVE);
 breeze_usb_request_storage();breeze_usb_poll();assert(phase==BUSB_STORAGE);msc(USB_EVENT_CONFIGURED,USB_ACTIVE);
 msc(USB_EVENT_SUSPEND,USB_SUSPENDED);fake_time+=999;breeze_usb_poll();assert(phase==BUSB_STORAGE);
 /* Duplicate suspend must not restart the timer. */
 msc(USB_EVENT_SUSPEND,USB_SUSPENDED);unsigned final_syncs=syncs;
 fake_time+=1;breeze_usb_poll();assert(phase==BUSB_IDLE&&release==2&&syncs==final_syncs+1);
 cdc(USB_EVENT_CONFIGURED,USB_ACTIVE);assert(!strcmp(last_status,"PC control - measuring"));
 /* RESET alone, and suspend before configuration, must not trigger exit. */
 breeze_usb_request_storage();breeze_usb_poll();assert(phase==BUSB_STORAGE);
 msc(USB_EVENT_SUSPEND,USB_SUSPENDED);fake_time+=1200;breeze_usb_poll();assert(phase==BUSB_STORAGE);
 msc(USB_EVENT_CONFIGURED,USB_ACTIVE);msc(USB_EVENT_SUSPEND,USB_SUSPENDED);
 fake_time+=999;msc(USB_EVENT_RESET,USB_READY);fake_time+=1500;breeze_usb_poll();assert(phase==BUSB_STORAGE&&release==2);
 msc(USB_EVENT_CONFIGURED,USB_ACTIVE);msc(USB_EVENT_SUSPEND,USB_SUSPENDED);
 fake_time+=999;msc(USB_EVENT_WAKEUP,USB_ACTIVE);fake_time+=1500;breeze_usb_poll();assert(phase==BUSB_STORAGE&&release==2);
 msc(USB_EVENT_CONFIGURED,USB_ACTIVE);
 /* Timeout sync failure must keep the SD locked, even with USB stopped.
  * Also exercise systime wraparound and delayed poll after suspend ISR. */
 fake_time=UINT32_MAX-500;USBD1.state=USB_SUSPENDED;fake_direction=0;
 USBD1.cfg->event(&USBD1,USB_EVENT_SUSPEND);fake_time+=1000;
 sync_ok=false;breeze_usb_poll();assert(phase==BUSB_STORAGE&&msc_exit_failed&&release==2&&USBD1.state==USB_STOP);
 sync_ok=true;breeze_usb_request_return();breeze_usb_poll();assert(phase==BUSB_IDLE&&release==3);
 /* Explicit Cancel after Windows eject also works if USB stays configured.
  * Host removal lock and in-progress commands must block writable exit. */
 cdc(USB_EVENT_CONFIGURED,USB_ACTIVE);
 breeze_usb_request_storage();breeze_usb_poll();msc(USB_EVENT_CONFIGURED,USB_ACTIVE);
 if (BREEZE_MSC_WRITE) {
   command(0x1e,0,false,6);fake_buf[19]=1;rx(31);tx(13);
   breeze_usb_request_return();breeze_usb_poll();assert(phase==BUSB_STORAGE&&release==3);
   command(0x1e,0,false,6);rx(31);tx(13);
 }
 /* A failed final sync cannot release the SD card. Retry with USB stopped. */
 sync_ok=false;breeze_usb_request_return();breeze_usb_poll();
 assert(phase==BUSB_STORAGE&&msc_exit_failed&&release==3&&USBD1.state==USB_STOP&&!breeze_usb_shell_allowed());
 breeze_usb_poll();assert(phase==BUSB_STORAGE&&release==3);
 sync_ok=true;breeze_usb_request_return();breeze_usb_poll();
 assert(phase==BUSB_IDLE&&release==4&&USBD1.cfg==&usbcfg);
 /* Even an acknowledged EJECT must not release on final sync failure. */
 cdc(USB_EVENT_CONFIGURED,USB_ACTIVE);breeze_usb_request_storage();breeze_usb_poll();msc(USB_EVENT_CONFIGURED,USB_ACTIVE);
 command(0x1b,0,false,6);fake_buf[19]=2;rx(31);assert(fake_buf[12]==0);
 sync_ok=false;tx(13);assert(phase==BUSB_STORAGE&&msc_exit_failed&&release==4);
 sync_ok=true;breeze_usb_request_return();breeze_usb_poll();assert(phase==BUSB_IDLE&&release==5);
 card=false;cdc(USB_EVENT_RESET,USB_READY);cdc(USB_EVENT_CONFIGURED,USB_ACTIVE);breeze_usb_request_storage();assert(phase==BUSB_CDC_DIALOG&&!breeze_usb_storage_active());
 printf("Breeze USB mock: CDC, automatic replug, shell ownership, MSC transfer, suspend, eject and no-card passed (write=%d)\n",BREEZE_MSC_WRITE);
}
'''
with tempfile.TemporaryDirectory() as d:
    tmp=Path(d)
    for name in ('breeze_usb.c','breeze_usb.h','breeze_bot.c','breeze_bot.h','usbcfg.h'):
        shutil.copy(root/name,tmp/name)
    (tmp/'hal.h').write_text(HAL)
    (tmp/'nanovna.h').write_text(NANO)
    (tmp/'test.c').write_text(TEST)
    for writable in (0,1,None):
        cmd=shlex.split(os.environ.get('CC','cc'))+['-std=c11','-O2','-Wall','-Wextra','-Werror',*([f'-DBREEZE_MSC_WRITE={writable}'] if writable is not None else []),'test.c','breeze_bot.c','-o','test']
        subprocess.run(cmd,cwd=tmp,check=True)
        subprocess.run([str(tmp/'test')],check=True)
