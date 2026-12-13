#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NUM_GRIDS 8
#define NUM_SEGMENTS 8
#define NUM_KEYS 8
#define RAM_SIZE 16

typedef struct {
  pin_t k1, k2, k3;
  pin_t seg[NUM_SEGMENTS];
  pin_t gr[NUM_GRIDS];
  pin_t dio, clk, stb;
  uint8_t ram[RAM_SIZE];
  uint8_t keys;
  uint8_t brightness;
  bool active_display;
  uint8_t command;
  uint8_t data_index;
  bool reading_keys;
} chip_state_t;

void on_stb_change(void *user_data, pin_t pin, uint32_t value);
void on_clk_rise(void *user_data, pin_t pin, uint32_t value);

static chip_state_t *chip_state;

void chip_init() {
  chip_state = malloc(sizeof(chip_state_t));
  memset(chip_state, 0, sizeof(chip_state_t));

  printf("chip_init");

  chip_state->k1 = pin_init("K1", INPUT_PULLUP);
  chip_state->k2 = pin_init("K2", INPUT_PULLUP);
  chip_state->k3 = pin_init("K3", INPUT_PULLUP);

  for (int i = 0; i < NUM_SEGMENTS; i++) {
    char pin_name[10];
    snprintf(pin_name, sizeof(pin_name), "SEG%d", i + 1);
    chip_state->seg[i] = pin_init(pin_name, OUTPUT);
  }

  for (int i = 0; i < NUM_GRIDS; i++) {
    char pin_name[10];
    snprintf(pin_name, sizeof(pin_name), "GR%d", NUM_GRIDS - i);
    chip_state->gr[i] = pin_init(pin_name, OUTPUT);
  }

  chip_state->dio = pin_init("DIO", INPUT_PULLUP);
  chip_state->clk = pin_init("CLK", INPUT);
  chip_state->stb = pin_init("STB", INPUT);

  chip_state->brightness = 7;
  chip_state->active_display = true;

  const pin_watch_config_t stb_config = {
    .edge = FALLING,
    .pin_change = on_stb_change,
  };
  pin_watch(chip_state->stb, &stb_config);

  const pin_watch_config_t clk_config = {
    .edge = RISING,
    .pin_change = on_clk_rise,
  };
  pin_watch(chip_state->clk, &clk_config);
}

static void update_display(void *user_data) {
  chip_state_t *chip = (chip_state_t*)user_data;
  printf("update_display");
  if (!chip->active_display) {
    for (int i = 0; i < NUM_GRIDS; i++) {
      pin_write(chip->gr[i], HIGH);
    }
    return;
  }

  for (int i = 0; i < NUM_GRIDS; i++) {
    uint8_t segment_data = chip->ram[i * 2];
    for (int j = 0; j < NUM_SEGMENTS; j++) {
      pin_write(chip->seg[j], (segment_data & (1 << j)) ? LOW : HIGH);
    }
    pin_write(chip->gr[i], LOW);
    // Simulate display multiplexing
    pin_write(chip->gr[i], HIGH);
  }
}

static void handle_command(chip_state_t *chip) {
  printf("handle_command");
  switch (chip->command & 0xC0) {
    case 0x40:
      chip->data_index = 0;
      break;
    case 0x80:
      chip->active_display = (chip->command & 0x08) != 0;
      chip->brightness = chip->command & 0x07;
      break;
    case 0xC0:
      chip->reading_keys = true;
      chip->data_index = 0;
      break;
  }
}

void on_stb_change(void *user_data, pin_t pin, uint32_t value) {
  chip_state_t *chip = (chip_state_t*)user_data;
  printf("on_stb_change");
  if (value == LOW) {
    chip->command = 0;
    chip->data_index = 0;
    chip->reading_keys = false;
    pin_mode(chip->dio, INPUT_PULLUP);
  } else {
    handle_command(chip);
    update_display(chip);
  }
}

void on_clk_rise(void *user_data, pin_t pin, uint32_t value) {
  chip_state_t *chip = (chip_state_t*)user_data;
  printf("on_clk_rise");
  if (pin_read(chip->stb) == LOW) return;

  if (chip->data_index < 8) {
    if (chip->reading_keys) {
      pin_write(chip->dio, (chip->keys & (1 << chip->data_index)) ? HIGH : LOW);
    } else {
      bool bit = pin_read(chip->dio);
      if (chip->data_index < 8) {
        chip->command = (chip->command << 1) | bit;
      } else {
        chip->ram[chip->data_index - 8] = (chip->ram[chip->data_index - 8] << 1) | bit;
      }
    }
    chip->data_index++;
  } else if (chip->data_index == 8) {
    pin_mode(chip->dio, OUTPUT);
    chip->data_index++;
  }
}

void chip_tick(void *user_data) {
  chip_state_t *chip = (chip_state_t*)user_data;
  printf("Chip tick");
  // Read key states
  chip->keys = 0;
  if (pin_read(chip->k1) == LOW) chip->keys |= 0x01;
  if (pin_read(chip->k2) == LOW) chip->keys |= 0x02;
  if (pin_read(chip->k3) == LOW) chip->keys |= 0x04;

  update_display(chip);
}