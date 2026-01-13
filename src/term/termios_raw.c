/*
 * termios_raw.c - Raw terminal mode implementation using POSIX termios
 */
#define _POSIX_C_SOURCE 200809L

#include "termios_raw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <errno.h>

/* Original terminal settings (to restore on exit) */
static struct termios orig_termios;
static bool raw_mode_active = false;
static bool atexit_registered = false;

/* Forward declarations */
static void cleanup_handler(void);
static void signal_handler(int sig);

bool term_enable_raw(void) {
    if (raw_mode_active) {
        return true;  /* Already in raw mode */
    }
    
    if (!isatty(STDIN_FILENO)) {
        return false;  /* Not a terminal */
    }
    
    /* Save original settings */
    if (tcgetattr(STDIN_FILENO, &orig_termios) == -1) {
        return false;
    }
    
    /* Register cleanup on exit (only once) */
    if (!atexit_registered) {
        atexit(cleanup_handler);
        atexit_registered = true;
    }
    
    /* Set up signal handlers for graceful cleanup */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGQUIT, &sa, NULL);
    sigaction(SIGHUP, &sa, NULL);
    
    /* Configure raw mode */
    struct termios raw = orig_termios;
    
    /* Input flags: disable break, CR->NL, parity, strip, flow control */
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    
    /* Output flags: disable post-processing */
    raw.c_oflag &= ~(OPOST);
    
    /* Control flags: set 8-bit chars */
    raw.c_cflag |= (CS8);
    
    /* Local flags: disable echo, canonical mode, signals, extended input */
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    
    /* Control chars: set minimal timeout for read */
    raw.c_cc[VMIN] = 0;   /* Return immediately with whatever is available */
    raw.c_cc[VTIME] = 1;  /* 100ms timeout */
    
    /* Apply settings */
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) {
        return false;
    }
    
    raw_mode_active = true;
    return true;
}

void term_disable_raw(void) {
    if (raw_mode_active) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
        raw_mode_active = false;
    }
}

TermSize term_get_size(void) {
    TermSize size = { .rows = 24, .cols = 80 };  /* Defaults */
    
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
        if (ws.ws_row > 0) size.rows = ws.ws_row;
        if (ws.ws_col > 0) size.cols = ws.ws_col;
    }
    
    return size;
}

int term_read_byte(int timeout_ms) {
    unsigned char c;
    
    if (timeout_ms == 0) {
        /* Non-blocking read */
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n == 1) return c;
        return -1;
    }
    
    if (timeout_ms < 0) {
        /* Blocking read */
        ssize_t n = read(STDIN_FILENO, &c, 1);
        while (n == 0) {
            n = read(STDIN_FILENO, &c, 1);
        }
        if (n == 1) return c;
        return -1;
    }
    
    /* Read with timeout using select */
    fd_set readfds;
    struct timeval tv;
    
    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);
    
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;
    
    int ret = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &tv);
    if (ret > 0 && FD_ISSET(STDIN_FILENO, &readfds)) {
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n == 1) return c;
    }
    
    return -1;
}

bool term_is_raw(void) {
    return raw_mode_active;
}

static void cleanup_handler(void) {
    term_disable_raw();
}

static void signal_handler(int sig) {
    term_disable_raw();
    /* Re-raise signal with default handler */
    signal(sig, SIG_DFL);
    raise(sig);
}

