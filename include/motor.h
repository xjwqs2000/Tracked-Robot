#pragma once

/**
 * @file motor.h
 * @brief DRV8833 双电机 PWM 驱动接口。
 */

#include <Arduino.h>

/**
 * @brief 初始化电机驱动引脚与 PWM 通道。
 * @param 无
 * @return 无
 */
void motorInit();

/**
 * @brief 双电机同步前进，使用指定 PWM 占空比。
 * @param pwm 占空比，范围 0~255；0 为停止，255 为全速。
 * @return 无
 */
void motorForward(uint8_t pwm);

/**
 * @brief 双电机同步后退。
 * @param pwm 占空比，范围 0~255。
 * @return 无
 */
void motorBackward(uint8_t pwm);

/**
 * @brief 原地左转（右轮前进、左轮后退）。
 * @param pwm 占空比，范围 0~255。
 * @return 无
 */
void motorTurnLeft(uint8_t pwm);

/**
 * @brief 原地右转（左轮前进、右轮后退）。
 * @param pwm 占空比，范围 0~255。
 * @return 无
 */
void motorTurnRight(uint8_t pwm);

/**
 * @brief 分别驱动左右轮（正转/反转由 forward 标志决定）。
 * @param rightPwm 右轮 PWM（0 为停）
 * @param rightForward true 前进，false 后退
 * @param leftPwm 左轮 PWM（0 为停）
 * @param leftForward true 前进，false 后退
 * @return 无
 */
void motorDrive(uint8_t rightPwm, bool rightForward, uint8_t leftPwm, bool leftForward);

/**
 * @brief 停止双电机并关闭驱动芯片待机使能。
 * @param 无
 * @return 无
 */
void motorStop();

/**
 * @brief 释放与电池 ADC 共用的 PWM 引脚以便采样（仅电机停止时调用）。
 * @param 无
 * @return 无
 */
void motorReleaseBatteryAdcPin();

/**
 * @brief 采样完成后恢复电池 ADC 引脚上的 PWM 配置。
 * @param 无
 * @return 无
 */
void motorRestoreBatteryAdcPin();
