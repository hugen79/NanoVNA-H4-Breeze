#ifndef BREEZE_USB_H
#define BREEZE_USB_H
/* Included after hal.h and nanovna.h. H4 only. */
#if defined(NANOVNA_F303) && defined(__USE_SD_CARD__)
#define BREEZE_USB 1
bool breeze_usb_dialog_active(void);
bool breeze_usb_storage_active(void);
bool breeze_usb_shell_allowed(void);
void breeze_usb_shell_idle(bool idle);
void breeze_usb_cdc_event_i(usbevent_t event);
bool breeze_usb_cdc_hooks_allowed_i(void);
void breeze_usb_poll(void);
void breeze_usb_request_storage(void);
void breeze_usb_request_return(void);
/* UI functions are called only by the sweep thread. */
void breeze_ui_usb_show(bool storage, bool card, const char *status);
void breeze_ui_usb_input(bool storage);
void breeze_ui_usb_hide(void);
void breeze_ui_usb_prepare_sd(void);
void breeze_ui_usb_release_sd(void);
uint32_t breeze_sd_sector_count(void);
#endif
#endif
