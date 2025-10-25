/*******************************************************************************************
 * termutils.h - single header cross platform basic utilities for terminal functions
 * 
 * This file is licensed under the Unlicense license.
 * For more information, read the license at LICENSE.txt
 *******************************************************************************************/

#ifndef TERM_UTILS_H
#define TERM_UTILS_H

size_t get_terminal_rows();
void move_cursor(int x, int y);
void clear_screen();
void hide_cursor();
void show_cursor();

#ifdef TERMUTILS_IMPL
#include <stdio.h>

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>

size_t get_terminal_rows() {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!GetConsoleScreenBufferInfo(h, &csbi)) return 20; // fallback
    return csbi.srWindow.Bottom - csbi.srWindow.Top; // visible rows
}

void move_cursor(int x, int y) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD pos = { (SHORT)x, (SHORT)y }; // 0-based
    SetConsoleCursorPosition(h, pos);
}

void clear_screen() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    DWORD count;
    DWORD cellCount;
    COORD homeCoords = {0, 0};

    if (!GetConsoleScreenBufferInfo(h, &csbi)) return;
    cellCount = csbi.dwSize.X * csbi.dwSize.Y;

    FillConsoleOutputCharacter(h, ' ', cellCount, homeCoords, &count);
    FillConsoleOutputAttribute(h, csbi.wAttributes, cellCount, homeCoords, &count);
    SetConsoleCursorPosition(h, homeCoords);
}

void hide_cursor() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(h, &cursorInfo);
    cursorInfo.bVisible = 0;
    SetConsoleCursorInfo(h, &cursorInfo);
}

void show_cursor() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(h, &cursorInfo);
    cursorInfo.bVisible = 1;
    SetConsoleCursorInfo(h, &cursorInfo);
}

#else
// POSIX / ANSI escape codes
#include <unistd.h>

size_t get_terminal_rows() {
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == -1) return 20; // default fallback
    return w.ws_row - 1; // leave 1 row for status/info
}

void move_cursor(int x, int y) {
    printf("\033[%d;%dH", y + 1, x + 1); // 1-based for ANSI
}

void clear_screen() {
    printf("\033[2J\033[H"); // Clear screen + move cursor home
}

void hide_cursor() {
    printf("\033[?25l");
}

void show_cursor() {
    printf("\033[?25h");
}

#endif
#endif

#endif