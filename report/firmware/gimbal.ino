#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_arduino_version.h>
#include <math.h>

static constexpr uint8_t PIN_SDA = 21;
static constexpr uint8_t PIN_SCL = 22;
static constexpr uint8_t PIN_SERVO_ROLL = 25;
static constexpr uint8_t PIN_SERVO_PITCH = 26;
static constexpr uint8_t PIN_BATTERY = 34;

static constexpr uint32_t I2C_FREQ = 400000;
static constexpr uint32_t LOOP_PERIOD_US = 10000;
static constexpr uint32_t PWM_FREQ = 50;
static constexpr uint8_t PWM_RES = 16;
static constexpr uint16_t PWM_PERIOD_US = 20000;
static constexpr uint16_t SERVO_MIN_US = 1000;
static constexpr uint16_t SERVO_MAX_US = 2000;
static constexpr float SERVO_CENTER_US =
    (SERVO_MIN_US + SERVO_MAX_US) / 2.0f;
static constexpr float SERVO_HALF_US =
    (SERVO_MAX_US - SERVO_MIN_US) / 2.0f;
static constexpr float SERVO_MIN_DEG = -45.0f;
static constexpr float SERVO_MAX_DEG = 45.0f;
static constexpr float ROLL_SIGN = 1.0f;
static constexpr float PITCH_SIGN = 1.0f;
static constexpr float COMP_ALPHA = 0.98f;
static constexpr float RAD2DEG = 57.2957795f;

static constexpr float BATTERY_R1 = 100000.0f;
static constexpr float BATTERY_R2 = 33000.0f;
static constexpr float BATTERY_RATIO =
    (BATTERY_R1 + BATTERY_R2) / BATTERY_R2;
static constexpr float BATTERY_LOW = 7.0f;
static constexpr float BATTERY_RECOVER = 7.2f;
static constexpr uint32_t BATTERY_PERIOD_MS = 100;

static constexpr uint8_t MPU_ADDR = 0x68;
static constexpr uint8_t REG_SMPLRT_DIV = 0x19;
static constexpr uint8_t REG_CONFIG = 0x1A;
static constexpr uint8_t REG_GYRO_CONFIG = 0x1B;
static constexpr uint8_t REG_ACCEL_CONFIG = 0x1C;
static constexpr uint8_t REG_ACCEL_XOUT_H = 0x3B;
static constexpr uint8_t REG_PWR_MGMT_1 = 0x6B;
static constexpr uint8_t REG_WHO_AM_I = 0x75;
static constexpr float ACCEL_SCALE = 16384.0f;
static constexpr float GYRO_SCALE = 65.5f;

static const char *AP_SSID = "Gimbal-ESP32";
static const char *AP_PASSWORD = "gimbal1234";

WebServer server(80);

static float rollAngle = 0.0f;
static float pitchAngle = 0.0f;
static float targetRoll = 0.0f;
static float targetPitch = 0.0f;
static float servoRoll = 0.0f;
static float servoPitch = 0.0f;

static bool stabilize = true;
static bool mpuOk = false;
static bool batteryLow = false;
static bool batteryValid = false;
static float batteryVoltage = 7.4f;

static float gyroBiasX = 0.0f;
static float gyroBiasY = 0.0f;
static float gyroBiasZ = 0.0f;

static uint32_t lastLoopUs = 0;
static uint32_t nextLoopUs = 0;
static uint32_t lastBatteryMs = 0;

static inline float clampf(float v, float lo,
                           float hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

static inline int16_t be16(const uint8_t *p) {
  return (int16_t)((p[0] << 8) | p[1]);
}

static bool mpuWrite(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

static bool mpuRead(uint8_t reg, uint8_t *buf,
                    size_t n) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  size_t got = Wire.requestFrom(
      (uint8_t)MPU_ADDR, (uint8_t)n);
  if (got != n) {
    return false;
  }
  for (size_t i = 0; i < n; ++i) {
    buf[i] = Wire.read();
  }
  return true;
}

static bool mpuInit() {
  uint8_t id = 0;
  if (!mpuRead(REG_WHO_AM_I, &id, 1)) {
    return false;
  }
  if (id != 0x68) {
    return false;
  }
  if (!mpuWrite(REG_PWR_MGMT_1, 0x01)) {
    return false;
  }
  delay(50);
  if (!mpuWrite(REG_SMPLRT_DIV, 9)) {
    return false;
  }
  if (!mpuWrite(REG_CONFIG, 0x03)) {
    return false;
  }
  if (!mpuWrite(REG_GYRO_CONFIG, 0x08)) {
    return false;
  }
  if (!mpuWrite(REG_ACCEL_CONFIG, 0x00)) {
    return false;
  }
  return true;
}

static bool readMotion(int16_t &ax, int16_t &ay,
                       int16_t &az, int16_t &gx,
                       int16_t &gy, int16_t &gz) {
  uint8_t b[14];
  if (!mpuRead(REG_ACCEL_XOUT_H, b, 14)) {
    return false;
  }
  ax = be16(&b[0]);
  ay = be16(&b[2]);
  az = be16(&b[4]);
  gx = be16(&b[8]);
  gy = be16(&b[10]);
  gz = be16(&b[12]);
  return true;
}

static bool calibrateGyro(uint16_t samples) {
  float sx = 0.0f, sy = 0.0f, sz = 0.0f;
  int16_t ax, ay, az, gx, gy, gz;
  for (uint16_t i = 0; i < samples; ++i) {
    if (!readMotion(ax, ay, az, gx, gy, gz)) {
      return false;
    }
    sx += gx;
    sy += gy;
    sz += gz;
    delay(5);
  }
  gyroBiasX = sx / samples;
  gyroBiasY = sy / samples;
  gyroBiasZ = sz / samples;
  return true;
}

static void updateAngles(float ax, float ay,
                         float az, float gx,
                         float gy, float dt) {
  float rollAcc = atan2f(ay, az) * RAD2DEG;
  float pitchAcc = atan2f(
      -ax, sqrtf(ay * ay + az * az));
  pitchAcc *= RAD2DEG;
  rollAngle = COMP_ALPHA * (rollAngle + gx * dt)
      + (1.0f - COMP_ALPHA) * rollAcc;
  pitchAngle = COMP_ALPHA * (pitchAngle + gy * dt)
      + (1.0f - COMP_ALPHA) * pitchAcc;
}

struct PidController {
  float kp = 0.0f;
  float ki = 0.0f;
  float kd = 0.0f;
  float integral = 0.0f;
  float prevMeas = 0.0f;
  float dFiltered = 0.0f;
  float outMin = -45.0f;
  float outMax = 45.0f;
  float iMin = -20.0f;
  float iMax = 20.0f;

  void configure(float p, float i, float d) {
    kp = p;
    ki = i;
    kd = d;
  }

  void reset(float measured) {
    integral = 0.0f;
    prevMeas = measured;
    dFiltered = 0.0f;
  }

  float update(float setpoint, float measured,
               float dt) {
    if (dt <= 0.0f) {
      return 0.0f;
    }
    float error = setpoint - measured;
    integral += error * dt;
    integral = clampf(integral, iMin, iMax);
    float dRaw = -(measured - prevMeas) / dt;
    dFiltered = 0.8f * dFiltered + 0.2f * dRaw;
    prevMeas = measured;
    float out = kp * error + ki * integral
        + kd * dFiltered;
    return clampf(out, outMin, outMax);
  }
};

PidController pidRoll;
PidController pidPitch;

static uint16_t angleToPulse(float angle) {
  angle = clampf(angle, SERVO_MIN_DEG, SERVO_MAX_DEG);
  float us = SERVO_CENTER_US
      + angle * (SERVO_HALF_US / 90.0f);
  return (uint16_t)us;
}

static uint32_t pulseToDuty(uint16_t pulseUs) {
  uint64_t full = (1ULL << PWM_RES) - 1ULL;
  uint64_t duty = (uint64_t)pulseUs * full;
  duty += PWM_PERIOD_US / 2;
  duty /= PWM_PERIOD_US;
  return (uint32_t)duty;
}

static void pwmSetup() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_SERVO_ROLL, PWM_FREQ, PWM_RES);
  ledcAttach(PIN_SERVO_PITCH, PWM_FREQ, PWM_RES);
#else
  ledcSetup(0, PWM_FREQ, PWM_RES);
  ledcSetup(1, PWM_FREQ, PWM_RES);
  ledcAttachPin(PIN_SERVO_ROLL, 0);
  ledcAttachPin(PIN_SERVO_PITCH, 1);
#endif
}

static void pwmWrite(uint8_t pin, uint8_t channel,
                     uint32_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)channel;
  ledcWrite(pin, duty);
#else
  (void)pin;
  ledcWrite(channel, duty);
#endif
}

static void writeServo(uint8_t pin, uint8_t channel,
                       float angle) {
  uint16_t pulse = angleToPulse(angle);
  pwmWrite(pin, channel, pulseToDuty(pulse));
}

static float readBattery() {
  uint32_t mv = 0;
  for (uint8_t i = 0; i < 8; ++i) {
    mv += analogReadMilliVolts(PIN_BATTERY);
  }
  float pin = (mv / 8.0f) / 1000.0f;
  return pin * BATTERY_RATIO;
}

static void updateBattery() {
  float v = readBattery();
  if (!batteryValid) {
    batteryVoltage = v;
    batteryValid = true;
  } else {
    batteryVoltage = 0.9f * batteryVoltage
        + 0.1f * v;
  }
  if (batteryVoltage < BATTERY_LOW) {
    batteryLow = true;
  } else if (batteryVoltage > BATTERY_RECOVER) {
    batteryLow = false;
  }
}

static String stateJson() {
  String s;
  s.reserve(320);
  s += "{\"roll\":"; s += String(rollAngle, 2);
  s += ",\"pitch\":"; s += String(pitchAngle, 2);
  s += ",\"targetRoll\":";
  s += String(targetRoll, 2);
  s += ",\"targetPitch\":";
  s += String(targetPitch, 2);
  s += ",\"servoRoll\":";
  s += String(servoRoll, 2);
  s += ",\"servoPitch\":";
  s += String(servoPitch, 2);
  s += ",\"battery\":";
  s += String(batteryVoltage, 2);
  s += ",\"lowBattery\":";
  s += batteryLow ? "true" : "false";
  s += ",\"mode\":\"";
  s += stabilize ? "stabilize" : "manual";
  s += "\",\"mpu\":";
  s += mpuOk ? "true" : "false";
  s += "}";
  return s;
}

static const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport"
      content="width=device-width, initial-scale=1">
<title>Гимбал ESP32</title>
<style>
body{font-family:system-ui,sans-serif;background:#111;
     color:#eee;margin:0;padding:16px}
h1{font-size:1.4rem;margin:0 0 12px}
.card{background:#1c1c1e;border-radius:12px;
      padding:12px;margin-bottom:12px}
.row{display:flex;justify-content:space-between;
     padding:4px 0}
.row b{font-variant-numeric:tabular-nums}
label{display:block;margin:10px 0}
input[type=range]{width:100%}
button{width:100%;padding:12px;border:0;
       border-radius:8px;background:#0a84ff;
       color:#fff;font-size:1rem}
.muted{color:#888;font-size:.9rem}
</style>
</head>
<body>
<h1>Гимбал ESP32</h1>
<div class="card">
  <div class="row"><span>Крен</span>
    <b id="roll">–</b></div>
  <div class="row"><span>Тангаж</span>
    <b id="pitch">–</b></div>
  <div class="row"><span>Батарея</span>
    <b id="battery">–</b></div>
  <div class="row"><span>Режим</span>
    <b id="mode">–</b></div>
  <div class="row"><span>MPU6050</span>
    <b id="mpu">–</b></div>
</div>
<div class="card">
  <label>Задание крена:
    <input id="targetRoll" type="range"
           min="-45" max="45" step="1" value="0">
    <span id="targetRollVal">0°</span>
  </label>
  <label>Задание тангажа:
    <input id="targetPitch" type="range"
           min="-45" max="45" step="1" value="0">
    <span id="targetPitchVal">0°</span>
  </label>
  <label><input id="stabilize" type="checkbox"
                checked> Стабилизация</label>
  <button id="calibrate">Калибровать гироскоп</button>
  <p class="muted">Подключение: Gimbal-ESP32,
     пароль gimbal1234</p>
</div>
<script>
const $ = id => document.getElementById(id);
let drag = false;
let sendTimer = null;

async function refresh() {
  const r = await fetch('/api/state');
  const s = await r.json();
  $('roll').textContent = s.roll.toFixed(1) + '°';
  $('pitch').textContent = s.pitch.toFixed(1) + '°';
  $('battery').textContent =
      s.battery.toFixed(2) + ' В'
      + (s.lowBattery ? ' (низкий)' : '');
  $('mode').textContent = s.mode === 'stabilize'
      ? 'стабилизация' : 'ручной';
  $('mpu').textContent = s.mpu ? 'OK' : 'нет';
  if (!drag) {
    $('targetRoll').value = s.targetRoll;
    $('targetPitch').value = s.targetPitch;
    $('targetRollVal').textContent =
        s.targetRoll.toFixed(0) + '°';
    $('targetPitchVal').textContent =
        s.targetPitch.toFixed(0) + '°';
  }
}

async function sendControl() {
  const q = new URLSearchParams({
    roll: $('targetRoll').value,
    pitch: $('targetPitch').value,
    mode: $('stabilize').checked
        ? 'stabilize' : 'manual'
  });
  await fetch('/api/control?' + q);
}

function queueControl() {
  clearTimeout(sendTimer);
  sendTimer = setTimeout(sendControl, 50);
}

function bindRange(id) {
  const el = $(id);
  el.addEventListener('input', () => {
    drag = true;
    $(id + 'Val').textContent = el.value + '°';
    queueControl();
  });
  el.addEventListener('change', () => {
    drag = false;
    sendControl();
  });
}

bindRange('targetRoll');
bindRange('targetPitch');
$('stabilize').addEventListener(
    'change', sendControl);
$('calibrate').addEventListener('click', async () => {
  $('calibrate').disabled = true;
  try {
    await fetch('/api/calibrate');
  } finally {
    $('calibrate').disabled = false;
  }
});
setInterval(refresh, 200);
refresh();
</script>
</body>
</html>
)HTML";

static void handleRoot() {
  server.send(200, "text/html; charset=utf-8",
              INDEX_HTML);
}

static void handleState() {
  server.send(200, "application/json",
              stateJson());
}

static void handleControl() {
  if (server.hasArg("roll")) {
    float r = server.arg("roll").toFloat();
    targetRoll = clampf(r, -45.0f, 45.0f);
  }
  if (server.hasArg("pitch")) {
    float p = server.arg("pitch").toFloat();
    targetPitch = clampf(p, -45.0f, 45.0f);
  }
  if (server.hasArg("mode")) {
    String m = server.arg("mode");
    stabilize = (m == "stabilize" || m == "1"
                 || m == "true");
    pidRoll.reset(rollAngle);
    pidPitch.reset(pitchAngle);
  }
  server.send(200, "application/json",
              stateJson());
}

static void handleCalibrate() {
  bool ok = calibrateGyro(200);
  String json = "{\"ok\":";
  json += ok ? "true" : "false";
  json += "}";
  server.send(200, "application/json", json);
}

static void handleNotFound() {
  server.send(404, "application/json",
              "{\"error\":\"not found\"}");
}

static void runControl() {
  if (!mpuOk) {
    return;
  }
  int16_t ax, ay, az, gx, gy, gz;
  if (!readMotion(ax, ay, az, gx, gy, gz)) {
    return;
  }
  uint32_t now = micros();
  float dt = (now - lastLoopUs) * 1e-6f;
  lastLoopUs = now;
  if (dt <= 0.0f || dt > 0.05f) {
    dt = 0.01f;
  }
  float fax = ax / ACCEL_SCALE;
  float fay = ay / ACCEL_SCALE;
  float faz = az / ACCEL_SCALE;
  float fgx = (gx - gyroBiasX) / GYRO_SCALE;
  float fgy = (gy - gyroBiasY) / GYRO_SCALE;
  updateAngles(fax, fay, faz, fgx, fgy, dt);

  if (stabilize) {
    servoRoll = ROLL_SIGN * pidRoll.update(
        targetRoll, rollAngle, dt);
    servoPitch = PITCH_SIGN * pidPitch.update(
        targetPitch, pitchAngle, dt);
  } else {
    servoRoll = ROLL_SIGN * clampf(
        targetRoll, SERVO_MIN_DEG, SERVO_MAX_DEG);
    servoPitch = PITCH_SIGN * clampf(
        targetPitch, SERVO_MIN_DEG, SERVO_MAX_DEG);
    pidRoll.reset(rollAngle);
    pidPitch.reset(pitchAngle);
  }

  if (!batteryLow) {
    writeServo(PIN_SERVO_ROLL, 0, servoRoll);
    writeServo(PIN_SERVO_PITCH, 1, servoPitch);
  } else {
    pwmWrite(PIN_SERVO_ROLL, 0, 0);
    pwmWrite(PIN_SERVO_PITCH, 1, 0);
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("Gimbal ESP32 start");

  Wire.begin(PIN_SDA, PIN_SCL, I2C_FREQ);
  Wire.setClock(I2C_FREQ);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_BATTERY, ADC_11db);
  updateBattery();

  pwmSetup();
  if (!batteryLow) {
    writeServo(PIN_SERVO_ROLL, 0, 0.0f);
    writeServo(PIN_SERVO_PITCH, 1, 0.0f);
  }

  mpuOk = mpuInit();
  if (mpuOk) {
    delay(100);
    mpuOk = calibrateGyro(200);
  }
  if (!mpuOk) {
    stabilize = false;
    pwmWrite(PIN_SERVO_ROLL, 0, 0);
    pwmWrite(PIN_SERVO_PITCH, 1, 0);
    Serial.println("MPU6050 not found");
  }

  pidRoll.configure(2.5f, 0.08f, 0.12f);
  pidPitch.configure(2.2f, 0.06f, 0.10f);
  pidRoll.reset(rollAngle);
  pidPitch.reset(pitchAngle);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  WiFi.setSleep(false);

  server.on("/", handleRoot);
  server.on("/api/state", handleState);
  server.on("/api/control", handleControl);
  server.on("/api/calibrate", handleCalibrate);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.print("AP: ");
  Serial.println(AP_SSID);
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());
  lastLoopUs = micros();
  nextLoopUs = lastLoopUs;
  lastBatteryMs = millis();
}
void loop() {
  server.handleClient();

  uint32_t now = micros();
  if ((int32_t)(now - nextLoopUs) >= 0) {
    nextLoopUs += LOOP_PERIOD_US;
    if ((int32_t)(now - nextLoopUs) > 0) {
      nextLoopUs = now + LOOP_PERIOD_US;
    }
    runControl();
  }

  uint32_t ms = millis();
  if (ms - lastBatteryMs >= BATTERY_PERIOD_MS) {
    lastBatteryMs = ms;
    updateBattery();
  }
}
