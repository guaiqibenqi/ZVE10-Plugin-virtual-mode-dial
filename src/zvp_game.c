#include "zvp_game.h"

#include <math.h>
#include <string.h>

static float clampf(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static uint32_t game_rng_next(zvp_game_t *g)
{
    uint32_t x = g->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    if (x == 0u) {
        x = 0x1234ABCDu;
    }
    g->rng = x;
    return x;
}

static void game_ball_on_paddle(zvp_game_t *g)
{
    g->vx = 0.0f;
    g->vy = 0.0f;
    g->ball_x = g->paddle_x + ZVP_GAME_PADDLE_W * 0.5f;
    g->ball_y = (float)ZVP_GAME_PADDLE_Y - (float)ZVP_GAME_BALL_R;
}

void zvp_game_init(zvp_game_t *g)
{
    if (!g) {
        return;
    }
    memset(g, 0, sizeof(*g));
    g->rng = 0x13579BDFu;
    zvp_game_reset(g);
}

void zvp_game_reset(zvp_game_t *g)
{
    if (!g) {
        return;
    }
    g->status = ZVP_GAME_READY;
    g->score = 0;
    g->lives = ZVP_GAME_LIVES;
    g->speed = ZVP_GAME_SPEED0;
    g->bricks_left = ZVP_GAME_ROWS * ZVP_GAME_COLS;
    memset(g->bricks, 1, sizeof(g->bricks));
    g->paddle_x = (float)(ZVP_GAME_W - ZVP_GAME_PADDLE_W) * 0.5f;
    game_ball_on_paddle(g);
}

void zvp_game_launch(zvp_game_t *g)
{
    if (!g || g->status != ZVP_GAME_READY) {
        return;
    }
    g->status = ZVP_GAME_PLAYING;
    float speed = g->speed;
    if (speed < ZVP_GAME_SPEED0) {
        speed = ZVP_GAME_SPEED0;
    }
    /* 水平分量 25%~50% 速度，方向随机，保证向上的分量始终足够大 */
    float mag = 0.25f + (float)((game_rng_next(g) >> 8) & 0xFFu) / 255.0f * 0.25f;
    float sign = (game_rng_next(g) & 1u) ? 1.0f : -1.0f;
    g->vx = sign * mag * speed;
    float rem = speed * speed - g->vx * g->vx;
    g->vy = -(rem > 0.0f ? sqrtf(rem) : 0.0f);
    if (g->vy > -1.0f) {
        g->vy = -speed;
    }
}

void zvp_game_set_paddle_center(zvp_game_t *g, float cx)
{
    if (!g) {
        return;
    }
    float half = (float)ZVP_GAME_PADDLE_W * 0.5f;
    cx = clampf(cx, half, (float)ZVP_GAME_W - half);
    g->paddle_x = cx - half;
    if (g->status == ZVP_GAME_READY) {
        game_ball_on_paddle(g);
    }
}

void zvp_game_move_paddle(zvp_game_t *g, float dx)
{
    if (!g) {
        return;
    }
    float half = (float)ZVP_GAME_PADDLE_W * 0.5f;
    zvp_game_set_paddle_center(g, g->paddle_x + half + dx);
}

static bool game_hit_brick(zvp_game_t *g, int r, int c)
{
    float rx = (float)(ZVP_GAME_BRICK_X + c * (ZVP_GAME_BRICK_W + ZVP_GAME_BRICK_GAP_X));
    float ry = (float)(ZVP_GAME_BRICK_Y + r * (ZVP_GAME_BRICK_H + ZVP_GAME_BRICK_GAP_Y));
    const float rad = (float)ZVP_GAME_BALL_R;
    if (g->ball_x + rad <= rx || g->ball_x - rad >= rx + (float)ZVP_GAME_BRICK_W ||
        g->ball_y + rad <= ry || g->ball_y - rad >= ry + (float)ZVP_GAME_BRICK_H) {
        return false;
    }

    float ox = (g->ball_x + rad < rx + (float)ZVP_GAME_BRICK_W
                    ? g->ball_x + rad
                    : rx + (float)ZVP_GAME_BRICK_W) -
               (g->ball_x - rad > rx ? g->ball_x - rad : rx);
    float oy = (g->ball_y + rad < ry + (float)ZVP_GAME_BRICK_H
                    ? g->ball_y + rad
                    : ry + (float)ZVP_GAME_BRICK_H) -
               (g->ball_y - rad > ry ? g->ball_y - rad : ry);

    if (ox < oy) {
        if (g->ball_x < rx + (float)ZVP_GAME_BRICK_W * 0.5f) {
            g->vx = -fabsf(g->vx);
            g->ball_x = rx - rad;
        } else {
            g->vx = fabsf(g->vx);
            g->ball_x = rx + (float)ZVP_GAME_BRICK_W + rad;
        }
    } else {
        if (g->ball_y < ry + (float)ZVP_GAME_BRICK_H * 0.5f) {
            g->vy = -fabsf(g->vy);
            g->ball_y = ry - rad;
        } else {
            g->vy = fabsf(g->vy);
            g->ball_y = ry + (float)ZVP_GAME_BRICK_H + rad;
        }
    }

    g->bricks[r][c] = 0u;
    g->bricks_left--;
    g->score += (ZVP_GAME_ROWS - r) * 10;
    if (g->score > g->best) {
        g->best = g->score;
    }

    float old_speed = g->speed;
    g->speed += 6.0f;
    if (g->speed > ZVP_GAME_SPEED_MAX) {
        g->speed = ZVP_GAME_SPEED_MAX;
    }
    if (old_speed > 0.0f) {
        float scale = g->speed / old_speed;
        g->vx *= scale;
        g->vy *= scale;
    }

    if (g->bricks_left <= 0) {
        g->status = ZVP_GAME_WIN;
        if (g->score > g->best) {
            g->best = g->score;
        }
    }
    return true;
}

void zvp_game_step(zvp_game_t *g, float dt)
{
    if (!g) {
        return;
    }
    if (g->status == ZVP_GAME_READY) {
        game_ball_on_paddle(g);
        return;
    }
    if (g->status != ZVP_GAME_PLAYING || dt <= 0.0f) {
        return;
    }
    if (dt > 0.05f) {
        dt = 0.05f;
    }

    /* 按每子步最多移动约 3px 切分，防止高速穿透挡板/砖块 */
    float dist = g->speed * dt;
    int steps = (int)(dist / 3.0f) + 1;
    if (steps > 24) {
        steps = 24;
    }
    float sub = dt / (float)steps;
    const float rad = (float)ZVP_GAME_BALL_R;

    for (int s = 0; s < steps; ++s) {
        g->ball_x += g->vx * sub;
        g->ball_y += g->vy * sub;

        /* 左右墙 */
        if (g->ball_x - rad < 0.0f) {
            g->ball_x = rad;
            g->vx = fabsf(g->vx);
        } else if (g->ball_x + rad > (float)ZVP_GAME_W) {
            g->ball_x = (float)ZVP_GAME_W - rad;
            g->vx = -fabsf(g->vx);
        }
        /* 顶部（标题栏下方） */
        if (g->ball_y - rad < (float)ZVP_GAME_PLAY_TOP) {
            g->ball_y = (float)ZVP_GAME_PLAY_TOP + rad;
            g->vy = fabsf(g->vy);
        }

        /* 挡板：仅下落时反弹，按击中位置偏移改变出射角 */
        if (g->vy > 0.0f &&
            g->ball_y + rad >= (float)ZVP_GAME_PADDLE_Y &&
            g->ball_y - rad <= (float)(ZVP_GAME_PADDLE_Y + ZVP_GAME_PADDLE_H) &&
            g->ball_x + rad >= g->paddle_x &&
            g->ball_x - rad <= g->paddle_x + (float)ZVP_GAME_PADDLE_W) {
            g->ball_y = (float)ZVP_GAME_PADDLE_Y - rad;
            float center = g->paddle_x + (float)ZVP_GAME_PADDLE_W * 0.5f;
            float rel = (g->ball_x - center) / ((float)ZVP_GAME_PADDLE_W * 0.5f);
            rel = clampf(rel, -1.0f, 1.0f);
            g->vx = rel * 0.78f * g->speed;
            float rem = g->speed * g->speed - g->vx * g->vx;
            g->vy = -(rem > 0.0f ? sqrtf(rem) : 0.0f);
            if (g->vy > -1.0f) {
                g->vy = -g->speed;
            }
        }

        /* 砖块：每子步最多击碎一块 */
        bool hit = false;
        for (int r = 0; r < ZVP_GAME_ROWS && !hit; ++r) {
            for (int c = 0; c < ZVP_GAME_COLS; ++c) {
                if (!g->bricks[r][c]) {
                    continue;
                }
                if (game_hit_brick(g, r, c)) {
                    hit = true;
                    if (g->status == ZVP_GAME_WIN) {
                        return;
                    }
                    break;
                }
            }
        }

        /* 漏球丢一条命 */
        if (g->ball_y - rad > (float)ZVP_GAME_H) {
            g->lives--;
            if (g->lives <= 0) {
                g->lives = 0;
                g->status = ZVP_GAME_OVER;
                if (g->score > g->best) {
                    g->best = g->score;
                }
                return;
            }
            g->status = ZVP_GAME_READY;
            g->speed = ZVP_GAME_SPEED0;
            game_ball_on_paddle(g);
            return;
        }
    }
}
