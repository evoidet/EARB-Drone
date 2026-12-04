#include "wokwi-api.h"

// Passive connector model only. Wokwi does not produce OV2640 frames here.
// All pins stay high impedance so the model cannot fake camera activity.
void chip_init(void) {
  static const char *pins[] = {
      "3V3", "GND", "SIOD", "SIOC", "XCLK", "PCLK", "VSYNC", "HREF",
      "D0",  "D1",  "D2",   "D3",   "D4",   "D5",   "D6",    "D7",
  };
  for (unsigned i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i) {
    pin_init(pins[i], INPUT);
  }
}
