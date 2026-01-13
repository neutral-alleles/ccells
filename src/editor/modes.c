/*
 * modes.c - Editor state machine implementation
 */
#define _POSIX_C_SOURCE 200809L
#include "modes.h"
#include "../io/format_ccells.h"
#include "../io/format_csv.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <ctype.h>

/* File format detection */
typedef enum {
    FORMAT_CCELLS,
    FORMAT_CSV,
    FORMAT_TSV
} FileFormat;

static FileFormat detect_format(const char *filename) {
    if (!filename) return FORMAT_CCELLS;
    
    const char *ext = strrchr(filename, '.');
    if (!ext) return FORMAT_CCELLS;
    
    if (strcasecmp(ext, ".csv") == 0) return FORMAT_CSV;
    if (strcasecmp(ext, ".tsv") == 0) return FORMAT_TSV;
    if (strcasecmp(ext, ".txt") == 0) return FORMAT_TSV;  /* Treat .txt as TSV */
    
    return FORMAT_CCELLS;
}

/* Forward declarations for mode handlers */
static bool handle_normal(Editor *ed, Key key);
static bool handle_insert(Editor *ed, Key key);
static bool handle_visual(Editor *ed, Key key);
static bool handle_command(Editor *ed, Key key);
static void execute_command(Editor *ed);

Editor *editor_new(void) {
    Editor *ed = calloc(1, sizeof(Editor));
    if (!ed) return NULL;
    
    ed->sheet = sheet_new();
    if (!ed->sheet) {
        free(ed);
        return NULL;
    }
    
    ed->mode = MODE_NORMAL;
    ed->cursor_row = 0;
    ed->cursor_col = 0;
    ed->view_row = 0;
    ed->view_col = 0;
    ed->view_rows = 20;
    ed->view_cols = 5;
    ed->dirty = false;
    ed->filename = NULL;
    ed->quit_requested = false;
    ed->force_quit = false;
    
    return ed;
}

void editor_free(Editor *editor) {
    if (!editor) return;
    
    sheet_free(editor->sheet);
    free(editor->filename);
    free(editor);
}

bool editor_load(Editor *editor, const char *filename) {
    if (!editor || !filename) return false;
    
    FileFormat fmt = detect_format(filename);
    bool success = false;
    
    switch (fmt) {
        case FORMAT_CSV:
            success = csv_load(editor->sheet, filename);
            break;
        case FORMAT_TSV:
            success = tsv_load(editor->sheet, filename);
            break;
        case FORMAT_CCELLS:
        default: {
            ParseResult result = ccells_load(editor->sheet, filename);
            success = result.success;
            if (!success) {
                editor_set_status(editor, result.error_msg);
                return false;
            }
            break;
        }
    }
    
    if (!success) {
        editor_set_status(editor, "Failed to load file");
        return false;
    }
    
    free(editor->filename);
    editor->filename = strdup(filename);
    editor->dirty = false;
    editor->cursor_row = 0;
    editor->cursor_col = 0;
    
    const char *fmt_name = (fmt == FORMAT_CSV) ? "CSV" : 
                          (fmt == FORMAT_TSV) ? "TSV" : "CCELLS";
    char msg[128];
    snprintf(msg, sizeof(msg), "\"%s\" (%s) loaded, %zu cells", 
            filename, fmt_name, sheet_cell_count(editor->sheet));
    editor_set_status(editor, msg);
    
    return true;
}

bool editor_save(Editor *editor, const char *path) {
    if (!editor) return false;
    
    const char *save_path = path ? path : editor->filename;
    if (!save_path) {
        editor_set_status(editor, "No filename specified");
        return false;
    }
    
    FileFormat fmt = detect_format(save_path);
    bool success = false;
    
    switch (fmt) {
        case FORMAT_CSV:
            success = csv_save(editor->sheet, save_path);
            break;
        case FORMAT_TSV:
            success = tsv_save(editor->sheet, save_path);
            break;
        case FORMAT_CCELLS:
        default:
            success = ccells_save(editor->sheet, save_path);
            break;
    }
    
    if (!success) {
        editor_set_status(editor, "Failed to save file");
        return false;
    }
    
    if (path && path != editor->filename) {
        free(editor->filename);
        editor->filename = strdup(path);
    }
    
    editor->dirty = false;
    
    const char *fmt_name = (fmt == FORMAT_CSV) ? "CSV" : 
                          (fmt == FORMAT_TSV) ? "TSV" : "CCELLS";
    char msg[128];
    snprintf(msg, sizeof(msg), "\"%s\" (%s) written, %zu cells", 
            save_path, fmt_name, sheet_cell_count(editor->sheet));
    editor_set_status(editor, msg);
    
    return true;
}

bool editor_handle_key(Editor *editor, Key key) {
    if (!editor || key.code == KEY_NONE) return false;
    
    /* Clear status on any action */
    if (editor->status_timeout > 0) {
        editor->status_timeout--;
        if (editor->status_timeout == 0) {
            editor->status_msg[0] = '\0';
        }
    }
    
    switch (editor->mode) {
        case MODE_NORMAL:  return handle_normal(editor, key);
        case MODE_INSERT:  return handle_insert(editor, key);
        case MODE_VISUAL:  return handle_visual(editor, key);
        case MODE_COMMAND: return handle_command(editor, key);
    }
    
    return false;
}

void editor_scroll_to_cursor(Editor *editor) {
    if (!editor) return;
    
    /* Ensure cursor is within visible area */
    if (editor->cursor_row < editor->view_row) {
        editor->view_row = editor->cursor_row;
    }
    if (editor->cursor_row >= editor->view_row + editor->view_rows) {
        editor->view_row = editor->cursor_row - editor->view_rows + 1;
    }
    
    if (editor->cursor_col < editor->view_col) {
        editor->view_col = editor->cursor_col;
    }
    if (editor->cursor_col >= editor->view_col + editor->view_cols) {
        editor->view_col = editor->cursor_col - editor->view_cols + 1;
    }
}

void editor_set_view_size(Editor *editor, int rows, int cols) {
    if (!editor) return;
    editor->view_rows = rows > 1 ? rows : 1;
    editor->view_cols = cols > 1 ? cols : 1;
    editor_scroll_to_cursor(editor);
}

void editor_set_status(Editor *editor, const char *msg) {
    if (!editor) return;
    if (msg) {
        strncpy(editor->status_msg, msg, sizeof(editor->status_msg) - 1);
        editor->status_msg[sizeof(editor->status_msg) - 1] = '\0';
    } else {
        editor->status_msg[0] = '\0';
    }
    editor->status_timeout = 0;  /* Persist until cleared by action */
}

const char *editor_mode_name(EditorMode mode) {
    switch (mode) {
        case MODE_NORMAL:  return "NORMAL";
        case MODE_INSERT:  return "INSERT";
        case MODE_VISUAL:  return "VISUAL";
        case MODE_COMMAND: return "COMMAND";
        default:           return "?";
    }
}

void editor_get_selection(const Editor *editor,
                         int *start_row, int *start_col,
                         int *end_row, int *end_col) {
    if (!editor) return;
    
    int r1 = editor->visual_row;
    int c1 = editor->visual_col;
    int r2 = editor->cursor_row;
    int c2 = editor->cursor_col;
    
    /* Normalize */
    if (start_row) *start_row = (r1 < r2) ? r1 : r2;
    if (start_col) *start_col = (c1 < c2) ? c1 : c2;
    if (end_row)   *end_row = (r1 > r2) ? r1 : r2;
    if (end_col)   *end_col = (c1 > c2) ? c1 : c2;
}

bool editor_cell_selected(const Editor *editor, int row, int col) {
    if (!editor || editor->mode != MODE_VISUAL) return false;
    
    int sr, sc, er, ec;
    editor_get_selection(editor, &sr, &sc, &er, &ec);
    
    return (row >= sr && row <= er && col >= sc && col <= ec);
}

const CellValue *editor_get_current_cell(const Editor *editor) {
    if (!editor) return NULL;
    return sheet_get(editor->sheet, editor->cursor_row, editor->cursor_col);
}

/* Movement helpers */
static void move_cursor(Editor *ed, int dr, int dc) {
    int new_row = ed->cursor_row + dr;
    int new_col = ed->cursor_col + dc;
    
    if (new_row < 0) new_row = 0;
    if (new_col < 0) new_col = 0;
    /* No upper bound - sheet can grow */
    
    ed->cursor_row = new_row;
    ed->cursor_col = new_col;
    editor_scroll_to_cursor(ed);
}

/* Enter insert mode with current cell content */
static void enter_insert_mode(Editor *ed) {
    ed->mode = MODE_INSERT;
    
    /* Load current cell content into edit buffer */
    const CellValue *cell = sheet_get(ed->sheet, ed->cursor_row, ed->cursor_col);
    if (cell && cell->type == CELL_TEXT && cell->data.text_val) {
        strncpy(ed->edit_buf, cell->data.text_val, sizeof(ed->edit_buf) - 1);
        ed->edit_buf[sizeof(ed->edit_buf) - 1] = '\0';
        ed->edit_len = strlen(ed->edit_buf);
    } else if (cell) {
        ed->edit_len = cell_format(cell, ed->edit_buf, sizeof(ed->edit_buf));
    } else {
        ed->edit_buf[0] = '\0';
        ed->edit_len = 0;
    }
    ed->edit_cursor = ed->edit_len;
}

/* Commit edit buffer to cell */
static void commit_edit(Editor *ed) {
    ed->edit_buf[ed->edit_len] = '\0';
    
    if (ed->edit_len == 0) {
        /* Empty = delete cell */
        sheet_delete(ed->sheet, ed->cursor_row, ed->cursor_col);
    } else {
        /* Try to parse as different types */
        char *endptr;
        
        /* Try integer */
        long long ival = strtoll(ed->edit_buf, &endptr, 10);
        if (*endptr == '\0' && ed->edit_buf[0] != '\0') {
            CellValue v = cell_int((int64_t)ival);
            sheet_set(ed->sheet, ed->cursor_row, ed->cursor_col, &v);
            ed->dirty = true;
            return;
        }
        
        /* Try float */
        double fval = strtod(ed->edit_buf, &endptr);
        if (*endptr == '\0' && ed->edit_buf[0] != '\0') {
            CellValue v = cell_float(fval);
            sheet_set(ed->sheet, ed->cursor_row, ed->cursor_col, &v);
            ed->dirty = true;
            return;
        }
        
        /* Try boolean */
        if (strcmp(ed->edit_buf, "true") == 0) {
            CellValue v = cell_bool(true);
            sheet_set(ed->sheet, ed->cursor_row, ed->cursor_col, &v);
            ed->dirty = true;
            return;
        }
        if (strcmp(ed->edit_buf, "false") == 0) {
            CellValue v = cell_bool(false);
            sheet_set(ed->sheet, ed->cursor_row, ed->cursor_col, &v);
            ed->dirty = true;
            return;
        }
        
        /* Default to text */
        CellValue v = cell_text(ed->edit_buf);
        sheet_set(ed->sheet, ed->cursor_row, ed->cursor_col, &v);
        cell_free(&v);
    }
    
    ed->dirty = true;
}

/* Normal mode handler */
static bool handle_normal(Editor *ed, Key key) {
    if (key.code == KEY_CHAR) {
        switch (key.ch) {
            case 'h': move_cursor(ed, 0, -1); return true;
            case 'j': move_cursor(ed, 1, 0);  return true;
            case 'k': move_cursor(ed, -1, 0); return true;
            case 'l': move_cursor(ed, 0, 1);  return true;
            
            case 'i': enter_insert_mode(ed); return true;
            
            case 'v':
                ed->mode = MODE_VISUAL;
                ed->visual_row = ed->cursor_row;
                ed->visual_col = ed->cursor_col;
                return true;
            
            case ':':
                ed->mode = MODE_COMMAND;
                ed->cmd_buf[0] = '\0';
                ed->cmd_len = 0;
                return true;
            
            case 'x':  /* Delete current cell */
                sheet_delete(ed->sheet, ed->cursor_row, ed->cursor_col);
                ed->dirty = true;
                return true;
            
            case 'G':  /* Go to end */
                ed->cursor_row = sheet_max_row(ed->sheet);
                if (ed->cursor_row > 0) ed->cursor_row--;
                editor_scroll_to_cursor(ed);
                return true;
            
            case 'g':  /* gg = go to start (simplified: just g) */
                ed->cursor_row = 0;
                ed->cursor_col = 0;
                editor_scroll_to_cursor(ed);
                return true;
            
            case '0':  /* Go to first column */
                ed->cursor_col = 0;
                editor_scroll_to_cursor(ed);
                return true;
            
            case '$':  /* Go to last column with data */
                ed->cursor_col = sheet_max_col(ed->sheet);
                if (ed->cursor_col > 0) ed->cursor_col--;
                editor_scroll_to_cursor(ed);
                return true;
        }
    }
    
    /* Arrow keys */
    switch (key.code) {
        case KEY_UP:    move_cursor(ed, -1, 0); return true;
        case KEY_DOWN:  move_cursor(ed, 1, 0);  return true;
        case KEY_LEFT:  move_cursor(ed, 0, -1); return true;
        case KEY_RIGHT: move_cursor(ed, 0, 1);  return true;
        case KEY_HOME:  ed->cursor_col = 0; editor_scroll_to_cursor(ed); return true;
        case KEY_END:   
            ed->cursor_col = sheet_max_col(ed->sheet);
            if (ed->cursor_col > 0) ed->cursor_col--;
            editor_scroll_to_cursor(ed);
            return true;
        case KEY_PAGE_UP:
            ed->cursor_row -= ed->view_rows;
            if (ed->cursor_row < 0) ed->cursor_row = 0;
            editor_scroll_to_cursor(ed);
            return true;
        case KEY_PAGE_DOWN:
            ed->cursor_row += ed->view_rows;
            editor_scroll_to_cursor(ed);
            return true;
        default:
            break;
    }
    
    /* Ctrl+S to save */
    if (key.code == KEY_CTRL && key.ch == 's') {
        editor_save(ed, NULL);
        return true;
    }
    
    return false;
}

/* Insert mode handler */
static bool handle_insert(Editor *ed, Key key) {
    if (key.code == KEY_ESCAPE) {
        commit_edit(ed);
        ed->mode = MODE_NORMAL;
        return true;
    }
    
    if (key.code == KEY_ENTER) {
        commit_edit(ed);
        ed->mode = MODE_NORMAL;
        move_cursor(ed, 1, 0);  /* Move down after enter */
        return true;
    }
    
    if (key.code == KEY_TAB) {
        commit_edit(ed);
        ed->mode = MODE_NORMAL;
        move_cursor(ed, 0, 1);  /* Move right after tab */
        return true;
    }
    
    if (key.code == KEY_BACKSPACE) {
        if (ed->edit_cursor > 0) {
            memmove(&ed->edit_buf[ed->edit_cursor - 1],
                   &ed->edit_buf[ed->edit_cursor],
                   ed->edit_len - ed->edit_cursor + 1);
            ed->edit_cursor--;
            ed->edit_len--;
        }
        return true;
    }
    
    if (key.code == KEY_DELETE) {
        if (ed->edit_cursor < ed->edit_len) {
            memmove(&ed->edit_buf[ed->edit_cursor],
                   &ed->edit_buf[ed->edit_cursor + 1],
                   ed->edit_len - ed->edit_cursor);
            ed->edit_len--;
        }
        return true;
    }
    
    if (key.code == KEY_LEFT) {
        if (ed->edit_cursor > 0) ed->edit_cursor--;
        return true;
    }
    
    if (key.code == KEY_RIGHT) {
        if (ed->edit_cursor < ed->edit_len) ed->edit_cursor++;
        return true;
    }
    
    if (key.code == KEY_HOME) {
        ed->edit_cursor = 0;
        return true;
    }
    
    if (key.code == KEY_END) {
        ed->edit_cursor = ed->edit_len;
        return true;
    }
    
    /* Regular character input */
    if (key.code == KEY_CHAR) {
        if (ed->edit_len < (int)sizeof(ed->edit_buf) - 1) {
            memmove(&ed->edit_buf[ed->edit_cursor + 1],
                   &ed->edit_buf[ed->edit_cursor],
                   ed->edit_len - ed->edit_cursor + 1);
            ed->edit_buf[ed->edit_cursor] = key.ch;
            ed->edit_cursor++;
            ed->edit_len++;
        }
        return true;
    }
    
    return false;
}

/* Visual mode handler */
static bool handle_visual(Editor *ed, Key key) {
    if (key.code == KEY_ESCAPE) {
        ed->mode = MODE_NORMAL;
        return true;
    }
    
    if (key.code == KEY_CHAR) {
        switch (key.ch) {
            case 'h': move_cursor(ed, 0, -1); return true;
            case 'j': move_cursor(ed, 1, 0);  return true;
            case 'k': move_cursor(ed, -1, 0); return true;
            case 'l': move_cursor(ed, 0, 1);  return true;
            
            case 'x':
            case 'd': {
                /* Delete selection */
                int sr, sc, er, ec;
                editor_get_selection(ed, &sr, &sc, &er, &ec);
                for (int r = sr; r <= er; r++) {
                    for (int c = sc; c <= ec; c++) {
                        sheet_delete(ed->sheet, r, c);
                    }
                }
                ed->dirty = true;
                ed->mode = MODE_NORMAL;
                return true;
            }
        }
    }
    
    /* Arrow keys in visual mode */
    switch (key.code) {
        case KEY_UP:    move_cursor(ed, -1, 0); return true;
        case KEY_DOWN:  move_cursor(ed, 1, 0);  return true;
        case KEY_LEFT:  move_cursor(ed, 0, -1); return true;
        case KEY_RIGHT: move_cursor(ed, 0, 1);  return true;
        default: break;
    }
    
    return false;
}

/* Command mode handler */
static bool handle_command(Editor *ed, Key key) {
    if (key.code == KEY_ESCAPE) {
        ed->mode = MODE_NORMAL;
        ed->cmd_buf[0] = '\0';
        ed->cmd_len = 0;
        return true;
    }
    
    if (key.code == KEY_ENTER) {
        execute_command(ed);
        ed->mode = MODE_NORMAL;
        return true;
    }
    
    if (key.code == KEY_BACKSPACE) {
        if (ed->cmd_len > 0) {
            ed->cmd_len--;
            ed->cmd_buf[ed->cmd_len] = '\0';
        } else {
            ed->mode = MODE_NORMAL;
        }
        return true;
    }
    
    if (key.code == KEY_CHAR) {
        if (ed->cmd_len < (int)sizeof(ed->cmd_buf) - 1) {
            ed->cmd_buf[ed->cmd_len++] = key.ch;
            ed->cmd_buf[ed->cmd_len] = '\0';
        }
        return true;
    }
    
    return false;
}

/* Execute : command */
static void execute_command(Editor *ed) {
    const char *cmd = ed->cmd_buf;
    
    /* Skip leading whitespace */
    while (*cmd && isspace((unsigned char)*cmd)) cmd++;
    
    /* :q - quit */
    if (strcmp(cmd, "q") == 0) {
        if (ed->dirty) {
            editor_set_status(ed, "Unsaved changes! Use :q! to force quit or :wq to save and quit");
        } else {
            ed->quit_requested = true;
        }
        return;
    }
    
    /* :q! - force quit */
    if (strcmp(cmd, "q!") == 0) {
        ed->quit_requested = true;
        ed->force_quit = true;
        return;
    }
    
    /* :wcsv <filename> - save as CSV */
    if (strncmp(cmd, "wcsv ", 5) == 0) {
        const char *filename = cmd + 5;
        while (*filename && isspace((unsigned char)*filename)) filename++;
        if (*filename) {
            if (csv_save(ed->sheet, filename)) {
                free(ed->filename);
                ed->filename = strdup(filename);
                ed->dirty = false;
                char msg[128];
                snprintf(msg, sizeof(msg), "\"%s\" (CSV) written", filename);
                editor_set_status(ed, msg);
            } else {
                editor_set_status(ed, "Failed to save CSV file");
            }
        } else {
            editor_set_status(ed, "Usage: :wcsv <filename>");
        }
        return;
    }
    
    /* :wtsv <filename> - save as TSV */
    if (strncmp(cmd, "wtsv ", 5) == 0) {
        const char *filename = cmd + 5;
        while (*filename && isspace((unsigned char)*filename)) filename++;
        if (*filename) {
            if (tsv_save(ed->sheet, filename)) {
                free(ed->filename);
                ed->filename = strdup(filename);
                ed->dirty = false;
                char msg[128];
                snprintf(msg, sizeof(msg), "\"%s\" (TSV) written", filename);
                editor_set_status(ed, msg);
            } else {
                editor_set_status(ed, "Failed to save TSV file");
            }
        } else {
            editor_set_status(ed, "Usage: :wtsv <filename>");
        }
        return;
    }
    
    /* :w - save (auto-detect format) */
    if (strcmp(cmd, "w") == 0) {
        editor_save(ed, NULL);
        return;
    }
    
    /* :w <filename> - save as (auto-detect format) */
    if (strncmp(cmd, "w ", 2) == 0) {
        const char *filename = cmd + 2;
        while (*filename && isspace((unsigned char)*filename)) filename++;
        if (*filename) {
            editor_save(ed, filename);
        } else {
            editor_set_status(ed, "No filename specified");
        }
        return;
    }
    
    /* :wq - save and quit */
    if (strcmp(cmd, "wq") == 0) {
        if (editor_save(ed, NULL)) {
            ed->quit_requested = true;
        }
        return;
    }
    
    /* :ecsv <filename> - open as CSV */
    if (strncmp(cmd, "ecsv ", 5) == 0) {
        const char *filename = cmd + 5;
        while (*filename && isspace((unsigned char)*filename)) filename++;
        if (*filename) {
            if (ed->dirty) {
                editor_set_status(ed, "Unsaved changes! Save first");
            } else if (csv_load(ed->sheet, filename)) {
                free(ed->filename);
                ed->filename = strdup(filename);
                ed->dirty = false;
                ed->cursor_row = 0;
                ed->cursor_col = 0;
                char msg[128];
                snprintf(msg, sizeof(msg), "\"%s\" (CSV) loaded", filename);
                editor_set_status(ed, msg);
            } else {
                editor_set_status(ed, "Failed to load CSV file");
            }
        } else {
            editor_set_status(ed, "Usage: :ecsv <filename>");
        }
        return;
    }
    
    /* :etsv <filename> - open as TSV */
    if (strncmp(cmd, "etsv ", 5) == 0) {
        const char *filename = cmd + 5;
        while (*filename && isspace((unsigned char)*filename)) filename++;
        if (*filename) {
            if (ed->dirty) {
                editor_set_status(ed, "Unsaved changes! Save first");
            } else if (tsv_load(ed->sheet, filename)) {
                free(ed->filename);
                ed->filename = strdup(filename);
                ed->dirty = false;
                ed->cursor_row = 0;
                ed->cursor_col = 0;
                char msg[128];
                snprintf(msg, sizeof(msg), "\"%s\" (TSV) loaded", filename);
                editor_set_status(ed, msg);
            } else {
                editor_set_status(ed, "Failed to load TSV file");
            }
        } else {
            editor_set_status(ed, "Usage: :etsv <filename>");
        }
        return;
    }
    
    /* :e <filename> - edit/open file (auto-detect) */
    if (strncmp(cmd, "e ", 2) == 0) {
        const char *filename = cmd + 2;
        while (*filename && isspace((unsigned char)*filename)) filename++;
        if (*filename) {
            if (ed->dirty) {
                editor_set_status(ed, "Unsaved changes! Save first or use :e! to discard");
            } else {
                editor_load(ed, filename);
            }
        } else {
            editor_set_status(ed, "No filename specified");
        }
        return;
    }
    
    /* :e! <filename> - force open (discard changes) */
    if (strncmp(cmd, "e! ", 3) == 0) {
        const char *filename = cmd + 3;
        while (*filename && isspace((unsigned char)*filename)) filename++;
        if (*filename) {
            editor_load(ed, filename);
        } else {
            editor_set_status(ed, "No filename specified");
        }
        return;
    }
    
    /* :new - new empty sheet */
    if (strcmp(cmd, "new") == 0) {
        if (ed->dirty) {
            editor_set_status(ed, "Unsaved changes! Save first");
        } else {
            sheet_clear(ed->sheet);
            free(ed->filename);
            ed->filename = NULL;
            ed->dirty = false;
            ed->cursor_row = 0;
            ed->cursor_col = 0;
            editor_set_status(ed, "New sheet");
        }
        return;
    }
    
    /* Unknown command */
    char msg[128];
    snprintf(msg, sizeof(msg), "Unknown command: %s", cmd);
    editor_set_status(ed, msg);
}

