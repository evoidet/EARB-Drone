// Flyback diode footprint, adapted from Maverick's Wokwi diode model.
// Digital pins cannot solve inductive current. Keep both terminals passive
// so a change at the drain cannot drive the common battery rail.
#include "wokwi-api.h"

void chip_init(void) {
  pin_init("ANODE", INPUT);
  pin_init("CATHODE", INPUT);
}
