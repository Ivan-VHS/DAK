#ifndef DAK_TEXT_CONSOLE_H
#define DAK_TEXT_CONSOLE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_TEXT_CONSOLE_COLUMNS 80u
#define DAK_TEXT_CONSOLE_ROWS 25u
#define DAK_TEXT_CONSOLE_CELL_COUNT (DAK_TEXT_CONSOLE_COLUMNS * DAK_TEXT_CONSOLE_ROWS)
#define DAK_TEXT_CONSOLE_MAX_WRITE 4096u

typedef enum dak_text_console_color {
    DAK_TEXT_BLACK = 0u, DAK_TEXT_BLUE = 1u, DAK_TEXT_GREEN = 2u,
    DAK_TEXT_CYAN = 3u, DAK_TEXT_RED = 4u, DAK_TEXT_MAGENTA = 5u,
    DAK_TEXT_BROWN = 6u, DAK_TEXT_LIGHT_GRAY = 7u, DAK_TEXT_DARK_GRAY = 8u,
    DAK_TEXT_LIGHT_BLUE = 9u, DAK_TEXT_LIGHT_GREEN = 10u,
    DAK_TEXT_LIGHT_CYAN = 11u, DAK_TEXT_LIGHT_RED = 12u,
    DAK_TEXT_LIGHT_MAGENTA = 13u, DAK_TEXT_YELLOW = 14u,
    DAK_TEXT_WHITE = 15u
} dak_text_console_color;

typedef enum dak_text_console_status {
    DAK_TEXT_CONSOLE_OK = 0,
    DAK_TEXT_CONSOLE_INVALID_ARGUMENT = 1,
    DAK_TEXT_CONSOLE_INVALID_STATE = 2,
    DAK_TEXT_CONSOLE_INVALID_COLOR = 3,
    DAK_TEXT_CONSOLE_INVALID_RADIX = 4,
    DAK_TEXT_CONSOLE_WRITE_TOO_LARGE = 5,
    DAK_TEXT_CONSOLE_UNSUPPORTED_CHARACTER = 6
} dak_text_console_status;

typedef struct dak_text_console {
    uint16_t cells[DAK_TEXT_CONSOLE_CELL_COUNT];
    uint32_t cursor_row;
    uint32_t cursor_column;
    uint8_t foreground;
    uint8_t background;
    uint32_t initialized;
} dak_text_console;

dak_text_console_status dak_text_console_format_cell(
    uint8_t character, uint8_t foreground, uint8_t background, uint16_t *cell);
dak_text_console_status dak_text_console_next_cursor(
    uint32_t *row, uint32_t *column, uint32_t width, uint32_t height);
dak_text_console_status dak_text_console_init(
    dak_text_console *console, uint8_t foreground, uint8_t background);
dak_text_console_status dak_text_console_set_color(
    dak_text_console *console, uint8_t foreground, uint8_t background);
dak_text_console_status dak_text_console_clear(dak_text_console *console);
dak_text_console_status dak_text_console_write(
    dak_text_console *console, const char *text, size_t length);
dak_text_console_status dak_text_console_write_u64(
    dak_text_console *console, uint64_t value, uint8_t radix);
dak_text_console_status dak_text_console_get_cell(
    const dak_text_console *console, uint32_t row, uint32_t column, uint16_t *cell);
dak_text_console_status dak_text_console_get_cursor(
    const dak_text_console *console, uint32_t *row, uint32_t *column);
const char *dak_text_console_status_name(dak_text_console_status status);

#ifdef __cplusplus
}
#endif

#endif
