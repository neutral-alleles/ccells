/*
 * render.h - ANSI terminal renderer for the spreadsheet
 */
#ifndef RENDER_H
#define RENDER_H

#include "modes.h"
#include "../term/termios_raw.h"

/* Render configuration */
typedef struct {
    int cell_width;      /* Width of each cell in characters */
    int row_header_width; /* Width of row number column */
    bool show_grid;      /* Show grid lines */
    bool show_row_nums;  /* Show row numbers */
    bool show_col_headers; /* Show column letters */
} RenderConfig;

/* Default configuration */
extern const RenderConfig RENDER_CONFIG_DEFAULT;

/* Render the entire screen */
void render_screen(const Editor *editor, TermSize size, const RenderConfig *config);

/* Convert column index to column name (A, B, ..., Z, AA, AB, ...) */
void col_to_name(int col, char *buf, int bufsize);

#endif /* RENDER_H */

