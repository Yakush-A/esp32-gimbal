#ifndef SRC_STABILIZER_H
#define SRC_STABILIZER_H

class Stabilizer {
public:
    Stabilizer() = default;
    ~Stabilizer() = default;

    void begin() const;
    void stabilize() const;

    void set_manual(float roll, float pitch) const;

    static void reset_calibration();

    static void calibrate();

private:
    void write_servo_positions() const;

    const int SERVO_ROLL_PIN = 26;
    const int SERVO_PITCH_PIN = 27;

    const float SERVO_ROLL_OFFSET = -3.0;
    const float SERVO_PITCH_OFFSET = 8.0;

    const float START_POS = 90;

    const float DEADBAND_ROLL = 2.5;
    const float DEADBAND_PITCH = 1.0;

    const float KP_ROLL = 0.12;
    const float KD_ROLL = 0.008;

    const float KP_PITCH = 0.15;
    const float KD_PITCH = 0.008;

};

#endif //SRC_STABILIZER_H
