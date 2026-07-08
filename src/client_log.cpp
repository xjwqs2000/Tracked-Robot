#include "client_log.h"

#include <WiFi.h>
#include <esp_netif.h>
#include <esp_wifi.h>
#include <string.h>

namespace {

bool g_stationLogPending = false;
unsigned long g_stationLogAt = 0;

// 作用：向串口打印带标签的单行键值信息。
// 入参：label — 字段名；value — 字段值（空则打印 "(empty)"）
// 出参：无
void logTrimmedLine(const char* label, const char* value) {
  Serial.printf("  - %s: %s\n", label, (value && value[0]) ? value : "(empty)");
}

// 作用：将 User-Agent 括号内 comment 按分号拆分为多行打印。
// 入参：comment — 括号内的原始字符串（如 "iPhone; CPU iPhone OS ..."）
// 出参：无
void logSemicolonFields(const char* comment) {
  if (!comment || comment[0] == '\0') {
    return;
  }

  char buffer[128];
  size_t len = strlen(comment);
  if (len >= sizeof(buffer)) {
    len = sizeof(buffer) - 1;
  }
  memcpy(buffer, comment, len);
  buffer[len] = '\0';

  uint8_t fieldIndex = 0;
  char* rest = buffer;
  while (rest && *rest) {
    char* semicolon = strchr(rest, ';');
    if (semicolon) {
      *semicolon = '\0';
    }

    while (*rest == ' ') {
      rest++;
    }

    size_t fieldLen = strlen(rest);
    while (fieldLen > 0 && rest[fieldLen - 1] == ' ') {
      rest[--fieldLen] = '\0';
    }

    if (fieldLen > 0) {
      Serial.printf("      [%u] %s\n", fieldIndex++, rest);
    }

    if (!semicolon) {
      break;
    }
    rest = semicolon + 1;
  }
}

// 作用：解析完整 User-Agent 字符串，逐段打印 product/comment 及子字段。
// 入参：ua — 完整 User-Agent 字符串
// 出参：无
void logUserAgentParts(const char* ua) {
  if (!ua || ua[0] == '\0') {
    Serial.println("[page-open] User-Agent: (empty)");
    return;
  }

  Serial.printf("[page-open] User-Agent (full): %s\n", ua);
  Serial.println("[page-open] User-Agent parts:");

  uint8_t partIndex = 0;
  const char* cursor = ua;

  while (*cursor) {
    while (*cursor == ' ') {
      cursor++;
    }
    if (!*cursor) {
      break;
    }

    char token[128];
    size_t tokenLen = 0;

    if (*cursor == '(') {
      cursor++;
      while (*cursor && *cursor != ')' && tokenLen < sizeof(token) - 1) {
        token[tokenLen++] = *cursor++;
      }
      if (*cursor == ')') {
        cursor++;
      }
      token[tokenLen] = '\0';
      Serial.printf("  [%u] comment: %s\n", partIndex, token);
      logSemicolonFields(token);
    } else {
      while (*cursor && *cursor != ' ' && *cursor != '(' && tokenLen < sizeof(token) - 1) {
        token[tokenLen++] = *cursor++;
      }
      token[tokenLen] = '\0';

      const char* slash = strchr(token, '/');
      if (slash) {
        const size_t nameLen = static_cast<size_t>(slash - token);
        char name[64];
        char version[64];
        size_t copyLen = nameLen < sizeof(name) - 1 ? nameLen : sizeof(name) - 1;
        memcpy(name, token, copyLen);
        name[copyLen] = '\0';
        snprintf(version, sizeof(version), "%s", slash + 1);
        Serial.printf("  [%u] product: %s\n", partIndex, token);
        logTrimmedLine("name", name);
        logTrimmedLine("version", version);
      } else {
        Serial.printf("  [%u] token: %s\n", partIndex, token);
      }
    }

    partIndex++;
  }
}

// 作用：在客户端连上 AP 约 500ms 后，打印各 station 的 IP 与 MAC。
// 入参：无
// 出参：无
void logApStationIps() {
  wifi_sta_list_t wifiStaList = {};
  if (esp_wifi_ap_get_sta_list(&wifiStaList) != ESP_OK) {
    return;
  }

  esp_netif_sta_list_t adapterStaList = {};
  esp_netif_get_sta_list(&wifiStaList, &adapterStaList);

  for (int i = 0; i < adapterStaList.num; i++) {
    const uint8_t* mac = adapterStaList.sta[i].mac;
    IPAddress ip(static_cast<uint32_t>(adapterStaList.sta[i].ip.addr));
    Serial.printf("[wifi] client connected | IP: %s | MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                  ip.toString().c_str(),
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    Serial.println("[wifi] (打开标定校准页后将打印完整 User-Agent)");
  }
}

// 作用：WiFi 事件回调，处理 AP 客户端连接与断开。
// 入参：event — 事件类型；info — 事件附带信息（含 MAC 等）
// 出参：无
void onWiFiEvent(arduino_event_id_t event, arduino_event_info_t info) {
  if (event == ARDUINO_EVENT_WIFI_AP_STACONNECTED) {
    const uint8_t* mac = info.wifi_ap_staconnected.mac;
    Serial.printf("[wifi] client joining | MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    g_stationLogPending = true;
    g_stationLogAt = millis();
  } else if (event == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) {
    const uint8_t* mac = info.wifi_ap_stadisconnected.mac;
    Serial.printf("[wifi] client disconnected | MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  }
}

}  // namespace

// 作用：注册 WiFi.onEvent 回调。
// 入参：无
// 出参：无
void clientLogInit() {
  WiFi.onEvent(onWiFiEvent);
}

// 作用：非阻塞轮询，延迟打印 AP 客户端 IP（等待 DHCP 分配）。
// 入参：无
// 出参：无
void clientLogPoll() {
  if (g_stationLogPending && millis() - g_stationLogAt >= 500) {
    g_stationLogPending = false;
    logApStationIps();
  }
}

// 作用：打开标定校准页时打印 IP、请求行及完整 User-Agent 解析结果。
// 入参：server — 当前 HTTP 请求的 WebServer 引用
// 出参：无
void clientLogPageOpen(WebServer& server) {
  const IPAddress ip = server.client().remoteIP();
  const String userAgent = server.header("User-Agent");
  const String uri = server.uri();
  const String method = (server.method() == HTTP_GET) ? "GET" : "OTHER";

  if (userAgent.length() == 0) {
    Serial.printf("[page-open] probe | IP: %s | %s %s\n",
                  ip.toString().c_str(), method.c_str(), uri.c_str());
    return;
  }

  Serial.println("[page-open] ===== 打开标定校准页 =====");
  Serial.printf("[page-open] IP: %s\n", ip.toString().c_str());
  Serial.printf("[page-open] Request: %s %s\n", method.c_str(), uri.c_str());
  logUserAgentParts(userAgent.c_str());
  Serial.println("[page-open] =====================");
}
