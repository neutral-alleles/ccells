/*
 * render.c - Simple terminal renderer
 */
#include "render.h"
#include "../term/ansi.h"
#include <stdio.h>
#include <string.h>

const RenderConfig RENDER_CONFIG_DEFAULT = {
    .cell_width = 10,
    .row_header_width = 5,
    .show_grid = true,
    .show_row_nums = true,
    .show_col_headers = true
};

void col_to_name(int col, char *buf, int bufsize) {
    snprintf(buf, bufsize, "%d", col + 1);
}

/* Truncate string to fit in width, adding ~ if truncated */
static void truncate_str(char *str, int max_width) {
    int len = strlen(str);
    if (len > max_width) {
        if (max_width > 1) {
            str[max_width - 1] = '~';
            str[max_width] = '\0';
        } else if (max_width > 0) {
            str[0] = '~';
            str[1] = '\0';
        } else {
            str[0] = '\0';
        }
    }
}

void render_screen(const Editor *editor, TermSize size, const RenderConfig *config) {
    if (!editor || !config) return;
    
    int cw = config->cell_width;
    int rw = config->row_header_width;
    int cols_visible = (size.cols - rw) / cw;
    if (cols_visible < 1) cols_visible = 5;
    
    int data_rows = size.rows - 3;  /* header + status + cmdline */
    if (data_rows < 1) data_rows = 1;
    
    /* Start at top-left */
    printf("\033[H");  /* cursor home */
    
    /* Row 1: Column numbers */
    printf("%*s", rw, "");  /* empty corner */
    for (int c = 0; c < cols_visible; c++) {
        int col = editor->view_col + c;
        if (col == editor->cursor_col) {
            printf("\033[7m");  /* reverse */
        }
        printf("%*d", cw, col + 1);
        printf("\033[0m");  /* reset */
    }
    printf("\033[K\r\n");  /* clear to EOL, newline */
    
    /* Data rows */
    for (int r = 0; r < data_rows; r++) {
        int row = editor->view_row + r;
        
        /* Row number */
        if (row == editor->cursor_row) {
            printf("\033[7m");
        }
        printf("%*d", rw, row + 1);
        printf("\033[0m");
        
        /* Render all cells normally (truncated) */
        int cursor_c_idx = -1;
        char cursor_content[256] = "";
        
        for (int c = 0; c < cols_visible; c++) {
            int col = editor->view_col + c;
            bool is_cursor = (row == editor->cursor_row && col == editor->cursor_col);
            
            const CellValue *cell = sheet_get(editor->sheet, row, col);
            char content[256] = "";
            
            if (editor->mode == MODE_INSERT && is_cursor) {
                strncpy(content, editor->edit_buf, sizeof(content) - 1);
            } else if (cell) {
                cell_format(cell, content, sizeof(content));
            }
            
            if (is_cursor) {
                cursor_c_idx = c;
                strncpy(cursor_content, content, sizeof(cursor_content) - 1);
                /* Render truncated version first */
                truncate_str(content, cw - 1);
                printf("\033[7m");
                printf("%*s", cw, content[0] ? content : ".");
                printf("\033[0m");
            } else {
                truncate_str(content, cw - 1);
                printf("%*s", cw, content[0] ? content : ".");
            }
        }
        
        /* Overwrite cursor cell with full text using absolute positioning */
        if (cursor_c_idx >= 0 && row == editor->cursor_row && cursor_content[0]) {
            int start_col = rw + cursor_c_idx * cw + 1;
            int screen_row = r + 2;
            int remaining = size.cols - start_col + 1;
            int len = strlen(cursor_content);
            
            /* Move to cursor cell, clear it, write full text */
            printf("\033[%d;%dH", screen_row, start_col);
            printf("%*s", cw, "");  /* Clear the cell area */
            printf("\033[%d;%dH", screen_row, start_col);  /* Move back */
            printf("\033[7m");
            if (len < remaining) {
                printf("%s", cursor_content);
            } else {
                printf("%.*s~", remaining - 1, cursor_content);
            }
            printf("\033[0m");
        }
        
        printf("\033[K\r\n");
    }
    
    /* Status bar */
    printf("\033[7m");  /* reverse video */
    printf(" %s | ", editor_mode_name(editor->mode));
    if (editor->filename) {
        /* Truncate filename if too long */
        char fname[30];
        strncpy(fname, editor->filename, sizeof(fname) - 1);
        fname[sizeof(fname) - 1] = '\0';
        if (strlen(editor->filename) > sizeof(fname) - 1) {
            fname[sizeof(fname) - 2] = '~';
        }
        printf("%s%s | ", fname, editor->dirty ? "[+]" : "");
    } else {
        printf("[New]%s | ", editor->dirty ? "[+]" : "");
    }
    printf("%d,%d | ", editor->cursor_row + 1, editor->cursor_col + 1);
    
    const CellValue *cell = sheet_get(editor->sheet, editor->cursor_row, editor->cursor_col);
    if (cell) {
        char val[40];
        cell_format(cell, val, sizeof(val));
        truncate_str(val, 35);
        printf("%s:%s", cell_type_str(cell->type), val);
    } else {
        printf("EMPTY");
    }
    printf("\033[K\033[0m\r\n");
    
    /* Command line */
    if (editor->mode == MODE_COMMAND) {
        printf(":%s", editor->cmd_buf);
    } else if (editor->mode == MODE_INSERT) {
        printf("-- INSERT -- %s", editor->edit_buf);
    } else if (editor->status_msg[0]) {
        printf("%s", editor->status_msg);
    }
    printf("\033[K");
    
    fflush(stdout);
}
