# 5-Node Smart Switch Module

A Zigbee controller board that fits behind a wall switch plate and switches five mains loads. The existing wall switches stay in use as low-voltage inputs, so they can keep working locally when Zigbee or Home Assistant is down.

Designed in KiCad 10. Every part is through-hole, so the board can be soldered by hand.

> **Warning: this board carries mains voltage.** Touching it while it is powered can kill. Disconnect the supply before working on it, and have the wiring checked by a qualified electrician. This is a hobby design with no safety certification.

## Status

Hardware revision 1.0. The firmware is not in this repository yet.

## Specifications

| | |
|---|---|
| Board | 75 x 65 mm, 2 copper layers, 1.6 mm thick |
| Controller | Seeed Studio XIAO ESP32-C6 |
| Outputs | 5 relays with normally open contacts, switching live |
| Inputs | 5 wall switches, 3.3 V, each closing to GND |
| Power | Hi-Link HLK-5M05, mains to 5 V |
| Other | Mains zero-cross detection through a PC817 optocoupler |
| Isolation | Slots cut between the mains and low-voltage sides |

Fuse F1 protects only the 5 V supply and the varistor. The relay outputs are fed from the live input ahead of the fuse, so they depend on the circuit breaker.

## Connectors

| Connector | Pin 1 | Pin 2 |
|---|---|---|
| J1 | Live in | Neutral |
| J2 | Output 1 | Output 2 |
| J3 | Output 3 | Output 4 |
| J4 | Output 5 | Not connected |
| J5 | Switch 2 | Switch 1 |
| J6 | Switch 4 | Switch 3 |
| J7 | GND (common for all switches) | Switch 5 |

J1 to J4 are mains. J5 to J7 are low voltage.

## Pin map

| Signal | XIAO pin | GPIO |
|---|---|---|
| Relay 1 | D0 | 0 |
| Relay 2 | D1 | 1 |
| Relay 3 | D2 | 2 |
| Relay 4 | D3 | 21 |
| Relay 5 | D4 | 22 |
| Switch 1 | D5 | 23 |
| Zero-cross | D6 | 16 |
| Switch 2 | D7 | 17 |
| Switch 3 | D8 | 19 |
| Switch 4 | D9 | 20 |
| Switch 5 | D10 | 18 |

Relays turn on when the pin is high. Switch inputs read low when the switch is closed.

## Parts

| Reference | Part | Quantity |
|---|---|---|
| U1 | Seeed Studio XIAO ESP32-C6 | 1 |
| U2 | ULN2003A, DIP-16 | 1 |
| U3 | PC817, DIP-4 | 1 |
| U4 | Hi-Link HLK-5M05 | 1 |
| K1-K5 | Hongfa HF46F/5-HS1T relay, 5 V coil | 5 |
| F1 | 5 x 20 mm fuse with clips | 1 |
| RV1 | Varistor, 7 mm disc | 1 |
| D1 | 1N4148 | 1 |
| R1-R6 | 1k | 6 |
| R7-R12 | 10k | 6 |
| R13, R14 | 47k, 0.5 W | 2 |
| C1-C6 | 100 nF ceramic | 6 |
| C7 | 220 uF electrolytic | 1 |
| J1-J7 | 2-way screw terminal, 5.08 mm pitch | 7 |

The relays use KiCad's Omron G5NB footprint.

## Files

Everything for the board is in the `pcb` folder.

| File | Contents |
|---|---|
| `pcb/5-Node-Smart-Switch-Module.kicad_pro` | KiCad project, open this one |
| `pcb/5-Node-Smart-Switch-Module.kicad_sch` | Schematic |
| `pcb/5-Node-Smart-Switch-Module.kicad_pcb` | Board layout |
| `pcb/5-Node-Smart-Switch-Module.kicad_dru` | Clearance rules for the mains side |
| `pcb/fabrication-toolkit-options.json` | Settings for the Fabrication Toolkit plugin |
| `pcb/production/gerber.zip` | Gerber and drill files, ready to upload to a board manufacturer |
| `pcb/production/bom.csv` | Parts list exported from KiCad |
| `pcb/production/positions.csv` | Part positions |
| `pcb/production/designators.csv` | Part count by reference |
| `pcb/production/netlist.ipc` | Netlist for electrical testing |

The XIAO footprint comes from Seeed's [OPL_Kicad_Library](https://github.com/Seeed-Studio/OPL_Kicad_Library).
