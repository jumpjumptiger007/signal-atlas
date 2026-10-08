#include "detail_layout.h"

#include <string.h>

static const char *const fields[] = {
    "Identity", "Protocol", "Network", "BSSID", "RSSI", "Last RSSI", "Channel",
    "Security", "Name", "Address", "Address type", "Company ID",
    "Appearance value", "Appearance name", "Advertising data owner",
    "UUID", "Major", "Minor", "Measured power", "Namespace", "Instance",
    "Battery", "Advertisements", "Uptime", "Manufacturer data",
    "Service data", "Company data", "IEEE prefix (24-bit)",
    "IEEE prefix (28-bit)", "IEEE prefix (36-bit)"
};

bool radio_detail_layout_field(const char *line, size_t length,
                               size_t *label_length, size_t *value_offset)
{
    if (line == NULL || label_length == NULL || value_offset == NULL ||
        length == 0 || line[0] == ' ' || line[0] == '\t') return false;
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i) {
        const size_t n = strlen(fields[i]);
        if (length > n && memcmp(line, fields[i], n) == 0 && line[n] == ':') {
            const size_t delimiter = n;
            size_t value = delimiter + 1;
            if (value < length && line[value] == ' ') ++value;
            *label_length = delimiter;
            *value_offset = value;
            return true;
        }
    }
    return false;
}

/* Formatter output is UTF-8; malformed sequences are passed through as bytes. */
static uint32_t next_letter(const char *text, size_t length, size_t *offset)
{
    uint32_t letter = (unsigned char)text[(*offset)++];
    unsigned remaining = letter >= 0xf0 ? 3 : letter >= 0xe0 ? 2 : letter >= 0xc0 ? 1 : 0;
    if (remaining == 0 || *offset + remaining > length) return letter;
    const uint32_t mask = remaining == 3 ? 7 : remaining == 2 ? 15 : 31;
    uint32_t decoded = letter & mask;
    const size_t start = *offset;
    for (unsigned i = 0; i < remaining; ++i) {
        const unsigned byte = (unsigned char)text[*offset];
        if ((byte & 0xc0) != 0x80) { *offset = start; return letter; }
        decoded = (decoded << 6) | (byte & 0x3f);
        ++*offset;
    }
    return decoded;
}

size_t radio_detail_layout_line_width(const char *line, size_t length,
                                      char *dst, size_t capacity,
                                      size_t value_column_chars,
                                      unsigned max_width,
                                      radio_detail_glyph_width_t glyph_width)
{
    if (dst == NULL || capacity == 0) return 0;
    if (line == NULL) { dst[0] = '\0'; return 0; }
    size_t label_length = 0, value_offset = 0;
    if (radio_detail_layout_field(line, length, &label_length, &value_offset)) {
        size_t out = 0;
        const size_t label_copy = label_length < capacity - 1 ? label_length : capacity - 1;
        memcpy(dst, line, label_copy);
        out += label_copy;
        const size_t target = value_column_chars > out ? value_column_chars : out + 1;
        while (out < target && out < capacity - 1) dst[out++] = ' ';
        unsigned width = 0;
        if (glyph_width != NULL) {
            for (size_t i = 0; i < out; ++i)
                width += glyph_width((unsigned char)dst[i], i + 1 < out ? (unsigned char)dst[i + 1] :
                                     value_offset < length ? (unsigned char)line[value_offset] : 0);
        }
        for (size_t i = value_offset; i < length;) {
            const size_t start = i;
            const uint32_t letter = next_letter(line, length, &i);
            size_t next_offset = i;
            const uint32_t next = next_offset < length ? next_letter(line, length, &next_offset) : 0;
            const unsigned advance = glyph_width != NULL ? glyph_width(letter, next) : 0;
            if (glyph_width != NULL && max_width > 0 && width + advance > max_width) {
                if (out + 3 >= capacity) break;
                memcpy(dst + out, "\n  ", 3);
                out += 3;
                width = glyph_width(' ', ' ') + glyph_width(' ', letter);
            }
            const size_t bytes = i - start;
            if (bytes >= capacity - out) break;
            memcpy(dst + out, line + start, bytes);
            out += bytes;
            width += advance;
        }
        dst[out] = '\0';
        return out;
    }
    const size_t copy = length < capacity - 1 ? length : capacity - 1;
    memcpy(dst, line, copy);
    dst[copy] = '\0';
    return copy;
}

size_t radio_detail_layout_line(const char *line, size_t length,
                                char *dst, size_t capacity,
                                size_t value_column_chars)
{
    return radio_detail_layout_line_width(line, length, dst, capacity,
                                          value_column_chars, 0, NULL);
}
