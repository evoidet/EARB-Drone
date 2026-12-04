#include "wokwi-api.h"

// Passive wiring model: no I2C acknowledgement, no PWM generation.
void chip_init(void) {
  const char *names[] = {"VCC", "GND", "SDA", "SCL", "OE", "PWM0", "PWM1", "PWM2", "PWM3"};
  for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
    pin_init(names[i], INPUT);
  }
}
