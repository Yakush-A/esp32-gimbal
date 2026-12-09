#include "GimbalWebServer.h"

#include "ApplicationContext.h"
#include "WebPage.h"

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <WiFi.h>

#include <cstdio>

namespace {

String read_string(const AsyncWebServerRequest *request, const char *name, const char *fallback) {
    const AsyncWebParameter *param = request->getParam(name);
    if (param == nullptr || param->value().isEmpty()) {
        return {fallback};
    }
    return param->value();
}

float read_float(const AsyncWebServerRequest *request, const char *name, const float fallback) {
    const AsyncWebParameter *param = request->getParam(name);
    if (param == nullptr || param->value().isEmpty()) {
        return fallback;
    }
    return param->value().toFloat();
}

void handle_root(AsyncWebServerRequest *request) {
    request->send(200, "text/html", INDEX_HTML);
}

void handle_state(AsyncWebServerRequest *request) {
    char body[256];
    snprintf(
        body,
        sizeof(body),
        R"({"mode":"%s","roll":%.2f,"pitch":%.2f,"targetRoll":%.2f,"targetPitch":%.2f,"servoRoll":%.2f,"servoPitch":%.2f})",
        stabilize ? "stabilize" : "manual",
        mpu6050.getAngleX(),
        mpu6050.getAngleY(),
        target_roll,
        target_pitch,
        servo_roll_pos,
        servo_pitch_pos
    );

    request->send(200, "application/json", body);
}

void handle_control(AsyncWebServerRequest *request) {
    if (const String mode = read_string(request, "mode", ""); mode == "stabilize") {
        stabilize = true;
        target_roll = 0;
        target_pitch = 0;
    } else if (mode == "manual") {
        const float roll = constrain(read_float(request, "roll", target_roll), -45.0f, 45.0f);
        const float pitch = constrain(read_float(request, "pitch", target_pitch), -45.0f, 45.0f);

        stabilize = false;
        target_roll = roll;
        target_pitch = pitch;
        stabilizer.set_manual(roll, pitch);
    } else {
        request->send(400, "application/json", R"({"error":"mode must be manual or stabilize"})");
        return;
    }

    request->send(200, "application/json", R"({"status":"OK"})");
}

void handle_calibrate(AsyncWebServerRequest *request) {
    calibrate_requested = true;
    request->send(200, "application/json", R"({"status":"started"})");
}

void handle_not_found(AsyncWebServerRequest *request) {
    request->send(404, "application/json", R"({"error":"not found"})");
}

} // namespace

void GimbalWebServer::begin() {
    xTaskCreatePinnedToCore(
        web_server_task,
        "WebTask",
        10000,
        this,
        1,
        &web_task_handler,
        0
    );
}

void GimbalWebServer::web_server_task(void *pvParameters) {
    auto *self = static_cast<GimbalWebServer *>(pvParameters);

    WiFi.softAP("Gimbal-ESP32", "gimbal1234");
    WiFi.setSleep(false);

    self->server.on("/", HTTP_GET, handle_root);
    self->server.on("/api/state", HTTP_GET, handle_state);
    self->server.on("/api/control", HTTP_GET, handle_control);
    self->server.on("/api/calibrate", HTTP_GET, handle_calibrate);
    self->server.onNotFound(handle_not_found);
    self->server.begin();

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
