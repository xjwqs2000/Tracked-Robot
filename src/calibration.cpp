#include "calibration.h"

#include <Preferences.h>
#include <ctype.h>
#include <string.h>

namespace {

Preferences g_prefs;
uint32_t g_distanceHundredths = CALIB_DISTANCE_DEFAULT_HUNDREDTHS;
bool g_running = false;

// 作用：判断字符是否为 ASCII 数字 '0'~'9'。
// 入参：c — 待检测字符
// 出参：true 是数字；false 不是数字
bool isDigitChar(char c) {
  return c >= '0' && c <= '9';
}

}  // namespace

// 作用：更新标定运行标志，运行中时禁止改距离。
// 入参：running — true 运行中；false 已停止
// 出参：无
void calibrationSetRunning(bool running) {
  g_running = running;
}

// 作用：查询是否允许修改标定距离。
// 入参：无
// 出参：true 可修改；false 运行中不可修改
bool calibrationCanChangeDistance() {
  return !g_running;
}

// 作用：从 Flash（NVS）读取标定距离，越界则恢复默认 10 cm。
// 入参：无
// 出参：无（结果存入全局 g_distanceHundredths）
void calibrationInit() {
  g_prefs.begin("calib", false);
  const uint32_t stored = g_prefs.getUInt("dist", CALIB_DISTANCE_DEFAULT_HUNDREDTHS);
  if (stored >= CALIB_DISTANCE_MIN_HUNDREDTHS && stored <= CALIB_DISTANCE_MAX_HUNDREDTHS) {
    g_distanceHundredths = stored;
  } else {
    g_distanceHundredths = CALIB_DISTANCE_DEFAULT_HUNDREDTHS;
  }

  char distanceText[16];
  calibrationFormatDistanceCm(distanceText, sizeof(distanceText));
  Serial.printf("[calib] distance loaded: %s cm\n", distanceText);
}

// 作用：返回当前标定距离的内部整型值。
// 入参：无
// 出参：距离（百分之一厘米，1000 = 10 cm）
uint32_t calibrationGetDistanceHundredths() {
  return g_distanceHundredths;
}

// 作用：将 g_distanceHundredths 格式化为人类可读的厘米字符串。
// 入参：out — 输出缓冲区；outLen — 缓冲区大小
// 出参：无（字符串写入 out，整数省略尾部 .00）
void calibrationFormatDistanceCm(char* out, size_t outLen) {
  const uint32_t whole = g_distanceHundredths / 100;
  const uint32_t frac = g_distanceHundredths % 100;
  if (frac == 0) {
    snprintf(out, outLen, "%lu", whole);
  } else if ((frac % 10) == 0) {
    snprintf(out, outLen, "%lu.%lu", whole, frac / 10);
  } else {
    snprintf(out, outLen, "%lu.%02lu", whole, frac);
  }
}

// 作用：校验用户输入的距离字符串，通过则保存到 NVS。
// 入参：input — 距离文本（cm）；errorOut — 错误信息缓冲；errorLen — 缓冲长度
// 出参：true 校验并保存成功；false 失败（错误信息写入 errorOut）
bool calibrationSetDistanceFromString(const char* input, char* errorOut, size_t errorLen) {
  if (!calibrationCanChangeDistance()) {
    snprintf(errorOut, errorLen, "运行中无法修改距离");
    return false;
  }

  if (!input || input[0] == '\0') {
    snprintf(errorOut, errorLen, "请输入距离");
    return false;
  }

  const size_t len = strlen(input);
  if (len > 6) {
    snprintf(errorOut, errorLen, "输入格式无效");
    return false;
  }

  uint32_t wholePart = 0;
  uint32_t fracPart = 0;
  uint8_t fracDigits = 0;
  bool seenDot = false;
  bool hasDigit = false;

  for (size_t i = 0; i < len; i++) {
    const char c = input[i];
    if (c == '.') {
      if (seenDot) {
        snprintf(errorOut, errorLen, "只能有一个小数点");
        return false;
      }
      seenDot = true;
      continue;
    }

    if (!isDigitChar(c)) {
      snprintf(errorOut, errorLen, "只能输入数字");
      return false;
    }

    hasDigit = true;
    if (!seenDot) {
      wholePart = wholePart * 10 + static_cast<uint32_t>(c - '0');
      if (wholePart > 100) {
        snprintf(errorOut, errorLen, "距离不能超过 100");
        return false;
      }
    } else {
      if (fracDigits >= 2) {
        snprintf(errorOut, errorLen, "最多保留两位小数");
        return false;
      }
      fracDigits++;
      fracPart = fracPart * 10 + static_cast<uint32_t>(c - '0');
    }
  }

  if (!hasDigit) {
    snprintf(errorOut, errorLen, "请输入距离");
    return false;
  }

  if (fracDigits == 1) {
    fracPart *= 10;
  }

  const uint32_t hundredths = wholePart * 100 + fracPart;
  if (hundredths < CALIB_DISTANCE_MIN_HUNDREDTHS) {
    snprintf(errorOut, errorLen, "距离不能小于 10");
    return false;
  }
  if (hundredths > CALIB_DISTANCE_MAX_HUNDREDTHS) {
    snprintf(errorOut, errorLen, "距离不能超过 100");
    return false;
  }

  g_distanceHundredths = hundredths;
  g_prefs.putUInt("dist", g_distanceHundredths);

  char distanceText[16];
  calibrationFormatDistanceCm(distanceText, sizeof(distanceText));
  Serial.printf("[calib] distance set: %s cm\n", distanceText);
  return true;
}
