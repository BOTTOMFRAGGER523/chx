/****************************************************
 * getch.h - cross platform getch implementation
 * 
 * This file is licensed under the Unlicense license.
 * For more information, read the license at LICENSE.txt
 ****************************************************/

#ifndef GETCHAR_H
#define GETCHAR_H

int getch();

#ifdef GETCH_IMPL
#if defined(_WIN32) || defined(_WIN64)
#include <conio.h>

int getch() {
    return _getch(); // Windows already does exactly what you want
}

#else
#include <termios.h>
#include <unistd.h>

int getch() {
    struct termios oldt, newt;
    int ch;

    // Get current terminal settings
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;

    // Disable canonical mode and echo
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    // Read one character
    ch = getchar();

    // Restore terminal settings
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);

    return ch;
}
#endif
#endif

#endif