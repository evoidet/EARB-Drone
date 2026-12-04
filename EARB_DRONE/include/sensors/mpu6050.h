#pragma once

#include <Wire.h>

namespace mpu6050 {

    struct Data {
        float ax;
        float ay;
        float az;

        float gx;
        float gy;
        float gz;
    };

    bool init(TwoWire& bus);
    bool read(TwoWire& bus, Data& data);

}