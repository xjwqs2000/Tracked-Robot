#include "motor_smooth.h"

#include "config.h"
#include "motor.h"

namespace {

struct WheelRamp {
  uint8_t pwm = 0;
  bool forward = true;
  uint8_t targetPwm = 0;
  bool targetForward = true;
};

WheelRamp g_right;
WheelRamp g_left;
MotorDriveMode g_targetMode = MotorDriveMode::Stop;
unsigned long g_lastRampMs = 0;
bool g_smoothEnabled = false;

// 作用：根据运动模式设置左右轮目标。
// 入参：mode — 运动方向；pwm — 目标占空比
// 出参：无
void motorSmoothApplyModeTargets(MotorDriveMode mode, uint8_t pwm) {
  g_targetMode = mode;
  switch (mode) {
    case MotorDriveMode::Forward:
      g_right.targetPwm = pwm;
      g_right.targetForward = true;
      g_left.targetPwm = pwm;
      g_left.targetForward = true;
      break;
    case MotorDriveMode::Backward:
      g_right.targetPwm = pwm;
      g_right.targetForward = false;
      g_left.targetPwm = pwm;
      g_left.targetForward = false;
      break;
    case MotorDriveMode::TurnLeft:
      g_right.targetPwm = pwm;
      g_right.targetForward = true;
      g_left.targetPwm = pwm;
      g_left.targetForward = false;
      break;
    case MotorDriveMode::TurnRight:
      g_right.targetPwm = pwm;
      g_right.targetForward = false;
      g_left.targetPwm = pwm;
      g_left.targetForward = true;
      break;
  case MotorDriveMode::Stop:
    default:
      g_right.targetPwm = 0;
      g_left.targetPwm = 0;
      break;
  }
}

// 作用：单轮 PWM 渐变；换向时先降到 0 再反向加速。
// 入参：wheel — 单轮状态
// 出参：无
void motorSmoothStepWheel(WheelRamp& wheel) {
  if (wheel.pwm > 0 && wheel.forward != wheel.targetForward) {
    if (wheel.pwm > MOTOR_RAMP_STEP) {
      wheel.pwm = static_cast<uint8_t>(wheel.pwm - MOTOR_RAMP_STEP);
    } else {
      wheel.pwm = 0;
      wheel.forward = wheel.targetForward;
    }
    return;
  }

  if (wheel.pwm < wheel.targetPwm) {
    const uint16_t next = static_cast<uint16_t>(wheel.pwm) + MOTOR_RAMP_STEP;
    wheel.pwm = static_cast<uint8_t>(next > wheel.targetPwm ? wheel.targetPwm : next);
    wheel.forward = wheel.targetForward;
  } else if (wheel.pwm > wheel.targetPwm) {
    const int next = static_cast<int>(wheel.pwm) - MOTOR_RAMP_STEP;
    wheel.pwm = static_cast<uint8_t>(next < static_cast<int>(wheel.targetPwm) ? wheel.targetPwm : next);
  }
}

// 作用：将当前渐变 PWM 写入电机驱动。
// 入参：无
// 出参：无
void motorSmoothApplyOutput() {
  if (g_right.pwm == 0 && g_left.pwm == 0) {
    motorStop();
    return;
  }
  motorDrive(g_right.pwm, g_right.forward, g_left.pwm, g_left.forward);
}

}  // namespace

// 作用：复位渐变状态。
// 入参：无
// 出参：无
void motorSmoothInit() {
  g_right = {};
  g_left = {};
  g_targetMode = MotorDriveMode::Stop;
  g_lastRampMs = millis();
  g_smoothEnabled = false;
}

// 作用：设置目标运动模式与 PWM。
// 入参：mode — 方向；pwm — 占空比
// 出参：无
void motorSmoothSet(MotorDriveMode mode, uint8_t pwm) {
  g_smoothEnabled = true;
  motorSmoothApplyModeTargets(mode, pwm);
}

// 作用：请求平滑停车。
// 入参：无
// 出参：无
void motorSmoothStop() {
  g_smoothEnabled = true;
  motorSmoothApplyModeTargets(MotorDriveMode::Stop, 0);
}

// 作用：立即硬停并清除渐变状态。
// 入参：无
// 出参：无
void motorSmoothCancel() {
  g_smoothEnabled = false;
  g_targetMode = MotorDriveMode::Stop;
  g_right = {};
  g_left = {};
  motorStop();
}

// 作用：定时更新渐变 PWM 并输出到电机。
// 入参：无
// 出参：无
void motorSmoothTick() {
  if (!g_smoothEnabled) {
    return;
  }

  const unsigned long now = millis();
  if (now - g_lastRampMs < MOTOR_RAMP_INTERVAL_MS) {
    return;
  }
  g_lastRampMs = now;

  motorSmoothStepWheel(g_right);
  motorSmoothStepWheel(g_left);
  motorSmoothApplyOutput();

  if (g_right.pwm == 0 && g_left.pwm == 0 && g_right.targetPwm == 0 && g_left.targetPwm == 0) {
    g_smoothEnabled = false;
    g_targetMode = MotorDriveMode::Stop;
  }
}

bool motorSmoothIsActive() {
  return g_smoothEnabled || g_right.pwm > 0 || g_left.pwm > 0;
}
