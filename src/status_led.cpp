#include "status_led.h"
#include "config.h"

namespace {

unsigned long g_nextToggleMs = 0;  ///< 下次翻转 LED 的时刻
bool g_ledOn = false;              ///< 当前 LED 是否点亮

// 作用：设置状态灯输出电平。
// 入参：on — true 点亮，false 熄灭
// 出参：无
void statusLedWrite(bool on) {
  g_ledOn = on;
  digitalWrite(STATUS_LED_PIN, on ? HIGH : LOW);
}

}  // namespace

// 作用：配置 GPIO 为上电快闪，再进入心跳待机。
// 入参：无
// 出参：无
void statusLedInit() {
  pinMode(STATUS_LED_PIN, OUTPUT);
  statusLedWrite(false);

  for (uint8_t i = 0; i < STATUS_LED_BOOT_BLINKS; ++i) {
    statusLedWrite(true);
    delay(STATUS_LED_BOOT_ON_MS);
    statusLedWrite(false);
    if (i + 1 < STATUS_LED_BOOT_BLINKS) {
      delay(STATUS_LED_BOOT_OFF_MS);
    }
  }

  g_nextToggleMs = millis() + STATUS_LED_HEARTBEAT_MS;
  Serial.println("[status_led] 外接状态灯已初始化（上电快闪完成）");
}

// 作用：非阻塞心跳——每 STATUS_LED_HEARTBEAT_MS 短亮 STATUS_LED_HEARTBEAT_ON_MS。
// 入参：无
// 出参：无
void statusLedTick() {
  const unsigned long now = millis();

  if (g_ledOn) {
    if (now >= g_nextToggleMs) {
      statusLedWrite(false);
      g_nextToggleMs = now + STATUS_LED_HEARTBEAT_MS - STATUS_LED_HEARTBEAT_ON_MS;
    }
    return;
  }

  if (now >= g_nextToggleMs) {
    statusLedWrite(true);
    g_nextToggleMs = now + STATUS_LED_HEARTBEAT_ON_MS;
  }
}
