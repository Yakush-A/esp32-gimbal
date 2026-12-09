#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>

#include "ApplicationContext.h"
#include "MPU6050_light.h"
#include "Stabilizer.h"

void setup() {
    Serial.begin(115200);
    Wire.begin(21, 22);

    stabilizer.begin();
    server.begin();
}

void loop() {
    if (calibrate_requested) {
        calibrate_requested = false;
        Stabilizer::calibrate();
    }

    mpu6050.update();

    if (millis() - timer > 10) {

        timer = millis();
        if (stabilize) stabilizer.stabilize();

    }
}
