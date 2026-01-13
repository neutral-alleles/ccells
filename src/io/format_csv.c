/*
 * format_csv.c - CSV/TSV file format implementation
 */
#define _POSIX_C_SOURCE 200809L
#include "format_csv.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>

/* Parse a single CSV field, handling quotes */
static char *parse_csv_field(const char **pp, char delimiter) {
    const char *p = *pp;
    char *result = NULL;
    
    /* Skip leading whitespace */
    while (*p == ' ' || *p == '\t') p++;
    
    if (*p == '"') {
        /* Quoted field */
        p++;  /* skip opening quote */
        size_t capacity = 64;
        size_t len = 0;
        result = malloc(capacity);
        
        while (*p) {
            if (*p == '"') {
                if (p[1] == '"') {
                    /* Escaped quote */
                    if (len + 1 >= capacity) {
                        capacity *= 2;
                        result = realloc(result, capacity);
                    }
                    result[len++] = '"';
                    p += 2;
                } else {
                    /* End of quoted field */
                    p++;
                    break;
                }
            } else {
                if (len + 1 >= capacity) {
                    capacity *= 2;
                    result = realloc(result, capacity);
                }
                result[len++] = *p++;
            }
        }
        result[len] = '\0';
        
        /* Skip to delimiter or end */
        while (*p && *p != delimiter && *p != '\n' && *p != '\r') p++;
    } else {
        /* Unquoted field */
        const char *start = p;
        while (*p && *p != delimiter && *p != '\n' && *p != '\r') p++;
        size_t len = p - start;
        
        /* Trim trailing whitespace */
        while (len > 0 && (start[len-1] == ' ' || start[len-1] == '\t')) len--;
        
        result = malloc(len + 1);
        memcpy(result, start, len);
        result[len] = '\0';
    }
    
    /* Skip delimiter */
    if (*p == delimiter) p++;
    
    *pp = p;
    return result;
}

/* Try to parse a value and determine its type */
static CellValue parse_value(const char *str) {
    if (!str || !*str) {
        return cell_empty();
    }
    
    /* Try integer */
    char *end;
    long long ival = strtoll(str, &end, 10);
    if (*end == '\0') {
        return cell_int((int64_t)ival);
    }
    
    /* Try float */
    double fval = strtod(str, &end);
    if (*end == '\0') {
        return cell_float(fval);
    }
    
    /* Try boolean */
    if (strcasecmp(str, "true") == 0 || strcasecmp(str, "yes") == 0) {
        return cell_bool(true);
    }
    if (strcasecmp(str, "false") == 0 || strcasecmp(str, "no") == 0) {
        return cell_bool(false);
    }
    
    /* Default to text */
    return cell_text(str);
}

static bool load_delimited(Sheet *sheet, const char *filename, char delimiter) {
    FILE *fp = fopen(filename, "r");
    if (!fp) return false;
    
    sheet_clear(sheet);
    
    char line[8192];
    int row = 0;
    
    while (fgets(line, sizeof(line), fp)) {
        /* Remove trailing newline */
        size_t len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
            line[--len] = '\0';
        }
        
        if (len == 0) {
            row++;
            continue;  /* Skip empty lines but count them */
        }
        
        const char *p = line;
        int col = 0;
        
        while (*p) {
            char *field = parse_csv_field(&p, delimiter);
            if (field) {
                if (*field) {  /* Only add non-empty cells */
                    CellValue val = parse_value(field);
                    sheet_set(sheet, row, col, &val);
                    cell_free(&val);
                }
                free(field);
            }
            col++;
            
            /* Skip newline at end */
            if (*p == '\n' || *p == '\r') break;
        }
        
        row++;
    }
    
    fclose(fp);
    return true;
}

/* Check if string needs quoting for CSV */
static bool needs_quoting(const char *str, char delimiter) {
    if (!str) return false;
    for (const char *p = str; *p; p++) {
        if (*p == delimiter || *p == '"' || *p == '\n' || *p == '\r') {
            return true;
        }
    }
    return false;
}

/* Write a field with proper CSV escaping */
static void write_field(FILE *fp, const char *str, char delimiter) {
    if (!str || !*str) {
        return;  /* Empty field */
    }
    
    if (needs_quoting(str, delimiter)) {
        fputc('"', fp);
        for (const char *p = str; *p; p++) {
            if (*p == '"') {
                fputs("\"\"", fp);
            } else {
                fputc(*p, fp);
            }
        }
        fputc('"', fp);
    } else {
        fputs(str, fp);
    }
}

static bool save_delimited(const Sheet *sheet, const char *filename, char delimiter) {
    FILE *fp = fopen(filename, "w");
    if (!fp) return false;
    
    int max_row = sheet_max_row(sheet);
    int max_col = sheet_max_col(sheet);
    
    for (int row = 0; row < max_row; row++) {
        for (int col = 0; col < max_col; col++) {
            if (col > 0) {
                fputc(delimiter, fp);
            }
            
            const CellValue *cell = sheet_get(sheet, row, col);
            if (cell) {
                char buf[256];
                cell_format(cell, buf, sizeof(buf));
                write_field(fp, buf, delimiter);
            }
        }
        fputc('\n', fp);
    }
    
    fclose(fp);
    return true;
}

bool csv_load(Sheet *sheet, const char *filename) {
    return load_delimited(sheet, filename, ',');
}

bool csv_save(const Sheet *sheet, const char *filename) {
    return save_delimited(sheet, filename, ',');
}

bool tsv_load(Sheet *sheet, const char *filename) {
    return load_delimited(sheet, filename, '\t');
}

bool tsv_save(const Sheet *sheet, const char *filename) {
    return save_delimited(sheet, filename, '\t');
}

