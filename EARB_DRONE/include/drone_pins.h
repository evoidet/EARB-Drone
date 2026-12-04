#pragma once
#include <stdint.h>
namespace pins {
// AI Thinker / JOY-IT: camera signals are internal to the camera board.
constexpr int CAM_PWDN = 32;
constexpr int CAM_RESET = -1;
constexpr int CAM_XCLK = 0;
constexpr int CAM_SIOD = 26;
constexpr int CAM_SIOC = 27;
constexpr int CAM_D0 = 5;
constexpr int CAM_D1 = 18;
constexpr int CAM_D2 = 19;
constexpr int CAM_D3 = 21;
constexpr int CAM_D4 = 36;
constexpr int CAM_D5 = 39;
constexpr int CAM_D6 = 34;
constexpr int CAM_D7 = 35;
constexpr int CAM_VSYNC = 25;
constexpr int CAM_HREF = 23;
constexpr int CAM_PCLK = 22;
// microSD must be empty and disabled. External I2C bus, not camera SCCB.
constexpr int MPU_SDA = 13;
constexpr int MPU_SCL = 14;
constexpr uint8_t MPU_ADDRESS = 0x68;
// Motor GPIO intentionally not assigned in this diagnostic revision.
}
