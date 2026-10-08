#include "ui_app.h"

#include "ui_activity_mark.h"
#include "ui_theme.h"
#include "detail_format.h"
#include "detail_layout.h"
#include "../identify/registry.h"
#include "../model/observation.h"

#include <stdio.h>
#include <string.h>

enum { ROWS = 4, HEADER_HEIGHT = 31, STATUS_HEIGHT = 24, FOOTER_TOP = 293 };
enum { DETAIL_SECTION_COUNT = 5 };

static lv_obj_t *s_screen;
static lv_obj_t *s_status_left;
static lv_obj_t *s_status_right;
static lv_obj_t *s_footer[3];
static lv_obj_t *s_summary_found;
static lv_obj_t *s_summary_wifi;
static lv_obj_t *s_summary_ble;
static lv_obj_t *s_rows[ROWS];
static lv_obj_t *s_row_index[ROWS];
static lv_obj_t *s_row_name[ROWS];
static lv_obj_t *s_row_meta[ROWS];
static lv_obj_t *s_row_rssi[ROWS];
static lv_obj_t *s_detail;
static lv_obj_t *s_detail_name;
static lv_obj_t *s_detail_meta;
static lv_obj_t *s_detail_seen;
static lv_obj_t *s_detail_content;
static lv_obj_t *s_detail_headings[DETAIL_SECTION_COUNT];
static lv_obj_t *s_detail_bodies[DETAIL_SECTION_COUNT];
static lv_obj_t *s_detail_rules[DETAIL_SECTION_COUNT - 1];
static radio_detail_document_t s_detail_document;
/* Formatter text plus at most 40 padding bytes for each bounded document line. */
static char s_detail_line_text[4096];
static lv_obj_t *s_modal;
static lv_obj_t *s_modal_rows[5];
static lv_obj_t *s_modal_number[5];
static lv_obj_t *s_modal_primary[5];
static lv_obj_t *s_modal_secondary[5];
static lv_obj_t *s_modal_value[5];
static lv_obj_t *s_modal_about;
static re_screen_t s_built_screen = (re_screen_t)-1;
static re_modal_t s_built_modal = (re_modal_t)-1;
static int s_battery_soc = -1;

static void footer_set(const char *left, const char *center, const char *right)
{
    const char *const text[3] = { left, center, right };
    for (size_t i = 0; i < 3; ++i) {
        lv_label_set_text(s_footer[i], text[i]);
        lv_obj_set_y(s_footer[i], strchr(text[i], '\n') != NULL ? 296 : 301);
    }
}

static void update_detail_more(void);

static unsigned detail_glyph_width(uint32_t letter, uint32_t next)
{
    return lv_font_get_glyph_width(&lv_font_montserrat_10, letter, next);
}

static lv_color_t color(uint32_t rgb) { return lv_color_hex(rgb); }

static lv_obj_t *label_create(lv_obj_t *parent, const char *text, uint32_t rgb,
                              const lv_font_t *font, lv_coord_t width)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, color(rgb), 0);
    lv_obj_set_style_text_font(label, font, 0);
    if (width > 0) lv_obj_set_width(label, width);
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    return label;
}

static lv_obj_t *flat_rect(lv_obj_t *parent, lv_coord_t x, lv_coord_t y,
                           lv_coord_t width, lv_coord_t height, uint32_t rgb)
{
    lv_obj_t *object = lv_obj_create(parent);
    lv_obj_remove_style_all(object);
    lv_obj_set_size(object, width, height);
    lv_obj_set_pos(object, x, y);
    lv_obj_set_style_bg_color(object, color(rgb), 0);
    lv_obj_set_style_bg_opa(object, LV_OPA_COVER, 0);
    lv_obj_clear_flag(object, LV_OBJ_FLAG_SCROLLABLE);
    return object;
}

static void style_screen(lv_obj_t *screen)
{
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, color(RE_COLOR_BACKGROUND), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
}

static const char *mode_name(re_mode_t mode)
{
    static const char *const names[] = { "ALL", "WI-FI", "BLE" };
    return mode <= RE_MODE_BLE ? names[mode] : "ALL";
}

static const char *backend_name(const re_app_state_t *state)
{
    if (state->backend == RE_BACKEND_FAILED) return "ERROR";
    if (state->backend == RE_BACKEND_UNAVAILABLE) return "UNAVAILABLE";
    if (state->backend == RE_BACKEND_IDLE) return "PAUSED";
    if (state->backend == RE_BACKEND_STARTING) return "STARTING";
    if (state->backend == RE_BACKEND_SCANNING) return "SCANNING";
    return "STOPPED";
}

static void format_identity(const radio_identity_t *id, char *dst, size_t cap)
{
    if (id == NULL || cap == 0) return;
    (void)snprintf(dst, cap, "%02X:%02X:%02X:%02X:%02X:%02X",
                   id->address[0], id->address[1], id->address[2],
                   id->address[3], id->address[4], id->address[5]);
}

static void safe_bytes(const uint8_t *src, size_t len, char *dst, size_t cap)
{
    if (dst == NULL || cap == 0) return;
    const size_t n = len < cap - 1 ? len : cap - 1;
    for (size_t i = 0; i < n; ++i) {
        const uint8_t c = src[i];
        dst[i] = (c >= 0x20 && c <= 0x7e) ? (char)c : '?';
    }
    dst[n] = '\0';
}

static void nearby_name(const nearby_record_t *record, char *dst, size_t cap)
{
    if (record->observation.kind == RADIO_KIND_WIFI) {
        const radio_wifi_data_t *wifi = &record->observation.data.wifi;
        if (wifi->hidden || wifi->ssid_len == 0) (void)snprintf(dst, cap, "Hidden network");
        else safe_bytes(wifi->ssid, wifi->ssid_len, dst, cap);
    } else if (record->observation.data.ble.name_len != 0) {
        safe_bytes(record->observation.data.ble.name,
                   record->observation.data.ble.name_len, dst, cap);
    } else {
        (void)snprintf(dst, cap, "BLE %02X:%02X:%02X",
                       record->observation.identity.address[3],
                       record->observation.identity.address[4],
                       record->observation.identity.address[5]);
    }
}

static const nearby_record_t *selected_nearby(const re_app_state_t *state)
{
    const int index = state->nearby_selection >= 0 ? state->nearby_selection : state->nearby.selected_index;
    if (index < 0 || index >= (int)RADIO_NEARBY_CAPACITY || !state->nearby.records[index].occupied)
        return NULL;
    return &state->nearby.records[index];
}

static const radio_history_record_t *selected_history(const re_app_state_t *state)
{
    const int index = state->history_selection;
    if (index < 0 || index >= (int)RE_HISTORY_VOLATILE_CAPACITY || !state->history[index].occupied)
        return NULL;
    return &state->history[index];
}

static void create_detail_view(lv_obj_t *screen)
{
    s_detail_name = label_create(screen, "", RE_COLOR_TEXT, &lv_font_montserrat_12, 224);
    s_detail_meta = label_create(screen, "", RE_COLOR_MUTED, &lv_font_montserrat_10, 224);
    s_detail_seen = label_create(screen, "", RE_COLOR_MUTED, &lv_font_montserrat_10, 224);
    lv_obj_set_pos(s_detail_name, 8, 60);
    lv_obj_set_pos(s_detail_meta, 8, 77);
    lv_obj_set_pos(s_detail_seen, 8, 91);
    flat_rect(screen, 6, 107, 228, 1, RE_COLOR_LINE);

    s_detail_content = lv_obj_create(screen);
    lv_obj_remove_style_all(s_detail_content);
    lv_obj_set_size(s_detail_content, 228, 180);
    lv_obj_set_pos(s_detail_content, 6, 112);
    lv_obj_set_style_pad_all(s_detail_content, 0, 0);
    lv_obj_set_style_bg_opa(s_detail_content, LV_OPA_TRANSP, 0);
    lv_obj_add_flag(s_detail_content, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(s_detail_content, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(s_detail_content, LV_SCROLLBAR_MODE_OFF);
    for (size_t i = 0; i < DETAIL_SECTION_COUNT; ++i) {
        s_detail_headings[i] = label_create(s_detail_content, "", RE_COLOR_ACCENT,
                                            &lv_font_montserrat_12, 218);
        lv_obj_add_flag(s_detail_headings[i], LV_OBJ_FLAG_HIDDEN);
        s_detail_bodies[i] = label_create(s_detail_content, "", RE_COLOR_TEXT,
                                          &lv_font_montserrat_10, 218);
        lv_label_set_long_mode(s_detail_bodies[i], LV_LABEL_LONG_WRAP);
        lv_obj_add_flag(s_detail_bodies[i], LV_OBJ_FLAG_HIDDEN);
    }
    for (size_t i = 0; i < sizeof(s_detail_rules) / sizeof(s_detail_rules[0]); ++i) {
        s_detail_rules[i] = flat_rect(s_detail_content, 0, 0, 218, 1, RE_COLOR_LINE);
        lv_obj_add_flag(s_detail_rules[i], LV_OBJ_FLAG_HIDDEN);
    }
    s_detail = s_detail_content;
}

static void build_shell(re_app_state_t *state)
{
    flat_rect(s_screen, 0, HEADER_HEIGHT, 240, 1, RE_COLOR_LINE);
    flat_rect(s_screen, 0, HEADER_HEIGHT + STATUS_HEIGHT, 240, 1, RE_COLOR_LINE);
    flat_rect(s_screen, 0, FOOTER_TOP, 240, 1, RE_COLOR_LINE);
    lv_obj_t *title = label_create(s_screen, "Signal Atlas", RE_COLOR_TEXT, &lv_font_montserrat_12, 150);
    lv_obj_set_pos(title, 8, 8);

    lv_obj_t *mark = lv_obj_create(s_screen);
    lv_obj_remove_style_all(mark);
    lv_obj_set_size(mark, 18, 18);
    lv_obj_set_pos(mark, 212, 6);
    lv_obj_clear_flag(mark, LV_OBJ_FLAG_SCROLLABLE);
    re_ui_activity_mark_create(mark);

    s_status_left = label_create(s_screen, "", RE_COLOR_TEXT, &lv_font_montserrat_10, 135);
    s_status_right = label_create(s_screen, "", RE_COLOR_MUTED, &lv_font_montserrat_10, 89);
    lv_obj_set_pos(s_status_left, 7, 38);
    lv_obj_set_pos(s_status_right, 145, 38);
    lv_obj_set_style_text_align(s_status_right, LV_TEXT_ALIGN_RIGHT, 0);

    static const lv_coord_t footer_x[3] = { 6, 82, 158 };
    for (size_t i = 0; i < 3; ++i) {
        s_footer[i] = label_create(s_screen, "", RE_COLOR_MUTED,
                                   &lv_font_montserrat_10, 76);
        lv_obj_set_pos(s_footer[i], footer_x[i], 301);
        lv_obj_set_style_text_align(s_footer[i], LV_TEXT_ALIGN_CENTER, 0);
    }
    (void)state;
}

static void build_summary_cell(lv_obj_t *screen, lv_coord_t x, lv_coord_t width,
                               const char *caption, lv_coord_t value_y,
                               lv_obj_t **value_target)
{
    lv_obj_t *caption_label = label_create(screen, caption, RE_COLOR_MUTED,
                                            &lv_font_montserrat_10, width - 10);
    lv_obj_set_pos(caption_label, x + 6, 62);
    lv_obj_t *value = label_create(screen, "00", RE_COLOR_TEXT, &lv_font_montserrat_16, width - 10);
    lv_obj_set_pos(value, x + 6, value_y);
    *value_target = value;
}

static void build_table_header(lv_obj_t *screen)
{
    flat_rect(screen, 6, 105, 228, 1, RE_COLOR_LINE);
    flat_rect(screen, 6, 122, 228, 1, RE_COLOR_LINE);
    lv_obj_t *number = label_create(screen, "#", RE_COLOR_MUTED, &lv_font_montserrat_10, 20);
    lv_obj_set_pos(number, 10, 108);
    lv_obj_t *name = label_create(screen, "SIGNAL / DETAILS", RE_COLOR_MUTED,
                                  &lv_font_montserrat_10, 145);
    lv_obj_set_pos(name, 33, 108);
    lv_obj_t *rssi = label_create(screen, "RSSI", RE_COLOR_MUTED, &lv_font_montserrat_10, 42);
    lv_obj_set_pos(rssi, 185, 108);
    lv_obj_set_style_text_align(rssi, LV_TEXT_ALIGN_RIGHT, 0);
}

static void build_rows(lv_obj_t *screen)
{
    for (int i = 0; i < ROWS; ++i) {
        const lv_coord_t y = (lv_coord_t)(123 + i * 39);
        s_rows[i] = lv_obj_create(screen);
        lv_obj_remove_style_all(s_rows[i]);
        lv_obj_set_size(s_rows[i], 228, 38);
        lv_obj_set_pos(s_rows[i], 6, y);
        lv_obj_set_style_bg_opa(s_rows[i], LV_OPA_TRANSP, 0);
        lv_obj_clear_flag(s_rows[i], LV_OBJ_FLAG_SCROLLABLE);

        s_row_index[i] = label_create(s_rows[i], "", RE_COLOR_MUTED, &lv_font_montserrat_10, 20);
        s_row_name[i] = label_create(s_rows[i], "", RE_COLOR_TEXT, &lv_font_montserrat_12, 146);
        s_row_meta[i] = label_create(s_rows[i], "", RE_COLOR_MUTED, &lv_font_montserrat_10, 146);
        s_row_rssi[i] = label_create(s_rows[i], "", RE_COLOR_TEXT, &lv_font_montserrat_12, 42);
        lv_obj_set_pos(s_row_index[i], 4, 5);
        lv_obj_set_pos(s_row_name[i], 27, 2);
        lv_obj_set_pos(s_row_meta[i], 27, 20);
        lv_obj_set_pos(s_row_rssi[i], 178, 10);
        lv_obj_set_style_text_align(s_row_rssi[i], LV_TEXT_ALIGN_RIGHT, 0);
        flat_rect(s_rows[i], 0, 37, 228, 1, RE_COLOR_LINE);
    }
}

static void build_primary(re_app_state_t *state)
{
    lv_obj_t *old_screen = s_screen;
    re_ui_activity_mark_reset();
    s_modal = NULL;
    s_screen = lv_obj_create(NULL);
    style_screen(s_screen);
    /* Replace the old screen before constructing the new one. Keeping both
     * trees alive at once can exhaust LVGL's bounded 24 KiB heap on Detail. */
    lv_screen_load(s_screen);
    if (old_screen != NULL) lv_obj_delete(old_screen);
    s_status_left = s_status_right = s_detail = NULL;
    memset(s_footer, 0, sizeof(s_footer));
    s_detail_name = s_detail_meta = s_detail_seen = s_detail_content = NULL;
    s_summary_found = s_summary_wifi = s_summary_ble = NULL;
    memset(s_rows, 0, sizeof(s_rows));
    memset(s_row_index, 0, sizeof(s_row_index));
    memset(s_row_name, 0, sizeof(s_row_name));
    memset(s_row_meta, 0, sizeof(s_row_meta));
    memset(s_row_rssi, 0, sizeof(s_row_rssi));
    memset(s_modal_rows, 0, sizeof(s_modal_rows));
    memset(s_modal_number, 0, sizeof(s_modal_number));
    memset(s_modal_primary, 0, sizeof(s_modal_primary));
    memset(s_modal_secondary, 0, sizeof(s_modal_secondary));
    memset(s_modal_value, 0, sizeof(s_modal_value));
    s_modal_about = NULL;
    build_shell(state);

    if (state->screen == RE_SCREEN_NEARBY) {
        lv_obj_t *summary = flat_rect(s_screen, 6, 60, 228, 41, RE_COLOR_PANEL);
        lv_obj_set_style_border_width(summary, 1, 0);
        lv_obj_set_style_border_color(summary, color(RE_COLOR_LINE), 0);
        build_summary_cell(s_screen, 6, 76, "FOUND", 75, &s_summary_found);
        build_summary_cell(s_screen, 82, 76, "WI-FI", 75, &s_summary_wifi);
        build_summary_cell(s_screen, 158, 76, "BLE", 75, &s_summary_ble);
        flat_rect(s_screen, 82, 65, 1, 31, RE_COLOR_LINE);
        flat_rect(s_screen, 158, 65, 1, 31, RE_COLOR_LINE);
        build_table_header(s_screen);
        build_rows(s_screen);
    } else if (state->screen == RE_SCREEN_HISTORY) {
        lv_obj_t *summary = flat_rect(s_screen, 6, 60, 228, 43, RE_COLOR_PANEL);
        lv_obj_set_style_border_width(summary, 1, 0);
        lv_obj_set_style_border_color(summary, color(RE_COLOR_LINE), 0);
        build_summary_cell(s_screen, 6, 76, "TOTAL", 75, &s_summary_found);
        build_summary_cell(s_screen, 82, 76, "WI-FI", 75, &s_summary_wifi);
        build_summary_cell(s_screen, 158, 76, "BLE", 75, &s_summary_ble);
        flat_rect(s_screen, 82, 65, 1, 31, RE_COLOR_LINE);
        flat_rect(s_screen, 158, 65, 1, 31, RE_COLOR_LINE);
        build_table_header(s_screen);
        build_rows(s_screen);
    } else {
        memset(s_detail_headings, 0, sizeof(s_detail_headings));
        memset(s_detail_bodies, 0, sizeof(s_detail_bodies));
        memset(s_detail_rules, 0, sizeof(s_detail_rules));
        create_detail_view(s_screen);
    }
    s_built_screen = state->screen;
    s_built_modal = (re_modal_t)-1;
}

static void set_row_selected(size_t row, bool selected)
{
    const uint32_t fg = selected ? RE_COLOR_SELECTED_FG : RE_COLOR_TEXT;
    lv_obj_set_style_bg_color(s_rows[row], color(RE_COLOR_SELECTED), 0);
    lv_obj_set_style_bg_opa(s_rows[row], selected ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(s_row_index[row], color(selected ? RE_COLOR_SELECTED_FG : RE_COLOR_MUTED), 0);
    lv_obj_set_style_text_color(s_row_name[row], color(fg), 0);
    lv_obj_set_style_text_color(s_row_meta[row], color(selected ? 0x193A1D : RE_COLOR_MUTED), 0);
    lv_obj_set_style_text_color(s_row_rssi[row], color(fg), 0);
}

static void hide_row(size_t row)
{
    lv_obj_add_flag(s_rows[row], LV_OBJ_FLAG_HIDDEN);
}

static void refresh_nearby(re_app_state_t *state)
{
    int indices[ROWS];
    const size_t visible = re_app_state_nearby_window(state, ROWS, indices);
    unsigned wifi_count = 0, ble_count = 0;
    for (size_t rank = 0; rank < re_app_state_nearby_visible_count(state); ++rank) {
        const int index = re_app_state_nearby_visible_at(state, rank);
        if (index < 0) continue;
        if (state->nearby.records[index].observation.kind == RADIO_KIND_WIFI) ++wifi_count;
        else ++ble_count;
    }
    char count[8], wifi[8], ble[8];
    (void)snprintf(count, sizeof(count), "%02u", (unsigned)re_app_state_nearby_visible_count(state));
    (void)snprintf(wifi, sizeof(wifi), "%02u", wifi_count);
    (void)snprintf(ble, sizeof(ble), "%02u", ble_count);
    lv_label_set_text(s_summary_found, count);
    lv_label_set_text(s_summary_wifi, wifi);
    lv_label_set_text(s_summary_ble, ble);

    for (size_t row = 0; row < visible; ++row) {
        const int index = indices[row];
        const nearby_record_t *record = &state->nearby.records[index];
        char name[40], meta[24], rssi[12];
        nearby_name(record, name, sizeof(name));
        (void)snprintf(meta, sizeof(meta), "%s · %s",
                       record->observation.kind == RADIO_KIND_WIFI ? "WI-FI" : "BLE",
                       re_app_state_is_new(state, &record->observation.identity) ? "NEW" : "SEEN");
        (void)snprintf(rssi, sizeof(rssi), "%d", record->observation.rssi);
        const size_t rank = re_app_state_nearby_visible_rank(state, index);
        (void)snprintf(count, sizeof(count), "%02u", (unsigned)(rank + 1));
        lv_label_set_text(s_row_index[row], count);
        lv_label_set_text(s_row_name[row], name);
        lv_label_set_text(s_row_meta[row], meta);
        lv_label_set_text(s_row_rssi[row], rssi);
        set_row_selected(row, index == state->nearby_selection);
        lv_obj_remove_flag(s_rows[row], LV_OBJ_FLAG_HIDDEN);
    }
    for (size_t row = visible; row < ROWS; ++row) hide_row(row);
    if (visible == 0) {
        const char *empty = state->backend == RE_BACKEND_FAILED ? "SCANNER ERROR · HOLD MENU" :
            state->backend == RE_BACKEND_UNAVAILABLE ? "SCANNER UNAVAILABLE" : "NO OBSERVATIONS YET";
        lv_label_set_text(s_row_index[0], "");
        lv_label_set_text(s_row_name[0], empty);
        lv_label_set_text(s_row_meta[0], "");
        lv_label_set_text(s_row_rssi[0], "");
        set_row_selected(0, false);
        lv_obj_remove_flag(s_rows[0], LV_OBJ_FLAG_HIDDEN);
    }
}

static void refresh_history(re_app_state_t *state)
{
    unsigned wifi_count = 0, ble_count = 0;
    for (size_t i = 0; i < RE_HISTORY_VOLATILE_CAPACITY; ++i) {
        if (!state->history[i].occupied) continue;
        if (state->history[i].identity.kind == RADIO_KIND_WIFI) ++wifi_count;
        else ++ble_count;
    }
    char total[8], wifi[8], ble[8];
    (void)snprintf(total, sizeof(total), "%02u", (unsigned)state->history_count);
    (void)snprintf(wifi, sizeof(wifi), "%02u", wifi_count);
    (void)snprintf(ble, sizeof(ble), "%02u", ble_count);
    lv_label_set_text(s_summary_found, total);
    lv_label_set_text(s_summary_wifi, wifi);
    lv_label_set_text(s_summary_ble, ble);

    int indices[ROWS];
    const size_t visible = re_app_state_history_window(state, ROWS, indices);
    for (size_t row = 0; row < visible; ++row) {
        const int index = indices[row];
        const radio_history_record_t *history = &state->history[index];
        char address[20], meta[28], rssi[12], number[8];
        format_identity(&history->identity, address, sizeof(address));
        (void)snprintf(meta, sizeof(meta), "%s · SEEN %lu",
                       history->identity.kind == RADIO_KIND_WIFI ? "WI-FI" : "BLE",
                       (unsigned long)history->observations);
        (void)snprintf(rssi, sizeof(rssi), "%d", history->last_rssi);
        const size_t rank = re_app_state_history_rank(state, index);
        (void)snprintf(number, sizeof(number), "%02u", (unsigned)(rank + 1));
        lv_label_set_text(s_row_index[row], number);
        lv_label_set_text(s_row_name[row], address);
        lv_label_set_text(s_row_meta[row], meta);
        lv_label_set_text(s_row_rssi[row], rssi);
        set_row_selected(row, index == state->history_selection);
        lv_obj_remove_flag(s_rows[row], LV_OBJ_FLAG_HIDDEN);
    }
    for (size_t row = visible; row < ROWS; ++row) hide_row(row);
    if (visible == 0) {
        lv_label_set_text(s_row_index[0], "");
        lv_label_set_text(s_row_name[0], "NO LOCAL HISTORY");
        lv_label_set_text(s_row_meta[0], "");
        lv_label_set_text(s_row_rssi[0], "");
        set_row_selected(0, false);
        lv_obj_remove_flag(s_rows[0], LV_OBJ_FLAG_HIDDEN);
    }
}

static void modal_item_text(re_app_state_t *state, int row,
                            const char **primary, const char **secondary,
                            char *value, size_t value_cap)
{
    static const char *const quick[] = { "FILTER", "HISTORY", "PAUSE / RESUME", "CLEAR HISTORY", "ABOUT" };
    static const char *const quick_sub[] = { "Choose observed signal types", "Open local sighting summaries",
        "Pause or resume radio work", "Remove saved summaries", "Build and registry information" };
    static const char *const mode_sub[] = { "Wi-Fi and BLE observations", "Wi-Fi access points", "BLE advertisements" };
    static const char *const confirm[] = { "CLEAR HISTORY", "CANCEL" };
    if (state->modal == RE_MODAL_QUICK_MENU) {
        *primary = quick[row];
        *secondary = quick_sub[row];
        switch (row) {
        case 0: (void)snprintf(value, value_cap, "%s", mode_name(state->mode)); break;
        case 1: (void)snprintf(value, value_cap, "%02u", (unsigned)state->history_count); break;
        case 2: (void)snprintf(value, value_cap, "%s", state->scan_paused ? "RESUME" : "PAUSE"); break;
        case 3: (void)snprintf(value, value_cap, "OK?"); break;
        default: (void)snprintf(value, value_cap, "v0.1"); break;
        }
    } else if (state->modal == RE_MODAL_FILTER) {
        *primary = mode_name((re_mode_t)row);
        *secondary = mode_sub[row];
        (void)snprintf(value, value_cap, "%s", state->mode == (re_mode_t)row ? "ACTIVE" : "");
    } else {
        *primary = confirm[row];
        *secondary = row == 0 ? "Delete local history summaries" : "Keep saved records";
        value[0] = '\0';
    }
}

static const char *modal_title(re_modal_t modal)
{
    switch (modal) {
    case RE_MODAL_QUICK_MENU: return "QUICK MENU";
    case RE_MODAL_FILTER: return "FILTER";
    case RE_MODAL_CLEAR_HISTORY: return "CLEAR HISTORY?";
    case RE_MODAL_ABOUT: return "ABOUT";
    default: return "";
    }
}

static void create_modal(re_app_state_t *state)
{
    if (s_modal != NULL) lv_obj_delete(s_modal);
    s_modal = NULL;
    memset(s_modal_rows, 0, sizeof(s_modal_rows));
    memset(s_modal_number, 0, sizeof(s_modal_number));
    memset(s_modal_primary, 0, sizeof(s_modal_primary));
    memset(s_modal_secondary, 0, sizeof(s_modal_secondary));
    memset(s_modal_value, 0, sizeof(s_modal_value));
    s_modal_about = NULL;
    s_built_modal = state->modal;
    if (state->modal == RE_MODAL_NONE) return;

    s_modal = lv_obj_create(s_screen);
    lv_obj_remove_style_all(s_modal);
    lv_obj_set_size(s_modal, 228, 232);
    lv_obj_set_pos(s_modal, 6, 59);
    lv_obj_set_style_bg_color(s_modal, color(RE_COLOR_PANEL), 0);
    lv_obj_set_style_bg_opa(s_modal, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_modal, 1, 0);
    lv_obj_set_style_border_color(s_modal, color(RE_COLOR_ACCENT), 0);
    lv_obj_clear_flag(s_modal, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *title = label_create(s_modal, modal_title(state->modal), RE_COLOR_ACCENT,
                                   &lv_font_montserrat_12, 200);
    lv_obj_set_pos(title, 9, 8);
    flat_rect(s_modal, 5, 29, 216, 1, RE_COLOR_LINE);

    if (state->modal == RE_MODAL_ABOUT) {
        char about[128];
        (void)snprintf(about, sizeof(about), "Signal Atlas v0.1\nOffline · read-only\nRegistry %s",
                       radio_registry_build_id());
        s_modal_about = label_create(s_modal, about, RE_COLOR_TEXT, &lv_font_montserrat_12, 204);
        lv_obj_set_pos(s_modal_about, 10, 44);
        return;
    }
    const int count = state->modal == RE_MODAL_QUICK_MENU ? 5 :
                      state->modal == RE_MODAL_FILTER ? 3 : 2;
    for (int i = 0; i < count; ++i) {
        const lv_coord_t y = (lv_coord_t)(33 + i * 39);
        s_modal_rows[i] = lv_obj_create(s_modal);
        lv_obj_remove_style_all(s_modal_rows[i]);
        lv_obj_set_size(s_modal_rows[i], 216, 36);
        lv_obj_set_pos(s_modal_rows[i], 5, y);
        lv_obj_set_style_bg_opa(s_modal_rows[i], LV_OPA_TRANSP, 0);
        lv_obj_clear_flag(s_modal_rows[i], LV_OBJ_FLAG_SCROLLABLE);
        if (state->modal == RE_MODAL_QUICK_MENU) {
            char number[4];
            (void)snprintf(number, sizeof(number), "%02d", i + 1);
            s_modal_number[i] = label_create(s_modal_rows[i], number, RE_COLOR_MUTED,
                                             &lv_font_montserrat_10, 20);
            lv_obj_set_pos(s_modal_number[i], 3, 9);
        }
        const lv_coord_t primary_x = state->modal == RE_MODAL_QUICK_MENU ? 28 : 7;
        const lv_coord_t primary_width = state->modal == RE_MODAL_QUICK_MENU ? 125 : 145;
        s_modal_primary[i] = label_create(s_modal_rows[i], "", RE_COLOR_TEXT,
                                          &lv_font_montserrat_12, primary_width);
        s_modal_secondary[i] = label_create(s_modal_rows[i], "", RE_COLOR_MUTED,
                                            &lv_font_montserrat_10, primary_width);
        s_modal_value[i] = label_create(s_modal_rows[i], "", RE_COLOR_MUTED,
                                        &lv_font_montserrat_10, 48);
        lv_obj_set_pos(s_modal_primary[i], primary_x, 2);
        lv_obj_set_pos(s_modal_secondary[i], primary_x, 19);
        lv_obj_set_pos(s_modal_value[i], 160, 10);
        lv_obj_set_style_text_align(s_modal_value[i], LV_TEXT_ALIGN_RIGHT, 0);
        if (i + 1 < count) flat_rect(s_modal_rows[i], 0, 35, 216, 1, RE_COLOR_LINE);
    }
}

static void refresh_modal(re_app_state_t *state)
{
    if (state->modal != s_built_modal) create_modal(state);
    if (state->modal == RE_MODAL_NONE || state->modal == RE_MODAL_ABOUT) return;
    const int count = state->modal == RE_MODAL_QUICK_MENU ? 5 :
                      state->modal == RE_MODAL_FILTER ? 3 : 2;
    for (int i = 0; i < count; ++i) {
        const char *primary, *secondary;
        char value[16];
        modal_item_text(state, i, &primary, &secondary, value, sizeof(value));
        lv_label_set_text(s_modal_primary[i], primary);
        lv_label_set_text(s_modal_secondary[i], secondary);
        lv_label_set_text(s_modal_value[i], value);
        const bool selected = i == state->modal_selection;
        lv_obj_set_style_bg_color(s_modal_rows[i], color(RE_COLOR_SELECTED), 0);
        lv_obj_set_style_bg_opa(s_modal_rows[i], selected ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
        lv_obj_set_style_text_color(s_modal_primary[i],
                                    color(selected ? RE_COLOR_SELECTED_FG : RE_COLOR_TEXT), 0);
        lv_obj_set_style_text_color(s_modal_secondary[i],
                                    color(selected ? 0x193A1D : RE_COLOR_MUTED), 0);
        lv_obj_set_style_text_color(s_modal_value[i],
                                    color(selected ? RE_COLOR_SELECTED_FG : RE_COLOR_MUTED), 0);
        if (s_modal_number[i] != NULL)
            lv_obj_set_style_text_color(s_modal_number[i],
                                        color(selected ? RE_COLOR_SELECTED_FG : RE_COLOR_MUTED), 0);
    }
}

static void update_status(re_app_state_t *state)
{
    char left[48], right[48];
    if (state->modal != RE_MODAL_NONE) {
        (void)snprintf(left, sizeof(left), "%s", state->modal == RE_MODAL_QUICK_MENU ? "QUICK MENU" :
            state->modal == RE_MODAL_FILTER ? "FILTER SIGNALS" :
            state->modal == RE_MODAL_CLEAR_HISTORY ? "CONFIRM CLEAR" : "DEVICE INFORMATION");
        (void)snprintf(right, sizeof(right), "%s", backend_name(state));
    } else if (state->screen == RE_SCREEN_NEARBY) {
        (void)snprintf(left, sizeof(left), "NEARBY · %02u SIGNALS",
                       (unsigned)re_app_state_nearby_visible_count(state));
        (void)snprintf(right, sizeof(right), "%s · %s", mode_name(state->mode), backend_name(state));
        if (state->overflow_seen) (void)snprintf(left, sizeof(left), "NEARBY · CAPACITY FULL");
    } else if (state->screen == RE_SCREEN_HISTORY) {
        (void)snprintf(left, sizeof(left), "HISTORY · %02u RECORDS", (unsigned)state->history_count);
        (void)snprintf(right, sizeof(right), "LOCAL");
    } else {
        const radio_history_record_t *history = state->detail_source == RE_DETAIL_HISTORY ? selected_history(state) : NULL;
        const nearby_record_t *record = state->detail_source == RE_DETAIL_NEARBY ? selected_nearby(state) : NULL;
        (void)snprintf(left, sizeof(left), "INSPECT · %s", state->detail_source == RE_DETAIL_HISTORY ? "HISTORY" : "NEARBY");
        if (history != NULL) (void)snprintf(right, sizeof(right), "RSSI %d DBM", history->last_rssi);
        else if (record != NULL) (void)snprintf(right, sizeof(right), "RSSI %d DBM", record->observation.rssi);
        else (void)snprintf(right, sizeof(right), "DETAIL");
    }
    if (s_battery_soc >= 0 && s_battery_soc <= 100 && state->screen == RE_SCREEN_NEARBY) {
        const size_t used = strlen(right);
        if (used < sizeof(right))
            (void)snprintf(right + used, sizeof(right) - used, " · %d%%", s_battery_soc);
    }
    lv_label_set_text(s_status_left, left);
    lv_label_set_text(s_status_right, right);
}

static void update_footer(re_app_state_t *state)
{
    if (state->modal == RE_MODAL_QUICK_MENU)
        footer_set("UP/DOWN\nMOVE", "OK\nSELECT", "HOLD\nCLOSE");
    else if (state->modal == RE_MODAL_FILTER)
        footer_set("UP/DOWN\nMOVE", "OK\nAPPLY", "HOLD\nBACK");
    else if (state->modal == RE_MODAL_CLEAR_HISTORY)
        footer_set("UP/DOWN\nMOVE", "OK\nCONFIRM", "HOLD\nBACK");
    else if (state->modal == RE_MODAL_ABOUT)
        footer_set("", "", "HOLD\nCLOSE");
    else if (state->screen == RE_SCREEN_NEARBY)
        footer_set("UP/DOWN\nMOVE", "OK\nOPEN", "HOLD\nMENU");
    else if (state->screen == RE_SCREEN_HISTORY)
        footer_set("UP/DOWN\nMOVE", "OK\nOPEN", "HOLD\nBACK");
    else
        footer_set("UP/DOWN\nSCROLL", "", "HOLD\nBACK");
    update_detail_more();
}

static void update_detail_more(void)
{
    if (s_detail_content == NULL || s_footer[1] == NULL ||
        s_built_screen != RE_SCREEN_DETAIL || s_built_modal != RE_MODAL_NONE) return;
    const bool more = s_built_screen == RE_SCREEN_DETAIL &&
                      s_built_modal == RE_MODAL_NONE &&
                      lv_obj_get_scroll_bottom(s_detail_content) > 0;
    if (more) lv_label_set_text(s_footer[1], "MORE");
    else lv_label_set_text(s_footer[1], "");
}

void re_ui_init(re_app_state_t *state)
{
    (void)state;
    s_screen = NULL;
    s_modal = NULL;
    s_built_screen = (re_screen_t)-1;
    s_built_modal = (re_modal_t)-1;
    s_battery_soc = -1;
    re_ui_activity_mark_reset();
    (void)lv_timer_create(re_ui_activity_mark_tick, 200, NULL);
}

static void refresh_detail(re_app_state_t *state)
{
    const nearby_record_t *record = selected_nearby(state);
    const radio_history_record_t *history = state->detail_source == RE_DETAIL_HISTORY ?
                                            selected_history(state) : NULL;
    radio_identity_t identity = {0};
    int8_t rssi = 0;
    uint32_t observations = 0;
    uint8_t kind = 0;
    bool has_identity = false;
    if (history != NULL) {
        identity = history->identity;
        has_identity = true;
        rssi = history->last_rssi;
        observations = history->observations;
        kind = history->identity.kind;
        record = NULL;
        for (size_t i = 0; i < RADIO_NEARBY_CAPACITY; ++i) {
            const nearby_record_t *candidate = &state->nearby.records[i];
            if (candidate->occupied && radio_identity_equal(&candidate->observation.identity, &identity)) {
                record = candidate;
                break;
            }
        }
    } else if (record != NULL) {
        identity = record->observation.identity;
        has_identity = true;
        rssi = record->observation.rssi;
        observations = record->observations;
        kind = (uint8_t)record->observation.kind;
    }

    char name[40], address[20], meta[48], seen[40];
    if (has_identity) {
        format_identity(&identity, address, sizeof(address));
        if (record != NULL) nearby_name(record, name, sizeof(name));
        else (void)snprintf(name, sizeof(name), "%s", address);
        (void)snprintf(meta, sizeof(meta), "%s · RSSI %d dBm",
                       kind == RADIO_KIND_WIFI ? "WI-FI BSSID" : "BLE ADDRESS", rssi);
        (void)snprintf(seen, sizeof(seen), "%s · SEEN %lu",
                       state->detail_source == RE_DETAIL_HISTORY ? "HISTORY" : address,
                       (unsigned long)observations);
    } else {
        (void)snprintf(name, sizeof(name), "NO SELECTION");
        (void)snprintf(meta, sizeof(meta), "DETAIL");
        seen[0] = '\0';
    }
    lv_label_set_text(s_detail_name, name);
    lv_label_set_text(s_detail_meta, meta);
    lv_label_set_text(s_detail_seen, seen);

    (void)radio_detail_document_build(record != NULL ? &record->observation : NULL,
                                      history != NULL ? &history->identity :
                                      (record != NULL ? &record->observation.identity : NULL),
                                      kind, rssi, observations, &s_detail_document);
    for (size_t i = 0; i < DETAIL_SECTION_COUNT; ++i) {
        lv_obj_add_flag(s_detail_headings[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_detail_bodies[i], LV_OBJ_FLAG_HIDDEN);
    }
    for (size_t i = 0; i < sizeof(s_detail_rules) / sizeof(s_detail_rules[0]); ++i)
        lv_obj_add_flag(s_detail_rules[i], LV_OBJ_FLAG_HIDDEN);

    bool section_present[DETAIL_SECTION_COUNT] = { false };
    lv_coord_t y = 0;
    size_t rule_count = 0;
    for (size_t section = 0; section < DETAIL_SECTION_COUNT; ++section) {
        const radio_detail_section_t wanted = (radio_detail_section_t)(section + RADIO_DETAIL_SECTION_OBSERVED);
        size_t used = 0;
        char heading_text[16] = "";
        for (size_t i = 0; i < s_detail_document.line_count; ++i) {
            const radio_detail_line_t *line = &s_detail_document.lines[i];
            if (line->section != wanted) continue;
            section_present[section] = true;
            if (line->is_heading) {
                (void)radio_detail_line_copy(&s_detail_document, line,
                                             heading_text, sizeof(heading_text));
                continue;
            }
            if (used != 0 && used < sizeof(s_detail_line_text) - 1)
                s_detail_line_text[used++] = '\n';
            size_t length = line->length;
            if (length > sizeof(s_detail_line_text) - used - 1)
                length = sizeof(s_detail_line_text) - used - 1;
            const char *text = s_detail_document.text + line->offset;
            size_t field_length = 0, value_offset = 0;
            size_t value_column = 14;
            if (radio_detail_layout_field(text, length, &field_length, &value_offset)) {
                unsigned field_width = 0;
                for (size_t c = 0; c < field_length; ++c)
                    field_width += lv_font_get_glyph_width(&lv_font_montserrat_10,
                        (unsigned char)text[c], c + 1 < field_length ? (unsigned char)text[c + 1] : ' ');
                const unsigned space_width = lv_font_get_glyph_width(&lv_font_montserrat_10, ' ', ' ');
                /* ASCII formatter-owned labels; align values to ~104 px using
                 * the configured font rather than character-count padding. */
                const unsigned padding = field_width < 104 && space_width != 0 ?
                    (104 - field_width + space_width - 1) / space_width : 1;
                value_column = field_length + padding;
            }
            used += radio_detail_layout_line_width(text, length, s_detail_line_text + used,
                    sizeof(s_detail_line_text) - used, value_column, 218, detail_glyph_width);
        }
        if (!section_present[section]) continue;
        s_detail_line_text[used] = '\0';
        lv_obj_t *heading_label = s_detail_headings[section];
        lv_label_set_text(heading_label, heading_text);
        lv_obj_set_pos(heading_label, 0, y);
        lv_obj_remove_flag(heading_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_update_layout(heading_label);
        lv_coord_t heading_height = lv_obj_get_height(heading_label);
        y = (lv_coord_t)(y + (heading_height > 0 ? heading_height : 14) + 1);

        lv_obj_t *body = s_detail_bodies[section];
        lv_label_set_text(body, s_detail_line_text);
        lv_obj_set_pos(body, 0, y);
        lv_obj_remove_flag(body, LV_OBJ_FLAG_HIDDEN);
        lv_obj_update_layout(body);
        const lv_coord_t body_height = lv_obj_get_height(body);
        y = (lv_coord_t)(y + (body_height > 0 ? body_height : 12) + 2);

        if (section + 1 < DETAIL_SECTION_COUNT && rule_count < sizeof(s_detail_rules) / sizeof(s_detail_rules[0])) {
            lv_obj_t *rule = s_detail_rules[rule_count++];
            lv_obj_set_pos(rule, 0, y);
            lv_obj_remove_flag(rule, LV_OBJ_FLAG_HIDDEN);
            y = (lv_coord_t)(y + 5);
        }
    }
    lv_obj_update_layout(s_detail_content);
    update_detail_more();
}

void re_ui_render(re_app_state_t *state, int battery_soc)
{
    if (state == NULL) return;
    s_battery_soc = battery_soc;
    if (s_screen == NULL || s_built_screen != state->screen) build_primary(state);
    if (state->screen == RE_SCREEN_NEARBY) refresh_nearby(state);
    else if (state->screen == RE_SCREEN_HISTORY) refresh_history(state);
    else if (s_detail != NULL) refresh_detail(state);
    refresh_modal(state);
    update_status(state);
    update_footer(state);
}

void re_ui_scroll_detail(int direction)
{
    if (s_detail == NULL || direction == 0) return;
    /* LVGL displacement moves the content: DOWN needs a negative Y delta.
     * Bounded scrolling avoids elastic blank space at either endpoint. */
    lv_obj_scroll_by_bounded(s_detail, 0, direction < 0 ? 32 : -32, LV_ANIM_OFF);
    update_detail_more();
}
