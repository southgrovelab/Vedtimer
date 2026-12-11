# Vedtimer

En enkel batteridriven timer. Man ställer in tiden med DIP-switchar (7 minuter per switch), trycker på knappen och får en blinkande lampa och vibrationer när tiden är ute. Den används till exempel för att komma ihåg att lägga in ett nytt vedträ, eller till äggkokning.

![Vedtimer](docs/images/vedtimer_render.png)

## Mappar

| Mapp | Innehåll |
|---|---|
| [`hardware/`](hardware/) | KiCad-projekt: schema, kretskort och tillverkningsfiler till JLCPCB |
| [`firmware/`](firmware/) | Programmet till STM32L010C6T6, färdiga `.hex`-filer och instruktioner för nedladdning |
| [`case/`](case/) | Lådan: Fusion-filer, STEP och STL för 3D-utskrift |
| [`docs/`](docs/) | Bruksanvisning, bilder och datablad |

## Kort om konstruktionen

- **MCU:** STM32L010C6T6, i Stop-läge med RTC mellan larmen
- **Matning:** 3 × AAA via MCP1700 (3,3 V), cirka 2 µA i viloläge
- **Inställning:** DIP-switch 1–6 = tid, switch 8 = vibrationsmotor på/av
- **Signaler:** lysdiod D4 på PB9 och vibrationsmotor via PWM på PA0
- **Programmering:** ST-Link via 14-polig STDC14-kontakt
