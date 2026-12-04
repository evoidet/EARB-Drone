#include <Arduino.h>
#include "sensors/mpu6050.h"
#include "drone_pins.h"

namespace mpu6050 {

    static bool writeRegister(TwoWire& bus,
                              uint8_t reg,
                              uint8_t value) {

        bus.beginTransmission(pins::MPU_ADDRESS);
        bus.write(reg);
        bus.write(value);

        return bus.endTransmission() == 0;
    }

    bool init(TwoWire& bus) {

        return writeRegister(bus, 0x6B, 0x00) &&
               writeRegister(bus, 0x1B, 0x00) &&
               writeRegister(bus, 0x1C, 0x00);
    }

    static int16_t readInt16(TwoWire& bus) {

        uint16_t high = bus.read();
        uint16_t low = bus.read();

        return static_cast<int16_t>((high << 8) | low);
    }

    bool read(TwoWire& bus, Data& data) {

        bus.beginTransmission(pins::MPU_ADDRESS);
        bus.write(0x3B);

        if (bus.endTransmission(false) != 0) {
            return false;
        }

        if (bus.requestFrom(
            (uint8_t)pins::MPU_ADDRESS,
            (uint8_t)14
        ) != 14) {
            return false;
        }

        data.ax = readInt16(bus) / 16384.0f;
        data.ay = readInt16(bus) / 16384.0f;
        data.az = readInt16(bus) / 16384.0f;

        readInt16(bus); // Temperature

        data.gx = readInt16(bus) / 131.0f;
        data.gy = readInt16(bus) / 131.0f;
        data.gz = readInt16(bus) / 131.0f;

        return true;
    }
}