#ifndef RADIO_EXPLORER_ACTIVITY_MARK_PHASE_H
#define RADIO_EXPLORER_ACTIVITY_MARK_PHASE_H

#include <stdint.h>

#define RE_UI_ACTIVITY_MARK_STEPS 9u

static inline uint8_t re_ui_activity_mark_cell(uint8_t phase)
{
    static const uint8_t cells[RE_UI_ACTIVITY_MARK_STEPS] = { 0, 1, 2, 5, 8, 7, 6, 3, 4 };
    return cells[phase % RE_UI_ACTIVITY_MARK_STEPS];
}

#endif
