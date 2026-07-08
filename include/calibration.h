#pragma once

/**
 * @file calibration.h
 * @brief 标定距离配置：读取、格式化、校验与持久化。
 */

#include <Arduino.h>

constexpr uint32_t CALIB_DISTANCE_DEFAULT_HUNDREDTHS = 1000;  ///< 默认标定距离：10 cm（内部单位：百分之一厘米）
constexpr uint32_t CALIB_DISTANCE_MIN_HUNDREDTHS = 1000;      ///< 最小标定距离：10 cm
constexpr uint32_t CALIB_DISTANCE_MAX_HUNDREDTHS = 10000;     ///< 最大标定距离：100 cm

/**
 * @brief 从 NVS 加载标定距离，无效则恢复默认值。
 * @param 无
 * @return 无
 */
void calibrationInit();

/**
 * @brief 获取当前标定距离（内部存储单位）。
 * @param 无
 * @return 距离值，单位为百分之一厘米（例如 1000 表示 10 cm）
 */
uint32_t calibrationGetDistanceHundredths();

/**
 * @brief 将当前标定距离格式化为厘米字符串。
 * @param out 输出缓冲区，用于写入格式化后的字符串
 * @param outLen 输出缓冲区长度（字节）
 * @return 无（结果写入 out，如 "10"、"10.5"、"10.25"）
 */
void calibrationFormatDistanceCm(char* out, size_t outLen);

/**
 * @brief 解析并保存用户输入的标定距离字符串。
 * @param input 用户输入的距离文本（单位 cm，如 "10"、"10.5"）
 * @param errorOut 校验失败时的错误信息输出缓冲区
 * @param errorLen 错误信息缓冲区长度（字节）
 * @return true 保存成功；false 校验失败或运行中禁止修改（错误信息写入 errorOut）
 */
bool calibrationSetDistanceFromString(const char* input, char* errorOut, size_t errorLen);

/**
 * @brief 判断当前是否允许修改标定距离。
 * @param 无
 * @return true 可修改（未在标定运行中）；false 运行中不可修改
 */
bool calibrationCanChangeDistance();

/**
 * @brief 设置标定运行状态，用于锁定/解锁距离修改。
 * @param running true 表示标定运行中；false 表示已停止
 * @return 无
 */
void calibrationSetRunning(bool running);
