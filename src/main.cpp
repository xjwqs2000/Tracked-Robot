#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <HTTP_Method.h>

#include "battery.h"
#include "calibration.h"
#include "client_log.h"
#include "config.h"
#include "motor.h"
#include "motor_smooth.h"
#include "status_led.h"
#include "web_page.h"

WebServer server(WEB_SERVER_PORT);

bool g_running = false;              ///< 标定是否运行中
unsigned long g_startMs = 0;         ///< 本次标定启动时刻（millis）
unsigned long g_lastElapsedMs = 0;   ///< 上次标定耗时（毫秒）
uint8_t g_freeModePwm = FREE_MODE_PWM_DEFAULT;  ///< 自由模式当前 PWM
bool g_freeDriving = false;          ///< 自由模式是否正在驱动

// 作用：将 PWM 限制在自由模式允许范围内。
// 入参：pwm — 原始值
// 出参：钳位后的 PWM
uint8_t clampFreeModePwm(int pwm) {
  if (pwm < static_cast<int>(FREE_MODE_PWM_MIN)) {
    return FREE_MODE_PWM_MIN;
  }
  if (pwm > static_cast<int>(FREE_MODE_PWM_MAX)) {
    return FREE_MODE_PWM_MAX;
  }
  return static_cast<uint8_t>(pwm);
}

// 作用：获取当前应显示的标定耗时。
// 入参：无
// 出参：运行中返回实时耗时；停止后返回上次记录的耗时（毫秒）
unsigned long currentElapsedMs() {
  if (g_running) {
    return millis() - g_startMs;
  }
  return g_lastElapsedMs;
}

// 作用：构造并发送 /api/status 的 JSON 响应。
// 入参：无
// 出参：无（HTTP 200 JSON 写入客户端）
void sendJsonStatus() {
  char distanceText[16];
  calibrationFormatDistanceCm(distanceText, sizeof(distanceText));

  char body[360];
  if (batteryIsAvailable()) {
    snprintf(body, sizeof(body),
             "{\"running\":%s,\"elapsed_ms\":%lu,\"last_elapsed_ms\":%lu,"
             "\"pwm\":%u,\"distance_cm\":\"%s\","
             "\"battery\":{\"available\":true,\"voltage_v\":%.2f,\"percent\":%d,"
             "\"status\":\"%s\",\"label\":\"%s\"}}",
             g_running ? "true" : "false",
             currentElapsedMs(),
             g_lastElapsedMs,
             CALIBRATION_PWM,
             distanceText,
             batteryGetVoltageV(),
             batteryGetPercent(),
             batteryGetStatusCode(),
             batteryGetStatusLabel());
  } else {
    snprintf(body, sizeof(body),
             "{\"running\":%s,\"elapsed_ms\":%lu,\"last_elapsed_ms\":%lu,"
             "\"pwm\":%u,\"distance_cm\":\"%s\","
             "\"battery\":{\"available\":false,\"voltage_v\":0,\"percent\":-1,"
             "\"status\":\"%s\",\"label\":\"%s\"}}",
             g_running ? "true" : "false",
             currentElapsedMs(),
             g_lastElapsedMs,
             CALIBRATION_PWM,
             distanceText,
             batteryGetStatusCode(),
             batteryGetStatusLabel());
  }
  server.send(200, "application/json", body);
}

// 作用：处理 GET /，记录访问日志并返回标定网页。
// 入参：无（使用全局 server 解析请求）
// 出参：无（HTTP 200 HTML 页面）
void handleRoot() {
  clientLogPageOpen(server);
  server.send_P(200, "text/html", WEB_PAGE);
}

// 作用：处理 GET /api/status，返回运行状态与耗时。
// 入参：无
// 出参：无（委托 sendJsonStatus 响应 JSON）
void handleStatus() {
  sendJsonStatus();
}

// 作用：处理 GET /api/distance，返回当前标定距离及是否可编辑。
// 入参：无
// 出参：无（HTTP 200 JSON：distance_cm、editable）
void handleGetDistance() {
  char distanceText[16];
  calibrationFormatDistanceCm(distanceText, sizeof(distanceText));

  char body[96];
  snprintf(body, sizeof(body),
           "{\"ok\":true,\"distance_cm\":\"%s\",\"editable\":%s}",
           distanceText,
           calibrationCanChangeDistance() ? "true" : "false");
  server.send(200, "application/json", body);
}

// 作用：处理 POST /api/distance，保存表单参数 distance。
// 入参：无（从 server.arg("distance") 读取请求体参数）
// 出参：无（成功 HTTP 200；失败 HTTP 400 含 error 字段）
void handleSetDistance() {
  if (!server.hasArg("distance")) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"缺少 distance 参数\"}");
    return;
  }

  const String distanceArg = server.arg("distance");
  char errorMsg[64];
  if (!calibrationSetDistanceFromString(distanceArg.c_str(), errorMsg, sizeof(errorMsg))) {
    char body[128];
    snprintf(body, sizeof(body), "{\"ok\":false,\"error\":\"%s\"}", errorMsg);
    server.send(400, "application/json", body);
    return;
  }

  char distanceText[16];
  calibrationFormatDistanceCm(distanceText, sizeof(distanceText));
  char body[96];
  snprintf(body, sizeof(body), "{\"ok\":true,\"distance_cm\":\"%s\"}", distanceText);
  server.send(200, "application/json", body);
}

// 作用：处理 POST /api/start，启动双电机并开始计时。
// 入参：无
// 出参：无（成功 HTTP 200 JSON：ok、elapsed_ms=0、pwm）
void handleStart() {
  if (g_freeDriving || motorSmoothIsActive()) {
    server.send(409, "application/json", "{\"ok\":false,\"error\":\"自由模式运行中，请先松开方向键\"}");
    return;
  }
  if (g_running) {
    server.send(409, "application/json", "{\"ok\":false,\"error\":\"已在运行中\"}");
    return;
  }

  motorSmoothCancel();
  motorForward(CALIBRATION_PWM);
  g_startMs = millis();
  g_running = true;
  calibrationSetRunning(true);

  char distanceText[16];
  calibrationFormatDistanceCm(distanceText, sizeof(distanceText));
  Serial.printf("[calib] start, pwm=%u, distance=%s cm\n", CALIBRATION_PWM, distanceText);

  char body[96];
  snprintf(body, sizeof(body), "{\"ok\":true,\"elapsed_ms\":0,\"pwm\":%u}", CALIBRATION_PWM);
  server.send(200, "application/json", body);
}

// 作用：处理 POST /api/stop，停止电机并记录本次标定耗时。
// 入参：无
// 出参：无（成功 HTTP 200 JSON：ok、elapsed_ms、distance_cm）
void handleStop() {
  if (!g_running) {
    server.send(409, "application/json", "{\"ok\":false,\"error\":\"当前未在运行\"}");
    return;
  }

  motorStop();
  motorSmoothCancel();
  g_lastElapsedMs = millis() - g_startMs;
  g_running = false;
  calibrationSetRunning(false);

  char distanceText[16];
  calibrationFormatDistanceCm(distanceText, sizeof(distanceText));
  Serial.printf("[calib] stop, elapsed=%lu ms, distance=%s cm\n", g_lastElapsedMs, distanceText);

  char body[128];
  snprintf(body, sizeof(body),
           "{\"ok\":true,\"elapsed_ms\":%lu,\"distance_cm\":\"%s\"}",
           g_lastElapsedMs,
           distanceText);
  server.send(200, "application/json", body);
}

// 作用：处理 POST /api/drive，自由模式方向控制。
// 入参：direction（forward|backward|left|right|stop）、pwm（可选，170~250）
// 出参：无（HTTP 200/400/409 JSON）
void handleDrive() {
  if (g_running) {
    server.send(409, "application/json", "{\"ok\":false,\"error\":\"标定运行中，无法使用自由模式\"}");
    return;
  }

  if (!server.hasArg("direction")) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"缺少 direction 参数\"}");
    return;
  }

  const String direction = server.arg("direction");
  if (server.hasArg("pwm")) {
    g_freeModePwm = clampFreeModePwm(server.arg("pwm").toInt());
  }

  if (direction == "stop") {
    motorSmoothStop();
    g_freeDriving = motorSmoothIsActive();
    Serial.println("[free] stop (ramp)");
    char body[80];
    snprintf(body, sizeof(body), "{\"ok\":true,\"direction\":\"stop\",\"pwm\":%u}", g_freeModePwm);
    server.send(200, "application/json", body);
    return;
  }

  g_freeDriving = true;
  if (direction == "forward") {
    motorSmoothSet(MotorDriveMode::Forward, g_freeModePwm);
  } else if (direction == "backward") {
    motorSmoothSet(MotorDriveMode::Backward, g_freeModePwm);
  } else if (direction == "left") {
    motorSmoothSet(MotorDriveMode::TurnLeft, g_freeModePwm);
  } else if (direction == "right") {
    motorSmoothSet(MotorDriveMode::TurnRight, g_freeModePwm);
  } else {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"无效 direction\"}");
    return;
  }

  Serial.printf("[free] drive dir=%s pwm=%u\n", direction.c_str(), g_freeModePwm);
  char body[96];
  snprintf(body, sizeof(body),
           "{\"ok\":true,\"direction\":\"%s\",\"pwm\":%u}",
           direction.c_str(),
           g_freeModePwm);
  server.send(200, "application/json", body);
}

// 作用：处理 GET /api/free，返回自由模式 PWM 配置。
// 入参：无
// 出参：无（HTTP 200 JSON）
void handleFreeStatus() {
  char body[128];
  snprintf(body, sizeof(body),
           "{\"ok\":true,\"pwm\":%u,\"pwm_min\":%u,\"pwm_max\":%u,\"driving\":%s}",
           g_freeModePwm,
           FREE_MODE_PWM_MIN,
           FREE_MODE_PWM_MAX,
           g_freeDriving ? "true" : "false");
  server.send(200, "application/json", body);
}

// 作用：对系统探测类请求返回 204，避免无意义 404 日志。
// 入参：无
// 出参：无（HTTP 204 No Content）
void handleNoContent() {
  server.send(204);
}

// 作用：处理未注册路由，返回 404。
// 入参：无（从 server.uri() 获取请求路径）
// 出参：无（HTTP 404 文本响应）
void handleNotFound() {
  Serial.printf("[web] 404: %s\n", server.uri().c_str());
  server.send(404, "text/plain", "Not Found");
}

// 作用：注册全部 HTTP 路由并启动 WebServer。
// 入参：无
// 出参：无
void setupWebServer() {
  server.on("/favicon.ico", HTTP_GET, handleNoContent);
  server.on("/apple-touch-icon.png", HTTP_GET, handleNoContent);
  server.on("/apple-touch-icon-precomposed.png", HTTP_GET, handleNoContent);
  server.on("/generate_204", HTTP_GET, handleNoContent);
  server.on("/hotspot-detect.html", HTTP_GET, handleNoContent);
  server.on("/library/test/success.html", HTTP_GET, handleNoContent);
  server.on("/success.txt", HTTP_GET, handleNoContent);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/distance", HTTP_GET, handleGetDistance);
  server.on("/api/distance", HTTP_POST, handleSetDistance);
  server.on("/api/start", HTTP_POST, handleStart);
  server.on("/api/stop", HTTP_POST, handleStop);
  server.on("/api/drive", HTTP_POST, handleDrive);
  server.on("/api/free", HTTP_GET, handleFreeStatus);
  server.onNotFound(handleNotFound);
  server.begin();
}

// 作用：配置 ESP32 为 WiFi AP 模式并打印连接信息。
// 入参：无
// 出参：无
void setupWiFiAp() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);

  Serial.println();
  Serial.println("JJ启动");
  Serial.println("=== 标定校准 Web 服务 ===");
  Serial.printf("WiFi AP: %s / %s\n", WIFI_AP_SSID, WIFI_AP_PASS);
  Serial.printf("访问地址: http://%s\n", WiFi.softAPIP().toString().c_str());
  Serial.printf("标定 PWM: %u\n", CALIBRATION_PWM);
}

// 作用：Arduino 入口，初始化串口、电机、标定、WiFi 与 Web 服务。
// 入参：无
// 出参：无
void setup() {
  Serial.begin(115200);

  unsigned long serialWaitStart = millis();
  while (!Serial && millis() - serialWaitStart < 3000) {
    delay(10);
  }

  statusLedInit();
  batteryInit();
  motorInit();
  motorSmoothInit();
  calibrationInit();
  setupWiFiAp();
  clientLogInit();
  setupWebServer();
}

// 作用：Arduino 主循环，非阻塞处理客户端日志轮询与 HTTP 请求。
// 入参：无
// 出参：无
void loop() {
  statusLedTick();
  motorSmoothTick();
  batteryTick(g_running || g_freeDriving || motorSmoothIsActive());
  if (!motorSmoothIsActive() && !g_running) {
    g_freeDriving = false;
  }
  clientLogPoll();
  server.handleClient();
}
