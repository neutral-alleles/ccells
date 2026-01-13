/*
 * ansi.h - ANSI escape sequence helpers for terminal rendering
 */
#ifndef ANSI_H
#define ANSI_H

#include <stdio.h>
#include <stdbool.h>

/* Screen operations */
void ansi_clear_screen(void);
void ansi_clear_line(void);
void ansi_move_cursor(int row, int col);  /* 1-based coordinates */
void ansi_hide_cursor(void);
void ansi_show_cursor(void);
void ansi_cursor_home(void);

/* Colors (basic 16-color palette) */
typedef enum {
    COLOR_BLACK = 0,
    COLOR_RED,
    COLOR_GREEN,
    COLOR_YELLOW,
    COLOR_BLUE,
    COLOR_MAGENTA,
    COLOR_CYAN,
    COLOR_WHITE,
    COLOR_DEFAULT = 9
} AnsiColor;

void ansi_set_fg(AnsiColor color);
void ansi_set_bg(AnsiColor color);
void ansi_set_fg_bright(AnsiColor color);
void ansi_set_bg_bright(AnsiColor color);

/* Text attributes */
void ansi_bold(void);
void ansi_dim(void);
void ansi_underline(void);
void ansi_reverse(void);
void ansi_reset(void);

/* Convenience: combined foreground + background */
void ansi_set_colors(AnsiColor fg, AnsiColor bg);

/* Flush output buffer */
void ansi_flush(void);

/* Enable/disable alternate screen buffer */
void ansi_enter_alt_screen(void);
void ansi_exit_alt_screen(void);

#endif /* ANSI_H */

