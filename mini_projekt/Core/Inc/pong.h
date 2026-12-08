/* pong.h - Pong jatek logika (hardverfuggetlen) */
#ifndef PONG_H
#define PONG_H

#include <stdint.h>

typedef enum {
    PONG_EVT_NONE = 0,
    PONG_EVT_HIT,          /* labda uton pattant */
    PONG_EVT_GOAL_PLAYER,  /* a jatekos (bal) golt lott */
    PONG_EVT_GOAL_CPU      /* a CPU (jobb) golt lott */
} pong_event_t;

typedef struct {
    int bx, by;          /* labda pozicio */
    int vx, vy;          /* labda sebesseg (pixel / tick) */
    int py;              /* jatekos uto teteje */
    int cy;              /* CPU uto teteje */
    uint8_t score_p;
    uint8_t score_c;
    uint8_t hits;        /* utesek szama az aktualis labdameneten */
    uint8_t game_over;
    uint16_t serve_delay;/* tick-ek a kovetkezo adogatasig */
    uint8_t cpu_div;     /* CPU lassitas szamlalo */
} pong_t;

void pong_init(pong_t *g);
/* pos: a jatekos uto helyzete 0..4095 (kalibralt ADC). Tick-enkent egyszer hivando. */
pong_event_t pong_step(pong_t *g, uint16_t pos_p1, uint16_t pos_p2);
void pong_draw(const pong_t *g);   /* framebufferbe rajzol, ssd1306_update() kell utana */

#endif
