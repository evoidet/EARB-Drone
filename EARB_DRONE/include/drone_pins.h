#pragma once

#include <stddef.h>
#include <stdint.h>

namespace pins {

// ESP32-S3-EYE/GOOUUU-compatible OV2640 DVP mapping. These pins avoid the
// ESP32-S3 strapping pins, native USB pins, UART0 and octal PSRAM bus.
static constexpr int CAM_SIOD = 4;
static constexpr int CAM_SIOC = 5;
static constexpr int CAM_VSYNC = 6;
static constexpr int CAM_HREF = 7;
static constexpr int CAM_D2 = 8;
static constexpr int CAM_D1 = 9;
static constexpr int CAM_D3 = 10;
static constexpr int CAM_D0 = 11;
static constexpr int CAM_D4 = 12;
static constexpr int CAM_PCLK = 13;
static constexpr int CAM_XCLK = 15;
static constexpr int CAM_D7 = 16;
static constexpr int CAM_D6 = 17;
static constexpr int CAM_D5 = 18;

static constexpr int MPU_SDA = 1;
static constexpr int MPU_SCL = 2;
static constexpr uint8_t MPU_ADDRESS = 0x68;

static constexpr int MOTOR[] = {39, 40, 41, 42};
static constexpr uint8_t MOTOR_PWM_CHANNEL[] = {4, 5, 6, 7};
static constexpr size_t MOTOR_COUNT = sizeof(MOTOR) / sizeof(MOTOR[0]);
static constexpr uint32_t MOTOR_PWM_HZ = 20000;
static constexpr uint8_t MOTOR_PWM_BITS = 10;

static_assert(MOTOR_COUNT == 4, "EARB-Drone requires four motor channels");

}  // namespace pins
