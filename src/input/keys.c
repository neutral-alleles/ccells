/*
 * keys.c - Key decoding implementation
 */
#define _POSIX_C_SOURCE 200809L
#define _DARWIN_C_SOURCE  /* For SIGWINCH on macOS */
#define _GNU_SOURCE       /* For SIGWINCH on Linux */

#include "keys.h"
#include "../term/termios_raw.h"
#include <signal.h>
#include <string.h>
#include <stdio.h>

/* Flag set by SIGWINCH handler */
static volatile sig_atomic_t resize_pending = 0;

static void sigwinch_handler(int sig) {
    (void)sig;
    resize_pending = 1;
}

void key_install_resize_handler(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigwinch_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGWINCH, &sa, NULL);
}

bool key_check_resize(void) {
    return resize_pending != 0;
}

void key_clear_resize(void) {
    resize_pending = 0;
}

/* Read escape sequence and decode */
static Key decode_escape_seq(void) {
    Key key = { .code = KEY_ESCAPE, .ch = 0, .shift = false, .alt = false };
    
    /* Try to read next byte with short timeout */
    int b1 = term_read_byte(50);
    if (b1 < 0) {
        /* Just ESC key */
        return key;
    }
    
    if (b1 == '[') {
        /* CSI sequence: ESC [ ... */
        int b2 = term_read_byte(50);
        if (b2 < 0) {
            key.code = KEY_UNKNOWN;
            return key;
        }
        
        /* Arrow keys and simple sequences */
        switch (b2) {
            case 'A': key.code = KEY_UP; return key;
            case 'B': key.code = KEY_DOWN; return key;
            case 'C': key.code = KEY_RIGHT; return key;
            case 'D': key.code = KEY_LEFT; return key;
            case 'H': key.code = KEY_HOME; return key;
            case 'F': key.code = KEY_END; return key;
        }
        
        /* Extended sequences: ESC [ <num> ~ */
        if (b2 >= '0' && b2 <= '9') {
            int num = b2 - '0';
            int b3 = term_read_byte(50);
            
            /* Could be multi-digit */
            while (b3 >= '0' && b3 <= '9') {
                num = num * 10 + (b3 - '0');
                b3 = term_read_byte(50);
            }
            
            if (b3 == '~') {
                switch (num) {
                    case 1:  key.code = KEY_HOME; return key;
                    case 3:  key.code = KEY_DELETE; return key;
                    case 4:  key.code = KEY_END; return key;
                    case 5:  key.code = KEY_PAGE_UP; return key;
                    case 6:  key.code = KEY_PAGE_DOWN; return key;
                    case 7:  key.code = KEY_HOME; return key;
                    case 8:  key.code = KEY_END; return key;
                }
            }
            
            /* Handle modifiers: ESC [ 1 ; <mod> <dir> */
            if (b3 == ';') {
                int mod = term_read_byte(50);
                int dir = term_read_byte(50);
                
                if (mod == '2') key.shift = true;
                else if (mod == '3') key.alt = true;
                else if (mod == '5') { /* ctrl */ }
                
                switch (dir) {
                    case 'A': key.code = KEY_UP; return key;
                    case 'B': key.code = KEY_DOWN; return key;
                    case 'C': key.code = KEY_RIGHT; return key;
                    case 'D': key.code = KEY_LEFT; return key;
                    case 'H': key.code = KEY_HOME; return key;
                    case 'F': key.code = KEY_END; return key;
                }
            }
        }
        
        key.code = KEY_UNKNOWN;
        return key;
    }
    
    if (b1 == 'O') {
        /* SS3 sequence: ESC O ... (some terminals) */
        int b2 = term_read_byte(50);
        switch (b2) {
            case 'A': key.code = KEY_UP; return key;
            case 'B': key.code = KEY_DOWN; return key;
            case 'C': key.code = KEY_RIGHT; return key;
            case 'D': key.code = KEY_LEFT; return key;
            case 'H': key.code = KEY_HOME; return key;
            case 'F': key.code = KEY_END; return key;
        }
        key.code = KEY_UNKNOWN;
        return key;
    }
    
    /* Alt+key: ESC followed by character */
    key.code = KEY_CHAR;
    key.ch = (char)b1;
    key.alt = true;
    return key;
}

Key key_read(int timeout_ms) {
    Key key = { .code = KEY_NONE, .ch = 0, .shift = false, .alt = false };
    
    /* Check for resize first */
    if (resize_pending) {
        key.code = KEY_RESIZE;
        return key;
    }
    
    int c = term_read_byte(timeout_ms);
    if (c < 0) {
        return key;  /* KEY_NONE */
    }
    
    /* Control characters */
    if (c == 27) {  /* ESC */
        return decode_escape_seq();
    }
    
    if (c == 13 || c == 10) {  /* CR or LF */
        key.code = KEY_ENTER;
        return key;
    }
    
    if (c == 9) {  /* Tab */
        key.code = KEY_TAB;
        return key;
    }
    
    if (c == 127 || c == 8) {  /* DEL or BS */
        key.code = KEY_BACKSPACE;
        return key;
    }
    
    /* Ctrl+letter (1-26 maps to Ctrl+A through Ctrl+Z) */
    if (c >= 1 && c <= 26) {
        key.code = KEY_CTRL;
        key.ch = (char)('a' + c - 1);
        return key;
    }
    
    /* Regular character */
    if (c >= 32 && c < 127) {
        key.code = KEY_CHAR;
        key.ch = (char)c;
        return key;
    }
    
    key.code = KEY_UNKNOWN;
    return key;
}

const char *key_name(Key key) {
    static char buf[32];
    
    switch (key.code) {
        case KEY_NONE:      return "NONE";
        case KEY_ENTER:     return "ENTER";
        case KEY_TAB:       return "TAB";
        case KEY_BACKSPACE: return "BACKSPACE";
        case KEY_ESCAPE:    return "ESC";
        case KEY_DELETE:    return "DELETE";
        case KEY_UP:        return "UP";
        case KEY_DOWN:      return "DOWN";
        case KEY_LEFT:      return "LEFT";
        case KEY_RIGHT:     return "RIGHT";
        case KEY_HOME:      return "HOME";
        case KEY_END:       return "END";
        case KEY_PAGE_UP:   return "PAGEUP";
        case KEY_PAGE_DOWN: return "PAGEDOWN";
        case KEY_RESIZE:    return "RESIZE";
        case KEY_UNKNOWN:   return "UNKNOWN";
        case KEY_CHAR:
            if (key.alt) {
                snprintf(buf, sizeof(buf), "Alt+%c", key.ch);
            } else {
                snprintf(buf, sizeof(buf), "'%c'", key.ch);
            }
            return buf;
        case KEY_CTRL:
            snprintf(buf, sizeof(buf), "Ctrl+%c", key.ch);
            return buf;
        default:
            return "?";
    }
}

