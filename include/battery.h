#pragma once

/**
 * @file battery.h
 * @brief 锂电池电压监测（BAT+ 经 1/2 分压接 ADC，电机停止时采样）。
 */

#include <Arduino.h>

/**
 * @brief 初始化 ADC 并在电机占用引脚前完成首次采样。
 * @param 无
 * @return 无
 */
void batteryInit();

/**
 * @brief 周期性更新电量缓存（电机运行中沿用上次读数）。
 * @param motorsRunning 电机是否正在运行
 * @return 无
 */
void batteryTick(bool motorsRunning);

/**
 * @brief 电池监测是否有效（已接分压且读数在合理范围）。
 * @param 无
 * @return true 表示可显示电压与百分比
 */
bool batteryIsAvailable();

/**
 * @brief 获取缓存的电池电压（V）。
 * @param 无
 * @return 电压值；无效时返回 0
 */
float batteryGetVoltageV();

/**
 * @brief 获取缓存的电量百分比（0~100）。
 * @param 无
 * @return 百分比；无效时返回 -1
 */
int batteryGetPercent();

/**
 * @brief 获取状态码：ok / low / critical / unwired。
 * @param 无
 * @return 只读 C 字符串
 */
const char* batteryGetStatusCode();

/**
 * @brief 获取面向用户的中文状态文案。
 * @param 无
 * @return 只读 C 字符串
 */
const char* batteryGetStatusLabel();
