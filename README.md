# EARB-Drone

ESP32-based Wi-Fi controlled educational drone

The primary ESP32 will receive joystick commands from a computer. A separate ESP32-CAM will transmit video over Wi-Fi. The current milestone is wiring review. The only firmware prints a startup message and idles.

## Open the wiring diagram

1. Open the **EARB_DRONE** folder in VS Code. From the repository root, run `code -n EARB_DRONE`. Install the **Wokwi Simulator** extension (`wokwi.wokwi-vscode`) if needed.
2. Open **diagram.json** in the Wokwi Diagram Editor. The seven compiled models sit beside their matching pin definitions. If a previously open tab shows “Missing chip”, close that tab and reopen the saved file after building the chips. Preserve unsaved edits before closing. Press **F** on the canvas to fit the diagram.
3. For simulation, build the idle firmware with `pio run` from **EARB_DRONE**, then press the green play button. The serial terminal should print `EARB wiring review - idle`. This workstation already has the build. Its isolated PlatformIO executable can be run in PowerShell with `& "$env:LOCALAPPDATA/EARB-tools/pio/Scripts/pio.exe" run` from the project folder.
4. To change the wiring as text, right-click the diagram tab and choose **Reopen Editor With → Text Editor**. Viewing and the tested simulator run work with the Community license. The graphical editing controls have separate plan requirements. [Wokwi Diagram Editor](https://docs.wokwi.com/vscode/diagram-editor) · [PlatformIO projects](https://docs.wokwi.com/vscode/platformio)

### Rebuild or check

From **EARB_DRONE**, use Python 3.11+ and the Wokwi CLI. The first chip build downloads the WASI SDK and Wokwi API header. The helper also finds the CLI installed in `%LOCALAPPDATA%/WokwiCLI` on this workstation. On another machine put the CLI on PATH or pass `--cli <executable>`. Only the seven types registered in the TOML are compiled. [Official compiler guide](https://docs.wokwi.com/guides/custom-chips-to-wasm) · [Wokwi project configuration](https://docs.wokwi.com/vscode/project-config)

```sh
python build_chips.py
python check_wiring.py
wokwi-cli lint --warnings-as-errors .
pio run
```

For the lint command on this workstation, PowerShell can invoke `& "$env:LOCALAPPDATA/WokwiCLI/wokwi-cli.exe" lint --warnings-as-errors .`. The shipped WASM files let the editor open without a compiler. To rebuild the firmware on another machine, install PlatformIO Core and run the last command above. PlatformIO supplies the pinned ESP32 platform and Xtensa toolchain. [PlatformIO Core installation](https://docs.platformio.org/en/latest/core/installation/index.html)

The original export had 19 custom C/JSON model pairs. The pre-wiring backup has 30 DevKit-to-breadboard connections. The working diagram inspected before integration also had the proposed flight wiring, unneeded breadboards and an unused `chip-inverter` dependency. The revised diagram retains the hardware IDs, groups four channels and connects the active circuit directly. The other 12 examples remain in the project as source. `wire_drone.py` remains available for the legacy breadboard draft. On the current diagram it validates the reviewed layout and preserves its routes.

## Components and power

| Available hardware | Quantity | Diagram ID or role |
|---|---:|---|
| ESP32 development board | 1 | `esp2`, Wokwi ESP32 DevKit V1 |
| JOY-IT SEN-MPU6050 | 1 | `imu1`, onboard I²C sensor |
| JOY-IT SBC-ESP32-CAM | 1 | `chip5`, separate Wi-Fi camera |
| Tello 1S Li-Po battery | 1 | `chip6`, nominal 3.8 V |
| DC/DC boost converter | 1 | `chip7`, target 5 V, actual module unidentified |
| Tello brushed DC motor | 4 | `chip1`–`chip4` |
| IRLZ34N N-channel MOSFET | 4 | `q1`–`q4`, generic digital switch |
| 1N5819 Schottky diode | 4 | `d1`–`d4`, passive footprints |
| 10 kΩ resistor | 4 | `r1`–`r4`, gate pull-downs |
| TP5100 charging module | 1 | `chip8`, isolated TP4056 placeholder |
| CP2102 USB-to-UART adapter | 1 | Off-board programming tool, disconnected |
| 30 × 70 mm prototyping board and connecting wires | 1 board, wires as supplied | Physical soldered interconnect |

| Net | Connected terminals |
|---|---|
| Battery positive, red | `chip6:OUT`, `chip7:VIN_P`, all four motor `M+` and diode `CATHODE` pins |
| Common ground, black | Battery `GND`, boost `VIN_N` and `VOUT_N`, both DevKit grounds, camera `GND`, IMU `GND` and `AD0`, four sources and four pull-down returns |
| Regulated 5 V, orange | `chip7:VOUT_P`, `esp2:VIN`, `chip5:5V` |
| Regulated 3.3 V, yellow | `esp2:3V3` to `imu1:VCC` |
| Switched motor return, gray | Each motor `M-` joins only its MOSFET `DRAIN` and diode `ANODE` |

Each motor takes power directly from the battery. On each channel the ESP32 drives the gate, the source returns to battery negative, and the 10 kΩ resistor holds the gate low while the GPIO is high impedance. The physical diode's banded cathode faces battery positive. Its recirculation loop closes through the winding when the switch turns off. The diagram shows shared nodes. Use separate low-impedance motor and logic return paths back to the supply junction on the soldered board.

| Function | GPIO | DevKit pin | Destination | Wire |
|---|---:|---|---|---|
| MPU6050 SDA | 21 | `esp2:D21` | `imu1:SDA` | Green |
| MPU6050 SCL | 22 | `esp2:D22` | `imu1:SCL` | Blue |
| Motor 1 PWM | 25 | `esp2:D25` | `q1:GATE` | Purple |
| Motor 2 PWM | 26 | `esp2:D26` | `q2:GATE` | Magenta |
| Motor 3 PWM | 27 | `esp2:D27` | `q3:GATE` | Cyan |
| Motor 4 PWM | 14 | `esp2:D14` | `q4:GATE` | Brown |

The pin names and targets match Wokwi's DevKit V1 definition. Verify the silkscreen, VIN path and regulator on the purchased board before applying 5 V. JOY-IT specifies a 3.3–5 V sensor supply and 3.3 V logic. Grounding AD0 selects address `0x68`. Check the breakout's SDA/SCL pull-ups go to 3.3 V, adding external pull-ups only if needed. The camera takes 5 V and ground and has no wired data connection to the flight ESP32. [DevKit pin definition](https://github.com/wokwi/wokwi-boards/blob/main/boards/esp32-devkit-v1/board.json) · [JOY-IT sensor](https://joy-it.net/en/products/SEN-MPU6050) · [Wokwi sensor pinout](https://docs.wokwi.com/parts/wokwi-mpu6050)

## What the simulator verifies

Wokwi for VS Code 4.1.0 displayed the motor, MOSFET, diode, battery, boost, camera and charger breakouts. PlatformIO built the idle ESP32 application. Running it under the Community license produced the startup message in the serial terminal. Wokwi CLI 0.29.1 lint reported one informational notice about the legacy DevKit type, zero warnings and zero errors. The local checker compares all 14 wire nets against the design, including each gate, each switched drain, separated power rails and charger isolation.

| Custom model | What it represents |
|---|---|
| Battery | Ideal adjustable analog output, set to nominal 3.8 V. Omits internal resistance, capacity and protection. |
| Boost | Four-pin footprint only. The original model title mentioned MT3608. The purchased converter's identity and current capability are unknown. |
| ESP32-CAM | Two power terminals. Camera firmware, images, Wi-Fi and current draw are outside the model. |
| DC motor | In the diagram's `lowSide` mode, the model reads the analog battery voltage at M+ and the digital switched drain at M−. It animates the forward duty cycle when supply is present. The original two-digital-input mode remains available for other circuits. The model omits winding current, torque, thrust and heating. |
| MOSFET | Copies source logic to the drain when on and drives the drain high when off. Omits the floating off-state, gate charge and losses. |
| Diode | High-impedance terminals. The inherited digital model could sink the common positive rail when an anode went low. The revised footprint preserves polarity without driving that rail. |
| TP4056 | Disconnected template. Implements neither charging nor the physical TP5100. |

During an instrumented Wokwi run, all four motor models read 3.80 V at M+, a high off-state drain and zero drive with the idle firmware. In a separate temporary diagram, tying only Q1's gate high produced one active motor and three idle motors. These checks cover model logic. Real boost regulation and motor current at 3.3 V gate drive require bench measurements. Generic breakout pin positions are diagram conventions. Use the actual package and module drawings at assembly. Original chip authorship and source license notices are retained in the model files.

## Hardware checks before assembly

- **Gate drive.** Infineon lists a maximum on-resistance of 60 mΩ at 4.5 V and 35 mΩ at 10 V. Its 1–2 V threshold describes the onset of conduction. There is no guaranteed 3.3 V on-resistance in those ratings. Verify the actual manufacturer's part, motor current, drain drop and switching temperature. Proposed alternatives are a MOSFET with guaranteed resistance at the minimum GPIO high voltage, or a 3.3 V-input gate driver with suitable output voltage. A proposed series resistor at each gate can limit GPIO peak current and damp ringing. Size it from the GPIO limit, gate charge, chosen PWM frequency and measured switching edges. The purchased 10 kΩ parts remain pull-downs. [Infineon IRLZ34N](https://www.infineon.com/part/IRLZ34N)
- **Motor and diode current.** No part-specific continuous or stall current is established for these four motors. Identify the motor, obtain its ratings, or characterize it on a current-limited fixture with propellers removed. Size the pack, wiring, connector and switches for simultaneous starts and faults. Vishay rates the 1N5819 at 40 V reverse and 1 A average under its mounting and temperature conditions. Its 25 A rating is a non-repetitive surge. Check the actual vendor, freewheel peak and average current over the PWM cycle, and thermal margin. A higher-rated diode may be needed. [Vishay 1N5819 datasheet](https://www.vishay.com/docs/88525/1n5817.pdf)
- **Converter and Wi-Fi load.** JOY-IT specifies 180 mA without flash and 310 mA with full flash at 5 V for the camera board. Espressif calls for a 3.3 V supply capable of at least 500 mA for an ESP32 design. These figures describe different conditions. The simultaneous startup and transmit peaks of the two purchased boards are unknown. Identify the converter, measure its regulated output at the lowest permitted pack voltage and check startup, ripple, efficiency and temperature with both boards active. Estimate converter input current as `5 V × measured output current / (loaded battery voltage × efficiency)` and add motor current for the pack budget. Check USB/UART and external supply paths for backfeed before connecting a computer. [JOY-IT camera datasheet](https://joy-it.net/files/files/Produkte/SBC-ESP32-Cam/Datasheet-SBC-ESP32-Cam.pdf) · [Espressif supply guidelines](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32/schematic-checklist.html)
- **Battery and charger.** Ryze specifies a 3.8 V, 1100 mAh Tello pack with protection and describes charging in the aircraft or charging hub. Verify the actual pack label, maximum charge voltage/current, connector contacts, temperature sensing, discharge limit and protection behavior. The TP5100 IC supports 4.2 V single-cell and 8.4 V two-cell modes. Keep the module disconnected. Its jumper, charge-current setting, termination and pack interface need independent confirmation. Use the manufacturer's charging path in the meantime. Assess low-voltage cutoff, short-circuit protection and pack-side fuse against the actual load. [Tello user manual](https://dl-cdn.ryzerobotics.com/downloads/Tello/Tello%20User%20Manual%20v1.4.pdf) · [TP5100 manufacturer](https://www.toppwr.com/product/view.php?id=482)
- **Interference and decoupling.** Proposed additions include a 100 nF ceramic at each brushed motor, local logic bypass capacitors where absent, and appropriately rated bulk capacitance near the distribution point. Check existing board capacitors first. Follow the converter datasheet for input/output capacitance and ESR, then scope the 5 V and 3.3 V rails during current steps. Keep motor/diode loops short, twist motor leads and route them away from I²C and the antennas. Verify I²C integrity and regulator stability under motor noise. [Pololu motor-noise guidance](https://www.pololu.com/docs/0J15/9) · [Espressif decoupling guidance](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32/schematic-checklist.html)
- **Physical review.** Confirm package pinouts, diode bands, polarity, cold continuity and isolation between rails before power-up. Qualify wire, solder joints, board copper and connector current capacity. The flight build uses the 30 × 70 mm soldered board. Solderless breadboard contacts are outside this motor-current design. Weigh the assembled parts, then verify thrust, endurance and radio range separately. The targets of 50–70 g, 140–200 g thrust, 10–15 minutes and 10–15 m remain unmeasured.

Gate resistors or drivers, replacement switches or diodes, capacitors, additional protection and any external I²C pull-ups are proposals. They are outside the supplied inventory and the drawn circuit.
