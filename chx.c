/****************************************************
 * chx.c - Main C file
 * 
 * This file is licensed under the Unlicense license.
 * For more information, read the license at LICENSE.txt
 ****************************************************/

#define GETCH_IMPL
#define TERMUTILS_IMPL

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "getch.h"
#include "termutils.h"

#define BOOL _Bool
#define TRUE 1
#define FALSE 0
#define ROW_BYTES 16 // more standard hex width

// Print a window of hex bytes + ASCII
void print_hex_window(unsigned char* buffer, size_t buffer_size, size_t start_offset, size_t rows,
                      size_t cursor_row, size_t cursor_col) {
    clear_screen();
    for (size_t r = 0; r < rows; r++) {
        size_t offset = start_offset + r * ROW_BYTES;
        if (offset >= buffer_size) break;

        printf("%08lX: ", offset);

        for (size_t i = 0; i < ROW_BYTES; i++) {
            if (offset + i < buffer_size) {
                if (r == cursor_row && i == cursor_col)
                    printf("\033[7m%.2X\033[0m ", buffer[offset + i]);
                else
                    printf("%.2X ", buffer[offset + i]);
            } else {
                printf("   ");
            }
        }

        printf(" | ");

        for (size_t i = 0; i < ROW_BYTES; i++) {
            if (offset + i < buffer_size) {
                unsigned char c = buffer[offset + i];
                if (c < 32 || c > 126) c = '.';
                if (r == cursor_row && i == cursor_col)
                    printf("\033[7m%c\033[0m", c);
                else
                    printf("%c", c);
            } else {
                printf(" ");
            }
        }

        printf("\n");
    }

    // Status line
    printf("\nCHX - CLI Hex editor. Copyright (c) BOTTOMFRAGGER523 2025-Present");
    printf("\n[h/j/k/l] move  [i] scroll up  [o] scroll down  [s] save  [q] quit\n");
}

int main(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage: %s <file>\n", argv[0]);
        return -1;
    }

    FILE *f = fopen(argv[1], "rb+"); // read/write
    if (!f) { perror("Failed to open file"); return -1; }

    fseek(f, 0, SEEK_END);
    long filesize = ftell(f);
    fseek(f, 0, SEEK_SET);

    unsigned char *buffer = malloc(filesize);
    if (!buffer) { perror("Failed to allocate memory"); fclose(f); return -1; }

    size_t bytesRead = fread(buffer, 1, filesize, f);
    if (bytesRead != filesize) { perror("Error reading file"); free(buffer); fclose(f); return -1; }

    size_t start_offset = 0;
    size_t term_rows = get_terminal_rows();
    size_t cursor_row = 0;
    size_t cursor_col = 0;
    BOOL running = TRUE;

    hide_cursor();

    int nybble_edit = -1; // -1 = high nibble, 0 = low nibble

    while (running) {
        term_rows = get_terminal_rows(); // update terminal rows dynamically
        print_hex_window(buffer, bytesRead, start_offset, term_rows, cursor_row, cursor_col);

        char cmd = getch();

        // Navigation (Vim-style)
        switch (cmd) {
            case 'k': // up
                if (cursor_row > 0) cursor_row--;
                else if (start_offset >= ROW_BYTES) start_offset -= ROW_BYTES;
                continue;
            case 'j': // down
                if (cursor_row < term_rows - 1 &&
                    start_offset + (cursor_row + 1) * ROW_BYTES < bytesRead)
                    cursor_row++;
                else if (start_offset + term_rows * ROW_BYTES < bytesRead)
                    start_offset += ROW_BYTES;
                continue;
            case 'h': // left
                if (cursor_col > 0) cursor_col--;
                continue;
            case 'l': // right
                if (cursor_col < ROW_BYTES - 1 &&
                    start_offset + cursor_row * ROW_BYTES + cursor_col + 1 < bytesRead)
                    cursor_col++;
                continue;

            // Scroll window manually
            case 'i': // scroll up one row
                if (start_offset >= ROW_BYTES) start_offset -= ROW_BYTES;
                continue;
            case 'o': // scroll down one row
                if (start_offset + term_rows * ROW_BYTES < bytesRead) start_offset += ROW_BYTES;
                continue;

            // Save to file
            case 's':
                fseek(f, 0, SEEK_SET);
                fwrite(buffer, 1, bytesRead, f);
                fflush(f);
                continue;

            case 'q': // quit
                running = FALSE;
                continue;
        }

        // Hex editing
        if (isxdigit(cmd)) {
            unsigned char val;
            if (cmd >= '0' && cmd <= '9') val = cmd - '0';
            else if (cmd >= 'a' && cmd <= 'f') val = 10 + cmd - 'a';
            else val = 10 + cmd - 'A';

            size_t index = start_offset + cursor_row * ROW_BYTES + cursor_col;
            if (nybble_edit == -1) {
                buffer[index] = (val << 4) | (buffer[index] & 0x0F);
                nybble_edit = 0;
            } else {
                buffer[index] = (buffer[index] & 0xF0) | val;
                nybble_edit = -1;
                // Move cursor right after completing byte
                if (cursor_col < ROW_BYTES - 1 &&
                    start_offset + cursor_row * ROW_BYTES + cursor_col + 1 < bytesRead)
                    cursor_col++;
            }
        }
    }

    show_cursor();
    clear_screen();

    // Save changes back to file before exit
    fseek(f, 0, SEEK_SET);
    fwrite(buffer, 1, bytesRead, f);
    fclose(f);
    free(buffer);

    return 0;
}