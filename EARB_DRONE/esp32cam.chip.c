#include "wokwi-api.h"

// Representacion de conexiones de alimentacion; enlace de datos por Wi-Fi.
// No genera imagenes ni una senal analogica hacia el ESP32 controlador.
void chip_init(void) {
  pin_init("5V", INPUT);
  pin_init("GND", INPUT);
}
