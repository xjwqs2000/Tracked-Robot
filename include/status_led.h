#pragma once

/**
 * @file status_led.h
 * @brief 外接状态 LED：上电快闪 + 运行心跳（非阻塞）。
 */

#include <Arduino.h>

/**
 * @brief 初始化状态灯引脚并执行上电快闪序列。
 * @param 无
 * @return 无
 */
void statusLedInit();

/**
 * @brief 主循环心跳闪烁，须在 loop() 中周期性调用。
 * @param 无
 * @return 无
 */
void statusLedTick();
