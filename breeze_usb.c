#include "hal.h"
#include "nanovna.h"
#include "usbcfg.h"
#include "breeze_usb.h"
#include "breeze_bot.h"

#ifdef BREEZE_USB
/* All new persistent state is CPU-only CCM. The sole bulk/SD DMA buffer
 * is the first 512 bytes of the existing SPI buffer, owned exclusively
 * by the sweep thread in MSC mode. STM32 USBv1 uses CPU copies to PMA. */
#define CCM __attribute__((section(".ram4_clear.h4_ui"), aligned(4)))
#ifndef BREEZE_MSC_WRITE
#define BREEZE_MSC_WRITE 1 /* Read/write by default; build with 0 for read-only. */
#endif
#define EP 1
#define SECTOR ((uint8_t *)spi_buffer)
_Static_assert(sizeof(spi_buffer)>=512,"MSC needs one DMA-accessible sector");

enum usb_phase { BUSB_IDLE, BUSB_CDC_DIALOG, BUSB_TO_STORAGE, BUSB_STORAGE };
static CCM volatile enum usb_phase phase;
static CCM volatile bool cdc_online;
static CCM volatile bool shell_idle, return_requested;
static CCM bool card_available;
static CCM uint32_t sectors;
static CCM breeze_bot bot;
static CCM USBInEndpointState msc_in;
static CCM USBOutEndpointState msc_out;
static CCM volatile uint32_t msc_epoch;
static CCM volatile bool msc_online, msc_done, msc_restart, msc_suspended;
static CCM volatile unsigned msc_actual;
static CCM volatile uint32_t seen_epoch;
static CCM volatile bool armed;
static CCM bool msc_exit_failed;
/* Timestamp the first suspend in the USB callback, not the next poll. */
static CCM volatile systime_t msc_suspend_since;
#define MSC_SUSPEND_EXIT_MS 1000u
static CCM uint8_t max_lun;
/* Keep successful EJECT status completion across immediate bus suspend/reset. */
static CCM volatile bool msc_eject_acked;

bool breeze_usb_dialog_active(void) { return phase!=BUSB_IDLE; }
bool breeze_usb_storage_active(void) { return phase==BUSB_STORAGE || phase==BUSB_TO_STORAGE; }
/* Preserve explicitly selected UART operation. The default USB console is
 * gated until its dialog is ready. */
bool breeze_usb_shell_allowed(void) {
    if (breeze_usb_storage_active()) return false;
#ifdef __USE_SERIAL_CONSOLE__
    if (VNA_MODE(VNA_MODE_CONNECTION)) return phase==BUSB_IDLE;
#endif
    return phase==BUSB_CDC_DIALOG && cdc_online;
}
void breeze_usb_shell_idle(bool idle) { shell_idle=idle; }
/* Keep the CDC bus attached during autonomous operation. H4 has no VBUS
 * sense input; suspend/reset closes the dialog but does not stop USB.
 * A subsequent host configuration can open it again without manual rearm. */
void breeze_usb_cdc_event_i(usbevent_t event) {
    switch(event) {
    case USB_EVENT_RESET:
    case USB_EVENT_ADDRESS:
    case USB_EVENT_SUSPEND:
        cdc_online=false; break;
    case USB_EVENT_CONFIGURED:
        cdc_online=true; break;
    case USB_EVENT_WAKEUP:
        cdc_online=usbGetDriverStateI(&USBD1)==USB_ACTIVE; break;
    default: break;
    }
}
bool breeze_usb_cdc_hooks_allowed_i(void) {
    return !breeze_usb_storage_active();
}

/* Private prototype: ST's MSC demo PID, distinct from existing 5740 CDC.
 * Do not distribute under ST VID/PID without appropriate authorization. */
static const uint8_t msc_device_data[]={18,1,0x00,0x02,0,0,0,64,0x83,0x04,0x20,0x57,0x02,0x00,1,2,0,1};
static const uint8_t msc_config_data[]={9,2,32,0,1,1,0,0xc0,250,
    9,4,0,0,2,8,6,0x50,0, 7,5,0x01,2,64,0,0, 7,5,0x81,2,64,0,0};
static const uint8_t msc_lang[]={4,3,9,4};
static const uint8_t msc_vendor[]={14,3,'B',0,'r',0,'e',0,'e',0,'z',0,'e',0};
static const uint8_t msc_product[]={28,3,'N',0,'a',0,'n',0,'o',0,'V',0,'N',0,'A',0,'-',0,'H',0,'4',0,' ',0,'S',0,'D',0};
static const USBDescriptor msc_desc[]={
    {sizeof(msc_device_data),msc_device_data},{sizeof(msc_config_data),msc_config_data},
    {sizeof(msc_lang),msc_lang},{sizeof(msc_vendor),msc_vendor},{sizeof(msc_product),msc_product}};
static const USBDescriptor *msc_get_descriptor(USBDriver *u,uint8_t type,uint8_t index,uint16_t lang) {
    (void)u;(void)lang;
    if (type==USB_DESCRIPTOR_DEVICE && index==0) return &msc_desc[0];
    if (type==USB_DESCRIPTOR_CONFIGURATION && index==0) return &msc_desc[1];
    if (type==USB_DESCRIPTOR_STRING && index<3) return &msc_desc[2+index];
    return NULL;
}
static void msc_rx(USBDriver *u,usbep_t ep) {
    msc_actual=usbGetReceiveTransactionSizeX(u,ep); msc_done=true;
}
static void msc_tx(USBDriver *u,usbep_t ep) {
    (void)u;(void)ep;
    /* IRQ runs before a following SUSPEND/RESET can erase msc_done.
     * Only latch a successfully transmitted EJECT CSW, not the command
     * receipt or a mere cache flush. */
    if (msc_online && armed && seen_epoch==msc_epoch &&
        bot.action==BOT_TX_CSW && bot.length==13 && bot.eject && bot.status==0)
        msc_eject_acked=true;
    msc_actual=bot.length; msc_done=true;
}
static const USBEndpointConfig msc_ep={USB_EP_MODE_TYPE_BULK,NULL,msc_tx,msc_rx,64,64,&msc_in,&msc_out};
static void msc_event(USBDriver *u,usbevent_t event) {
    chSysLockFromISR();
    switch(event) {
    case USB_EVENT_CONFIGURED:
        usbInitEndpointI(u,EP,&msc_ep); msc_online=true; msc_done=msc_suspended=false; ++msc_epoch; break;
    case USB_EVENT_RESET:
    case USB_EVENT_ADDRESS:
        msc_online=false; msc_done=msc_suspended=false; ++msc_epoch; break;
    case USB_EVENT_SUSPEND:
        /* ChibiOS cancels transfers on suspend. Start the timeout only
         * after a configured MSC session, and never extend it on repeats. */
        if (msc_online && !msc_suspended) {
            msc_suspend_since=chVTGetSystemTimeX();
            msc_suspended=true;
        }
        msc_online=false; msc_done=false; ++msc_epoch; break;
    case USB_EVENT_WAKEUP:
        if (msc_suspended) msc_restart=true;
        msc_suspended=false;
        break;
    default: break;
    }
    chSysUnlockFromISR();
}
static void msc_reset_done(USBDriver *u) { (void)u; msc_restart=true; }
static bool msc_requests(USBDriver *u) {
    /* NanoVNA ChibiOS stores the USB SETUP packet as setup_pack_t,
     * not a byte array. Read its eight wire-format bytes by address. */
    _Static_assert(sizeof(u->setup)==8,"USB SETUP packet must be 8 bytes");
    const uint8_t *s=(const uint8_t *)&u->setup;
    if (s[2]||s[3]||s[4]||s[5]) return false;
    if (s[0]==0xa1 && s[1]==0xfe && s[6]==1 && s[7]==0) {
        usbSetupTransfer(u,&max_lun,1,NULL); return true;
    }
    if (s[0]==0x21 && s[1]==0xff && s[6]==0 && s[7]==0) {
        /* Restart the interface after acknowledging BOT reset. This avoids
         * leaving an in-flight PMA transfer pointing at a reused sector. */
        usbSetupTransfer(u,NULL,0,msc_reset_done); return true;
    }
    return false;
}
static const USBConfig msc_cfg={msc_event,msc_get_descriptor,msc_requests,NULL};
static bool sd_read(uint32_t lba,uint8_t *p) {return disk_read(0,p,lba,1)==RES_OK;}
static bool sd_write(uint32_t lba,const uint8_t *p) {
#if BREEZE_MSC_WRITE
    return disk_write(0,p,lba,1)==RES_OK;
#else
    (void)lba;(void)p;return false;
#endif
}
static bool sd_sync(void) {return disk_ioctl(0,CTRL_SYNC,NULL)==RES_OK;}
static const breeze_bot_io media={sd_read,sd_write,sd_sync};

/* Called only from sweep thread after the shell has become idle. */
static void msc_begin(void) {
    usbDisconnectBus(&USBD1); usbStop(&USBD1);
    chSysLock(); msc_online=msc_done=msc_restart=msc_suspended=false; ++msc_epoch; chSysUnlock();
    armed=false; msc_exit_failed=false; seen_epoch=msc_epoch;
    breeze_bot_init(&bot,sectors,BREEZE_MSC_WRITE!=0);
    chThdSleepMilliseconds(150);
    usbStart(&USBD1,&msc_cfg); usbConnectBus(&USBD1);
}
static void msc_end(void) {
    /* Stop all USB transfers before reusing spi_buffer or remounting FatFs. */
    if (!msc_exit_failed) {
        usbDisconnectBus(&USBD1); usbStop(&USBD1);
        chSysLock(); msc_online=msc_done=msc_restart=msc_suspended=false; chSysUnlock();
        armed=false;
    }
    /* Always flush after stopping USB, even after an acknowledged EJECT.
     * Do not remount on failure; buffer is safe for an error message. */
    if (!sd_sync()) {
        msc_exit_failed=true;
        breeze_ui_usb_show(true,true,"SD sync failed - retry Cancel");
        return;
    }
    msc_exit_failed=false;
    msc_eject_acked=false;
    breeze_ui_usb_release_sd();
    chSysLock(); cdc_online=false; chSysUnlock();
    phase=BUSB_IDLE; return_requested=false;
    sweep_mode|=SWEEP_ENABLE;
    breeze_ui_usb_hide();
    chThdSleepMilliseconds(150);
    sduStart(&SDU1,&serusbcfg);
    usbStart(&USBD1,&usbcfg); usbConnectBus(&USBD1);
}
static void msc_poll(void) {
    if (msc_exit_failed) {
        if (return_requested) { return_requested=false; msc_end(); }
        return;
    }
    if (msc_eject_acked) {
        /* Bus has stopped before final CTRL_SYNC even if the host already
         * acknowledged its eject. Retain the SD lock on sync failure. */
        msc_end(); return;
    }
    if (msc_restart) { msc_begin(); return; }
    unsigned actual=0;
    bool reset=false, complete=false;
    chSysLock();
    if (seen_epoch!=msc_epoch) {seen_epoch=msc_epoch; armed=false; msc_done=false; reset=true;}
    if (armed && msc_done) {actual=msc_actual; msc_done=false; armed=false; complete=true;}
    bool online=msc_online && usbGetDriverStateI(&USBD1)==USB_ACTIVE;
    chSysUnlock();
    if (reset) breeze_bot_init(&bot,sectors,BREEZE_MSC_WRITE!=0);
    if (online && complete) {
        breeze_bot_complete(&bot,&media,SECTOR,actual);
    }
    if (seen_epoch!=msc_epoch) return;
    if (bot.action==BOT_EJECT) { msc_end(); return; }
    if (return_requested) {
        return_requested=false;
        /* Cancel means the user has safely removed the disk in Windows.
         * Windows may keep USB configured. Never interrupt an active BOT
         * command or a host removal lock. */
        chSysLock();
        bool idle=bot.action==BOT_RX_CBW && !msc_done && !bot.prevent;
        bool offline=!msc_online;
        chSysUnlock();
        if (!BREEZE_MSC_WRITE || offline || idle) { msc_end(); return; }
    }
    /* User-selected fallback for both writable and read-only builds.
     * Only a continuous, configured-session USB SUSPEND qualifies; reset,
     * wake, or new configuration cancels it. This is NOT a host cache flush.
     * msc_end stops USB and requires CTRL_SYNC before releasing the card. */
    chSysLock();
    bool suspend_timeout=msc_suspended && !msc_restart && !msc_online &&
        usbGetDriverStateI(&USBD1)==USB_SUSPENDED &&
        (systime_t)(chVTGetSystemTimeX()-msc_suspend_since)>=MS2ST(MSC_SUSPEND_EXIT_MS);
    chSysUnlock();
    if (suspend_timeout) {msc_end(); return;}
    if (!online) return;
    /* A reset/suspend during SD I/O must not queue data to an old endpoint. */
    if (seen_epoch!=msc_epoch) return;
    chSysLock();
    if (!armed && msc_online && seen_epoch==msc_epoch && usbGetDriverStateI(&USBD1)==USB_ACTIVE) {
        armed=true;
        if (bot.action==BOT_RX_CBW || bot.action==BOT_RX_DATA)
            usbStartReceiveI(&USBD1,EP,SECTOR,bot.length);
        else if (bot.action==BOT_TX_DATA || bot.action==BOT_TX_CSW)
            usbStartTransmitI(&USBD1,EP,SECTOR,bot.length);
        else { usbStallReceiveI(&USBD1,EP); usbStallTransmitI(&USBD1,EP); }
    }
    chSysUnlock();
}
void breeze_usb_request_storage(void) {
    if (phase!=BUSB_CDC_DIALOG || !card_available) return;
    phase=BUSB_TO_STORAGE;
    chSysLock(); sduDisconnectI(&SDU1); chSysUnlock();
    // Do not touch the shared SPI buffer until the shell has become idle.
}
void breeze_usb_request_return(void) {
    /* Explicit user confirmation of safe removal. msc_poll validates
     * the transfer boundary and synchronizes before granting ownership. */
    if (phase==BUSB_STORAGE) return_requested=true;
}
void breeze_usb_poll(void) {
    if (phase==BUSB_STORAGE) {
        msc_poll(); if (phase==BUSB_STORAGE) breeze_ui_usb_input(true); return;
    }
    if (phase==BUSB_TO_STORAGE) {
        if (!shell_idle) return; /* No FatFs or shell access after this point. */
        if (!cdc_online) {phase=BUSB_IDLE; sweep_mode|=SWEEP_ENABLE; breeze_ui_usb_hide(); return;}
        breeze_ui_usb_prepare_sd();
        card_available=disk_initialize(0)==0;
        sectors=card_available?breeze_sd_sector_count():0;
        if (!sectors || !sd_sync()) {
            card_available=false;
            phase=BUSB_CDC_DIALOG;
            chSysLock(); if (cdc_online) sduConfigureHookI(&SDU1); chSysUnlock();
            breeze_ui_usb_show(false,false,"microSD unavailable");
            return;
        }
        if (!cdc_online) {phase=BUSB_IDLE; sweep_mode|=SWEEP_ENABLE; breeze_ui_usb_hide(); return;}
        sweep_mode&=~(SWEEP_ENABLE|SWEEP_ONCE|SWEEP_REMOTE);
        breeze_ui_usb_show(true,true,BREEZE_MSC_WRITE?"Read / write":"Read only - test build");
        lcd_bulk_finish();
        sduStop(&SDU1);
        phase=BUSB_STORAGE;
        msc_eject_acked=false;
        msc_begin(); return;
    }
#ifdef __USE_SERIAL_CONSOLE__
    if (VNA_MODE(VNA_MODE_CONNECTION)) {
        if (phase==BUSB_CDC_DIALOG) {phase=BUSB_IDLE; breeze_ui_usb_hide();}
        return;
    }
#endif
    if (!cdc_online) {
        if (phase==BUSB_CDC_DIALOG) {
            phase=BUSB_IDLE; sweep_mode|=SWEEP_ENABLE; breeze_ui_usb_hide();
        }
        return;
    }
    if (phase==BUSB_IDLE) {
        /* No VBUS detection on charger-only connections: open only after
         * host configuration. The normal LCD is not updated while active. */
        phase=BUSB_CDC_DIALOG; sweep_mode|=SWEEP_ENABLE; sweep_mode&=~SWEEP_REMOTE;
        card_available=disk_initialize(0)==0;
        breeze_ui_usb_show(false,card_available,"PC control - measuring");
    }
    breeze_ui_usb_input(false);
}
#endif
