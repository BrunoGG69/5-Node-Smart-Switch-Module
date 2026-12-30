# 5-Node Smart Switch Module

[![View PCB on KiCanvas](https://hack.club/pcb-badge)](https://kicanvas.org/?repo=https://github.com/BrunoGG69/5-Node-Smart-Switch-Module/tree/main/pcb)

![Exploded view](assets/images/renders/case-exploded-studio.jpg)
![Assembled board and case](assets/images/collage/build.jpg)


I am building a smart switch module that fits behind my existing wall switches. For this project, I had a few requirements:
- Has to control 5 lights from one board
- The normal wall switches need to keep working
- Has to work with Home Assistant over Zigbee
- Every part has to be through-hole, so I can solder it by hand

> [!WARNING]
> **This board runs on mains voltage and can kill you.** Turn off the breaker before touching it and get the wiring checked by a qualified electrician. This is a hobby project and has no safety certification.

## Why I made this
I wanted to make my lights smart without replacing the wall switches. With this module the switches still work like normal, even
if Zigbee or Home Assistant is down, and I can also control every light from my phone.

## Features
- 5 relay outputs and 5 wall switch inputs
- Seeed Studio XIAO ESP32-C6 with Zigbee (works with Zigbee2MQTT)
- Also acts as a Zigbee router, so it extends the network
- Remembers which lights were on after a power cut
- Zero-cross detection, to switch the relays close to 0 V
- Slots cut in the PCB between the mains side and the low voltage side
- 3D printed snap-fit case

## 3D Model
![Case](assets/images/collage/case.png)
![PCB Front and Back](assets/images/collage/pcb_front_back.png)


The case is 78.8 x 68.8 x 28.2 mm. The top slides down and clips onto the bottom.

- STEP files: `cad/Case-Top.step` and `cad/Case-Bottom.step`
- Bambu Studio project: `cad/3D-PRINT-FILE.3mf`
- Print the top with the logo side on the bed. No supports needed.
- Use PETG for the final case, as PLA can go soft inside a warm wall box.

## PCB

<table>
  <tr><th>Schematic</th><th>PCB layout</th><th>PCB (front)</th></tr>
  <tr>
    <td><img src="assets/images/screenshots/sch-1.png" width="300"></td>
    <td><img src="assets/images/screenshots/pcb-layout.png" width="300"></td>
    <td><img src="assets/images/screenshots/pcb-front.png" width="300"></td>
  </tr>
</table>

The board is 75 x 65 mm with 2 copper layers.

- KiCad project: `pcb/5-Node-Smart-Switch-Module.kicad_pro`
- Schematic PDF: `assets/schematic/5-Node-Smart-Switch-Module.pdf`
- Gerbers: `pcb/production/gerber.zip`
- The XIAO footprint comes from Seeed's [OPL_Kicad_Library](https://github.com/Seeed-Studio/OPL_Kicad_Library)

<details>
<summary><b>Connectors</b></summary>

| Connector | Pin 1 | Pin 2 | Side |
|---|---|---|---|
| J1 | Live in | Neutral | Mains |
| J2 | Output 1 | Output 2 | Mains |
| J3 | Output 3 | Output 4 | Mains |
| J4 | Output 5 | Not connected | Mains |
| J5 | Switch 2 | Switch 1 | 3.3 V |
| J6 | Switch 4 | Switch 3 | 3.3 V |
| J7 | GND (shared by all switches) | Switch 5 | 3.3 V |

- The wall switches connect to the 3.3 V side only. **Never connect mains to J5, J6 or J7.**
- The fuse on the board (F1) does not protect the relay outputs. Add a 2 A fuse in the live wire going to J1.
- Use it for lights only, not for sockets or heavy appliances.

</details>

<details>
<summary><b>Pin map</b></summary>

| Signal | XIAO pin | GPIO |
|---|---|---|
| Relay 1 to 5 | D0, D1, D2, D3, D4 | 0, 1, 2, 21, 22 |
| Switch 1 to 5 | D5, D7, D8, D9, D10 | 23, 17, 19, 20, 18 |
| Zero-cross | D6 | 16 |

Relays turn on when the pin is HIGH. Switches read LOW when they are closed.

</details>

<details>
<summary><b>Parts</b></summary>

| Part | Quantity |
|---|---|
| Seeed Studio XIAO ESP32-C6 | 1 |
| Hi-Link HLK-5M05 power supply | 1 |
| Hongfa HF46F/5-HS1T relay | 5 |
| ULN2003A relay driver (DIP-16) | 1 |
| PC817 optocoupler (DIP-4) | 1 |
| 2-way screw terminal, 5.08 mm | 7 |
| 5 x 20 mm fuse with clips | 1 |
| Varistor, 7 mm disc | 1 |
| 1N4148 diode | 1 |
| 1k resistor | 6 |
| 10k resistor | 6 |
| 47k 0.5 W resistor | 2 |
| 100 nF ceramic capacitor | 6 |
| 220 uF electrolytic capacitor | 1 |

</details>

## Firmware

- Source: `firmware/firmware.ino`
- Flashing:
  1. Install the **esp32** boards package by Espressif in Arduino IDE. I used version 3.3.13.
  2. Select **XIAO_ESP32C6** as the board.
  3. In **Tools**, set **USB CDC On Boot** to `Enabled`, **Zigbee Mode** to `Zigbee ZCZR (coordinator/router)` and **Partition Scheme** to `Zigbee ZCZR 4MB with spiffs`.
  4. Disconnect the mains, plug in USB and upload. **Never connect USB and mains at the same time.**
  5. Turn on **Permit join** in Zigbee2MQTT and wait for the module to show up.
- To pair it again, hold the **BOOT** button on the XIAO for 3 seconds.

The firmware uses the XIAO's external antenna, so connect one before pairing.

## Repository Structure
```
5-Node-Smart-Switch-Module/
├── README.md
├── assets/
│   ├── images/                  renders and screenshots
│   └── schematic/               schematic as a PDF
├── cad/
│   ├── Case-Top.step
│   ├── Case-Bottom.step
│   └── 3D-PRINT-FILE.3mf        both case parts, ready for Bambu Studio
├── firmware/
│   └── firmware.ino             Arduino sketch
└── pcb/
    ├── 5-Node-Smart-Switch-Module.kicad_pro
    ├── 5-Node-Smart-Switch-Module.kicad_sch
    ├── 5-Node-Smart-Switch-Module.kicad_pcb
    ├── 5-Node-Smart-Switch-Module.kicad_dru   clearance rules for the mains side
    ├── fabrication-toolkit-options.json
    ├── 3D/                      XIAO ESP32-C6 3D model
    └── production/
        ├── gerber.zip           gerbers + drill files
        ├── bom.csv
        ├── positions.csv
        ├── designators.csv
        └── netlist.ipc
```
