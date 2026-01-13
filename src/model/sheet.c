/*
 * sheet.c - Sparse sheet implementation with binary search
 */
#include "sheet.h"
#include <stdlib.h>
#include <string.h>

#define INITIAL_CAPACITY 64

/* Compare two (row, col) positions */
static int pos_compare(int r1, int c1, int r2, int c2) {
    if (r1 != r2) return (r1 < r2) ? -1 : 1;
    if (c1 != c2) return (c1 < c2) ? -1 : 1;
    return 0;
}

Sheet *sheet_new(void) {
    Sheet *sheet = calloc(1, sizeof(Sheet));
    if (!sheet) return NULL;
    
    sheet->cells = malloc(sizeof(SheetCell) * INITIAL_CAPACITY);
    if (!sheet->cells) {
        free(sheet);
        return NULL;
    }
    
    sheet->count = 0;
    sheet->capacity = INITIAL_CAPACITY;
    sheet->max_row = 0;
    sheet->max_col = 0;
    
    return sheet;
}

void sheet_free(Sheet *sheet) {
    if (!sheet) return;
    
    /* Free all cell values */
    for (size_t i = 0; i < sheet->count; i++) {
        cell_free(&sheet->cells[i].value);
    }
    
    free(sheet->cells);
    free(sheet);
}

void sheet_clear(Sheet *sheet) {
    if (!sheet) return;
    
    /* Free all cell values */
    for (size_t i = 0; i < sheet->count; i++) {
        cell_free(&sheet->cells[i].value);
    }
    
    sheet->count = 0;
    sheet->max_row = 0;
    sheet->max_col = 0;
}

bool sheet_find_index(const Sheet *sheet, int row, int col, size_t *index) {
    if (!sheet || sheet->count == 0) {
        if (index) *index = 0;
        return false;
    }
    
    /* Binary search */
    size_t left = 0;
    size_t right = sheet->count;
    
    while (left < right) {
        size_t mid = left + (right - left) / 2;
        int cmp = pos_compare(sheet->cells[mid].row, sheet->cells[mid].col, row, col);
        
        if (cmp == 0) {
            if (index) *index = mid;
            return true;
        } else if (cmp < 0) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    
    if (index) *index = left;
    return false;
}

const CellValue *sheet_get(const Sheet *sheet, int row, int col) {
    size_t idx;
    if (sheet_find_index(sheet, row, col, &idx)) {
        return &sheet->cells[idx].value;
    }
    return NULL;
}

bool sheet_set(Sheet *sheet, int row, int col, const CellValue *value) {
    if (!sheet || row < 0 || col < 0) return false;
    
    /* If value is empty, delete the cell */
    if (!value || value->type == CELL_EMPTY) {
        sheet_delete(sheet, row, col);
        return true;
    }
    
    size_t idx;
    bool exists = sheet_find_index(sheet, row, col, &idx);
    
    if (exists) {
        /* Replace existing cell */
        cell_free(&sheet->cells[idx].value);
        sheet->cells[idx].value = cell_copy(value);
    } else {
        /* Insert new cell */
        if (sheet->count >= sheet->capacity) {
            size_t new_cap = sheet->capacity * 2;
            SheetCell *new_cells = realloc(sheet->cells, sizeof(SheetCell) * new_cap);
            if (!new_cells) return false;
            sheet->cells = new_cells;
            sheet->capacity = new_cap;
        }
        
        /* Shift cells to make room */
        if (idx < sheet->count) {
            memmove(&sheet->cells[idx + 1], &sheet->cells[idx], 
                   (sheet->count - idx) * sizeof(SheetCell));
        }
        
        /* Insert new cell */
        sheet->cells[idx].row = row;
        sheet->cells[idx].col = col;
        sheet->cells[idx].value = cell_copy(value);
        sheet->count++;
    }
    
    /* Update bounds */
    if (row >= sheet->max_row) sheet->max_row = row + 1;
    if (col >= sheet->max_col) sheet->max_col = col + 1;
    
    return true;
}

void sheet_delete(Sheet *sheet, int row, int col) {
    if (!sheet) return;
    
    size_t idx;
    if (!sheet_find_index(sheet, row, col, &idx)) {
        return;  /* Cell doesn't exist */
    }
    
    /* Free cell value */
    cell_free(&sheet->cells[idx].value);
    
    /* Shift cells to fill gap */
    if (idx < sheet->count - 1) {
        memmove(&sheet->cells[idx], &sheet->cells[idx + 1],
               (sheet->count - idx - 1) * sizeof(SheetCell));
    }
    
    sheet->count--;
    
    /* Note: We don't shrink max_row/max_col here, as that would require
     * scanning all cells. Could add a sheet_compact() function later. */
}

size_t sheet_cell_count(const Sheet *sheet) {
    return sheet ? sheet->count : 0;
}

void sheet_foreach(const Sheet *sheet, SheetIterFunc fn, void *user_data) {
    if (!sheet || !fn) return;
    
    for (size_t i = 0; i < sheet->count; i++) {
        if (!fn(sheet->cells[i].row, sheet->cells[i].col, 
               &sheet->cells[i].value, user_data)) {
            break;
        }
    }
}

int sheet_max_row(const Sheet *sheet) {
    return sheet ? sheet->max_row : 0;
}

int sheet_max_col(const Sheet *sheet) {
    return sheet ? sheet->max_col : 0;
}

