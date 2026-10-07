#ifndef RADIO_EXPLORER_UI_ACTIVITY_MARK_H
#define RADIO_EXPLORER_UI_ACTIVITY_MARK_H

#include "lvgl.h"

void re_ui_activity_mark_create(lv_obj_t *parent);
void re_ui_activity_mark_reset(void);
void re_ui_activity_mark_tick(lv_timer_t *timer);

#endif
