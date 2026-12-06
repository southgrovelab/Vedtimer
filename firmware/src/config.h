/*
 * Vedtimer – inställningar
 *
 * Här finns alla värden som styr hur timern beter sig. Ändra här,
 * kör "make" igen och ladda ner den nya .hex-filen till kortet.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---- Timer ------------------------------------------------------------ */

/* Antal minuter som varje aktiverad DIP-switch (1–6) lägger till. */
#define MINUTES_PER_SWITCH      7

/*
 * Testläge: 1 = varje DIP-switch räknas som sekunder i stället för minuter
 * (7 s per switch). Praktiskt när man provar kortet. Sätts normalt via
 * "make TEST=1" i stället för att ändras här.
 */
#ifndef TEST_MODE
#define TEST_MODE               0
#endif

/* ---- Larm ------------------------------------------------------------- */

/* Hur länge larmet pågår innan allt återgår till viloläge (ms). */
#define ALARM_DURATION_MS       10000

/* Blinkfrekvens för lysdiod D4 under larmet (Hz). 2 Hz = 250 ms på, 250 ms av. */
#define LED_BLINK_HZ            2

/*
 * Motormönster (om DIP-switch 8 är på):
 *   puls – paus – puls – lång paus – puls – paus – puls – klart
 */
#define MOTOR_PULSE_MS          200     /* längd på en vibrationspuls     */
#define MOTOR_PULSE_GAP_MS      200     /* paus mellan två pulser          */
#define MOTOR_GROUP_PAUSE_MS    2000    /* paus mellan de två pulsparen    */

/* PWM till motorn på PA0. 100 % = full styrka (3,3 V). */
#define MOTOR_PWM_HZ            20000
#define MOTOR_DUTY_PERCENT      100

/* ---- Lysdiod D4 ------------------------------------------------------- */

/* Port och pinne för lysdioden som blinkar vid larm (stift 46 = PB9). */
#define LED_PORT                GPIOB
#define LED_PIN                 9U

/* ---- Knapp ------------------------------------------------------------ */

/* Avstudsningstid för SW2 (ms). */
#define DEBOUNCE_MS             30

/* ---- Felsökning ------------------------------------------------------- */

/*
 * 1 = skriv statusmeddelanden på USART2 (PA9, 9600 baud, 8N1).
 * Syns via ST-Link (J2) eller en USB-UART-adapter på J1.
 */
#ifndef LOG_ENABLED
#define LOG_ENABLED             1
#endif

/*
 * 1 = låt debuggern vara ansluten även i Stop-läge. Drar mer ström,
 * använd bara vid felsökning ("make DEBUG=1").
 */
#ifndef DEBUG_IN_STOP
#define DEBUG_IN_STOP           0
#endif

/* ---- Klockor ---------------------------------------------------------- */

/* Max väntetid på att 32,768 kHz-kristallen (LSE) startar. */
#define LSE_TIMEOUT_MS          3000

/* LSE-drivstyrka 0–3 (0 = lägst, 3 = högst). 2 = medium-high. */
#define LSE_DRIVE               2

/* Ungefärlig frekvens för interna LSI, används bara om kristallen inte startar. */
#define LSI_HZ                  37000

#endif /* CONFIG_H */
