/*
 * format_ccells.c - CCELLS file format implementation
 */
#include "format_ccells.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

/* Helper: skip whitespace, return pointer to next non-space */
static const char *skip_ws(const char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    return s;
}

/* Helper: read an integer, advance pointer */
static bool parse_int(const char **pp, int *out) {
    const char *p = *pp;
    p = skip_ws(p);
    
    if (!*p || (!isdigit((unsigned char)*p) && *p != '-')) {
        return false;
    }
    
    char *end;
    long val = strtol(p, &end, 10);
    if (end == p) return false;
    
    *out = (int)val;
    *pp = end;
    return true;
}

/* Helper: read a word (non-whitespace), advance pointer */
static bool parse_word(const char **pp, char *buf, size_t bufsize) {
    const char *p = *pp;
    p = skip_ws(p);
    
    if (!*p) return false;
    
    size_t i = 0;
    while (*p && !isspace((unsigned char)*p) && i < bufsize - 1) {
        buf[i++] = *p++;
    }
    buf[i] = '\0';
    
    if (i == 0) return false;
    
    *pp = p;
    return true;
}

char *ccells_escape_string(const char *str) {
    if (!str) return strdup("\"\"");
    
    /* Calculate required size */
    size_t len = 2;  /* quotes */
    for (const char *p = str; *p; p++) {
        switch (*p) {
            case '"':
            case '\\':
            case '\n':
            case '\t':
            case '\r':
                len += 2;
                break;
            default:
                len += 1;
        }
    }
    
    char *result = malloc(len + 1);
    if (!result) return NULL;
    
    char *d = result;
    *d++ = '"';
    
    for (const char *p = str; *p; p++) {
        switch (*p) {
            case '"':  *d++ = '\\'; *d++ = '"'; break;
            case '\\': *d++ = '\\'; *d++ = '\\'; break;
            case '\n': *d++ = '\\'; *d++ = 'n'; break;
            case '\t': *d++ = '\\'; *d++ = 't'; break;
            case '\r': *d++ = '\\'; *d++ = 'r'; break;
            default:   *d++ = *p;
        }
    }
    
    *d++ = '"';
    *d = '\0';
    
    return result;
}

char *ccells_unescape_string(const char *str) {
    if (!str) return NULL;
    
    const char *p = str;
    p = skip_ws(p);
    
    if (*p != '"') return NULL;  /* Must start with quote */
    p++;
    
    /* Calculate max size */
    size_t maxlen = strlen(p);
    char *result = malloc(maxlen + 1);
    if (!result) return NULL;
    
    char *d = result;
    
    while (*p && *p != '"') {
        if (*p == '\\' && p[1]) {
            p++;
            switch (*p) {
                case 'n':  *d++ = '\n'; break;
                case 't':  *d++ = '\t'; break;
                case 'r':  *d++ = '\r'; break;
                case '"':  *d++ = '"'; break;
                case '\\': *d++ = '\\'; break;
                default:   *d++ = *p;  /* Keep unknown escapes */
            }
            p++;
        } else {
            *d++ = *p++;
        }
    }
    
    *d = '\0';
    
    if (*p != '"') {
        free(result);
        return NULL;  /* Missing closing quote */
    }
    
    return result;
}

/* Parse a single cell line */
static bool parse_cell_line(const char *line, int *row, int *col, 
                           CellValue *value, ParseResult *result) {
    const char *p = line;
    
    /* Parse row */
    if (!parse_int(&p, row)) {
        snprintf(result->error_msg, sizeof(result->error_msg),
                "Expected row number");
        return false;
    }
    
    /* Parse col */
    if (!parse_int(&p, col)) {
        snprintf(result->error_msg, sizeof(result->error_msg),
                "Expected column number");
        return false;
    }
    
    if (*row < 0 || *col < 0) {
        snprintf(result->error_msg, sizeof(result->error_msg),
                "Row and column must be non-negative");
        return false;
    }
    
    /* Parse type */
    char type_str[32];
    if (!parse_word(&p, type_str, sizeof(type_str))) {
        snprintf(result->error_msg, sizeof(result->error_msg),
                "Expected cell type");
        return false;
    }
    
    p = skip_ws(p);
    
    /* Parse value based on type */
    if (strcmp(type_str, "EMPTY") == 0) {
        *value = cell_empty();
    }
    else if (strcmp(type_str, "INT") == 0) {
        char *end;
        long long val = strtoll(p, &end, 10);
        if (end == p) {
            snprintf(result->error_msg, sizeof(result->error_msg),
                    "Invalid integer value");
            return false;
        }
        *value = cell_int((int64_t)val);
        p = end;
    }
    else if (strcmp(type_str, "FLOAT") == 0) {
        char *end;
        double val = strtod(p, &end);
        if (end == p) {
            snprintf(result->error_msg, sizeof(result->error_msg),
                    "Invalid float value");
            return false;
        }
        *value = cell_float(val);
        p = end;
    }
    else if (strcmp(type_str, "TEXT") == 0) {
        char *text = ccells_unescape_string(p);
        if (!text) {
            snprintf(result->error_msg, sizeof(result->error_msg),
                    "Invalid quoted string");
            return false;
        }
        *value = cell_text(text);
        free(text);
    }
    else if (strcmp(type_str, "BOOL") == 0) {
        char bool_str[16];
        if (!parse_word(&p, bool_str, sizeof(bool_str))) {
            snprintf(result->error_msg, sizeof(result->error_msg),
                    "Expected boolean value");
            return false;
        }
        if (strcmp(bool_str, "true") == 0) {
            *value = cell_bool(true);
        } else if (strcmp(bool_str, "false") == 0) {
            *value = cell_bool(false);
        } else {
            snprintf(result->error_msg, sizeof(result->error_msg),
                    "Invalid boolean value: %s", bool_str);
            return false;
        }
    }
    else if (strcmp(type_str, "ERROR") == 0) {
        char err_str[32];
        if (!parse_word(&p, err_str, sizeof(err_str))) {
            snprintf(result->error_msg, sizeof(result->error_msg),
                    "Expected error code");
            return false;
        }
        CellError err = cell_error_parse(err_str);
        *value = cell_error(err);
    }
    else {
        snprintf(result->error_msg, sizeof(result->error_msg),
                "Unknown cell type: %s", type_str);
        return false;
    }
    
    /* Parse optional STYLE=... (ignore for now but accept it) */
    p = skip_ws(p);
    if (strncmp(p, "STYLE=", 6) == 0) {
        /* Skip style specification */
        char style_str[64];
        parse_word(&p, style_str, sizeof(style_str));
    }
    
    return true;
}

ParseResult ccells_load_fp(Sheet *sheet, FILE *fp) {
    ParseResult result = { .success = false, .error_line = 0, .error_msg = "" };
    
    if (!sheet || !fp) {
        snprintf(result.error_msg, sizeof(result.error_msg),
                "Invalid arguments");
        return result;
    }
    
    sheet_clear(sheet);
    
    char line[4096];
    int line_num = 0;
    bool header_found = false;
    
    while (fgets(line, sizeof(line), fp)) {
        line_num++;
        
        /* Remove trailing newline */
        size_t len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
            line[--len] = '\0';
        }
        
        /* Skip empty lines and comments */
        const char *p = skip_ws(line);
        if (*p == '\0' || *p == '#') continue;
        
        /* First non-comment line should be header */
        if (!header_found) {
            char magic[32];
            int version = 0;
            if (sscanf(line, "%31s %d", magic, &version) != 2 ||
                strcmp(magic, "CCELLS") != 0) {
                result.error_line = line_num;
                snprintf(result.error_msg, sizeof(result.error_msg),
                        "Invalid file header (expected 'CCELLS <version>')");
                return result;
            }
            if (version > CCELLS_VERSION) {
                result.error_line = line_num;
                snprintf(result.error_msg, sizeof(result.error_msg),
                        "Unsupported version %d (max supported: %d)",
                        version, CCELLS_VERSION);
                return result;
            }
            header_found = true;
            continue;
        }
        
        /* Parse cell line */
        int row, col;
        CellValue value;
        result.error_line = line_num;
        
        if (!parse_cell_line(line, &row, &col, &value, &result)) {
            return result;
        }
        
        if (!sheet_set(sheet, row, col, &value)) {
            cell_free(&value);
            snprintf(result.error_msg, sizeof(result.error_msg),
                    "Failed to add cell");
            return result;
        }
        cell_free(&value);  /* sheet_set copies the value */
    }
    
    if (!header_found) {
        snprintf(result.error_msg, sizeof(result.error_msg),
                "Missing file header");
        return result;
    }
    
    result.success = true;
    result.error_line = 0;
    result.error_msg[0] = '\0';
    return result;
}

ParseResult ccells_load(Sheet *sheet, const char *filename) {
    ParseResult result = { .success = false, .error_line = 0, .error_msg = "" };
    
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        snprintf(result.error_msg, sizeof(result.error_msg),
                "Cannot open file: %s", strerror(errno));
        return result;
    }
    
    result = ccells_load_fp(sheet, fp);
    fclose(fp);
    return result;
}

/* Write callback for sheet_foreach */
typedef struct {
    FILE *fp;
    bool success;
} WriteContext;

static bool write_cell(int row, int col, const CellValue *value, void *user_data) {
    WriteContext *ctx = user_data;
    
    if (!ctx->success) return false;
    
    /* Write row col type */
    fprintf(ctx->fp, "%d %d %s ", row, col, cell_type_str(value->type));
    
    /* Write value */
    switch (value->type) {
        case CELL_EMPTY:
            fprintf(ctx->fp, "_");
            break;
        case CELL_INT:
            fprintf(ctx->fp, "%lld", (long long)value->data.int_val);
            break;
        case CELL_FLOAT:
            fprintf(ctx->fp, "%.17g", value->data.float_val);
            break;
        case CELL_TEXT: {
            char *escaped = ccells_escape_string(value->data.text_val);
            if (escaped) {
                fprintf(ctx->fp, "%s", escaped);
                free(escaped);
            } else {
                fprintf(ctx->fp, "\"\"");
            }
            break;
        }
        case CELL_BOOL:
            fprintf(ctx->fp, "%s", value->data.bool_val ? "true" : "false");
            break;
        case CELL_ERROR:
            fprintf(ctx->fp, "%s", cell_error_str(value->data.error_val));
            break;
    }
    
    /* Write style (placeholder) */
    fprintf(ctx->fp, " STYLE=none\n");
    
    if (ferror(ctx->fp)) {
        ctx->success = false;
        return false;
    }
    
    return true;
}

bool ccells_save_fp(const Sheet *sheet, FILE *fp) {
    if (!sheet || !fp) return false;
    
    /* Write header */
    fprintf(fp, "CCELLS %d\n", CCELLS_VERSION);
    fprintf(fp, "# row col type value style\n");
    
    /* Write cells (already sorted in sheet) */
    WriteContext ctx = { .fp = fp, .success = true };
    sheet_foreach(sheet, write_cell, &ctx);
    
    return ctx.success && !ferror(fp);
}

bool ccells_save(const Sheet *sheet, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (!fp) return false;
    
    bool success = ccells_save_fp(sheet, fp);
    fclose(fp);
    return success;
}

