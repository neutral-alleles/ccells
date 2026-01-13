/*
 * cell.h - Cell value types and styling
 */
#ifndef CELL_H
#define CELL_H

#include <stdint.h>
#include <stdbool.h>

/* Cell value types */
typedef enum {
    CELL_EMPTY = 0,
    CELL_INT,
    CELL_FLOAT,
    CELL_TEXT,
    CELL_BOOL,
    CELL_ERROR
} CellType;

/* Error types for CELL_ERROR */
typedef enum {
    ERR_NONE = 0,
    ERR_DIV0,      /* #DIV0  - Division by zero */
    ERR_VALUE,     /* #VALUE - Wrong value type */
    ERR_REF,       /* #REF   - Invalid reference */
    ERR_NAME,      /* #NAME  - Unknown name */
    ERR_NUM,       /* #NUM   - Invalid number */
    ERR_NA,        /* #N/A   - Not available */
    ERR_GENERIC    /* #ERROR - Generic error */
} CellError;

/* Cell style (placeholder for v1, extensible) */
typedef struct {
    uint8_t flags;  /* Reserved for bold, italic, etc. */
    /* Future: alignment, color indices, etc. */
} CellStyle;

#define STYLE_NONE ((CellStyle){ .flags = 0 })

/* Cell value - tagged union */
typedef struct {
    CellType type;
    union {
        int64_t int_val;
        double float_val;
        char *text_val;    /* Heap-allocated, owned by the cell */
        bool bool_val;
        CellError error_val;
    } data;
    CellStyle style;
} CellValue;

/* Create cell values */
CellValue cell_empty(void);
CellValue cell_int(int64_t val);
CellValue cell_float(double val);
CellValue cell_text(const char *text);  /* Makes a copy of text */
CellValue cell_bool(bool val);
CellValue cell_error(CellError err);

/* Copy a cell value (deep copy for text) */
CellValue cell_copy(const CellValue *src);

/* Free resources held by a cell value */
void cell_free(CellValue *cell);

/* Check if cell is empty */
bool cell_is_empty(const CellValue *cell);

/* Get string representation of cell type */
const char *cell_type_str(CellType type);

/* Get string representation of error type */
const char *cell_error_str(CellError err);

/* Parse error string to enum (e.g., "#DIV0" -> ERR_DIV0) */
CellError cell_error_parse(const char *str);

/* Format cell value to string buffer.
 * Returns number of chars written (excluding null terminator).
 * If buf is NULL, returns required size. */
int cell_format(const CellValue *cell, char *buf, int bufsize);

#endif /* CELL_H */

