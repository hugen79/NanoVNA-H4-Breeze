/* CPU-only streaming INI reader for H4. No FatFs or LCD dependencies. */
#ifndef BREEZE_THEME_IO_H
#define BREEZE_THEME_IO_H
#include <stdbool.h>
#include <stddef.h>
#include "breeze_theme.h"
#define BREEZE_THEME_HEADER "# Breeze themes v1"
#define BREEZE_THEME_NAME 24u
#define BREEZE_THEME_CHUNK 128u
#define BREEZE_THEME_MAX_FILE 65536u
#define BREEZE_THEME_LINE 128u

typedef enum {
  THEME_OK, THEME_INVALID, THEME_VERSION, THEME_IO, THEME_NOT_FOUND
} breeze_theme_result_t;
/* read returns bytes read (0 at EOF), or -1 on I/O error. */
typedef int (*breeze_theme_read_fn)(void *ctx, char *buf, unsigned len);
typedef bool (*breeze_theme_rewind_fn)(void *ctx);
typedef bool (*breeze_theme_write_fn)(void *ctx, const char *buf, unsigned len);
void breeze_theme_reset(breeze_theme_t *out, char name[BREEZE_THEME_NAME]);
breeze_theme_result_t breeze_theme_read(breeze_theme_read_fn read, breeze_theme_rewind_fn rewind,
    void *ctx, char chunk[BREEZE_THEME_CHUNK], breeze_theme_t *out, char name[BREEZE_THEME_NAME]);
#define BREEZE_THEME_PAGE 4u
typedef struct {
  char names[BREEZE_THEME_PAGE][BREEZE_THEME_NAME];
  unsigned total;
} breeze_theme_page_t;
breeze_theme_result_t breeze_theme_list(breeze_theme_read_fn read, void *ctx,
    char chunk[BREEZE_THEME_CHUNK], unsigned page, breeze_theme_page_t *out);
breeze_theme_result_t breeze_theme_read_named(breeze_theme_read_fn read, breeze_theme_rewind_fn rewind,
    void *ctx, char chunk[BREEZE_THEME_CHUNK], breeze_theme_t *out, const char *selected);
/* Input begins at offset zero. Only active= is changed; preserve other bytes.
 * CPU-only scratch: three consecutive 128-byte chunks (not palette storage). */
bool breeze_theme_copy_active(breeze_theme_read_fn read, breeze_theme_rewind_fn rewind, void *ctx,
    char scratch[3*BREEZE_THEME_CHUNK], breeze_theme_write_fn write, void *dst, const char *selected);
bool breeze_theme_write_default(breeze_theme_write_fn write, void *ctx);
#endif
