// Wokwi Custom Chip - For information and examples see:
// https://link.wokwi.com/custom-chips-alpha
//
// SPDX-License-Identifier: MIT
// Copyright (C) 2022 Uri Shaked / wokwi.com

#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  pin_t ins[8];
  pin_t outs[8];
} chip_state_t;

void update_pins(chip_state_t *chip) {
  for (int i = 0; i < 8; i++) {
    pin_write(chip->outs[i], pin_read(chip->ins[i]));
  }
}

static void chip_pin_change(void *user_data, pin_t pin, uint32_t value) {
  update_pins((chip_state_t*)user_data);
}

void chip_init() {
  chip_state_t *chip = malloc(sizeof(chip_state_t));

  chip->ins[0] = pin_init("OUT0", INPUT);
  chip->ins[1] = pin_init("OUT1", INPUT);
  chip->ins[2] = pin_init("OUT2", INPUT);
  chip->ins[3] = pin_init("OUT3", INPUT);
  chip->ins[4] = pin_init("OUT4", INPUT);
  chip->ins[5] = pin_init("OUT5", INPUT);
  chip->ins[6] = pin_init("OUT6", INPUT);
  chip->ins[7] = pin_init("OUT7", INPUT);
  
  chip->outs[0] = pin_init("EXTOUT0", OUTPUT);
  chip->outs[1] = pin_init("EXTOUT1", OUTPUT);
  chip->outs[2] = pin_init("EXTOUT2", OUTPUT);
  chip->outs[3] = pin_init("EXTOUT3", OUTPUT);
  chip->outs[4] = pin_init("EXTOUT4", OUTPUT);
  chip->outs[5] = pin_init("EXTOUT5", OUTPUT);
  chip->outs[6] = pin_init("EXTOUT6", OUTPUT);
  chip->outs[7] = pin_init("EXTOUT7", OUTPUT);

  update_pins(chip);

  pin_watch_config_t watch_config = {
    .edge = BOTH,
    .pin_change = chip_pin_change,
    .user_data = chip,
  };
  for (int i = 0; i < 8; i++) {
    pin_watch(chip->ins[i], &watch_config);
  }

  // The following message will appear in the browser's DevTools console:
  printf("Hello from output 8 pins!\n");
}