#include "motor.h"
#include "config.h"

namespace {

// 作用：确保双通道 PWM 引脚已绑定（含电池采样后的恢复）。
// 入参：无
// 出参：无
void motorEnsurePwmReady() {
  motorRestoreBatteryAdcPin();
  ledcAttachPin(MOTOR_A_IN1, PWM_CH_A);
  ledcAttachPin(MOTOR_B_IN1, PWM_CH_B);
}

// 作用：单路 H 桥输出：IN1/IN2 之一 PWM，另一脚拉低。
// 入参：in1Pin — 正转脚；in2Pin — 反转脚；pwmCh — LEDC 通道；pwm — 占空比；forward — 是否正转
// 出参：无
void motorWriteWheel(uint8_t in1Pin, uint8_t in2Pin, uint8_t pwmCh, uint8_t pwm, bool forward) {
  if (pwm == 0) {
    ledcDetachPin(in1Pin);
    ledcDetachPin(in2Pin);
    pinMode(in1Pin, OUTPUT);
    pinMode(in2Pin, OUTPUT);
    digitalWrite(in1Pin, LOW);
    digitalWrite(in2Pin, LOW);
    return;
  }

  if (forward) {
    ledcDetachPin(in2Pin);
    pinMode(in2Pin, OUTPUT);
    digitalWrite(in2Pin, LOW);
    ledcAttachPin(in1Pin, pwmCh);
    ledcWrite(pwmCh, pwm);
  } else {
    ledcDetachPin(in1Pin);
    pinMode(in1Pin, OUTPUT);
    digitalWrite(in1Pin, LOW);
    ledcAttachPin(in2Pin, pwmCh);
    ledcWrite(pwmCh, pwm);
  }
}

}  // namespace

// 作用：初始化 DRV8833 方向引脚、待机引脚，并配置双通道 PWM。
// 入参：无
// 出参：无
void motorInit() {
  pinMode(MOTOR_A_IN2, OUTPUT);
  pinMode(MOTOR_B_IN2, OUTPUT);
  pinMode(MOTOR_STBY, OUTPUT);

  digitalWrite(MOTOR_A_IN2, LOW);
  digitalWrite(MOTOR_B_IN2, LOW);
  digitalWrite(MOTOR_STBY, LOW);

  ledcSetup(PWM_CH_A, PWM_FREQ, PWM_RESOLUTION);
  ledcSetup(PWM_CH_B, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(MOTOR_A_IN1, PWM_CH_A);
  ledcAttachPin(MOTOR_B_IN1, PWM_CH_B);
  ledcWrite(PWM_CH_A, 0);
  ledcWrite(PWM_CH_B, 0);
}

// 作用：分别驱动左右轮。
// 入参：rightPwm — 右轮 PWM；rightForward — 右轮方向；leftPwm — 左轮 PWM；leftForward — 左轮方向
// 出参：无
void motorDrive(uint8_t rightPwm, bool rightForward, uint8_t leftPwm, bool leftForward) {
  motorEnsurePwmReady();
  digitalWrite(MOTOR_STBY, HIGH);
  motorWriteWheel(MOTOR_A_IN1, MOTOR_A_IN2, PWM_CH_A, rightPwm, rightForward);
  const bool leftSwForward = MOTOR_B_DIRECTION_INVERT ? !leftForward : leftForward;
  motorWriteWheel(MOTOR_B_IN1, MOTOR_B_IN2, PWM_CH_B, leftPwm, leftSwForward);
}

// 作用：双电机同步前进。
// 入参：pwm — PWM 占空比（0~255）
// 出参：无
void motorForward(uint8_t pwm) {
  motorDrive(pwm, true, pwm, true);
  Serial.printf("[motor] forward pwm=%u\n", pwm);
}

// 作用：双电机同步后退。
// 入参：pwm — PWM 占空比（0~255）
// 出参：无
void motorBackward(uint8_t pwm) {
  motorDrive(pwm, false, pwm, false);
  Serial.printf("[motor] backward pwm=%u\n", pwm);
}

// 作用：原地左转（履带差速：右前进、左后退）。
// 入参：pwm — PWM 占空比（0~255）
// 出参：无
void motorTurnLeft(uint8_t pwm) {
  motorDrive(pwm, true, pwm, false);
  Serial.printf("[motor] turn-left pwm=%u\n", pwm);
}

// 作用：原地右转（履带差速：左前进、右后退）。
// 入参：pwm — PWM 占空比（0~255）
// 出参：无
void motorTurnRight(uint8_t pwm) {
  motorDrive(pwm, false, pwm, true);
  Serial.printf("[motor] turn-right pwm=%u\n", pwm);
}

// 作用：关闭 PWM 输出并拉低 STBY，彻底停止电机。
// 入参：无
// 出参：无
void motorStop() {
  motorWriteWheel(MOTOR_A_IN1, MOTOR_A_IN2, PWM_CH_A, 0, true);
  motorWriteWheel(MOTOR_B_IN1, MOTOR_B_IN2, PWM_CH_B, 0, true);
  digitalWrite(MOTOR_STBY, LOW);
}

// 作用：若电池 ADC 与左轮 PWM 同脚，则暂时解除 LEDC 绑定。
// 入参：无
// 出参：无
void motorReleaseBatteryAdcPin() {
#if BATTERY_MONITOR_ENABLED
  if (BATTERY_ADC_PIN != MOTOR_B_IN1) {
    return;
  }
  ledcWrite(PWM_CH_B, 0);
  ledcDetachPin(MOTOR_B_IN1);
  ledcDetachPin(MOTOR_B_IN2);
  pinMode(MOTOR_B_IN1, INPUT);
#endif
}

// 作用：恢复左轮 PWM 引脚绑定。
// 入参：无
// 出参：无
void motorRestoreBatteryAdcPin() {
#if BATTERY_MONITOR_ENABLED
  if (BATTERY_ADC_PIN != MOTOR_B_IN1) {
    return;
  }
  ledcAttachPin(MOTOR_B_IN1, PWM_CH_B);
  ledcWrite(PWM_CH_B, 0);
#endif
}
