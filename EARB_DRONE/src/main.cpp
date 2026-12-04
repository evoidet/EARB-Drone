#include <Arduino.h>
#include <Wire.h>
#include "drone_pins.h"
#include "drone_config.h"
#if !EARB_WOKWI_SIM
#include <WiFi.h>
#include <WebServer.h>
#include <esp_camera.h>
#endif

// Camera SCCB uses its own I2C controller. Use I2C controller 1 for the MPU.
TwoWire imuBus(1);
bool imuReady = false;
bool cameraReady = false;

bool initImu() {
  if (!imuBus.begin(pins::MPU_SDA, pins::MPU_SCL, 100000)) return false;
  imuBus.beginTransmission(pins::MPU_ADDRESS);
  return imuBus.endTransmission() == 0;
}

#if !EARB_WOKWI_SIM
WebServer server(80);
bool initCamera() {
  if (!psramFound()) {
    Serial.println("ERROR: PSRAM not detected");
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
  camera.pin_pwdn = pins::CAM_PWDN;
  camera.pin_reset = pins::CAM_RESET;
  camera.xclk_freq_hz = 20000000;
  camera.pixel_format = PIXFORMAT_JPEG;
  camera.frame_size = FRAMESIZE_QVGA;
  camera.jpeg_quality = 12;
  camera.fb_count = 1;
  camera.fb_location = CAMERA_FB_IN_PSRAM;
  camera.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  esp_err_t error = esp_camera_init(&camera);
  if (error != ESP_OK) Serial.printf("Camera init error: 0x%x\n", error);
  return error == ESP_OK;
}
void handleStatus() {
  String json = "{\"camera\":";
  json += cameraReady ? "true" : "false";
  json += ",\"imu\":";
  json += imuReady ? "true" : "false";
  json += ",\"motorsArmed\":false}";
  server.send(200, "application/json", json);
}
void handleCapture() {
  if (!cameraReady) { server.send(503, "text/plain", "camera unavailable"); return; }
  camera_fb_t *frame = esp_camera_fb_get();
  if (!frame) { server.send(503, "text/plain", "capture failed"); return; }
  server.setContentLength(frame->len);
  server.send(200, "image/jpeg", "");
  server.client().write(frame->buf, frame->len);
  esp_camera_fb_return(frame);
}
void startNetwork() {
  if (!config::WIFI_SSID[0]) { Serial.println("Wi-Fi disabled: no SSID"); return; }
  WiFi.mode(WIFI_STA);
  WiFi.begin(config::WIFI_SSID, config::WIFI_PASSWORD);
  const uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < config::WIFI_TIMEOUT_MS) delay(100);
  if (WiFi.status() != WL_CONNECTED) { Serial.println("Wi-Fi timeout"); return; }
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/capture", HTTP_GET, handleCapture);
  server.begin();
  Serial.printf("HTTP diagnostics: http://%s/status and /capture\n", WiFi.localIP().toString().c_str());
}
#endif

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("EARB-Drone JOY-IT ESP32-CAM diagnostics");
  Serial.println("MOTORS: disconnected; no motor commands implemented");
#if !EARB_WOKWI_SIM
  cameraReady = initCamera();
  Serial.printf("OV2640: %s\n", cameraReady ? "ready" : "not ready");
#else
  Serial.println("Wokwi: ESP32 proxy; no camera simulation");
#endif
  imuReady = initImu();
  Serial.printf("MPU6050: %s\n", imuReady ? "detected" : "not detected");
#if !EARB_WOKWI_SIM
  startNetwork();
#endif
}
void loop() {
#if !EARB_WOKWI_SIM
  if (WiFi.status() == WL_CONNECTED) server.handleClient();
#endif
  delay(10);
}
