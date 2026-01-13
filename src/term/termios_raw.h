/*
 * termios_raw.h - Raw terminal mode handling
 */
#ifndef TERMIOS_RAW_H
#define TERMIOS_RAW_H

#include <stdbool.h>

/* Terminal window size */
typedef struct {
    int rows;
    int cols;
} TermSize;

/* Initialize raw mode; returns true on success.
 * Registers atexit handler and signal handlers to restore terminal. */
bool term_enable_raw(void);

/* Restore original terminal settings (safe to call multiple times) */
void term_disable_raw(void);

/* Query current terminal window size */
TermSize term_get_size(void);

/* Read a single byte from stdin with timeout.
 * Returns the byte read, or -1 on timeout/error.
 * timeout_ms: timeout in milliseconds (0 = non-blocking, -1 = blocking) */
int term_read_byte(int timeout_ms);

/* Check if raw mode is currently active */
bool term_is_raw(void);

#endif /* TERMIOS_RAW_H */

