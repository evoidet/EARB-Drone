// DC motor (visual model): the rotor spins at a speed proportional to the
// average voltage between M+ and M- (the PWM duty cycle), in either direction.
#include "wokwi-api.h"
#include <math.h>
#include <stdlib.h>

#define MAX_RAD_PER_S (4.0 * 3.14159265)   // full duty = 2 turns per second on screen
#define FRAME_US 20000                      // redraw every 20 ms

typedef struct {
  pin_t p, m;
  bool low_side;
  int state;            // +1 forward, -1 reverse, 0 off
  uint64_t last_t;      // time of the last pin change (ns)
  double acc;           // signed on-time accumulated in this frame (ns)
  double speed;         // smoothed duty, -1..1
  double angle;         // rotor angle (rad)
  buffer_t fb;
  uint32_t w, h;
} chip_t;

static int drive(chip_t *c) {
  // The EARB circuit has an analog battery and a digital low-side switch.
  // Reading the battery DAC as a digital pin gives a false reverse command.
  if (c->low_side) {
    return pin_adc_read(c->p) > 0.0f && !pin_read(c->m);
  }
  uint32_t a = pin_read(c->p), b = pin_read(c->m);
  return (a && !b) ? 1 : (b && !a) ? -1 : 0;
}

static void accumulate(chip_t *c) {
  uint64_t now = get_sim_nanos();
  c->acc += c->state * (double)(now - c->last_t);
  c->last_t = now;
}

static void on_pin(void *ud, pin_t pin, uint32_t value) {
  chip_t *c = ud;
  accumulate(c);
  c->state = drive(c);
}

static void draw(chip_t *c) {
  static uint8_t row[64 * 4];
  float cx = (c->w - 1) / 2.0f, cy = (c->h - 1) / 2.0f;
  for (uint32_t y = 0; y < c->h; y++) {
    for (uint32_t x = 0; x < c->w; x++) {
      float dx = x - cx, dy = y - cy, r = sqrtf(dx * dx + dy * dy);
      uint8_t R = 235, G = 235, B = 238;                 // background
      if (r <= 30.5f) { R = 200; G = 200; B = 206; }     // motor can
      if (r > 29.0f && r <= 30.5f) { R = 120; G = 120; B = 125; }  // rim
      if (r <= 9.0f) { R = 235; G = 190; B = 40; }       // shaft gear
      if (r <= 3.5f) { R = 150; G = 110; B = 20; }
      if (r > 11.0f && r < 27.0f) {                      // rotating marker
        float d = atan2f(dy, dx) - (float)c->angle;
        while (d > 3.14159265f) d -= 6.2831853f;
        while (d < -3.14159265f) d += 6.2831853f;
        if (fabsf(d) < 0.16f) { R = 50; G = 50; B = 55; }
      }
      uint8_t *px = &row[x * 4];
      px[0] = R; px[1] = G; px[2] = B; px[3] = 255;
    }
    buffer_write(c->fb, y * c->w * 4, row, c->w * 4);
  }
}

static void on_frame(void *ud) {
  chip_t *c = ud;
  accumulate(c);
  if (c->low_side) {
    c->state = drive(c);  // Analog supply changes do not generate digital edges.
  }
  double duty = c->acc / (FRAME_US * 1000.0);
  c->acc = 0;
  c->speed += (duty - c->speed) * 0.25;                  // a little inertia
  c->angle += c->speed * MAX_RAD_PER_S * (FRAME_US / 1e6);
  if (c->angle > 6.2831853) c->angle -= 6.2831853;
  if (c->angle < 0) c->angle += 6.2831853;
  draw(c);
}

void chip_init(void) {
  chip_t *c = calloc(1, sizeof(chip_t));
  c->low_side = attr_read(attr_init("lowSide", 0)) != 0;
  c->p = pin_init("M+", c->low_side ? ANALOG : INPUT);
  c->m = pin_init("M-", INPUT);
  c->state = drive(c);
  c->last_t = get_sim_nanos();
  c->fb = framebuffer_init(&c->w, &c->h);
  const pin_watch_config_t w = { .edge = BOTH, .pin_change = on_pin, .user_data = c };
  if (!c->low_side) {
    pin_watch(c->p, &w);
  }
  pin_watch(c->m, &w);
  const timer_config_t tc = { .callback = on_frame, .user_data = c };
  timer_start(timer_init(&tc), FRAME_US, true);
  draw(c);
}
