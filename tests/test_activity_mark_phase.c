#include "../main/ui/activity_mark_phase.h"

#include <assert.h>

int main(void)
{
    static const unsigned char expected[RE_UI_ACTIVITY_MARK_STEPS] = { 0, 1, 2, 5, 8, 7, 6, 3, 4 };
    for (unsigned char phase = 0; phase < RE_UI_ACTIVITY_MARK_STEPS; ++phase)
        assert(re_ui_activity_mark_cell(phase) == expected[phase]);
    assert(re_ui_activity_mark_cell(RE_UI_ACTIVITY_MARK_STEPS) == expected[0]);
    return 0;
}
