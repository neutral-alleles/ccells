/*
 * modes.h - Editor state machine with Vim-like modes
 */
#ifndef MODES_H
#define MODES_H

#include "../model/sheet.h"
#include "../input/keys.h"
#include <stdbool.h>

/* Editor modes */
typedef enum {
    MODE_NORMAL,
    MODE_INSERT,
    MODE_VISUAL,
    MODE_COMMAND    /* For : command line */
} EditorMode;

/* Editor state */
typedef struct {
    /* Mode */
    EditorMode mode;
    
    /* Sheet data */
    Sheet *sheet;
    
    /* Cursor position */
    int cursor_row;
    int cursor_col;
    
    /* Visual mode anchor (selection start) */
    int visual_row;
    int visual_col;
    
    /* Viewport (top-left visible cell) */
    int view_row;
    int view_col;
    int view_rows;  /* Number of visible rows */
    int view_cols;  /* Number of visible columns */
    
    /* Command line buffer (for : commands) */
    char cmd_buf[256];
    int cmd_len;
    
    /* Insert mode: editing buffer for current cell */
    char edit_buf[1024];
    int edit_len;
    int edit_cursor;  /* Cursor position within edit buffer */
    
    /* File info */
    char *filename;
    bool dirty;       /* Has unsaved changes */
    
    /* Status message */
    char status_msg[256];
    int status_timeout;  /* Frames until status clears */
    
    /* Quit flag */
    bool quit_requested;
    bool force_quit;
} Editor;

/* Create a new editor with empty sheet */
Editor *editor_new(void);

/* Free editor and its resources */
void editor_free(Editor *editor);

/* Load file into editor */
bool editor_load(Editor *editor, const char *filename);

/* Save editor content to file (uses current filename if path is NULL) */
bool editor_save(Editor *editor, const char *path);

/* Process a key event. Returns true if editor state changed. */
bool editor_handle_key(Editor *editor, Key key);

/* Update viewport to ensure cursor is visible */
void editor_scroll_to_cursor(Editor *editor);

/* Set visible area size (called on terminal resize) */
void editor_set_view_size(Editor *editor, int rows, int cols);

/* Set status message (with optional timeout in frames, 0 = until next action) */
void editor_set_status(Editor *editor, const char *msg);

/* Get mode name for display */
const char *editor_mode_name(EditorMode mode);

/* Get selection bounds (normalized: start <= end) */
void editor_get_selection(const Editor *editor, 
                         int *start_row, int *start_col,
                         int *end_row, int *end_col);

/* Check if cell is within current selection */
bool editor_cell_selected(const Editor *editor, int row, int col);

/* Get the current cell being edited */
const CellValue *editor_get_current_cell(const Editor *editor);

#endif /* MODES_H */

