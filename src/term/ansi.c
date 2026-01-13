/*
 * ansi.c - ANSI escape sequence implementation
 */
#include "ansi.h"
#include <stdio.h>

/* All output goes to stdout */

void ansi_clear_screen(void) {
    printf("\x1b[2J");
}

void ansi_clear_line(void) {
    printf("\x1b[2K");
}

void ansi_move_cursor(int row, int col) {
    printf("\x1b[%d;%dH", row, col);
}

void ansi_hide_cursor(void) {
    printf("\x1b[?25l");
}

void ansi_show_cursor(void) {
    printf("\x1b[?25h");
}

void ansi_cursor_home(void) {
    printf("\x1b[H");
}

void ansi_set_fg(AnsiColor color) {
    printf("\x1b[%dm", 30 + color);
}

void ansi_set_bg(AnsiColor color) {
    printf("\x1b[%dm", 40 + color);
}

void ansi_set_fg_bright(AnsiColor color) {
    printf("\x1b[%dm", 90 + color);
}

void ansi_set_bg_bright(AnsiColor color) {
    printf("\x1b[%dm", 100 + color);
}

void ansi_bold(void) {
    printf("\x1b[1m");
}

void ansi_dim(void) {
    printf("\x1b[2m");
}

void ansi_underline(void) {
    printf("\x1b[4m");
}

void ansi_reverse(void) {
    printf("\x1b[7m");
}

void ansi_reset(void) {
    printf("\x1b[0m");
}

void ansi_set_colors(AnsiColor fg, AnsiColor bg) {
    printf("\x1b[%d;%dm", 30 + fg, 40 + bg);
}

void ansi_flush(void) {
    fflush(stdout);
}

void ansi_enter_alt_screen(void) {
    printf("\x1b[?1049h");
    ansi_flush();
}

void ansi_exit_alt_screen(void) {
    printf("\x1b[?1049l");
    ansi_flush();
}

