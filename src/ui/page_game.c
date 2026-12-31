#include "zvp_ui_internal.h"
#include "zvp_game.h"

#if ZVP_FEAT_GAME

#define GAME_BRICK_COUNT (ZVP_GAME_ROWS * ZVP_GAME_COLS)

typedef struct {
    bool built;
    zvp_game_t g;

    lv_obj_t *root;
    lv_obj_t *bricks[ZVP_GAME_ROWS][ZVP_GAME_COLS];
    lv_obj_t *paddle;
    lv_obj_t *ball;
    lv_obj_t *lbl_score;
    lv_obj_t *lbl_best;
    lv_obj_t *lbl_lives;
    lv_obj_t *lbl_msg;
    lv_obj_t *lbl_sub;

    uint64_t last_ms;
    uint64_t shown_mask;
    int last_score;
    int last_best;
    int last_lives;
    int last_status;
    int last_paddle_x;
    int last_paddle_y;
    int last_ball_x;
    int last_ball_y;

    bool touch_active;
    bool touch_moved;
    int32_t touch_start_x;
} game_ui_t;

static game_ui_t s_game;

static const uint32_t k_brick_colors[ZVP_GAME_ROWS] = {
    0xFF5555u, /* 顶行红 */
    0xFFAA00u, /* 琥珀 */
    0x44DD88u, /* 绿 */
    0x44BBFFu, /* 蓝 */
    0xBB88FFu, /* 紫 */
};

static lv_obj_t *game_make_block(lv_obj_t *parent, int32_t x, int32_t y,
                                 int32_t w, int32_t h, lv_color_t col, int32_t radius)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, col, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(o, 0, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_set_style_pad_all(o, 0, 0);
    lv_obj_set_style_shadow_width(o, 0, 0);
    lv_obj_set_style_outline_width(o, 0, 0);
    lv_obj_set_scrollbar_mode(o, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return o;
}

static bool game_set_pos_if_changed(lv_obj_t *obj, int *cache_x, int *cache_y, int x, int y)
{
    if (*cache_x == x && *cache_y == y) {
        return false;
    }
    zvp_ui_set_pos_if_changed(obj, x, y);
    *cache_x = x;
    *cache_y = y;
    return true;
}

static void game_update_message_text(void)
{
    const zvp_game_t *g = &s_game.g;
    char sub[96];
    sub[0] = '\0';

    bool show = true;
    const char *msg = "";
    lv_color_t msg_col = ZVP_COLOR_WHITE;
    switch (g->status) {
        case ZVP_GAME_READY:
            msg = ZVP_TR("点击屏幕或按 OK 发射",
                         "Tap screen or OK to launch",
                         "Cham man hinh hoac OK de ban",
                         "タップまたは OK でスタート",
                         "แตะหน้าจอหรือ OK เพื่อยิง",
                         "Ketuk layar atau OK untuk tembak",
                         "點擊螢幕或按 OK 開始");
            snprintf(sub, sizeof(sub), "%s",
                     ZVP_TR("方向键或滑动移动",
                            "Arrows or drag to move",
                            "Phim hoac keo de di chuyen",
                            "方向キーまたはドラッグで移動",
                            "ปุ่มลูกศรหรือลากเพื่อเลื่อน",
                            "Tombol arah atau geser untuk gerak",
                            "方向鍵或滑動移動"));
            msg_col = ZVP_COLOR_WHITE;
            break;
        case ZVP_GAME_PLAYING:
            show = false;
            break;
        case ZVP_GAME_PAUSED:
            msg = ZVP_TR("暂停", "Paused", "Tam dung", "一時停止", "หยุดชั่วคราว", "Jeda", "暫停");
            snprintf(sub, sizeof(sub), "%s",
                     ZVP_TR("按 OK 或点击继续",
                            "OK or tap to resume",
                            "OK hoac cham de tiep tuc",
                            "OK またはタップで再開",
                            "กด OK หรือแตะเพื่อเล่นต่อ",
                            "OK atau ketuk untuk lanjut",
                            "按 OK 或點擊再開"));
            msg_col = ZVP_COLOR_FOCUS_AMBER;
            break;
        case ZVP_GAME_OVER:
            msg = ZVP_TR("失败", "Game Over", "Thua", "ゲームオーバー", "เกมโอเวอร์", "Kalah", "失敗");
            snprintf(sub, sizeof(sub),
                     ZVP_TR("分数 %d · 按 OK 重新开始",
                            "Score %d · OK to restart",
                            "Diem %d · OK de choi lai",
                            "スコア %d · OK でリスタート",
                            "คะแนน %d · OK เพื่อเริ่มใหม่",
                            "Skor %d · OK untuk ulangi",
                            "分數 %d · 按 OK 重新開始"),
                     g->score);
            msg_col = ZVP_COLOR_DANGER_RED;
            break;
        case ZVP_GAME_WIN:
            msg = ZVP_TR("通关！", "You Win!", "Thang!", "クリア！", "ผ่านด่าน!", "Menang!", "通關！");
            snprintf(sub, sizeof(sub),
                     ZVP_TR("分数 %d · 按 OK 重新开始",
                            "Score %d · OK to restart",
                            "Diem %d · OK de choi lai",
                            "スコア %d · OK でリスタート",
                            "คะแนน %d · OK เพื่อเริ่มใหม่",
                            "Skor %d · OK untuk ulangi",
                            "分數 %d · 按 OK 重新開始"),
                     g->score);
            msg_col = ZVP_COLOR_EDIT_GREEN;
            break;
        default:
            show = false;
            break;
    }

    zvp_ui_set_hidden_if_changed(s_game.lbl_msg, !show);
    zvp_ui_set_hidden_if_changed(s_game.lbl_sub, !show || sub[0] == '\0');
    if (show) {
        zvp_ui_set_label_if_changed(s_game.lbl_msg, msg);
        zvp_ui_set_text_color_if_changed(s_game.lbl_msg, msg_col);
        zvp_ui_set_label_if_changed(s_game.lbl_sub, sub);
    }
}

/* 将逻辑状态同步到 LVGL 对象；返回是否有可见变化（用于决定是否立即刷新） */
static bool game_sync_ui(bool force)
{
    if (!s_game.built) {
        return false;
    }
    zvp_game_t *g = &s_game.g;
    bool changed = false;
    char buf[64];

    int px = (int)(g->paddle_x + 0.5f);
    changed |= game_set_pos_if_changed(s_game.paddle, &s_game.last_paddle_x,
                                       &s_game.last_paddle_y, px, ZVP_GAME_PADDLE_Y);

    int bx = (int)(g->ball_x - (float)ZVP_GAME_BALL_R + 0.5f);
    int by = (int)(g->ball_y - (float)ZVP_GAME_BALL_R + 0.5f);
    changed |= game_set_pos_if_changed(s_game.ball, &s_game.last_ball_x,
                                       &s_game.last_ball_y, bx, by);

    uint64_t mask = 0u;
    for (int r = 0; r < ZVP_GAME_ROWS; ++r) {
        for (int c = 0; c < ZVP_GAME_COLS; ++c) {
            if (g->bricks[r][c]) {
                mask |= (1ULL << (r * ZVP_GAME_COLS + c));
            }
        }
    }
    if (force || mask != s_game.shown_mask) {
        s_game.shown_mask = mask;
        for (int r = 0; r < ZVP_GAME_ROWS; ++r) {
            for (int c = 0; c < ZVP_GAME_COLS; ++c) {
                zvp_ui_set_hidden_if_changed(s_game.bricks[r][c], g->bricks[r][c] == 0u);
            }
        }
        changed = true;
    }

    if (force || g->score != s_game.last_score) {
        s_game.last_score = g->score;
        snprintf(buf, sizeof(buf),
                 ZVP_TR("分数 %d", "Score %d", "Diem %d", "スコア %d", "คะแนน %d", "Skor %d", "分數 %d"),
                 g->score);
        zvp_ui_set_label_if_changed(s_game.lbl_score, buf);
        changed = true;
    }
    if (force || g->best != s_game.last_best) {
        s_game.last_best = g->best;
        snprintf(buf, sizeof(buf),
                 ZVP_TR("最高分 %d", "Best %d", "Cao nhat %d", "ベスト %d", "สูงสุด %d", "Terbaik %d", "最高分 %d"),
                 g->best);
        zvp_ui_set_label_if_changed(s_game.lbl_best, buf);
        changed = true;
    }
    if (force || g->lives != s_game.last_lives) {
        s_game.last_lives = g->lives;
        snprintf(buf, sizeof(buf),
                 ZVP_TR("生命 %d", "Lives %d", "Mang %d", "ライフ %d", "ชีวิต %d", "Nyawa %d", "生命 %d"),
                 g->lives);
        zvp_ui_set_label_if_changed(s_game.lbl_lives, buf);
        changed = true;
    }
    if (force || (int)g->status != s_game.last_status) {
        s_game.last_status = (int)g->status;
        game_update_message_text();
        changed = true;
    }
    return changed;
}

static void game_primary_action(void)
{
    zvp_game_t *g = &s_game.g;
    switch (g->status) {
        case ZVP_GAME_READY:
            zvp_game_launch(g);
            break;
        case ZVP_GAME_PLAYING:
            g->status = ZVP_GAME_PAUSED;
            break;
        case ZVP_GAME_PAUSED:
            g->status = ZVP_GAME_PLAYING;
            break;
        case ZVP_GAME_OVER:
        case ZVP_GAME_WIN:
            zvp_game_reset(g);
            zvp_game_launch(g);
            break;
        default:
            break;
    }
    s_game.last_ms = 0u;
    (void)game_sync_ui(true);
}

static void game_touch_apply(lv_point_t *pt, bool *moved)
{
    if (!s_game.root || !pt) {
        return;
    }
    lv_area_t area;
    lv_obj_get_coords(s_game.root, &area);
    int32_t lx = (int32_t)pt->x - area.x1;
    if (lx < 0) {
        lx = 0;
    }
    if (lx > ZVP_GAME_W - 1) {
        lx = ZVP_GAME_W - 1;
    }
    if (moved && (lx > s_game.touch_start_x + 8 || lx < s_game.touch_start_x - 8)) {
        *moved = true;
    }
    zvp_game_set_paddle_center(&s_game.g, (float)lx);
}

static void on_game_touch(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    zvp_runtime_t *rt = zvp_runtime_get();
    if (!rt || !s_game.built || !s_game.root) {
        return;
    }

    lv_indev_t *indev = lv_indev_active();
    lv_point_t pt = {0, 0};
    if (indev) {
        lv_indev_get_point(indev, &pt);
    }

    if (code == LV_EVENT_PRESSED) {
        zvp_ui_set_focus_obj(&rt->ui, s_game.root);
        s_game.touch_active = true;
        s_game.touch_moved = false;
        s_game.touch_start_x = pt.x;
        if (s_game.g.status != ZVP_GAME_OVER && s_game.g.status != ZVP_GAME_WIN) {
            game_touch_apply(&pt, NULL);
        }
        (void)game_sync_ui(false);
        return;
    }

    if (code == LV_EVENT_PRESSING) {
        if (!s_game.touch_active) {
            return;
        }
        if (s_game.g.status != ZVP_GAME_OVER && s_game.g.status != ZVP_GAME_WIN) {
            game_touch_apply(&pt, &s_game.touch_moved);
            (void)game_sync_ui(false);
        }
        return;
    }

    if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        if (!s_game.touch_active) {
            return;
        }
        s_game.touch_active = false;
        if (code == LV_EVENT_PRESS_LOST) {
            return;
        }
        bool tap = !s_game.touch_moved;
        zvp_game_t *g = &s_game.g;
        if (g->status == ZVP_GAME_READY) {
            zvp_game_launch(g);
        } else if (g->status == ZVP_GAME_PAUSED) {
            g->status = ZVP_GAME_PLAYING;
        } else if (g->status == ZVP_GAME_PLAYING) {
            if (tap) {
                g->status = ZVP_GAME_PAUSED;
            }
        } else if (g->status == ZVP_GAME_OVER || g->status == ZVP_GAME_WIN) {
            zvp_game_reset(g);
            zvp_game_launch(g);
        }
        s_game.last_ms = 0u;
        (void)game_sync_ui(true);
    }
}

static void game_build(zvp_ui_t *ui, lv_obj_t *page)
{
    (void)ui;
    memset(&s_game, 0, sizeof(s_game));
    zvp_game_init(&s_game.g);
    s_game.last_score = -1;
    s_game.last_best = -1;
    s_game.last_lives = -1;
    s_game.last_status = -1;
    s_game.last_paddle_x = -9999;
    s_game.last_paddle_y = -9999;
    s_game.last_ball_x = -9999;
    s_game.last_ball_y = -9999;

    lv_obj_t *root = lv_obj_create(page);
    s_game.root = root;
    lv_obj_set_pos(root, 0, 0);
    lv_obj_set_size(root, ZVP_GAME_W, ZVP_GAME_H);
    lv_obj_set_style_bg_color(root, ZVP_COLOR_BG_BLACK, 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(root, 0, 0);
    lv_obj_set_style_radius(root, 0, 0);
    lv_obj_set_style_pad_all(root, 0, 0);
    lv_obj_set_style_shadow_width(root, 0, 0);
    lv_obj_set_style_outline_width(root, 0, 0);
    lv_obj_set_style_outline_width(root, 0, LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(root, 0, LV_STATE_FOCUSED);
    lv_obj_set_scrollbar_mode(root, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(root, on_game_touch, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(root, on_game_touch, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(root, on_game_touch, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(root, on_game_touch, LV_EVENT_PRESS_LOST, NULL);

    s_game.lbl_score = zvp_ui_make_label(root, "", &zvp_font_zh20, ZVP_COLOR_WHITE);
    lv_obj_set_pos(s_game.lbl_score, 16, 9);
    s_game.lbl_best = zvp_ui_make_label(root, "", &zvp_font_zh20, ZVP_COLOR_FOCUS_AMBER);
    lv_obj_set_pos(s_game.lbl_best, 220, 9);
    s_game.lbl_lives = zvp_ui_make_label(root, "", &zvp_font_zh20, ZVP_COLOR_WHITE);
    lv_obj_set_pos(s_game.lbl_lives, 500, 9);
    lv_obj_set_width(s_game.lbl_lives, 124);
    lv_obj_set_style_text_align(s_game.lbl_lives, LV_TEXT_ALIGN_RIGHT, 0);

    (void)zvp_ui_make_divider(root, 0, 40, ZVP_GAME_W, 1, ZVP_UI_OPA_B1_DIVIDER);

    for (int r = 0; r < ZVP_GAME_ROWS; ++r) {
        for (int c = 0; c < ZVP_GAME_COLS; ++c) {
            int32_t x = ZVP_GAME_BRICK_X + c * (ZVP_GAME_BRICK_W + ZVP_GAME_BRICK_GAP_X);
            int32_t y = ZVP_GAME_BRICK_Y + r * (ZVP_GAME_BRICK_H + ZVP_GAME_BRICK_GAP_Y);
            s_game.bricks[r][c] = game_make_block(
                root, x, y, ZVP_GAME_BRICK_W, ZVP_GAME_BRICK_H,
                lv_color_hex(k_brick_colors[r]), 3);
        }
    }

    s_game.paddle = game_make_block(root, 0, ZVP_GAME_PADDLE_Y,
                                    ZVP_GAME_PADDLE_W, ZVP_GAME_PADDLE_H,
                                    ZVP_COLOR_WHITE, 6);
    s_game.ball = game_make_block(root, 0, 0,
                                  ZVP_GAME_BALL_R * 2, ZVP_GAME_BALL_R * 2,
                                  ZVP_COLOR_FOCUS_AMBER, LV_RADIUS_CIRCLE);

    s_game.lbl_msg = zvp_ui_make_label(root, "", &zvp_font_zh24, ZVP_COLOR_WHITE);
    lv_obj_set_pos(s_game.lbl_msg, 0, 212);
    lv_obj_set_width(s_game.lbl_msg, ZVP_GAME_W);
    lv_obj_set_style_text_align(s_game.lbl_msg, LV_TEXT_ALIGN_CENTER, 0);
    s_game.lbl_sub = zvp_ui_make_label(root, "", &zvp_font_zh18, ZVP_COLOR_TEXT_SUB);
    lv_obj_set_pos(s_game.lbl_sub, 0, 258);
    lv_obj_set_width(s_game.lbl_sub, ZVP_GAME_W);
    lv_obj_set_style_text_align(s_game.lbl_sub, LV_TEXT_ALIGN_CENTER, 0);

    s_game.built = true;
    (void)game_sync_ui(true);
}

static void game_refresh(zvp_ui_t *ui, const zvp_runtime_t *rt)
{
    (void)ui;
    (void)rt;
}

static lv_obj_t *game_initial_focus(void)
{
    return s_game.root;
}

static void game_pause_for_focus_loss(void)
{
    if (s_game.g.status == ZVP_GAME_PLAYING) {
        s_game.g.status = ZVP_GAME_PAUSED;
    }
    s_game.last_ms = 0u;
    s_game.touch_active = false;
    s_game.touch_moved = false;
}

static bool game_on_key(zvp_ui_t *ui, zvp_runtime_t *rt, uint32_t act_mask)
{
    (void)rt;
    if (!s_game.built || !s_game.root) {
        return false;
    }
    if (act_mask & ZVP_ACT_NAV_UP) {
        game_pause_for_focus_loss();
        (void)game_sync_ui(true);
        zvp_ui_shell_focus_active_tab(ui);
        return true;
    }
    if (act_mask & ZVP_ACT_NAV_ENTER) {
        game_primary_action();
        return true;
    }
    if (act_mask & ZVP_ACT_NAV_DOWN) {
        zvp_game_t *g = &s_game.g;
        if (g->status == ZVP_GAME_PLAYING) {
            g->status = ZVP_GAME_PAUSED;
        } else if (g->status == ZVP_GAME_PAUSED) {
            g->status = ZVP_GAME_PLAYING;
        }
        s_game.last_ms = 0u;
        (void)game_sync_ui(true);
        return true;
    }
    if (act_mask & (ZVP_ACT_NAV_LEFT | ZVP_ACT_NAV_RIGHT |
                    ZVP_ACT_DIAL_NEXT | ZVP_ACT_DIAL_PREV)) {
        return true;
    }
    return true;
}

static void game_on_leave(zvp_ui_t *ui, zvp_runtime_t *rt)
{
    (void)ui;
    (void)rt;
    game_pause_for_focus_loss();
}

static void game_reset_state(void)
{
    s_game.last_ms = 0u;
    s_game.touch_active = false;
    s_game.touch_moved = false;
    s_game.shown_mask = 0u;
    s_game.last_score = -1;
    s_game.last_best = -1;
    s_game.last_lives = -1;
    s_game.last_status = -1;
    s_game.last_paddle_x = -9999;
    s_game.last_paddle_y = -9999;
    s_game.last_ball_x = -9999;
    s_game.last_ball_y = -9999;
    zvp_game_init(&s_game.g);
    if (s_game.built) {
        (void)game_sync_ui(true);
    }
}

void zvp_ui_game_tick(zvp_runtime_t *rt, uint64_t now_ms)
{
    if (!s_game.built) {
        return;
    }
    bool active = rt && rt->ui.built && rt->input.menu_visible &&
                  rt->ui.active_page == ZVP_PAGE_GAME;
    if (!active) {
        game_pause_for_focus_loss();
        if (rt) {
            rt->input.nav_left_down = false;
            rt->input.nav_right_down = false;
        }
        return;
    }

    uint64_t dt_ms = (s_game.last_ms != 0u && now_ms > s_game.last_ms)
                         ? (now_ms - s_game.last_ms)
                         : 0u;
    if (dt_ms > 60u) {
        dt_ms = 60u;
    }
    s_game.last_ms = now_ms;
    float dt = (float)dt_ms / 1000.0f;

    bool dirty = false;
    bool left = rt->input.nav_left_down;
    bool right = rt->input.nav_right_down;
    bool focused = (rt->ui.focused_obj == s_game.root);
    zvp_game_t *g = &s_game.g;

    if (focused && left != right &&
        g->status != ZVP_GAME_OVER && g->status != ZVP_GAME_WIN) {
        float dir = right ? 1.0f : -1.0f;
        zvp_game_move_paddle(g, dir * 380.0f * dt);
        dirty = true;
    }

    if (g->status == ZVP_GAME_PLAYING && dt > 0.0f) {
        zvp_game_step(g, dt);
        dirty = true;
    } else if (g->status == ZVP_GAME_READY) {
        zvp_game_step(g, 0.0f);
    }

    if (game_sync_ui(false)) {
        dirty = true;
    }
    if (dirty && rt->lvgl.initialized && rt->lvgl.disp) {
        lv_refr_now(rt->lvgl.disp);
    }
}

const zvp_ui_page_ops_t g_zvp_ui_page_game = {
    .build             = game_build,
    .build_layers      = NULL,
    .refresh           = game_refresh,
    .sync_overlay      = NULL,
    .get_initial_focus = game_initial_focus,
    .on_key            = game_on_key,
    .handle_modal_key  = NULL,
    .on_leave          = game_on_leave,
    .reset_state       = game_reset_state,
};

#endif /* ZVP_FEAT_GAME */
