# Vedtimer

**English** | [Svenska](README.sv.md)

A simple battery-powered timer. The time is set with DIP switches, 7 minutes per switch turned on, and started with a push button. When the time is up a light strip around the box flashes and, if enabled, a vibration motor gives a few short pulses. The timer is meant as a reminder to put a new log in the wood stove (*ved* is Swedish for firewood), but works just as well for boiling eggs.

<p align="center"><img src="10_Media/Rendered_Img_400.png" alt="Vedtimer in a green box with the push button on the lid" width="320"></p>

## How it works

| Event | What happens |
|---|---|
| Batteries inserted | The light strip flashes twice, the timer is ready |
| Button pressed | DIP switches 1–6 are read (7 min per switch, max 42 min), the light strip flashes once and the countdown starts |
| Button pressed during countdown | The countdown restarts with the current setting |
| No time set | The light strip flashes three times, no countdown starts |
| Time is up | The light strip flashes at 2 Hz for 10 s; with switch 8 on, the motor gives two short pulses, pauses 2 s, then two more |
| Button pressed during the alarm | The alarm stops |

The full user manual (in Swedish) is in [`07_User_documentation/`](07_User_documentation/).

## Folders

| Folder | Contents |
|---|---|
| [`03_Firmware/`](03_Firmware/) | Firmware for the STM32L010C6T6 (`firmware/`) and ready-built `.hex` files for 5 and 7 minutes per switch |
| [`05_Compliance/`](05_Compliance/) | Datasheets for the components on the board |
| [`06_Production/`](06_Production/) | Prices and manufacturing documents |
| [`07_User_documentation/`](07_User_documentation/) | User manual as PDF, Word and Markdown (Swedish) |
| [`08_KiCAD_files/`](08_KiCAD_files/) | KiCad project per revision, with BOM and JLCPCB manufacturing files under `production/` |
| [`09_3D-files/`](09_3D-files/) | Enclosure and stencil holder for 3D printing |
| [`10_Media/`](10_Media/) | Renders, pictures and sketches |

## Hardware (Rev D)

| Part | Component |
|---|---|
| Microcontroller | STM32L010C6T6, in Stop mode with the RTC running between alarms |
| Clock | 32.768 kHz crystal for the RTC |
| Power | 3 × AAA through an MCP1700 (3.3 V LDO) |
| Current draw | about 2 µA when idle (measured) |
| Time setting | DIP switches 1–6 on PA3–PA7 and PB0; switch 8 (motor on/off) on PA8 |
| Button | SW2 on PC13 |
| Alarm light | LED filament in place of D4, on PB9 through R4 (330 Ω) — see below |
| Vibration motor | Si2304 driven by PWM from PA0, SS14 flyback diode |
| Programming | ST-Link through the 14-pin STDC14 connector (J2) or the 5-pin header (J3) |

## Alarm light: LED filament

Instead of a single LED sticking up through the lid, the alarm light is a flexible LED filament that runs all the way around the box, in the white band just below the lid. The band is the printed spacer `09_3D-files/Mellanlägg_Med_Ljusslinga.stl`.

| | |
|---|---|
| Part | DFRobot Flexible LED Filament, [Mouser 426-FIT0812](https://eu.mouser.com/c/?q=426-FIT0812) ([datasheet](https://www.mouser.com/catalog/additional/DFRobot_FlexibleLEDFilamentChipsPO.pdf)) |
| Length | 260 mm |
| Rating | 3 V, 80 mA |
| Connection | Soldered where D4 was: PB9 → R4 (330 Ω) → filament → GND. No change to the Rev D board or the firmware |

Through R4 the filament gets only a few mA, far below its 80 mA rating. It is therefore dimmer than it could be, but the current stays well within what an STM32 pin may supply. A future revision should drive the filament through a MOSFET, as the vibration motor is driven, to reach full brightness.

The brightness can be adjusted by changing R4, without changing the board:

| R4 | Approximate current | Note |
|---|---|---|
| 330 Ω (default) | a few mA | soft light |
| 150 Ω | about 4–5 mA | clearly brighter |
| 68 Ω | about 8–10 mA | about the most an STM32 pin should supply |

The currents are estimates; measure with a multimeter to be sure. Do not go below about 68 Ω.

The schematic has since been extended for the next board revision: the filament is switched by its own MOSFET (Q3) and the brightness is chosen with jumpers JP1–JP3 (3.9 Ω, 10 Ω or 33 Ω in series).

<p align="center"><img src="10_Media/3D-box.png" alt="Vedtimer with the lid lifted: the LED filament lies in the white band below the lid, and the DIP switch cover is open" width="480"></p>
<p align="center"><em>The LED filament runs in the white band below the lid. The side cover is open to show the DIP switch.</em></p>

<p align="center"><img src="10_Media/PCB.png" alt="The Vedtimer circuit board with DIP switch, connectors and programming headers" width="560"></p>

## Programming the board

1. Connect the ST-Link to J2 and insert the batteries.
2. Open STM32CubeProgrammer, select **ST-LINK** with **Mode: Under reset**, and click **Connect**.
3. Flash `03_Firmware/Vedtimer_7_minuter/vedtimer.hex` under **Erasing & Programming**.

Building and changing the firmware is described in [`03_Firmware/firmware/README.md`](03_Firmware/firmware/README.md) (Swedish). Times, flash patterns and motor pulses are set in `03_Firmware/firmware/src/config.h`.
