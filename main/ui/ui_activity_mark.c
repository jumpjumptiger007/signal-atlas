#include "ui_activity_mark.h"

#include "activity_mark_phase.h"
#include "ui_theme.h"

enum { CELL_SIZE = 4, CELL_GAP = 2 };
static lv_obj_t *s_cells[RE_UI_ACTIVITY_MARK_STEPS];
static uint8_t s_phase;

void re_ui_activity_mark_reset(void)
{
    for (size_t i = 0; i < RE_UI_ACTIVITY_MARK_STEPS; ++i) s_cells[i] = NULL;
}

void re_ui_activity_mark_create(lv_obj_t *parent)
{
    re_ui_activity_mark_reset();
    for (uint8_t i = 0; i < RE_UI_ACTIVITY_MARK_STEPS; ++i) {
        lv_obj_t *cell = lv_obj_create(parent);
        lv_obj_remove_style_all(cell);
        lv_obj_set_size(cell, CELL_SIZE, CELL_SIZE);
        lv_obj_set_pos(cell, (i % 3u) * (CELL_SIZE + CELL_GAP),
                       (i / 3u) * (CELL_SIZE + CELL_GAP));
        lv_obj_set_style_bg_color(cell, lv_color_hex(
            i == re_ui_activity_mark_cell(s_phase) ? RE_COLOR_MARK_ACTIVE : RE_COLOR_MARK_IDLE), 0);
        lv_obj_set_style_bg_opa(cell, LV_OPA_COVER, 0);
        lv_obj_clear_flag(cell, LV_OBJ_FLAG_SCROLLABLE);
        s_cells[i] = cell;
    }
}

void re_ui_activity_mark_tick(lv_timer_t *timer)
{
    (void)timer;
    const uint8_t previous = re_ui_activity_mark_cell(s_phase);
    s_phase = (uint8_t)((s_phase + 1u) % RE_UI_ACTIVITY_MARK_STEPS);
    const uint8_t next = re_ui_activity_mark_cell(s_phase);
    if (s_cells[previous] != NULL)
        lv_obj_set_style_bg_color(s_cells[previous], lv_color_hex(RE_COLOR_MARK_IDLE), 0);
    if (s_cells[next] != NULL)
        lv_obj_set_style_bg_color(s_cells[next], lv_color_hex(RE_COLOR_MARK_ACTIVE), 0);
}
