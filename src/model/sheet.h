/*
 * sheet.h - Sparse sheet model with sorted cell storage
 */
#ifndef SHEET_H
#define SHEET_H

#include "cell.h"
#include <stddef.h>
#include <stdbool.h>

/* A cell entry with its position */
typedef struct {
    int row;
    int col;
    CellValue value;
} SheetCell;

/* Sparse sheet - cells stored in sorted order by (row, col) */
typedef struct {
    SheetCell *cells;    /* Dynamic array of cells, sorted by (row, col) */
    size_t count;        /* Number of non-empty cells */
    size_t capacity;     /* Allocated capacity */
    
    /* Logical bounds (max row/col seen + 1) */
    int max_row;
    int max_col;
} Sheet;

/* Create a new empty sheet */
Sheet *sheet_new(void);

/* Free sheet and all its cells */
void sheet_free(Sheet *sheet);

/* Clear all cells from the sheet */
void sheet_clear(Sheet *sheet);

/* Get cell at (row, col). Returns NULL if cell is empty/doesn't exist. */
const CellValue *sheet_get(const Sheet *sheet, int row, int col);

/* Set cell at (row, col). Copies the value.
 * If value is CELL_EMPTY, removes the cell.
 * Returns true on success. */
bool sheet_set(Sheet *sheet, int row, int col, const CellValue *value);

/* Delete cell at (row, col) - equivalent to setting EMPTY */
void sheet_delete(Sheet *sheet, int row, int col);

/* Get number of non-empty cells */
size_t sheet_cell_count(const Sheet *sheet);

/* Iterate over all cells in sorted order.
 * Callback receives (row, col, value, user_data).
 * Return false from callback to stop iteration. */
typedef bool (*SheetIterFunc)(int row, int col, const CellValue *value, void *user_data);
void sheet_foreach(const Sheet *sheet, SheetIterFunc fn, void *user_data);

/* Get sheet bounds (max row/col that have been used) */
int sheet_max_row(const Sheet *sheet);
int sheet_max_col(const Sheet *sheet);

/* Find index of cell at (row, col), or insertion point if not found.
 * Returns true if cell exists, false if not.
 * *index is set to the position (existing or insertion point). */
bool sheet_find_index(const Sheet *sheet, int row, int col, size_t *index);

#endif /* SHEET_H */

