#include "text_console.h"

#define DAK_TEXT_CONSOLE_INITIALIZED UINT32_C(0x44434f4e)
#define DAK_TEXT_CONSOLE_DIGITS "0123456789ABCDEF"

static int console_is_ready(const dak_text_console *console)
{
    return console != NULL &&
           console->initialized == DAK_TEXT_CONSOLE_INITIALIZED &&
           console->cursor_row < DAK_TEXT_CONSOLE_ROWS &&
           console->cursor_column < DAK_TEXT_CONSOLE_COLUMNS &&
           console->foreground <= 15u && console->background <= 15u;
}

static uint16_t blank_cell(const dak_text_console *console)
{
    const uint8_t attribute = (uint8_t)(
        (uint8_t)(console->background << 4u) | console->foreground);
    return (uint16_t)(((uint16_t)attribute << 8u) | (uint16_t)' ');
}

dak_text_console_status dak_text_console_format_cell(
    uint8_t character, uint8_t foreground, uint8_t background, uint16_t *cell)
{
    uint8_t attribute;
    if (cell == NULL) return DAK_TEXT_CONSOLE_INVALID_ARGUMENT;
    if (foreground > 15u || background > 15u) return DAK_TEXT_CONSOLE_INVALID_COLOR;
    attribute = (uint8_t)((uint8_t)(background << 4u) | foreground);
    *cell = (uint16_t)(((uint16_t)attribute << 8u) | character);
    return DAK_TEXT_CONSOLE_OK;
}

dak_text_console_status dak_text_console_next_cursor(
    uint32_t *row, uint32_t *column, uint32_t width, uint32_t height)
{
    if (row == NULL || column == NULL || width == 0u || height == 0u ||
        *row >= height || *column >= width) {
        return DAK_TEXT_CONSOLE_INVALID_ARGUMENT;
    }
    *column += 1u;
    if (*column >= width) {
        *column = 0u;
        *row += 1u;
    }
    if (*row >= height) *row = height - 1u;
    return DAK_TEXT_CONSOLE_OK;
}

static void fill_cells(dak_text_console *console)
{
    const uint16_t cell = blank_cell(console);
    size_t index;
    for (index = 0u; index < (size_t)DAK_TEXT_CONSOLE_CELL_COUNT; ++index) {
        console->cells[index] = cell;
    }
}

dak_text_console_status dak_text_console_init(
    dak_text_console *console, uint8_t foreground, uint8_t background)
{
    if (console == NULL) return DAK_TEXT_CONSOLE_INVALID_ARGUMENT;
    if (foreground > 15u || background > 15u) return DAK_TEXT_CONSOLE_INVALID_COLOR;
    console->cursor_row = 0u;
    console->cursor_column = 0u;
    console->foreground = foreground;
    console->background = background;
    console->initialized = DAK_TEXT_CONSOLE_INITIALIZED;
    fill_cells(console);
    return DAK_TEXT_CONSOLE_OK;
}

dak_text_console_status dak_text_console_set_color(
    dak_text_console *console, uint8_t foreground, uint8_t background)
{
    if (!console_is_ready(console)) return DAK_TEXT_CONSOLE_INVALID_STATE;
    if (foreground > 15u || background > 15u) return DAK_TEXT_CONSOLE_INVALID_COLOR;
    console->foreground = foreground;
    console->background = background;
    return DAK_TEXT_CONSOLE_OK;
}

dak_text_console_status dak_text_console_clear(dak_text_console *console)
{
    if (!console_is_ready(console)) return DAK_TEXT_CONSOLE_INVALID_STATE;
    console->cursor_row = 0u;
    console->cursor_column = 0u;
    fill_cells(console);
    return DAK_TEXT_CONSOLE_OK;
}

static void scroll_one_row(dak_text_console *console)
{
    size_t index;
    const size_t columns = (size_t)DAK_TEXT_CONSOLE_COLUMNS;
    const size_t count = (size_t)DAK_TEXT_CONSOLE_CELL_COUNT;
    const uint16_t blank = blank_cell(console);
    for (index = 0u; index + columns < count; ++index) {
        console->cells[index] = console->cells[index + columns];
    }
    for (; index < count; ++index) console->cells[index] = blank;
}

static void put_printable(dak_text_console *console, uint8_t character)
{
    const uint32_t old_row = console->cursor_row;
    const uint32_t old_column = console->cursor_column;
    const size_t index = (size_t)old_row * (size_t)DAK_TEXT_CONSOLE_COLUMNS +
                         (size_t)old_column;
    uint16_t cell = 0u;
    (void)dak_text_console_format_cell(
        character, console->foreground, console->background, &cell);
    console->cells[index] = cell;
    (void)dak_text_console_next_cursor(
        &console->cursor_row, &console->cursor_column,
        DAK_TEXT_CONSOLE_COLUMNS, DAK_TEXT_CONSOLE_ROWS);
    if (old_row == DAK_TEXT_CONSOLE_ROWS - 1u &&
        old_column == DAK_TEXT_CONSOLE_COLUMNS - 1u) {
        scroll_one_row(console);
        console->cursor_row = DAK_TEXT_CONSOLE_ROWS - 1u;
        console->cursor_column = 0u;
    }
}

static void put_newline(dak_text_console *console)
{
    console->cursor_column = 0u;
    if (console->cursor_row + 1u < DAK_TEXT_CONSOLE_ROWS) {
        console->cursor_row += 1u;
    } else {
        scroll_one_row(console);
        console->cursor_row = DAK_TEXT_CONSOLE_ROWS - 1u;
    }
}

static void put_character(dak_text_console *console, uint8_t character)
{
    switch (character) {
    case (uint8_t)'\n':
        put_newline(console);
        break;
    case (uint8_t)'\r':
        console->cursor_column = 0u;
        break;
    case (uint8_t)'\t': {
        const uint32_t spaces = 4u - (console->cursor_column % 4u);
        uint32_t count;
        for (count = 0u; count < spaces; ++count) put_printable(console, (uint8_t)' ');
        break;
    }
    case (uint8_t)'\b':
        if (console->cursor_column > 0u) {
            console->cursor_column -= 1u;
        } else if (console->cursor_row > 0u) {
            console->cursor_row -= 1u;
            console->cursor_column = DAK_TEXT_CONSOLE_COLUMNS - 1u;
        }
        console->cells[(size_t)console->cursor_row *
                       (size_t)DAK_TEXT_CONSOLE_COLUMNS +
                       (size_t)console->cursor_column] = blank_cell(console);
        break;
    default:
        put_printable(console, character);
        break;
    }
}

dak_text_console_status dak_text_console_write(
    dak_text_console *console, const char *text, size_t length)
{
    size_t index;
    if (!console_is_ready(console)) return DAK_TEXT_CONSOLE_INVALID_STATE;
    if (text == NULL && length != 0u) return DAK_TEXT_CONSOLE_INVALID_ARGUMENT;
    if (length > (size_t)DAK_TEXT_CONSOLE_MAX_WRITE) {
        return DAK_TEXT_CONSOLE_WRITE_TOO_LARGE;
    }
    /* Validate the complete input before mutating visible state. */
    for (index = 0u; index < length; ++index) {
        const uint8_t character = (uint8_t)text[index];
        if (character != (uint8_t)'\n' && character != (uint8_t)'\r' &&
            character != (uint8_t)'\t' && character != (uint8_t)'\b' &&
            (character < 0x20u || character > 0x7eu)) {
            return DAK_TEXT_CONSOLE_UNSUPPORTED_CHARACTER;
        }
    }
    for (index = 0u; index < length; ++index) put_character(console, (uint8_t)text[index]);
    return DAK_TEXT_CONSOLE_OK;
}

dak_text_console_status dak_text_console_write_u64(
    dak_text_console *console, uint64_t value, uint8_t radix)
{
    char buffer[20];
    size_t length = 0u;
    if (!console_is_ready(console)) return DAK_TEXT_CONSOLE_INVALID_STATE;
    if (radix != 10u && radix != 16u) return DAK_TEXT_CONSOLE_INVALID_RADIX;
    do {
        const uint8_t digit = (uint8_t)(value % (uint64_t)radix);
        buffer[length] = DAK_TEXT_CONSOLE_DIGITS[digit];
        length += 1u;
        value /= (uint64_t)radix;
    } while (value != 0u && length < sizeof(buffer));
    while (length > 0u) {
        const char character = buffer[length - 1u];
        const dak_text_console_status status =
            dak_text_console_write(console, &character, 1u);
        if (status != DAK_TEXT_CONSOLE_OK) return status;
        length -= 1u;
    }
    return DAK_TEXT_CONSOLE_OK;
}

dak_text_console_status dak_text_console_get_cell(
    const dak_text_console *console, uint32_t row, uint32_t column, uint16_t *cell)
{
    if (!console_is_ready(console)) return DAK_TEXT_CONSOLE_INVALID_STATE;
    if (cell == NULL || row >= DAK_TEXT_CONSOLE_ROWS ||
        column >= DAK_TEXT_CONSOLE_COLUMNS) {
        return DAK_TEXT_CONSOLE_INVALID_ARGUMENT;
    }
    *cell = console->cells[(size_t)row * (size_t)DAK_TEXT_CONSOLE_COLUMNS +
                           (size_t)column];
    return DAK_TEXT_CONSOLE_OK;
}

dak_text_console_status dak_text_console_get_cursor(
    const dak_text_console *console, uint32_t *row, uint32_t *column)
{
    if (!console_is_ready(console)) return DAK_TEXT_CONSOLE_INVALID_STATE;
    if (row == NULL || column == NULL) return DAK_TEXT_CONSOLE_INVALID_ARGUMENT;
    *row = console->cursor_row;
    *column = console->cursor_column;
    return DAK_TEXT_CONSOLE_OK;
}

const char *dak_text_console_status_name(dak_text_console_status status)
{
    switch (status) {
    case DAK_TEXT_CONSOLE_OK: return "ok";
    case DAK_TEXT_CONSOLE_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_TEXT_CONSOLE_INVALID_STATE: return "invalid-state";
    case DAK_TEXT_CONSOLE_INVALID_COLOR: return "invalid-color";
    case DAK_TEXT_CONSOLE_INVALID_RADIX: return "invalid-radix";
    case DAK_TEXT_CONSOLE_WRITE_TOO_LARGE: return "write-too-large";
    case DAK_TEXT_CONSOLE_UNSUPPORTED_CHARACTER: return "unsupported-character";
    }
    return "unknown-status";
}
