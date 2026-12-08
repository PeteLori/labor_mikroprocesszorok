/* app_config.h - Pong projekt beallitasai
 * Itt kell atirni, ha a CubeMX mas neveket generalt.
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* --- Periferia handle-ok (a CubeMX altal generalt nevek a main.c-ben) --- */
#define APP_I2C   hi2c1    /* OLED (SSD1306) */
#define APP_ADC   hadc1    /* potenciometer */

/* ADC: 1 = potmeteres uto (ADC1 kell a CubeMX-ben),
 *      0 = gombos uto: BTN1 (PD8) fel, BTN5 (PB12) le */
#define APP_USE_ADC   0
#define APP_TIM   htim6    /* jatek ido-alap, 100 Hz megszakitas */

/* UART naplozas: 1 = be (kell egy USART a CubeMX-ben), 0 = ki */
#define APP_USE_UART  0
#define APP_UART  huart1   /* soros naplozas, 115200 8N1 */

/* --- LED es gomb: CubeMX-ben a labra jobb klikk -> Enter User Label ---
 * Panel F405: BTN1=PD8 (fel), BTN2=PB15 (bal), BTN3=PB14 (kozep),
 *             BTN4=PB13 (jobb), BTN5=PB12 (le)
 * A LED opcionalis: ha nincs LED1 User Label, a LED-kod kimarad.
 */
#define BTN_PORT  BTN3_GPIO_Port     /* kozepso gomb = uj jatek */
#define BTN_PIN   BTN3_Pin
#define BTN_ACTIVE_STATE  GPIO_PIN_SET     /* Pull-down eseten lenyomva = 1.
                                              Ha nem reagal: GPIO_PIN_RESET */

/* --- Potenciometer kalibracio ---
 * 1. Allitsd POT_CAL_MODE-ot 1-re, forditsd le, toltsd fel.
 * 2. Tekerd a potit ket vegallasba, olvasd le a nyers erteket (OLED / UART).
 * 3. Ird be ide a min/max erteket, POT_CAL_MODE vissza 0-ra.
 */
#define POT_CAL_MODE  0
#define POT_RAW_MIN   30
#define POT_RAW_MAX   4060
#define POT_INVERT    0        /* 1 = forditott iranyu uto */

/* --- Jatek --- */
#define GAME_TICK_HZ  100      /* a timer megszakitas frekvenciaja */
#define WIN_SCORE     5        /* ennyi golig tart egy jatek */

#endif
