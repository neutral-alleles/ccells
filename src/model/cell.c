/*
 * cell.c - Cell value implementation
 */
#include "cell.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

CellValue cell_empty(void) {
    return (CellValue){
        .type = CELL_EMPTY,
        .data = { .int_val = 0 },
        .style = STYLE_NONE
    };
}

CellValue cell_int(int64_t val) {
    return (CellValue){
        .type = CELL_INT,
        .data = { .int_val = val },
        .style = STYLE_NONE
    };
}

CellValue cell_float(double val) {
    return (CellValue){
        .type = CELL_FLOAT,
        .data = { .float_val = val },
        .style = STYLE_NONE
    };
}

CellValue cell_text(const char *text) {
    CellValue cell = {
        .type = CELL_TEXT,
        .style = STYLE_NONE
    };
    if (text) {
        cell.data.text_val = strdup(text);
    } else {
        cell.data.text_val = strdup("");
    }
    return cell;
}

CellValue cell_bool(bool val) {
    return (CellValue){
        .type = CELL_BOOL,
        .data = { .bool_val = val },
        .style = STYLE_NONE
    };
}

CellValue cell_error(CellError err) {
    return (CellValue){
        .type = CELL_ERROR,
        .data = { .error_val = err },
        .style = STYLE_NONE
    };
}

CellValue cell_copy(const CellValue *src) {
    if (!src) return cell_empty();
    
    CellValue copy = *src;
    if (src->type == CELL_TEXT && src->data.text_val) {
        copy.data.text_val = strdup(src->data.text_val);
    }
    return copy;
}

void cell_free(CellValue *cell) {
    if (cell && cell->type == CELL_TEXT && cell->data.text_val) {
        free(cell->data.text_val);
        cell->data.text_val = NULL;
    }
    if (cell) {
        cell->type = CELL_EMPTY;
    }
}

bool cell_is_empty(const CellValue *cell) {
    return !cell || cell->type == CELL_EMPTY;
}

const char *cell_type_str(CellType type) {
    switch (type) {
        case CELL_EMPTY: return "EMPTY";
        case CELL_INT:   return "INT";
        case CELL_FLOAT: return "FLOAT";
        case CELL_TEXT:  return "TEXT";
        case CELL_BOOL:  return "BOOL";
        case CELL_ERROR: return "ERROR";
        default:         return "UNKNOWN";
    }
}

const char *cell_error_str(CellError err) {
    switch (err) {
        case ERR_NONE:    return "";
        case ERR_DIV0:    return "#DIV0";
        case ERR_VALUE:   return "#VALUE";
        case ERR_REF:     return "#REF";
        case ERR_NAME:    return "#NAME";
        case ERR_NUM:     return "#NUM";
        case ERR_NA:      return "#N/A";
        case ERR_GENERIC: return "#ERROR";
        default:          return "#ERROR";
    }
}

CellError cell_error_parse(const char *str) {
    if (!str) return ERR_GENERIC;
    if (strcmp(str, "#DIV0") == 0 || strcmp(str, "#DIV/0") == 0) return ERR_DIV0;
    if (strcmp(str, "#VALUE") == 0) return ERR_VALUE;
    if (strcmp(str, "#REF") == 0) return ERR_REF;
    if (strcmp(str, "#NAME") == 0) return ERR_NAME;
    if (strcmp(str, "#NUM") == 0) return ERR_NUM;
    if (strcmp(str, "#N/A") == 0) return ERR_NA;
    return ERR_GENERIC;
}

int cell_format(const CellValue *cell, char *buf, int bufsize) {
    if (!cell) {
        if (buf && bufsize > 0) buf[0] = '\0';
        return 0;
    }
    
    char tmp[256];
    int len = 0;
    
    switch (cell->type) {
        case CELL_EMPTY:
            tmp[0] = '\0';
            len = 0;
            break;
        case CELL_INT:
            len = snprintf(tmp, sizeof(tmp), "%lld", (long long)cell->data.int_val);
            break;
        case CELL_FLOAT:
            len = snprintf(tmp, sizeof(tmp), "%g", cell->data.float_val);
            break;
        case CELL_TEXT:
            len = snprintf(tmp, sizeof(tmp), "%s", 
                          cell->data.text_val ? cell->data.text_val : "");
            break;
        case CELL_BOOL:
            len = snprintf(tmp, sizeof(tmp), "%s", 
                          cell->data.bool_val ? "true" : "false");
            break;
        case CELL_ERROR:
            len = snprintf(tmp, sizeof(tmp), "%s", 
                          cell_error_str(cell->data.error_val));
            break;
        default:
            tmp[0] = '\0';
            len = 0;
    }
    
    if (buf) {
        if (bufsize > 0) {
            int copy_len = (len < bufsize - 1) ? len : bufsize - 1;
            memcpy(buf, tmp, copy_len);
            buf[copy_len] = '\0';
        }
    }
    
    return len;
}

