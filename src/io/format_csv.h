/*
 * format_csv.h - CSV/TSV file format parser/writer
 */
#ifndef FORMAT_CSV_H
#define FORMAT_CSV_H

#include "../model/sheet.h"
#include <stdbool.h>

/* Load sheet from CSV file */
bool csv_load(Sheet *sheet, const char *filename);

/* Save sheet to CSV file */
bool csv_save(const Sheet *sheet, const char *filename);

/* Load sheet from TSV file */
bool tsv_load(Sheet *sheet, const char *filename);

/* Save sheet to TSV file */
bool tsv_save(const Sheet *sheet, const char *filename);

#endif /* FORMAT_CSV_H */

