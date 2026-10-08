#ifndef SIGNAL_ATLAS_DETAIL_LAYOUT_H
#define SIGNAL_ATLAS_DETAIL_LAYOUT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Recognizes only formatter-owned key/value fields. Unknown lines (including
 * URLs, UUIDs, MAC addresses, and indented raw data) are left intact. */
bool radio_detail_layout_field(const char *line, size_t length,
                               size_t *label_length, size_t *value_offset);

/* Adds bounded spacing so recognized labels share a stable value column. */
size_t radio_detail_layout_line(const char *line, size_t length,
                                char *dst, size_t capacity,
                                size_t value_column_chars);

/* Optional pixel metrics wrap long field values with a two-space continuation
 * indent, while preserving UTF-8 character boundaries and all value bytes. */
typedef unsigned (*radio_detail_glyph_width_t)(uint32_t letter, uint32_t next);
size_t radio_detail_layout_line_width(const char *line, size_t length,
                                      char *dst, size_t capacity,
                                      size_t value_column_chars,
                                      unsigned max_width,
                                      radio_detail_glyph_width_t glyph_width);

#endif
