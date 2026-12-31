#include "zvp_game.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int nearf(float a, float b, float eps)
{
    return fabsf(a - b) <= eps;
}

static void setup_playing(zvp_game_t *g, float bx, float by, float vx, float vy)
{
    zvp_game_init(g);
    g->status = ZVP_GAME_PLAYING;
    g->speed = sqrtf(vx * vx + vy * vy);
    g->ball_x = bx;
    g->ball_y = by;
    g->vx = vx;
    g->vy = vy;
}

static void test_init_and_launch(void)
{
    zvp_game_t g;
    zvp_game_init(&g);
    assert(g.status == ZVP_GAME_READY);
    assert(g.lives == ZVP_GAME_LIVES);
    assert(g.bricks_left == ZVP_GAME_ROWS * ZVP_GAME_COLS);
    assert(g.score == 0 && g.best == 0);
    assert(nearf(g.paddle_x, (float)(ZVP_GAME_W - ZVP_GAME_PADDLE_W) * 0.5f, 0.01f));
    assert(nearf(g.ball_y, (float)ZVP_GAME_PADDLE_Y - (float)ZVP_GAME_BALL_R, 0.01f));

    g.best = 120;
    zvp_game_reset(&g);
    assert(g.best == 120); /* best survives reset */
    assert(g.status == ZVP_GAME_READY);

    zvp_game_launch(&g);
    assert(g.status == ZVP_GAME_PLAYING);
    assert(g.vy < -100.0f);
    assert(nearf(sqrtf(g.vx * g.vx + g.vy * g.vy), ZVP_GAME_SPEED0, 1.0f));

    /* launch is a no-op unless READY */
    float vx = g.vx;
    zvp_game_launch(&g);
    assert(g.vx == vx);
}

static void test_paddle_control(void)
{
    zvp_game_t g;
    zvp_game_init(&g);
    zvp_game_set_paddle_center(&g, -100.0f);
    assert(g.paddle_x == 0.0f);
    zvp_game_set_paddle_center(&g, 9999.0f);
    assert(g.paddle_x == (float)(ZVP_GAME_W - ZVP_GAME_PADDLE_W));
    zvp_game_step(&g, 0.0f);
    assert(nearf(g.ball_x, g.paddle_x + ZVP_GAME_PADDLE_W * 0.5f, 0.01f));

    zvp_game_move_paddle(&g, -40.0f);
    assert(nearf(g.paddle_x, (float)(ZVP_GAME_W - ZVP_GAME_PADDLE_W) - 40.0f, 0.01f));
}

static void test_paddle_bounce(void)
{
    zvp_game_t g;
    zvp_game_init(&g);
    g.status = ZVP_GAME_PLAYING;
    g.speed = 320.0f;
    g.vx = 0.0f;
    g.vy = 200.0f;
    g.ball_x = g.paddle_x + ZVP_GAME_PADDLE_W * 0.75f;
    g.ball_y = (float)ZVP_GAME_PADDLE_Y - ZVP_GAME_BALL_R + 1.0f;
    zvp_game_step(&g, 0.01f);
    assert(g.vy < 0.0f);
    assert(g.vx > 0.0f); /* hit right of center -> rightwards */
    assert(g.ball_y < (float)ZVP_GAME_PADDLE_Y - ZVP_GAME_BALL_R);
    assert(g.ball_y > (float)ZVP_GAME_PADDLE_Y - ZVP_GAME_BALL_R - 5.0f);
    assert(nearf(sqrtf(g.vx * g.vx + g.vy * g.vy), g.speed, 0.5f));
}

static void test_wall_bounce(void)
{
    zvp_game_t g;
    setup_playing(&g, (float)ZVP_GAME_BALL_R + 0.5f, 150.0f, -240.0f, -160.0f);
    zvp_game_step(&g, 0.01f);
    assert(g.vx > 0.0f);
    assert(g.ball_x >= (float)ZVP_GAME_BALL_R);

    setup_playing(&g, 300.0f, (float)ZVP_GAME_PLAY_TOP + ZVP_GAME_BALL_R + 0.5f, 100.0f, -200.0f);
    zvp_game_step(&g, 0.01f);
    assert(g.vy > 0.0f);
    assert(g.ball_y >= (float)ZVP_GAME_PLAY_TOP + ZVP_GAME_BALL_R);
}

static void test_brick_hit_score_and_win(void)
{
    zvp_game_t g;
    zvp_game_init(&g);
    int c = 3, r = ZVP_GAME_ROWS - 1;
    float bx = (float)(ZVP_GAME_BRICK_X + c * (ZVP_GAME_BRICK_W + ZVP_GAME_BRICK_GAP_X) +
                       ZVP_GAME_BRICK_W / 2);
    float by = (float)(ZVP_GAME_BRICK_Y + r * (ZVP_GAME_BRICK_H + ZVP_GAME_BRICK_GAP_Y) +
                       ZVP_GAME_BRICK_H) +
               (float)ZVP_GAME_BALL_R + 1.0f;
    setup_playing(&g, bx, by, 0.0f, -200.0f);
    zvp_game_step(&g, 0.02f);
    assert(g.bricks[r][c] == 0u);
    assert(g.bricks_left == ZVP_GAME_ROWS * ZVP_GAME_COLS - 1);
    assert(g.score == 10);
    assert(g.vy > 0.0f); /* bounced down off brick bottom */
    assert(g.speed > 200.0f);

    /* last brick -> WIN */
    zvp_game_t w;
    zvp_game_init(&w);
    memset(w.bricks, 0, sizeof(w.bricks));
    w.bricks[r][c] = 1u;
    w.bricks_left = 1;
    w.status = ZVP_GAME_PLAYING;
    w.speed = 200.0f;
    w.vx = 0.0f;
    w.vy = -200.0f;
    w.ball_x = bx;
    w.ball_y = by;
    zvp_game_step(&w, 0.02f);
    assert(w.status == ZVP_GAME_WIN);
    assert(w.bricks_left == 0);
    assert(w.score == 10);
    assert(w.best == 10);
}

static void test_life_loss_and_game_over(void)
{
    zvp_game_t g;
    zvp_game_init(&g);
    g.score = 42;
    for (int life = ZVP_GAME_LIVES; life > 1; --life) {
        g.status = ZVP_GAME_PLAYING;
        g.speed = 200.0f;
        g.vx = 0.0f;
        g.vy = 200.0f;
        g.ball_x = 320.0f;
        g.ball_y = (float)(ZVP_GAME_H + ZVP_GAME_BALL_R) - 1.0f;
        zvp_game_step(&g, 0.01f);
        assert(g.status == ZVP_GAME_READY);
        assert(g.lives == life - 1);
        assert(nearf(g.ball_y, (float)ZVP_GAME_PADDLE_Y - ZVP_GAME_BALL_R, 0.01f));
    }
    /* one more miss -> GAME_OVER, best updated */
    g.status = ZVP_GAME_PLAYING;
    g.speed = 200.0f;
    g.vx = 0.0f;
    g.vy = 200.0f;
    g.ball_x = 320.0f;
    g.ball_y = (float)(ZVP_GAME_H + ZVP_GAME_BALL_R) - 1.0f;
    zvp_game_step(&g, 0.01f);
    assert(g.status == ZVP_GAME_OVER);
    assert(g.lives == 0);
    assert(g.best == 42);
}

int main(void)
{
    test_init_and_launch();
    test_paddle_control();
    test_paddle_bounce();
    test_wall_bounce();
    test_brick_hit_score_and_win();
    test_life_loss_and_game_over();
    printf("zvp_game_tests: OK\n");
    return 0;
}
