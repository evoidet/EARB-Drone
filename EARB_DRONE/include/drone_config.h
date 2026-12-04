#pragma once

#include <stdint.h>

namespace config {

// Leave empty for a safe offline boot. Do not commit real credentials.
static constexpr char WIFI_SSID[] = "";
static constexpr char WIFI_PASSWORD[] = "";
static constexpr uint32_t WIFI_TIMEOUT_MS = 15000;

}  // namespace config
