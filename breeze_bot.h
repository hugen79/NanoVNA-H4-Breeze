#ifndef BREEZE_BOT_H
#define BREEZE_BOT_H
#include <stdbool.h>
#include <stdint.h>

/* Single-LUN USB Bulk-Only Transport. The caller owns a 512-byte buffer
 * and must complete exactly one action before asking for the next one.
 * All media callbacks run in the sweep thread, never in USB IRQ context. */
enum breeze_bot_action { BOT_RX_CBW, BOT_RX_DATA, BOT_TX_DATA, BOT_TX_CSW, BOT_STALL, BOT_EJECT };
typedef struct {
    bool (*read)(uint32_t lba, uint8_t *sector);
    bool (*write)(uint32_t lba, const uint8_t *sector);
    bool (*sync)(void);
} breeze_bot_io;
typedef struct {
    uint32_t sectors, tag, residue, lba, remaining;
    uint16_t length;
    uint8_t action, status, sense, asc, ascq;
    bool writable, reading, writing, eject, zlp, prevent;
} breeze_bot;
void breeze_bot_init(breeze_bot *b, uint32_t sectors, bool writable);
void breeze_bot_complete(breeze_bot *b, const breeze_bot_io *io, uint8_t *buf, unsigned actual);
#endif
