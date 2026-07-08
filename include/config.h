#pragma once

/**
 * @file config.h
 * @brief 项目全局硬件与网络配置常量。
 */

#include <Arduino.h>

// DRV8833 电机驱动引脚（XIAO ESP32C3）
// 电机动力 VCC：USB 时可接 XIAO 5V；纯电池时必须接 BAT+（5V 脚无输出），见 DOC/zhijia.md §2.5
constexpr uint8_t MOTOR_A_IN1 = D0;  ///< 电机 A 正转 PWM 引脚
constexpr uint8_t MOTOR_A_IN2 = D1;  ///< 电机 A 反转方向引脚
constexpr uint8_t MOTOR_B_IN1 = D2;  ///< 电机 B 正转 PWM 引脚
constexpr uint8_t MOTOR_B_IN2 = D3;  ///< 电机 B 反转方向引脚
constexpr bool MOTOR_B_DIRECTION_INVERT = true;  ///< 左轮接线与右轮相反时置 true
constexpr uint8_t MOTOR_STBY = D4;   ///< DRV8833 待机使能引脚（HIGH=工作）

constexpr uint8_t CALIBRATION_PWM = 190;  ///< 标定运行时固定 PWM 占空比（0~255）

constexpr uint8_t FREE_MODE_PWM_MIN = 170;  ///< 自由模式 PWM 下限
constexpr uint8_t FREE_MODE_PWM_MAX = 250;  ///< 自由模式 PWM 上限
constexpr uint8_t FREE_MODE_PWM_DEFAULT = 190;  ///< 自由模式 PWM 默认值

// 自由模式 PWM 渐变（加减速更丝滑）
constexpr uint8_t MOTOR_RAMP_STEP = 3;              ///< 每步 PWM 变化量
constexpr uint16_t MOTOR_RAMP_INTERVAL_MS = 12;     ///< 渐变步进间隔（毫秒）

constexpr uint32_t PWM_FREQ = 20000;       ///< 电机 PWM 频率（Hz）
constexpr uint8_t PWM_RESOLUTION = 8;      ///< PWM 分辨率（位）
constexpr uint8_t PWM_CH_A = 0;            ///< 电机 A LEDC 通道号
constexpr uint8_t PWM_CH_B = 1;            ///< 电机 B LEDC 通道号

constexpr const char* WIFI_AP_SSID = "TrackedRobot-JJ";  ///< WiFi 热点名称
constexpr const char* WIFI_AP_PASS = "12345678";         ///< WiFi 热点密码

constexpr uint16_t WEB_SERVER_PORT = 80;  ///< HTTP 服务端口

// 外接状态 LED（XIAO ESP32-C3 无板载用户 LED，需外接；见 Seeed Blink 示例 D10）
constexpr uint8_t STATUS_LED_PIN = D10;           ///< 状态灯 GPIO（经 150Ω 接 LED 负极，正极接 3V3 或负极接 GND）
constexpr uint8_t STATUS_LED_BOOT_BLINKS = 3;     ///< 上电快闪次数
constexpr uint16_t STATUS_LED_BOOT_ON_MS = 120;   ///< 上电快闪亮灯时长（毫秒）
constexpr uint16_t STATUS_LED_BOOT_OFF_MS = 120;  ///< 上电快闪灭灯时长（毫秒）
constexpr uint32_t STATUS_LED_HEARTBEAT_MS = 2000; ///< 运行心跳周期（毫秒）
constexpr uint16_t STATUS_LED_HEARTBEAT_ON_MS = 80; ///< 心跳亮灯脉宽（毫秒）

// 锂电池电压监测（BAT+ 经 200k+200k 分压至 ADC；Seeed 官方 FAQ 推荐 A2）
constexpr bool BATTERY_MONITOR_ENABLED = true;       ///< 是否启用电池电压采样
constexpr uint8_t BATTERY_ADC_PIN = A2;              ///< 分压中点接 D2 / GPIO4（与左轮 PWM 同脚，仅停止时采样）
constexpr float BATTERY_DIVIDER_RATIO = 2.0f;        ///< 分压比（上拉与下拉电阻相等时为 2）
constexpr uint8_t BATTERY_ADC_SAMPLES = 16;           ///< 每次采样平均次数
constexpr uint32_t BATTERY_SAMPLE_INTERVAL_MS = 5000; ///< 静止时重新采样间隔（毫秒）
