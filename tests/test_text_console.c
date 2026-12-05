#include "text_console.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

static void test_vga_cell_encoding(void)
{
    uint16_t cell = 0u;
    assert(dak_text_console_format_cell((uint8_t)'A', 10u, 0u, &cell) == DAK_TEXT_CONSOLE_OK);
    assert(cell == UINT16_C(0x0a41));
    assert(dak_text_console_format_cell((uint8_t)' ', 16u, 0u, &cell) == DAK_TEXT_CONSOLE_INVALID_COLOR);
    assert(dak_text_console_format_cell((uint8_t)' ', 0u, 16u, &cell) == DAK_TEXT_CONSOLE_INVALID_COLOR);
    assert(dak_text_console_format_cell((uint8_t)' ', 0u, 0u, NULL) == DAK_TEXT_CONSOLE_INVALID_ARGUMENT);
}

static void test_cursor_geometry(void)
{
    uint32_t row = 0u;
    uint32_t column = DAK_TEXT_CONSOLE_COLUMNS - 1u;
    assert(dak_text_console_next_cursor(&row, &column, DAK_TEXT_CONSOLE_COLUMNS, DAK_TEXT_CONSOLE_ROWS) == DAK_TEXT_CONSOLE_OK);
    assert(row == 1u && column == 0u);
    row = DAK_TEXT_CONSOLE_ROWS - 1u;
    column = DAK_TEXT_CONSOLE_COLUMNS - 1u;
    assert(dak_text_console_next_cursor(&row, &column, DAK_TEXT_CONSOLE_COLUMNS, DAK_TEXT_CONSOLE_ROWS) == DAK_TEXT_CONSOLE_OK);
    assert(row == DAK_TEXT_CONSOLE_ROWS - 1u && column == 0u);
    assert(dak_text_console_next_cursor(&row, &column, 0u, 25u) == DAK_TEXT_CONSOLE_INVALID_ARGUMENT);
}

static void test_init_write_and_numeric_formatting(void)
{
    dak_text_console console = {0};
    uint16_t cell = 0u;
    uint32_t row = 0u;
    uint32_t column = 0u;
    static const char banner[] = "DAK KERNEL\n";
    assert(dak_text_console_init(&console, DAK_TEXT_LIGHT_GREEN, DAK_TEXT_BLACK) == DAK_TEXT_CONSOLE_OK);
    assert(dak_text_console_get_cell(&console, 0u, 0u, &cell) == DAK_TEXT_CONSOLE_OK);
    assert(cell == UINT16_C(0x0a20));
    assert(dak_text_console_write(&console, banner, sizeof(banner) - 1u) == DAK_TEXT_CONSOLE_OK);
    assert(dak_text_console_get_cell(&console, 0u, 0u, &cell) == DAK_TEXT_CONSOLE_OK);
    assert(cell == UINT16_C(0x0a44));
    assert(dak_text_console_get_cursor(&console, &row, &column) == DAK_TEXT_CONSOLE_OK);
    assert(row == 1u && column == 0u);
    assert(dak_text_console_write(&console, "value=", 6u) == DAK_TEXT_CONSOLE_OK);
    assert(dak_text_console_write_u64(&console, UINT64_C(0x2badb002), 16u) == DAK_TEXT_CONSOLE_OK);
    assert(dak_text_console_write(&console, "\n", 1u) == DAK_TEXT_CONSOLE_OK);
    assert(dak_text_console_write_u64(&console, UINT64_MAX, 10u) == DAK_TEXT_CONSOLE_OK);
    assert(dak_text_console_write_u64(&console, 1u, 8u) == DAK_TEXT_CONSOLE_INVALID_RADIX);
}

static void test_invalid_write_is_atomic_and_bounded(void)
{
    dak_text_console console = {0};
    uint32_t row = 0u;
    uint32_t column = 0u;
    const char invalid[] = {'O', 'K', (char)0x80};
    assert(dak_text_console_init(&console, 7u, 0u) == DAK_TEXT_CONSOLE_OK);
    assert(dak_text_console_write(&console, invalid, sizeof(invalid)) == DAK_TEXT_CONSOLE_UNSUPPORTED_CHARACTER);
    assert(dak_text_console_get_cursor(&console, &row, &column) == DAK_TEXT_CONSOLE_OK);
    assert(row == 0u && column == 0u);
    assert(dak_text_console_write(&console, "", (size_t)DAK_TEXT_CONSOLE_MAX_WRITE + 1u) == DAK_TEXT_CONSOLE_WRITE_TOO_LARGE);
}

static void test_scroll_and_bottom_cursor(void)
{
    dak_text_console console = {0};
    uint32_t index;
    uint32_t row = 0u;
    uint32_t column = 0u;
    uint16_t cell = 0u;
    assert(dak_text_console_init(&console, 14u, 1u) == DAK_TEXT_CONSOLE_OK);
    for (index = 0u; index < DAK_TEXT_CONSOLE_ROWS; ++index) {
        const char line[2] = {(char)('A' + (char)index), '\n'};
        assert(dak_text_console_write(&console, line, sizeof(line)) == DAK_TEXT_CONSOLE_OK);
    }
    assert(dak_text_console_get_cell(&console, 0u, 0u, &cell) == DAK_TEXT_CONSOLE_OK);
    assert((cell & UINT16_C(0x00ff)) == (uint16_t)'B');
    assert(dak_text_console_get_cell(&console, DAK_TEXT_CONSOLE_ROWS - 1u, 0u, &cell) == DAK_TEXT_CONSOLE_OK);
    assert(cell == UINT16_C(0x1e20));
    assert(dak_text_console_get_cursor(&console, &row, &column) == DAK_TEXT_CONSOLE_OK);
    assert(row == DAK_TEXT_CONSOLE_ROWS - 1u && column == 0u);
}

static void test_invalid_state_and_bounds(void)
{
    dak_text_console console = {0};
    uint16_t cell = 0u;
    uint32_t row = 0u;
    uint32_t column = 0u;
    assert(dak_text_console_get_cursor(&console, &row, &column) == DAK_TEXT_CONSOLE_INVALID_STATE);
    assert(dak_text_console_init(&console, 7u, 0u) == DAK_TEXT_CONSOLE_OK);
    assert(dak_text_console_get_cell(&console, DAK_TEXT_CONSOLE_ROWS, 0u, &cell) == DAK_TEXT_CONSOLE_INVALID_ARGUMENT);
    assert(dak_text_console_set_color(&console, 0u, 16u) == DAK_TEXT_CONSOLE_INVALID_COLOR);
    assert(dak_text_console_clear(&console) == DAK_TEXT_CONSOLE_OK);

    console.cursor_row = DAK_TEXT_CONSOLE_ROWS;
    assert(dak_text_console_write(&console, "X", 1u) == DAK_TEXT_CONSOLE_INVALID_STATE);
    assert(dak_text_console_get_cursor(&console, &row, &column) == DAK_TEXT_CONSOLE_INVALID_STATE);
}

int main(void)
{
    test_vga_cell_encoding();
    test_cursor_geometry();
    test_init_write_and_numeric_formatting();
    test_invalid_write_is_atomic_and_bounded();
    test_scroll_and_bottom_cursor();
    test_invalid_state_and_bounds();
    return 0;
}
