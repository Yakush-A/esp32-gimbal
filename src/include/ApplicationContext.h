#ifndef SRC_APPLICATIONCONTEXT_H
#define SRC_APPLICATIONCONTEXT_H
#include "ESP32Servo.h"
#include "GimbalWebServer.h"
#include "MPU6050_light.h"
#include "Stabilizer.h"

inline volatile float servo_roll_pos = 90;
inline volatile float servo_pitch_pos = 90;

inline Servo servo_roll;
inline Servo servo_pitch;

inline MPU6050 mpu6050(Wire);
inline unsigned long timer{};

inline volatile bool stabilize = true;
inline volatile bool calibrate_requested = false;
inline volatile float target_roll = 0;
inline volatile float target_pitch = 0;

inline Stabilizer stabilizer{};
inline GimbalWebServer server;

#endif //SRC_APPLICATIONCONTEXT_H
