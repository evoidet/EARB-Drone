# EARB-Drone — proposed bench wiring (JOY-IT ESP32-CAM)

This update illustrates assembly only; no flight code is changed. PCA9685 is a candidate for bench testing, not approved for flight. The model is passive: no PWM or I2C acknowledgement. Compile it locally with `python tools/build_chips.py` or `wokwi-cli chip compile chips/pca9685.chip.c -o chips/pca9685.chip.wasm`. The existing firmware does not control PCA9685.

- ESP32 GPIO13 SDA and GPIO14 SCL shared by MPU6050 (0x68) and PCA9685 (0x40 with A0-A5 low). Logic VCC 3.3 V, common ground. Verify I2C pull-ups to 3.3 V; leave servo V+ unconnected.
- OE directly at 3.3 V for this locked-out assembly. No active motor test. A later revision must provide independent hardware disable and timeout protection.
- PWM0-3 connect via 100 ohm series resistors to gates. Existing 10k gate-source pull-downs remain. Motor negative to MOSFET drain; MOSFET source to GND; diode anode at drain, cathode at motor positive.
- All four motor positives connect to battery positive through a normally-open motor supply disconnect. The Wokwi slide switch is a symbolic disconnect, not a recommendation to use a small switch in a high-current circuit. In physical assembly leave the motor power link disconnected.
- Verify exact motor rated voltage and stall current, MOSFET RDS(on) at 3.3 V, diode current and battery protection before any powered test. PCA9685 PWM max ~1.5 kHz; evaluate suitability before selecting for flight.
- Charger remains disconnected. No propellers during bench work.
- Real video, supply behavior, and PWM performance are not validated by this model.
