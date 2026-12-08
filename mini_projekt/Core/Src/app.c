/* app.c - Pong alkalmazas

- I2C: SSD1306 OLED kijelzo
- ADC: potenciometer -> jatekos uto (kalibralva, szurve)
- TIMER: 100 Hz megszakitas -> jatek ido-alap
- UART: idobelyeges naplo (golok, eredmeny)
- GPIO: LED visszajelzes golnal, gomb az uj jatekhoz
*/

#include "app.h"

#include "app_config.h"

#include "main.h"

#include "ssd1306.h"

#include "pong.h"

#include <stdio.h>

#include <string.h>



extern I2C_HandleTypeDef APP_I2C;

#if APP_USE_ADC

extern ADC_HandleTypeDef APP_ADC;

#endif

extern TIM_HandleTypeDef APP_TIM;

#if APP_USE_UART

extern UART_HandleTypeDef APP_UART;

#endif



static volatile uint32_t s_ticks; /* a timer ISR noveli */

static pong_t s_game;

static uint32_t s_led_off_at; /* 0 = LED nem villan */

#if APP_USE_ADC

static uint16_t s_pot_filt;

#endif



/* ---------- UART ---------- */

static void uart_print(const char *s)

{

#if APP_USE_UART

HAL_UART_Transmit(&APP_UART, (uint8_t *)s, (uint16_t)strlen(s), 50);

#else

(void)s;

#endif

}



static void uart_log(const char *msg)

{

char buf[96];

uint32_t t = HAL_GetTick() / 1000;

snprintf(buf, sizeof(buf), "[%02lu:%02lu] %s\r\n",

(unsigned long)(t / 60), (unsigned long)(t % 60), msg);

uart_print(buf);

}



/* ---------- ADC + kalibracio ---------- */

#if APP_USE_ADC

static uint16_t adc_read_raw(void)

{

uint16_t v = 0;

HAL_ADC_Start(&APP_ADC);

if (HAL_ADC_PollForConversion(&APP_ADC, 5) == HAL_OK)

v = (uint16_t)HAL_ADC_GetValue(&APP_ADC);

HAL_ADC_Stop(&APP_ADC);

return v;

}



static uint16_t pot_calibrate(uint16_t raw)

{

int32_t v = raw;

if (v < POT_RAW_MIN) v = POT_RAW_MIN;

if (v > POT_RAW_MAX) v = POT_RAW_MAX;

v = (v - POT_RAW_MIN) * 4095 / (POT_RAW_MAX - POT_RAW_MIN);

#if POT_INVERT

v = 4095 - v;

#endif

/* egyszeru atlagolo szuro a remeges ellen */

s_pot_filt = (uint16_t)((s_pot_filt * 3u + (uint32_t)v) / 4u);

return s_pot_filt;

}



static uint16_t input_position(void)

{

uint16_t raw = adc_read_raw();

#if POT_CAL_MODE

/* Kalibracios mod: nyers ADC ertek kijelzese */

char buf[32];

snprintf(buf, sizeof(buf), "ADC: %4u", raw);

ssd1306_clear();

ssd1306_string(4, 4, "KALIBRACIO", 1);

ssd1306_string(4, 24, buf, 2);

ssd1306_update();

uart_log(buf);

HAL_Delay(200);

#endif

return pot_calibrate(raw);

}

#else

/* Gombos vezerles, amig nincs ADC */

static uint16_t input_position(void)

{

static int32_t pos = 2048;

const int32_t step = 80;

(void)step;

#ifdef BTN1_Pin

if (HAL_GPIO_ReadPin(BTN1_GPIO_Port, BTN1_Pin) == BTN_ACTIVE_STATE) pos -= step;

#endif

#ifdef BTN5_Pin

if (HAL_GPIO_ReadPin(BTN5_GPIO_Port, BTN5_Pin) == BTN_ACTIVE_STATE) pos += step;

#endif

if (pos < 0) pos = 0;

if (pos > 4095) pos = 4095;

return (uint16_t)pos;

}

#endif



/* ---------- LED ---------- */

static void led_flash(uint32_t ms)

{

#ifdef LED1_Pin

HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);

#endif

s_led_off_at = HAL_GetTick() + ms;

if (s_led_off_at == 0) s_led_off_at = 1;

}



static void led_service(void)

{

if (s_led_off_at && (int32_t)(HAL_GetTick() - s_led_off_at) >= 0) {

#ifdef LED1_Pin

HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);

#endif

s_led_off_at = 0;

}

}



/* ---------- Jatek esemenyek ---------- */

static void handle_event(pong_event_t e)

{

char msg[64];

switch (e) {

case PONG_EVT_HIT:

led_flash(30);

break;

case PONG_EVT_GOAL_PLAYER:

case PONG_EVT_GOAL_CPU:

led_flash(500);

snprintf(msg, sizeof(msg), "GOL! (%s) Jatekos %u - %u CPU",

e == PONG_EVT_GOAL_PLAYER ? "jatekos" : "CPU",

s_game.score_p, s_game.score_c);

uart_log(msg);

if (s_game.game_over)

uart_log(s_game.score_p > s_game.score_c ? "VEGE: a jatekos nyert!"

: "VEGE: a CPU nyert.");

break;

default:

break;

}

}



/* ---------- Publikus fuggvenyek ---------- */

void app_init(void)

{

uart_print("\r\n=== STM32 PONG ===\r\n");



if (ssd1306_init(&APP_I2C) != HAL_OK)

uart_log("HIBA: az OLED nem valaszol (I2C cim 0x3C?, bekotes?)");

else

uart_log("OLED OK");



#if APP_USE_ADC

s_pot_filt = pot_calibrate(adc_read_raw());

#endif

pong_init(&s_game);



HAL_TIM_Base_Start_IT(&APP_TIM);

uart_log("Jatek indul. Tekerd a potmetert!");

}



void app_loop(void)

{

#if APP_USE_ADC && POT_CAL_MODE

input_position(); /* kalibracios mod: csak kijelzes */

return;

#endif

uint16_t pos = input_position();



/* Annyi jateklepes, ahany timer tick eltelt a legutobbi rajzolas ota */

__disable_irq();

uint32_t n = s_ticks;

s_ticks = 0;

__enable_irq();

if (n > 5) n = 5;

while (n--)

handle_event(pong_step(&s_game, pos));



/* Uj jatek gombbal, ha vege */

if (s_game.game_over &&

HAL_GPIO_ReadPin(BTN_PORT, BTN_PIN) == BTN_ACTIVE_STATE) {

pong_init(&s_game);

uart_log("Uj jatek");

}



led_service();



pong_draw(&s_game);

ssd1306_update(); /* ~23 ms 400 kHz-en -> ~40 FPS */

}



/* Timer megszakitas (HAL callback) */

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)

{

if (htim->Instance == APP_TIM.Instance)

s_ticks++;

}
