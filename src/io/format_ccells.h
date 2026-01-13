/*
 * format_ccells.h - CCELLS file format parser/writer
 * 
 * File format:
 *   CCELLS <version>
 *   # comments start with #
 *   <row> <col> <type> <value> [STYLE=<style>]
 * 
 * Cells are sorted by (row, col) on write.
 */
#ifndef FORMAT_CCELLS_H
#define FORMAT_CCELLS_H

#include "../model/sheet.h"
#include <stdio.h>
#include <stdbool.h>

/* Current format version */
#define CCELLS_VERSION 1

/* Parse result */
typedef struct {
    bool success;
    int error_line;       /* Line number where error occurred (1-based) */
    char error_msg[256];  /* Human-readable error message */
} ParseResult;

/* Load sheet from file.
 * Returns ParseResult with success=true on success.
 * On error, error_line and error_msg are set. */
ParseResult ccells_load(Sheet *sheet, const char *filename);

/* Load sheet from FILE stream */
ParseResult ccells_load_fp(Sheet *sheet, FILE *fp);

/* Save sheet to file.
 * Returns true on success. */
bool ccells_save(const Sheet *sheet, const char *filename);

/* Save sheet to FILE stream */
bool ccells_save_fp(const Sheet *sheet, FILE *fp);

/* Escape a string for TEXT value (adds quotes, escapes special chars).
 * Returns heap-allocated string that caller must free. */
char *ccells_escape_string(const char *str);

/* Unescape a quoted string (removes quotes, processes escapes).
 * Returns heap-allocated string that caller must free.
 * Returns NULL on parse error. */
char *ccells_unescape_string(const char *str);

#endif /* FORMAT_CCELLS_H */

