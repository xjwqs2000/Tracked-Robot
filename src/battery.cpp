#include "battery.h"
#include "config.h"
#include "motor.h"

namespace {

constexpr float kLiPoEmptyV = 3.0f;
constexpr float kLiPoFullV = 4.2f;
constexpr float kAdcValidMinV = 2.5f;
constexpr float kAdcValidMaxV = 4.5f;

float g_voltageV = 0.0f;
int g_percent = -1;
bool g_available = false;
const char* g_statusCode = "unwired";
const char* g_statusLabel = "未检测";

unsigned long g_lastSampleMs = 0;

// 作用：将毫伏 ADC 读数换算为电池电压。
// 入参：adcMilliVolts — analogReadMilliVolts 结果
// 出参：电池端电压（V）
float batteryMilliVoltsToCellV(uint32_t adcMilliVolts) {
  return (static_cast<float>(adcMilliVolts) / 1000.0f) * BATTERY_DIVIDER_RATIO;
}

// 作用：根据电压计算百分比并更新状态文案。
// 入参：cellV — 电池电压（V）
// 出参：无
void batteryApplyReading(float cellV) {
  g_voltageV = cellV;

  if (cellV < kAdcValidMinV || cellV > kAdcValidMaxV) {
    g_available = false;
    g_percent = -1;
    g_statusCode = "unwired";
    g_statusLabel = "未检测";
    return;
  }

  g_available = true;

  float ratio = (cellV - kLiPoEmptyV) / (kLiPoFullV - kLiPoEmptyV);
  if (ratio < 0.0f) {
    ratio = 0.0f;
  }
  if (ratio > 1.0f) {
    ratio = 1.0f;
  }
  g_percent = static_cast<int>(ratio * 100.0f + 0.5f);

  if (g_percent <= 10) {
    g_statusCode = "critical";
    g_statusLabel = "电量极低";
  } else if (g_percent <= 20) {
    g_statusCode = "low";
    g_statusLabel = "电量偏低";
  } else {
    g_statusCode = "ok";
    g_statusLabel = "电量正常";
  }
}

// 作用：对 ADC 引脚采样并换算电池电压。
// 入参：无
// 出参：无
void batterySampleNow() {
#if !BATTERY_MONITOR_ENABLED
  g_available = false;
  g_percent = -1;
  g_statusCode = "unwired";
  g_statusLabel = "未启用";
  return;
#else
  uint32_t sumMilliVolts = 0;
  for (uint8_t i = 0; i < BATTERY_ADC_SAMPLES; ++i) {
    sumMilliVolts += analogReadMilliVolts(BATTERY_ADC_PIN);
  }
  const float cellV = batteryMilliVoltsToCellV(sumMilliVolts / BATTERY_ADC_SAMPLES);
  batteryApplyReading(cellV);
#endif
}

}  // namespace

// 作用：配置 ADC 衰减并在 motorInit 占用引脚前完成首次读数。
// 入参：无
// 出参：无
void batteryInit() {
#if BATTERY_MONITOR_ENABLED
  analogSetAttenuation(ADC_11db);
  analogReadResolution(12);
  pinMode(BATTERY_ADC_PIN, INPUT);
  batterySampleNow();
  g_lastSampleMs = millis();
  Serial.printf("[battery] init: %.2f V, %d%%, %s\n",
                g_voltageV,
                g_percent,
                g_statusLabel);
#else
  g_statusLabel = "未启用";
  Serial.println("[battery] monitor disabled");
#endif
}

// 作用：电机停止时定期重新采样；运行中保留缓存。
// 入参：motorsRunning — 电机是否在跑
// 出参：无
void batteryTick(bool motorsRunning) {
#if !BATTERY_MONITOR_ENABLED
  return;
#else
  if (motorsRunning) {
    return;
  }

  const unsigned long now = millis();
  if (now - g_lastSampleMs < BATTERY_SAMPLE_INTERVAL_MS) {
    return;
  }
  g_lastSampleMs = now;

  motorReleaseBatteryAdcPin();
  batterySampleNow();
  motorRestoreBatteryAdcPin();
#endif
}

bool batteryIsAvailable() {
  return g_available;
}

float batteryGetVoltageV() {
  return g_voltageV;
}

int batteryGetPercent() {
  return g_percent;
}

const char* batteryGetStatusCode() {
  return g_statusCode;
}

const char* batteryGetStatusLabel() {
  return g_statusLabel;
}
