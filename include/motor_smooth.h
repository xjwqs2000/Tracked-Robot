#pragma once

/**
 * @file motor_smooth.h
 * @brief 自由模式电机 PWM 渐变（加减速、换向先归零）。
 */

#include <Arduino.h>

/** 自由模式驱动方向 */
enum class MotorDriveMode : uint8_t {
  Stop,
  Forward,
  Backward,
  TurnLeft,
  TurnRight,
};

/**
 * @brief 初始化渐变控制状态。
 * @param 无
 * @return 无
 */
void motorSmoothInit();

/**
 * @brief 设置目标运动（由渐变层逐步逼近）。
 * @param mode 运动方向
 * @param pwm 目标 PWM（0~255）
 * @return 无
 */
void motorSmoothSet(MotorDriveMode mode, uint8_t pwm);

/**
 * @brief 请求平滑停车（PWM 渐降至 0）。
 * @param 无
 * @return 无
 */
void motorSmoothStop();

/**
 * @brief 立即取消渐变并硬停止电机。
 * @param 无
 * @return 无
 */
void motorSmoothCancel();

/**
 * @brief 主循环调用，按步进更新 PWM。
 * @param 无
 * @return 无
 */
void motorSmoothTick();

/**
 * @brief 渐变层是否仍在输出（含减速中）。
 * @param 无
 * @return true 表示电机未完全停稳
 */
bool motorSmoothIsActive();
