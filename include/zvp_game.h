#ifndef ZVP_GAME_LOGIC_H
#define ZVP_GAME_LOGIC_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 内置「打方块」小游戏：纯逻辑（无 LVGL / 平台依赖，可在宿主单元测试）。
 * UI 页（src/ui/page_game.c）只负责把状态画到 LVGL 对象上。 */

#define ZVP_GAME_W              640
#define ZVP_GAME_H              372
#define ZVP_GAME_PLAY_TOP       44
#define ZVP_GAME_COLS           8
#define ZVP_GAME_ROWS           5
#define ZVP_GAME_BRICK_X        23
#define ZVP_GAME_BRICK_Y        72
#define ZVP_GAME_BRICK_W        69
#define ZVP_GAME_BRICK_H        18
#define ZVP_GAME_BRICK_GAP_X    6
#define ZVP_GAME_BRICK_GAP_Y    6
#define ZVP_GAME_PADDLE_W       92
#define ZVP_GAME_PADDLE_H       12
#define ZVP_GAME_PADDLE_Y       350
#define ZVP_GAME_BALL_R         6
#define ZVP_GAME_LIVES          3
#define ZVP_GAME_SPEED0         320.0f
#define ZVP_GAME_SPEED_MAX      520.0f

typedef enum {
    ZVP_GAME_READY = 0,
    ZVP_GAME_PLAYING,
    ZVP_GAME_PAUSED,
    ZVP_GAME_OVER,
    ZVP_GAME_WIN
} zvp_game_status_t;

typedef struct zvp_game {
    zvp_game_status_t status;
    float paddle_x;                    /* 挡板左上角 X */
    float ball_x, ball_y;              /* 球心坐标 */
    float vx, vy;                      /* 速度 px/s */
    float speed;                       /* 当前速度标量 */
    uint8_t bricks[ZVP_GAME_ROWS][ZVP_GAME_COLS]; /* 1=存活 */
    int bricks_left;
    int score;
    int best;                          /* 本次运行内最高分（跨局保留） */
    int lives;
    uint32_t rng;
} zvp_game_t;

/* 全量初始化（清零最高分，进入 READY） */
void zvp_game_init(zvp_game_t *g);
/* 重新开局（保留最高分，进入 READY） */
void zvp_game_reset(zvp_game_t *g);
/* READY -> PLAYING，按随机角度发球 */
void zvp_game_launch(zvp_game_t *g);
/* 挡板中心移动到 cx（自动钳制到屏幕内） */
void zvp_game_set_paddle_center(zvp_game_t *g, float cx);
/* 挡板相对移动 dx 像素 */
void zvp_game_move_paddle(zvp_game_t *g, float dx);
/* 推进物理；dt 秒（内部钳制与子步进防穿透） */
void zvp_game_step(zvp_game_t *g, float dt);

#ifdef __cplusplus
}
#endif

#endif /* ZVP_GAME_LOGIC_H */
