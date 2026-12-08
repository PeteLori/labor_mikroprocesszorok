/* pong.c - Pong jatek logika */

#include "pong.h"

#include "ssd1306.h"

#include "app_config.h"



#define W SSD1306_WIDTH

#define H SSD1306_HEIGHT

#define TOP 10 /* felso 10 sor: pontszam */

#define PAD_H 14

#define PAD_W 2

#define BALL 2

#define P_X 2 /* jatekos uto x */

#define C_X (W - 2 - PAD_W) /* CPU uto x */

#define SERVE_TICKS (GAME_TICK_HZ * 6 / 10) /* 0.6 s szunet adogatas elott */

#define MAX_VX 3

#ifndef CPU_DIV

#define CPU_DIV 1 /* 1 = nehez, 2 = konnyu */

#endif



static int clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }



static void serve(pong_t *g, int dir)

{

g->bx = W / 2 - 1;

g->by = (TOP + H) / 2;

g->vx = dir;

g->vy = ((g->score_p + g->score_c) & 1) ? 1 : -1;

g->hits = 0;

g->serve_delay = SERVE_TICKS;

}



void pong_init(pong_t *g)

{

g->score_p = g->score_c = 0;

g->game_over = 0;

g->py = g->cy = (TOP + H - PAD_H) / 2;

g->cpu_div = 0;

serve(g, 1);

}



/* Az uto melyik reszen talalt -> fuggoleges sebesseg (-2..2) */

static int bounce_vy(int ball_y, int pad_y)

{

int rel = (ball_y + BALL / 2) - (pad_y + PAD_H / 2); /* kb. -8..8 */

int vy = rel / 3;

if (vy == 0) vy = (rel < 0) ? -1 : 1;

return clamp(vy, -2, 2);

}



static void speed_up(pong_t *g)

{

g->hits++;

if (g->hits % 4 == 0) { /* minden 4. utes utan gyorsul */

int s = (g->vx < 0) ? -g->vx : g->vx;

if (s < MAX_VX) g->vx += (g->vx < 0) ? -1 : 1;

}

}



pong_event_t pong_step(pong_t *g, uint16_t pos)

{

pong_event_t evt = PONG_EVT_NONE;

if (g->game_over) return evt;



/* Jatekos uto: ADC -> pozicio */

g->py = TOP + (int)((uint32_t)pos * (H - TOP - PAD_H) / 4095u);



/* CPU uto: koveti a labdat, CPU_DIV tick-enkent lep 1 pixelt (nehezseg) */

if (++g->cpu_div >= CPU_DIV) {

g->cpu_div = 0;

int center = g->cy + PAD_H / 2;

int target = (g->vx > 0) ? g->by + BALL / 2 : (TOP + H) / 2;

if (target > center + 1) g->cy++;

else if (target < center - 1) g->cy--;

g->cy = clamp(g->cy, TOP, H - PAD_H);

}



if (g->serve_delay) { g->serve_delay--; return evt; }



/* Labda mozgas */

g->bx += g->vx;

g->by += g->vy;



if (g->by <= TOP) { g->by = TOP; g->vy = -g->vy; }

if (g->by >= H - BALL) { g->by = H - BALL; g->vy = -g->vy; }



/* Utkozes a jatekos utovel */

if (g->vx < 0 && g->bx <= P_X + PAD_W && g->bx + BALL >= P_X &&

g->by + BALL >= g->py && g->by <= g->py + PAD_H) {

g->bx = P_X + PAD_W;

g->vx = -g->vx;

g->vy = bounce_vy(g->by, g->py);

speed_up(g);

evt = PONG_EVT_HIT;

}



/* Utkozes a CPU utovel */

if (g->vx > 0 && g->bx + BALL >= C_X && g->bx <= C_X + PAD_W &&

g->by + BALL >= g->cy && g->by <= g->cy + PAD_H) {

g->bx = C_X - BALL;

g->vx = -g->vx;

g->vy = bounce_vy(g->by, g->cy);

speed_up(g);

evt = PONG_EVT_HIT;

}



/* Gol */

if (g->bx < 0) {

g->score_c++;

evt = PONG_EVT_GOAL_CPU;

serve(g, -1); /* a jatekos fele adogat */

} else if (g->bx > W - BALL) {

g->score_p++;

evt = PONG_EVT_GOAL_PLAYER;

serve(g, 1);

}



if (g->score_p >= WIN_SCORE || g->score_c >= WIN_SCORE)

g->game_over = 1;



return evt;

}



void pong_draw(const pong_t *g)

{

char s[4];

ssd1306_clear();



/* Pontszam */

s[0] = (char)('0' + g->score_p % 10); s[1] = 0;

ssd1306_string(46, 1, s, 1);

s[0] = (char)('0' + g->score_c % 10);

ssd1306_string(78, 1, s, 1);

ssd1306_fill_rect(0, TOP - 1, W, 1, 1); /* felso vonal */



if (g->game_over) {

const char *msg = (g->score_p > g->score_c) ? "NYERTEL!" : "CPU NYERT";

int len = (g->score_p > g->score_c) ? 8 : 9;

ssd1306_string((W - len * 12) / 2, 22, msg, 2);

ssd1306_string((W - 15 * 6) / 2, 50, "GOMB = UJ JATEK", 1);

return;

}



/* Szaggatott kozepvonal */

for (int y = TOP; y < H; y += 4)

ssd1306_fill_rect(W / 2 - 1, y, 1, 2, 1);



/* Utok es labda */

ssd1306_fill_rect(P_X, g->py, PAD_W, PAD_H, 1);

ssd1306_fill_rect(C_X, g->cy, PAD_W, PAD_H, 1);

ssd1306_fill_rect(g->bx, g->by, BALL, BALL, 1);

}

