#include "zvp_ui_internal.h"

/* ============================================================================
 * 外部 USB-C 供电电量浮窗
 *
 * ZV-E10 在外部 C 口供电时会隐藏右上角的电池图标/电量显示。
 * 本浮窗固定在原厂电池图标位置，覆盖该区域并显示读取到的电池百分比。
 * ========================================================================== */
#define ZVP_BAT_WIN_X      522
#define ZVP_BAT_WIN_Y      42
#define ZVP_BAT_WIN_W      82
#define ZVP_BAT_WIN_H      30
#define ZVP_BAT_FILL_MAX   16

typedef struct zvp_battery_ui {
    lv_obj_t *win;
    lv_obj_t *body;
    lv_obj_t *nub;
    lv_obj_t *fill;
    lv_obj_t *label;
    int       last_pct;
} zvp_battery_ui_t;

static zvp_battery_ui_t s_bat;

void zvp_ui_overlay_battery_build(zvp_ui_t *ui, lv_obj_t *scr)
{
    (void)ui;
    memset(&s_bat, 0, sizeof(s_bat));
    s_bat.last_pct = -1;

    s_bat.win = lv_obj_create(scr);
    lv_obj_set_pos(s_bat.win, ZVP_BAT_WIN_X, ZVP_BAT_WIN_Y);
    lv_obj_set_size(s_bat.win, ZVP_BAT_WIN_W, ZVP_BAT_WIN_H);
    lv_obj_set_style_bg_color(s_bat.win, ZVP_COLOR_BG_BLACK, 0);
    lv_obj_set_style_bg_opa(s_bat.win, 190, 0);
    lv_obj_set_style_border_width(s_bat.win, 1, 0);
    lv_obj_set_style_border_color(s_bat.win, lv_color_hex(0x555555), 0);
    lv_obj_set_style_radius(s_bat.win, 5, 0);
    lv_obj_set_style_pad_all(s_bat.win, 0, 0);
    lv_obj_set_style_shadow_width(s_bat.win, 0, 0);
    lv_obj_clear_flag(s_bat.win, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(s_bat.win, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(s_bat.win, LV_OBJ_FLAG_HIDDEN);

    /* 小电池图标：外框 + 正极凸起 + 按百分比填充的内芯 */
    s_bat.body = lv_obj_create(s_bat.win);
    lv_obj_set_pos(s_bat.body, 5, 8);
    lv_obj_set_size(s_bat.body, 22, 14);
    lv_obj_set_style_bg_opa(s_bat.body, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_bat.body, 1, 0);
    lv_obj_set_style_border_color(s_bat.body, ZVP_COLOR_WHITE, 0);
    lv_obj_set_style_radius(s_bat.body, 2, 0);
    lv_obj_set_style_pad_all(s_bat.body, 0, 0);
    lv_obj_set_style_shadow_width(s_bat.body, 0, 0);
    lv_obj_clear_flag(s_bat.body, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(s_bat.body, LV_OBJ_FLAG_CLICKABLE);

    s_bat.nub = lv_obj_create(s_bat.win);
    lv_obj_set_pos(s_bat.nub, 28, 12);
    lv_obj_set_size(s_bat.nub, 3, 6);
    lv_obj_set_style_bg_color(s_bat.nub, ZVP_COLOR_WHITE, 0);
    lv_obj_set_style_bg_opa(s_bat.nub, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_bat.nub, 0, 0);
    lv_obj_set_style_radius(s_bat.nub, 1, 0);
    lv_obj_set_style_pad_all(s_bat.nub, 0, 0);
    lv_obj_set_style_shadow_width(s_bat.nub, 0, 0);
    lv_obj_clear_flag(s_bat.nub, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(s_bat.nub, LV_OBJ_FLAG_CLICKABLE);

    s_bat.fill = lv_obj_create(s_bat.body);
    lv_obj_set_pos(s_bat.fill, 2, 2);
    lv_obj_set_size(s_bat.fill, 0, 9);
    lv_obj_set_style_bg_color(s_bat.fill, ZVP_COLOR_WHITE, 0);
    lv_obj_set_style_bg_opa(s_bat.fill, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_bat.fill, 0, 0);
    lv_obj_set_style_radius(s_bat.fill, 1, 0);
    lv_obj_set_style_pad_all(s_bat.fill, 0, 0);
    lv_obj_set_style_shadow_width(s_bat.fill, 0, 0);
    lv_obj_clear_flag(s_bat.fill, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(s_bat.fill, LV_OBJ_FLAG_CLICKABLE);

    s_bat.label = zvp_ui_make_label(s_bat.win, "", &zvp_font_zh18, ZVP_COLOR_WHITE);
    lv_obj_set_pos(s_bat.label, 36, 6);
    lv_obj_set_width(s_bat.label, 44);
    lv_obj_set_style_text_align(s_bat.label, LV_TEXT_ALIGN_LEFT, 0);
    lv_label_set_long_mode(s_bat.label, LV_LABEL_LONG_CLIP);
}

void zvp_ui_overlay_battery_refresh(zvp_ui_t *ui, const zvp_runtime_t *rt)
{
    (void)ui;
    if (!s_bat.win || !rt) {
        return;
    }
    int pct = rt->battery_percent;
    if (pct < 0) {
        pct = 0;
    }
    if (pct > 100) {
        pct = 100;
    }
    if (pct == s_bat.last_pct) {
        return;
    }
    s_bat.last_pct = pct;

    char buf[16];
    snprintf(buf, sizeof(buf), "%d%%", pct);
    zvp_ui_set_label_if_changed(s_bat.label, buf);

    int fw = (pct * ZVP_BAT_FILL_MAX + 50) / 100;
    if (pct > 0 && fw < 1) {
        fw = 1;
    }
    lv_obj_set_width(s_bat.fill, fw);
    lv_color_t col = (pct <= 15) ? ZVP_COLOR_DANGER_RED
                    : (pct <= 30) ? ZVP_COLOR_FOCUS_AMBER
                                  : ZVP_COLOR_WHITE;
    lv_obj_set_style_bg_color(s_bat.fill, col, 0);
}

void zvp_ui_overlay_battery_sync(zvp_ui_t *ui, bool show, const zvp_runtime_t *rt)
{
    (void)ui;
    if (!s_bat.win) {
        return;
    }
    if (show) {
        zvp_ui_overlay_battery_refresh(ui, rt);
        lv_obj_clear_flag(s_bat.win, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(s_bat.win, LV_OBJ_FLAG_HIDDEN);
    }
}
