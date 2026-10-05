# Vedtimer – firmware

Firmware för Vedtimer-kortet med STM32L010C6T6 (schema Rev C).

## Funktion

| Händelse | Vad som händer |
|---|---|
| Batteriet ansluts / reset | D4 blinkar snabbt två gånger. Kortet går sedan till viloläge. |
| Tryck på SW2 | DIP-switch 1–6 läses av: **5 minuter per aktiverad switch**. D4 blinkar en gång som kvittens och nedräkningen startar. |
| Tryck på SW2 utan någon av switch 1–6 aktiverad | D4 blinkar snabbt tre gånger, ingen timer startas. |
| Nytt tryck på SW2 under nedräkningen | Timern startar om med aktuell DIP-inställning. |
| Tiden har gått ut | D4 blinkar med 2 Hz i 10 sekunder. Om DIP-switch 8 är på ger motorn två korta pulser, väntar 2 s och ger två korta pulser till. |
| Tryck på SW2 under larmet | Larmet avbryts direkt. |

DIP-switch 7 används inte. Switch 8 läses av när larmet startar, så den kan ändras under nedräkningen.

Mellan händelserna ligger processorn i Stop-läge med RTC igång (32,768 kHz-kristallen Y1), vilket drar bara några µA.

## Ladda ner programmet till kortet

Färdigbyggda filer finns i [`release/`](release/):

- `vedtimer.hex` – vanlig version (5 **minuter** per switch)
- `vedtimer_test.hex` – testversion (5 **sekunder** per switch), praktisk när man provar kortet

### Med STM32CubeProgrammer

1. Installera [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html) (gratis från ST).
2. Anslut ST-Link till **J2** (14-polig) eller **J3** (5-polig). Sätt i batterierna, eftersom kortet inte får ström från ST-Link.
3. Välj **ST-LINK** uppe till höger och ställ in:
   - **Mode:** `Under reset` (krävs eftersom processorn oftast sover i Stop-läge)
   - **Reset mode:** `Hardware reset`
4. Klicka på **Connect**.
5. Gå till **Erasing & Programming** (andra ikonen till vänster), välj `.hex`-filen, bocka i **Verify programming** och **Run after programming**, och klicka på **Start Programming**.
6. Klicka på **Disconnect**. D4 ska blinka två gånger.

## Statusutskrifter (felsökning)

Firmware skriver korta meddelanden på USART2 (PA9), **9600 baud, 8N1**. Du kan läsa dem på två sätt:

- via ST-Link på J2 (STLINK-V3 har en virtuell COM-port)
- via en USB-UART-adapter (3,3 V) på J1: GND till pinne 1, adapterns TX till pinne 2 (PA10) och adapterns RX till pinne 3 (PA9)

Öppna COM-porten i ett terminalprogram, till exempel PuTTY eller den seriella monitorn i Arduino IDE. Exempel:

```
Vedtimer start
LSE ok
Timer startad: 900 s, motor pa
Larm
```

Om det står `LSE startade inte, anvander LSI` svänger inte kristallen Y1. Timern fungerar ändå, men tiden kan avvika med 10–15 %. Kontrollera i så fall Y1, C9 och C10.

## Ändra inställningar

Alla inställningar finns i [`src/config.h`](src/config.h): minuter per switch, larmtid, blinkfrekvens, motorpulsernas längd och pauser samt PWM-styrka. Efter en ändring byggs en ny `.hex`-fil.

## Bygga själv (valfritt)

Kräver `arm-none-eabi-gcc` och `make`.

```
make            # build/vedtimer.hex
make TEST=1     # testläge, sekunder i stället för minuter
make DEBUG=1    # debugger fungerar även i Stop-läge (drar mer ström)
```

## Filer

- `src/main.c` – programmet
- `src/config.h` – inställningar
- `stm32l010c6.ld` – minneslayout
- `cmsis/` – registerdefinitioner från ST och Arm (Apache-2.0, se licensfilerna i respektive mapp)
