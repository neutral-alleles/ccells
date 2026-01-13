/*
 * keys.h - Key decoding and Vim-like command mapping
 */
#ifndef KEYS_H
#define KEYS_H

#include <stdbool.h>

/* High-level key codes */
typedef enum {
    /* Basic keys */
    KEY_NONE = 0,
    KEY_CHAR,       /* Regular character (use key.ch) */
    KEY_ENTER,
    KEY_TAB,
    KEY_BACKSPACE,
    KEY_ESCAPE,
    KEY_DELETE,
    
    /* Arrow keys */
    KEY_UP,
    KEY_DOWN,
    KEY_LEFT,
    KEY_RIGHT,
    
    /* Navigation keys */
    KEY_HOME,
    KEY_END,
    KEY_PAGE_UP,
    KEY_PAGE_DOWN,
    
    /* Control keys (ctrl+letter) */
    KEY_CTRL,       /* Ctrl+ch is in key.ch ('a'-'z') */
    
    /* Special */
    KEY_RESIZE,     /* Terminal resized (SIGWINCH) */
    KEY_UNKNOWN     /* Unknown escape sequence */
} KeyCode;

/* Decoded key event */
typedef struct {
    KeyCode code;
    char ch;        /* Character for KEY_CHAR and KEY_CTRL */
    bool shift;     /* Shift modifier (if detectable) */
    bool alt;       /* Alt/Meta modifier (if detectable) */
} Key;

/* Read and decode next key from terminal.
 * timeout_ms: -1 = blocking, 0 = non-blocking, >0 = timeout in ms
 * Returns KEY_NONE if no key available (timeout/non-blocking) */
Key key_read(int timeout_ms);

/* Check if a SIGWINCH was received (terminal resize) */
bool key_check_resize(void);

/* Clear the resize flag */
void key_clear_resize(void);

/* Install SIGWINCH handler */
void key_install_resize_handler(void);

/* Get printable name for a key (for debugging/status) */
const char *key_name(Key key);

#endif /* KEYS_H */

