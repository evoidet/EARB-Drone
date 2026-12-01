// Digital N-MOSFET (low-side switch) for Wokwi
#include "wokwi-api.h"
#include <stdlib.h>
#include <stdio.h>

typedef struct {
  pin_t gate;      // Gate
  pin_t drain;     // Drain
  pin_t source;    // Source (tie to GND)
} chip_state_t;

static void gate_changed(void *user_data, pin_t pin, uint32_t level) {
  chip_state_t *m = (chip_state_t *)user_data;

  if (level) {
    // Gate HIGH → MOSFET ON → Drain pulled to Source (GND)
    pin_write(m->drain, pin_read(m->source));
  } else {
    // Gate LOW → MOSFET OFF → Drain pulled HIGH (simulate disconnection)
    pin_write(m->drain, HIGH);
  }
}

void chip_init(void) {
  chip_state_t *m = malloc(sizeof(chip_state_t));
  m->gate   = pin_init("GATE", INPUT);
  m->drain  = pin_init("DRAIN", OUTPUT);
  m->source = pin_init("SOURCE", INPUT);

  if (pin_read(m->gate)) {
    pin_write(m->drain, pin_read(m->source));
  } else {
    pin_write(m->drain, HIGH);
  }

  const pin_watch_config_t cfg = {
    .edge = BOTH,
    .pin_change = gate_changed,
    .user_data = m,
  };
  pin_watch(m->gate, &cfg);

  printf("MOSFET-N initialized (low-side switch)\n");
}