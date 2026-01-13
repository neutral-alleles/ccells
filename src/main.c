/*
 * ccells - A Vim-style console spreadsheet application
 * 
 * Usage: ccells [filename]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "term/termios_raw.h"
#include "term/ansi.h"
#include "input/keys.h"
#include "editor/modes.h"
#include "editor/render.h"

/* Global editor instance (for signal handlers) */
static Editor *g_editor = NULL;

/* Cleanup on exit */
static void cleanup(void) {
    ansi_exit_alt_screen();
    ansi_show_cursor();
    ansi_reset();
    term_disable_raw();
}

static void print_usage(const char *prog) {
    fprintf(stderr, "Usage: %s [filename]\n", prog);
    fprintf(stderr, "\nVim-style spreadsheet editor\n");
    fprintf(stderr, "\nCommands:\n");
    fprintf(stderr, "  h/j/k/l    - Move cursor\n");
    fprintf(stderr, "  i          - Enter insert mode\n");
    fprintf(stderr, "  v          - Enter visual mode\n");
    fprintf(stderr, "  x          - Delete cell\n");
    fprintf(stderr, "  :w         - Save file\n");
    fprintf(stderr, "  :q         - Quit (use :q! to force)\n");
    fprintf(stderr, "  :wq        - Save and quit\n");
    fprintf(stderr, "  :e <file>  - Open file\n");
    fprintf(stderr, "  :new       - New empty sheet\n");
}

int main(int argc, char *argv[]) {
    const char *filename = NULL;
    
    /* Parse arguments */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (argv[i][0] != '-') {
            filename = argv[i];
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }
    
    /* Create editor */
    g_editor = editor_new();
    if (!g_editor) {
        fprintf(stderr, "Failed to create editor\n");
        return 1;
    }
    
    /* Load file if specified */
    if (filename) {
        /* Try to load, but don't fail if file doesn't exist */
        FILE *f = fopen(filename, "r");
        if (f) {
            fclose(f);
            if (!editor_load(g_editor, filename)) {
                /* Error message already set */
            }
        } else {
            /* New file - just set the filename */
            g_editor->filename = strdup(filename);
            editor_set_status(g_editor, "New file");
        }
    }
    
    /* Initialize terminal */
    if (!term_enable_raw()) {
        fprintf(stderr, "Failed to enable raw mode. Is this a terminal?\n");
        editor_free(g_editor);
        return 1;
    }
    
    /* Register cleanup */
    atexit(cleanup);
    
    /* Install resize handler */
    key_install_resize_handler();
    
    /* Enter alternate screen buffer */
    ansi_enter_alt_screen();
    ansi_clear_screen();
    
    /* Get initial terminal size */
    TermSize size = term_get_size();
    RenderConfig config = RENDER_CONFIG_DEFAULT;
    
    /* Calculate visible rows/cols based on terminal size */
    int header_rows = config.show_col_headers ? 1 : 0;
    int status_rows = 2;
    int data_rows = size.rows - header_rows - status_rows;
    int data_cols = (size.cols - config.row_header_width) / config.cell_width;
    
    editor_set_view_size(g_editor, data_rows, data_cols);
    
    /* Initial render */
    render_screen(g_editor, size, &config);
    
    /* Main event loop */
    while (!g_editor->quit_requested) {
        /* Check for terminal resize */
        if (key_check_resize()) {
            key_clear_resize();
            size = term_get_size();
            
            data_rows = size.rows - header_rows - status_rows;
            data_cols = (size.cols - config.row_header_width) / config.cell_width;
            editor_set_view_size(g_editor, data_rows, data_cols);
            
            ansi_clear_screen();
            render_screen(g_editor, size, &config);
            continue;
        }
        
        /* Read and handle key */
        Key key = key_read(100);  /* 100ms timeout for responsive resize handling */
        
        if (key.code == KEY_RESIZE) {
            key_clear_resize();
            size = term_get_size();
            
            data_rows = size.rows - header_rows - status_rows;
            data_cols = (size.cols - config.row_header_width) / config.cell_width;
            editor_set_view_size(g_editor, data_rows, data_cols);
            
            ansi_clear_screen();
        }
        
        if (key.code != KEY_NONE) {
            editor_handle_key(g_editor, key);
        }
        
        /* Render */
        render_screen(g_editor, size, &config);
    }
    
    /* Cleanup is handled by atexit */
    editor_free(g_editor);
    g_editor = NULL;
    
    return 0;
}

