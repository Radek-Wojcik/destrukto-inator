# Destrukto-Inator

Remote-controlled 451 g horizontal-spinner combat robot for the 454 g Antweight class, with a custom ESP32 control board and ExpressLRS radio link.

![License](https://img.shields.io/badge/license-All%20rights%20reserved-red) ![Firmware](https://img.shields.io/badge/firmware-Arduino%20C%2B%2B-informational) ![MCU](https://img.shields.io/badge/MCU-ESP32-informational)

<img src="docs/assets/render-iso.jpg" alt="Fusion 360 render of the Destrukto-Inator V2 with carbon-fiber plates, wheels and blade" width="700">

## Key features

- **451 g total mass in a 454 g class** — the whole robot, weapon and battery included, fits the Antweight limit with 3 g to spare; CAD done in Autodesk Fusion 360.
- **Hybrid structure** — chassis shells printed in PA12 + carbon fiber, carbon-fiber base and top plates, 1 mm Grade 5 titanium reinforcements on the corners that take frontal hits.
- **Custom ESP32 control PCB** — one board carries the MCU, the dual DC-motor driver (TB6612), the brushless ESC interface and the battery monitor, which removes most of the wiring and its weight.
- **Brown-out protection in hardware** — the battery monitor uses an op-amp and a comparator with hysteresis and drives three status LEDs, so the robot reports a sagging pack instead of rebooting mid-fight.
- **Low-latency radio link** — ExpressLRS 2.4 GHz (CRSF protocol, read with AlfredoCRSF) from a RadioMaster Pocket transmitter, with a failsafe and a watchdog in the firmware.
- **Spinner built to survive its own hits** — 1100 kV brushless motor, hardened-steel blade on a turned aluminum hub, magnets secured with resin, vibration-isolating wheel rims, cast-silicone tire tread.

## Hardware

<table>
<tr>
<td><img src="docs/assets/hero.jpg" alt="Destrukto-Inator V1 and V2 horizontal-spinner combat robots with their blades on a desk" width="400"></td>
<td><img src="docs/assets/internals.jpg" alt="Internals of the robot: PCB, motors, battery and weapon motor" width="400"></td>
</tr>
<tr>
<td><img src="docs/assets/pcb-render.png" alt="3D render of the custom ESP32 control board" width="400"></td>
<td><img src="docs/assets/schematic.png" alt="Schematic of the control board" width="400"></td>
</tr>
</table>

| Subsystem | Implementation |
|---|---|
| Weapon | 1100 kV BLDC motor, hardened-steel horizontal blade, turned aluminum hub, driven through an ESC (1400–2000 µs signal) |
| Drive | 2 × Pololu N20 1:50 gearmotors, printed wheels with a cast-silicone outer layer |
| Power | 3S high-voltage LiPo, about 30 A start-up current, brass-screw main switch |
| Control board | Custom PCB (ordered from JLCPCB), ESP32, TB6612 motor driver, ESC header, battery monitor |
| Radio | ExpressLRS 2.4 GHz receiver, RadioMaster Pocket; PS3 Bluetooth controller supported on V1 |
| Shell | PA12 + carbon fiber (3D printed), CF plates, Grade 5 titanium corner reinforcements, resin coating |

## Gallery

<table>
<tr>
<td><img src="docs/assets/v1-v2-top.jpg" alt="Top view of Destrukto-Inator V1 and V2 next to each other" width="260"></td>
<td><img src="docs/assets/v2-assembled.jpg" alt="Assembled Destrukto-Inator V2 with carbon-fiber top plate and blade" width="400"></td>
<td><img src="docs/assets/cf-plates.jpg" alt="Two machined carbon-fiber plates held in a hand in the workshop" width="400"></td>
</tr>
<tr>
<td><img src="docs/assets/render-top.jpg" alt="Top-down Fusion 360 render of the robot" width="260"></td>
<td><img src="docs/assets/render-cutaway.jpg" alt="Cutaway render showing the electronics and drive motors inside the shell" width="400"></td>
<td><img src="docs/assets/v2-internals-top.jpg" alt="Top view of the opened V2 robot with the brushless weapon motor and drive motors" width="400"></td>
</tr>
<tr>
<td colspan="2"><img src="docs/assets/cut-parts.jpg" alt="Carbon-fiber plate and cut steel blade parts on a workbench" width="500"></td>
<td><img src="docs/assets/wheel-rim.png" alt="Rim design that isolates the motor shaft from impact vibration" width="260"></td>
</tr>
</table>

Dimensioned drawings of the carbon plates, plates layout and blade are in [`docs/drawings/`](docs/drawings/).

## Firmware

The V2 firmware is written in Arduino C++ for the ESP32 and handles:

- CRSF channel decoding over UART (RX on GPIO 25, TX on GPIO 32) with AlfredoCRSF,
- differential drive mixing for the two N20 motors using 8-bit LEDC PWM at 800 Hz,
- weapon control over the ESC (1400–2000 µs) with a fixed spin-up level and an analog boost on the throttle stick,
- a watchdog and failsafe that stop the weapon and drive when the radio link is lost,
- a remote reset and an option to invert the drive controls.

V1 used a PS3 controller over Bluetooth; its firmware is kept in `firmware/v1-ps3/` for comparison (the controller's Bluetooth address is replaced with a placeholder, set your own in `Ps3.begin(...)`).

```mermaid
flowchart LR
  TX[RadioMaster Pocket] -- ELRS 2.4 GHz --> RX[ELRS receiver]
  RX -- CRSF over UART --> ESP[ESP32]
  ESP -- PWM + direction --> DRV[TB6612 driver] --> WHEELS[2 x N20 gearmotors]
  ESP -- ESC signal 1400-2000 us --> ESC[ESC] --> BLDC[1100 kV weapon motor]
  BAT[3S LiPo] --> ESC
  BAT --> BUCK[Board supply] --> ESP
```

## Testing

The robot went through three test groups: mechanical (structure under impact), drive and weapon, and electronics. The tests were run in a combat cage.

## Project structure

```
destrukto-inator/
├── cad/              # STEP models: robot v2 and the horizontal spinner v1
├── firmware/
│   ├── v2-elrs/      # ESP32 + ExpressLRS firmware
│   └── v1-ps3/       # first version, PS3 Bluetooth controller
├── pcb/
│   ├── v2/           # Altium project, schematic, board, 3D STEP, Gerber files
│   └── v1/           # first-version board and schematic
└── docs/
    ├── assets/       # photos, renders, schematic
    └── drawings/     # dimensioned drawings (carbon plates, blade)
```

The CAD models (Fusion 360, exported as STEP) are in [`cad/`](cad/).

## Lessons learned

Notes from testing V1 and V2 that shaped the next revision:

- **Harden the blade.** An unhardened blade is the first thing to fail; the weight target for the next one is around 70 g.
- **Fuse titanium inserts into the print** instead of gluing them, and fit the shells tightly to the titanium.
- **Allow for material shrinkage** when sizing shells and wheel and battery clearances; both revisions ran short of space.
- **Make the board programmable without disassembly** (accessible programming header) and protect the motor magnets.
- **Size the ESC for the real current**; the one used struggled under higher load.

## My role

Designed and built both robot versions: mechanics and CAD, the PCB, the firmware, assembly and testing.

## License

Copyright (c) 2026 Radosław Wójcik. All rights reserved. No use, copying, modification or distribution without the author's written permission. See [LICENSE](LICENSE).

## Author

**Radosław Wójcik** — [GitHub](https://github.com/Radek-Wojcik)
