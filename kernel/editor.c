#include "include/terminal.h"
#include "include/keyboard.h"
#include "include/filesystem.h"
#include "include/string.h"
#include "include/kmalloc.h"
#include "include/editor.h"
#include <stddef.h>

/**
 * @file editor.c
 * @brief Built-in Text Editor Implementation
 * 
 * Simple editor with file loading/saving capability
 * and basic editing operations.
 */

#define EDITOR_BUFFER_SIZE MAX_FILE_SIZE
#define EDITOR_MAX_ROWS (VGA_HEIGHT - 1)

static char buffer[EDITOR_BUFFER_SIZE];
static size_t buffer_len = 0;
static const char* current_file = NULL;
static size_t cursor_pos = 0;
static bool modified = false;
static bool should_exit = false;

static size_t editor_line_start(size_t pos) {
    while (pos > 0 && buffer[pos - 1] != '\n') {
        pos--;
    }
    return pos;
}

static size_t editor_current_column(size_t pos) {
    size_t col = 0;
    while (pos > 0 && buffer[pos - 1] != '\n') {
        pos--;
        col++;
    }
    return col;
}

static size_t editor_line_length_from(size_t line_start) {
    size_t len = 0;
    while ((line_start + len) < buffer_len && buffer[line_start + len] != '\n') {
        len++;
    }
    return len;
}

static void editor_move_up(void) {
    size_t current_start = editor_line_start(cursor_pos);
    if (current_start == 0) {
        return;
    }

    size_t col = editor_current_column(cursor_pos);
    size_t prev_line_end = current_start - 1;
    size_t prev_start = prev_line_end;
    while (prev_start > 0 && buffer[prev_start - 1] != '\n') {
        prev_start--;
    }

    size_t prev_len = editor_line_length_from(prev_start);
    cursor_pos = prev_start + (col < prev_len ? col : prev_len);
}

static void editor_move_down(void) {
    size_t col = editor_current_column(cursor_pos);
    size_t current_start = editor_line_start(cursor_pos);
    size_t current_len = editor_line_length_from(current_start);
    size_t next_start = current_start + current_len;

    if (next_start >= buffer_len || buffer[next_start] != '\n') {
        return;
    }
    next_start++;

    size_t next_len = editor_line_length_from(next_start);
    cursor_pos = next_start + (col < next_len ? col : next_len);
}

/**
 * @brief Open file for editing
 */
void editor_open(const char* path) {
    buffer_len = 0;
    cursor_pos = 0;
    modified = false;
    should_exit = false;
    current_file = path;
    
    // Read file if exists
    size_t size;
    if (fs_read_file(path, (uint8_t*)buffer, &size)) {
        buffer_len = size;
        buffer[buffer_len] = '\0';
    } else {
        buffer[0] = '\0';
        buffer_len = 0;
    }
    
    terminal_initialize();
    editor_render();
    
    // Show editor instructions
    terminal_row = VGA_HEIGHT - 2;
    terminal_column = 0;
    uint8_t old_color = terminal_color;
    terminal_set_color(vga_entry_color(VGA_COLOR_DARK_GREY, VGA_COLOR_BLACK));
    print("Ctrl+S: Save | Ctrl+Q: Quit | Ctrl+X: Cut");
    terminal_color = old_color;

    // Enter editor input loop until user quits
    while (!editor_should_exit()) {
        char k = read_key();
        editor_handle_input(k);
    }
}

/**
 * @brief Render editor content and status bar
 */
void editor_render(void) {
    terminal_initialize();
    
    // Display buffer
    for (size_t i = 0; i < buffer_len && i < (size_t)(VGA_WIDTH * VGA_HEIGHT - VGA_WIDTH); i++) {
        terminal_putchar(buffer[i]);
    }
    
    // Status bar
    terminal_row = VGA_HEIGHT - 1;
    terminal_column = 0;
    uint8_t old_color = terminal_color;
    terminal_color = vga_entry_color(VGA_COLOR_BLACK, VGA_COLOR_WHITE);
    
    char status[VGA_WIDTH + 1];
    size_t status_len = 0;
    const char* fname = current_file ? current_file : "[New File]";
    const char* mod = modified ? " [Modified]" : "";
    
    size_t max_width = (size_t)VGA_WIDTH;
    
    for (size_t i = 0; fname[i] && status_len < max_width; i++)
        status[status_len++] = fname[i];
    for (size_t i = 0; mod[i] && status_len < max_width; i++)
        status[status_len++] = mod[i];
    while (status_len < max_width)
        status[status_len++] = ' ';
    
    for (size_t i = 0; i < max_width; i++) {
        terminal_putentryat(status[i], terminal_color, i, VGA_HEIGHT - 1);
    }
    
    terminal_color = old_color;
    
    // Restore cursor
    size_t row = 0, col = 0;
    for (size_t i = 0; i < cursor_pos; i++) {
        if (buffer[i] == '\n') {
            row++;
            col = 0;
        } else {
            col++;
            if (col >= (size_t)VGA_WIDTH) {
                row++;
                col = 0;
            }
        }
    }
    terminal_row = row;
    terminal_column = col;
    update_cursor();
}

/**
 * @brief Handle keyboard input in editor
 */
void editor_handle_input(char c) {
    unsigned char uc = (unsigned char)c;

    if (c == CTRL_KEY('s')) {  // Ctrl+S: Save
        if (current_file && fs_write_file(current_file, (uint8_t*)buffer, buffer_len)) {
            modified = false;
            terminal_row = VGA_HEIGHT - 2;
            terminal_column = 0;
            uint8_t old_color = terminal_color;
            terminal_color = vga_entry_color(VGA_COLOR_BLACK, VGA_COLOR_GREEN);
            print("File saved successfully!                          ");
            terminal_color = old_color;
        } else {
            terminal_row = VGA_HEIGHT - 2;
            terminal_column = 0;
            uint8_t old_color = terminal_color;
            terminal_color = vga_entry_color(VGA_COLOR_BLACK, VGA_COLOR_RED);
            print("Failed to save file!                              ");
            terminal_color = old_color;
        }
        return;
    }
    
    if (c == CTRL_KEY('q')) {  // Ctrl+Q: Quit
        if (modified) {
            terminal_row = VGA_HEIGHT - 2;
            terminal_column = 0;
            uint8_t old_color = terminal_color;
            terminal_color = vga_entry_color(VGA_COLOR_BLACK, VGA_COLOR_YELLOW);
            print("Unsaved changes! Ctrl+S to save, Ctrl+Q to discard");
            terminal_color = old_color;
            modified = false;
            return;
        }
        should_exit = true;
        terminal_initialize();
        return;
    }
    
    // Cursor movement keys
    if (uc == KEY_ARROW_LEFT) {
        if (cursor_pos > 0) cursor_pos--;
        editor_render();
        return;
    }
    if (uc == KEY_ARROW_RIGHT) {
        if (cursor_pos < buffer_len) cursor_pos++;
        editor_render();
        return;
    }
    if (uc == KEY_ARROW_UP) {
        editor_move_up();
        editor_render();
        return;
    }
    if (uc == KEY_ARROW_DOWN) {
        editor_move_down();
        editor_render();
        return;
    }

    if (buffer_len < EDITOR_BUFFER_SIZE - 1) {
        if (c == '\b' || c == 127) {  // Backspace
            if (cursor_pos > 0) {
                memmove(&buffer[cursor_pos - 1], &buffer[cursor_pos], buffer_len - cursor_pos);
                cursor_pos--;
                buffer_len--;
                modified = true;
            }
        } else if (c == '\t') {  // Tab = 4 spaces
            if (buffer_len + 4 < EDITOR_BUFFER_SIZE) {
                memmove(&buffer[cursor_pos + 4], &buffer[cursor_pos], buffer_len - cursor_pos);
                buffer[cursor_pos] = ' ';
                buffer[cursor_pos + 1] = ' ';
                buffer[cursor_pos + 2] = ' ';
                buffer[cursor_pos + 3] = ' ';
                cursor_pos += 4;
                buffer_len += 4;
                modified = true;
            }
        } else if (uc >= 32 && uc != 127) {  // Printable chars, including extended VGA set
            memmove(&buffer[cursor_pos + 1], &buffer[cursor_pos], buffer_len - cursor_pos);
            buffer[cursor_pos] = c;
            cursor_pos++;
            buffer_len++;
            modified = true;
        } else if (c == '\n') {  // Newline
            memmove(&buffer[cursor_pos + 1], &buffer[cursor_pos], buffer_len - cursor_pos);
            buffer[cursor_pos] = '\n';
            cursor_pos++;
            buffer_len++;
            modified = true;
        }
    }
    
    editor_render();
}

/**
 * @brief Save file without exiting
 */
void editor_save(void) {
    if (current_file && fs_write_file(current_file, (uint8_t*)buffer, buffer_len)) {
        modified = false;
    }
}

/**
 * @brief Check if editor should exit
 */
bool editor_should_exit(void) {
    return should_exit;
}