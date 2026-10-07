#ifndef RADIO_EXPLORER_DETAIL_FORMAT_H
#define RADIO_EXPLORER_DETAIL_FORMAT_H

#include "../model/observation.h"

#include <stddef.h>
#include <stdint.h>

enum { RADIO_DETAIL_DOCUMENT_TEXT_CAPACITY = 1800, RADIO_DETAIL_DOCUMENT_LINE_CAPACITY = 48 };

typedef enum {
    RADIO_DETAIL_SECTION_NONE,
    RADIO_DETAIL_SECTION_OBSERVED,
    RADIO_DETAIL_SECTION_RESOLVED,
    RADIO_DETAIL_SECTION_POSSIBLE,
    RADIO_DETAIL_SECTION_SEEN,
    RADIO_DETAIL_SECTION_RAW,
} radio_detail_section_t;

typedef struct {
    uint16_t offset;
    uint16_t length;
    radio_detail_section_t section;
    uint8_t is_heading;
} radio_detail_line_t;

typedef struct {
    char text[RADIO_DETAIL_DOCUMENT_TEXT_CAPACITY];
    radio_detail_line_t lines[RADIO_DETAIL_DOCUMENT_LINE_CAPACITY];
    size_t line_count;
} radio_detail_document_t;

/* Formats a bounded, evidence-labelled detail view. `observation` may be NULL
 * for an older history summary that is no longer in Nearby. */
size_t radio_detail_format(const radio_observation_t *observation,
                           const radio_identity_t *identity, uint8_t kind,
                           int8_t last_rssi, uint32_t observations,
                           char *dst, size_t capacity);

/* Splits the existing evidence-labelled formatter output into bounded lines
 * for structured UI presentation without changing evidence classification. */
size_t radio_detail_document_build(const radio_observation_t *observation,
                                   const radio_identity_t *identity, uint8_t kind,
                                   int8_t last_rssi, uint32_t observations,
                                   radio_detail_document_t *document);

/* Copies exactly one document line into a bounded, null-terminated buffer. */
size_t radio_detail_line_copy(const radio_detail_document_t *document,
                              const radio_detail_line_t *line,
                              char *dst, size_t capacity);

#endif
