# Vedtimer

[English](README.md) | **Svenska**

En enkel batteridriven timer. Tiden ställs in med DIP-switchar, 7 minuter per påslagen switch, och startas med en knapp. När tiden är ute blinkar en ljusslinga runt lådan och, om man vill, ger en vibrationsmotor några korta pulser. Timern är tänkt för att påminna om att lägga in ett nytt vedträ i vedspisen, men fungerar lika bra vid äggkokning.

<p align="center"><img src="10_Media/Rendered_Img_400.png" alt="Vedtimer i grön låda med knappen på locket" width="320"></p>

## Funktion

| Händelse | Vad som händer |
|---|---|
| Batterierna sätts i | Ljusslingan blinkar två gånger, timern är redo |
| Tryck på knappen | DIP-switch 1–6 läses av (7 min per switch, max 42 min), ljusslingan blinkar en gång och nedräkningen startar |
| Tryck under nedräkningen | Nedräkningen börjar om med aktuell inställning |
| Ingen tid inställd | Ljusslingan blinkar tre gånger, ingen nedräkning startar |
| Tiden är ute | Ljusslingan blinkar med 2 Hz i 10 s; med switch 8 på ger motorn två korta pulser, paus 2 s, två korta pulser till |
| Tryck under larmet | Larmet stängs av |

Hela bruksanvisningen finns i [`07_User_documentation/`](07_User_documentation/).

## Mappar

| Mapp | Innehåll |
|---|---|
| [`03_Firmware/`](03_Firmware/) | Programmet till STM32L010C6T6 (`firmware/`) och färdiga `.hex`-filer för 5 och 7 minuter per switch |
| [`05_Compliance/`](05_Compliance/) | Datablad för komponenterna på kortet |
| [`06_Production/`](06_Production/) | Priser och underlag för tillverkning |
| [`07_User_documentation/`](07_User_documentation/) | Bruksanvisning som PDF, Word och Markdown |
| [`08_KiCAD_files/`](08_KiCAD_files/) | KiCad-projektet per revision, med BOM och tillverkningsfiler till JLCPCB under `production/` |
| [`09_3D-files/`](09_3D-files/) | Lådan och stencilhållaren för 3D-utskrift |
| [`10_Media/`](10_Media/) | Renderingar, bilder och skisser |

## Hårdvara (Rev D)

| Del | Komponent |
|---|---|
| Mikrokontroller | STM32L010C6T6, i Stop-läge med RTC mellan larmen |
| Klocka | 32,768 kHz-kristall för RTC |
| Matning | 3 × AAA via MCP1700 (3,3 V LDO) |
| Strömförbrukning | cirka 2 µA i viloläge (uppmätt) |
| Tidsinställning | DIP-switch 1–6 på PA3–PA7 och PB0; switch 8 (motor på/av) på PA8 |
| Knapp | SW2 på PC13 |
| Larmljus | LED-filament i stället för D4, på PB9 via R4 (330 Ω), se nedan |
| Vibrationsmotor | Si2304 med PWM från PA0, frihjulsdiod SS14 |
| Programmering | ST-Link via 14-polig STDC14-kontakt (J2) eller 5-polig (J3) |

## Larmljus: LED-filament

I stället för en lysdiod som sticker upp genom locket är larmljuset ett böjligt LED-filament som går runt hela lådan, i det ljusa bandet strax under locket. Bandet är det utskrivna mellanlägget `09_3D-files/Mellanlägg_Med_Ljusslinga.stl`.

| | |
|---|---|
| Komponent | DFRobot Flexible LED Filament, [Mouser 426-FIT0812](https://eu.mouser.com/c/?q=426-FIT0812) ([datablad](https://www.mouser.com/catalog/additional/DFRobot_FlexibleLEDFilamentChipsPO.pdf)) |
| Längd | 260 mm |
| Märkdata | 3 V, 80 mA |
| Inkoppling | Lött där D4 satt: PB9 → R4 (330 Ω) → filament → GND. Kortet (Rev D) och programmet är oförändrade |

Via R4 får filamentet bara några mA, långt under märkströmmen 80 mA. Det lyser därför svagare än det kan, men strömmen ligger väl inom vad en STM32-pinne klarar. En framtida revision bör driva filamentet via en MOSFET, på samma sätt som vibrationsmotorn, för att få full ljusstyrka.

Ljusstyrkan kan justeras genom att byta R4, utan att ändra kortet:

| R4 | Ungefärlig ström | Kommentar |
|---|---|---|
| 330 Ω (standard) | några mA | behagligt ljus |
| 150 Ω | cirka 4–5 mA | tydligt starkare |
| 68 Ω | cirka 8–10 mA | ungefär max för vad en STM32-pinne bör leverera |

Strömmarna är uppskattningar. Mät gärna med en multimeter för att vara säker. Gå inte under cirka 68 Ω.

Schemat har sedan dess byggts ut inför nästa kortrevision: filamentet slås på och av med en egen MOSFET (Q3), och ljusstyrkan väljs med byglarna JP1–JP3 (3,9 Ω, 10 Ω eller 33 Ω i serie).

<p align="center"><img src="10_Media/3D-box.png" alt="Vedtimer med locket lyft: LED-filamentet ligger i det vita bandet under locket och luckan till DIP-switchen är öppen" width="480"></p>
<p align="center"><em>LED-filamentet ligger i det vita bandet under locket. Sidoluckan är öppen så att DIP-switchen syns.</em></p>

<p align="center"><img src="10_Media/PCB.png" alt="Vedtimer-kortet med DIP-switch, kontakter och programmeringskontakter" width="560"></p>

## Programmera kortet

1. Anslut ST-Link till J2 och sätt i batterierna.
2. Öppna STM32CubeProgrammer, välj **ST-LINK** med **Mode: Under reset**, och klicka **Connect**.
3. Ladda ner `03_Firmware/Vedtimer_7_minuter/vedtimer.hex` under **Erasing & Programming**.

Mer om att bygga och ändra programmet finns i [`03_Firmware/firmware/README.md`](03_Firmware/firmware/README.md). Tider, blinkmönster och motorpulser ställs in i `03_Firmware/firmware/src/config.h`.
