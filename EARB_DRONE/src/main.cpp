#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp_camera.h>

#include "drone_config.h"
#include "drone_pins.h"

namespace {

WebServer server(80);
bool cameraReady = false;
bool motorsArmed = false;

void keepMotorsOff() {
  for (size_t i = 0; i < pins::MOTOR_COUNT; ++i) {
    digitalWrite(pins::MOTOR[i], LOW);
    pinMode(pins::MOTOR[i], OUTPUT);
    ledcSetup(pins::MOTOR_PWM_CHANNEL[i], pins::MOTOR_PWM_HZ,
              pins::MOTOR_PWM_BITS);
    ledcAttachPin(pins::MOTOR[i], pins::MOTOR_PWM_CHANNEL[i]);
    ledcWrite(pins::MOTOR_PWM_CHANNEL[i], 0);
  }
}

void stopAllMotors() {
  motorsArmed = false;
  for (size_t i = 0; i < pins::MOTOR_COUNT; ++i) {
    ledcWrite(pins::MOTOR_PWM_CHANNEL[i], 0);
  }
}

bool probeMpu6050() {
  Wire.begin(pins::MPU_SDA, pins::MPU_SCL, 400000);
  Wire.beginTransmission(pins::MPU_ADDRESS);
  return Wire.endTransmission() == 0;
}

#if !EARB_WOKWI_SIM
bool initCamera() {
  if (!psramFound()) {
    Serial.println("ERROR: PSRAM not detected; camera disabled");
    return false;
  }

  camera_config_t camera{};
  camera.ledc_channel = LEDC_CHANNEL_0;
  camera.ledc_timer = LEDC_TIMER_0;
  camera.pin_d0 = pins::CAM_D0;
  camera.pin_d1 = pins::CAM_D1;
  camera.pin_d2 = pins::CAM_D2;
  camera.pin_d3 = pins::CAM_D3;
  camera.pin_d4 = pins::CAM_D4;
  camera.pin_d5 = pins::CAM_D5;
  camera.pin_d6 = pins::CAM_D6;
  camera.pin_d7 = pins::CAM_D7;
  camera.pin_xclk = pins::CAM_XCLK;
  camera.pin_pclk = pins::CAM_PCLK;
  camera.pin_vsync = pins::CAM_VSYNC;
  camera.pin_href = pins::CAM_HREF;
  camera.pin_sccb_sda = pins::CAM_SIOD;
  camera.pin_sccb_scl = pins::CAM_SIOC;
  camera.pin_pwdn = -1;
  camera.pin_reset = -1;
  camera.xclk_freq_hz = 16000000;
  camera.pixel_format = PIXFORMAT_JPEG;
  camera.frame_size = FRAMESIZE_VGA;
  camera.jpeg_quality = 12;
  camera.fb_count = 2;
  camera.fb_location = CAMERA_FB_IN_PSRAM;
  camera.grab_mode = CAMERA_GRAB_LATEST;
  camera.sccb_i2c_port = -1;

  const esp_err_t error = esp_camera_init(&camera);
  if (error != ESP_OK) {
    Serial.printf("ERROR: camera init failed: 0x%04x\n", error);
    return false;
  }
  return true;
}

void handleStatus() {
  String json = "{\"camera\":";
  json += cameraReady ? "true" : "false";
  json += ",\"motorsArmed\":";
  json += motorsArmed ? "true" : "false";
  json += ",\"psramBytes\":" + String(ESP.getPsramSize()) + "}";
  server.send(200, "application/json", json);
}

void handleCapture() {
  if (!cameraReady) {
    server.send(503, "text/plain", "camera unavailable\n");
    return;
  }
  camera_fb_t *frame = esp_camera_fb_get();
  if (frame == nullptr) {
    server.send(503, "text/plain", "capture failed\n");
    return;
  }
  server.setContentLength(frame->len);
  server.send(200, "image/jpeg", "");
  server.client().write(frame->buf, frame->len);
  esp_camera_fb_return(frame);
}

void startNetwork() {
  if (config::WIFI_SSID[0] == '\0') {
    Serial.println("Wi-Fi disabled: set WIFI_SSID in include/drone_config.h");
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(config::WIFI_SSID, config::WIFI_PASSWORD);
  const uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED &&
         millis() - started < config::WIFI_TIMEOUT_MS) {
    delay(100);
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("ERROR: Wi-Fi connection timed out");
    return;
  }
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/capture", HTTP_GET, handleCapture);
  server.begin();
  Serial.printf("HTTP diagnostics: http://%s/status and /capture\n",
                WiFi.localIP().toString().c_str());
}
#endif

}  // namespace

void setup() {
  // External 10 kOhm gate pull-downs keep the motors off before this executes.
  keepMotorsOff();
  Serial.begin(115200);
  delay(50);
  Serial.println("EARB-Drone single-MCU ESP32-S3 diagnostics");
  Serial.println("Motors: DISARMED (all PWM duty cycles are zero)");
  Serial.printf("MPU6050 at 0x%02x: %s\n", pins::MPU_ADDRESS,
                probeMpu6050() ? "detected" : "not detected");

#if EARB_WOKWI_SIM
  Serial.println("Wokwi: camera/OV2640 video path intentionally not simulated");
  Serial.printf("Wokwi: PSRAM reported: %u bytes\n", ESP.getPsramSize());
#else
  cameraReady = initCamera();
  Serial.printf("OV2640: %s\n", cameraReady ? "ready" : "not ready");
  startNetwork();
#endif
}

void loop() {
  stopAllMotors();
#if !EARB_WOKWI_SIM
  server.handleClient();
#endif
  delay(2);
}
