# 微型 Wi-Fi 履带车项目全局蓝图 (Project Blueprint V2.1)

> 版本：V2.1 · 2026-07-08  
> 定位：项目总览、框架与语言说明、功能点清单、PCB 设计参考  
> 相关文档：[PWM 设定说明](zhijia.md) · [CHANGELOG](../CHANGELOG.md)

---

## 0. 框架与语言总览

| 类别 | 选型 | 说明 |
|------|------|------|
| **编程语言** | **C++**（Arduino 风格） | 固件主体；街头尾命名 `.cpp` / `.h` |
| **前端语言** | **HTML / CSS / JavaScript** | 内嵌于 `web_page.h`（PROGMEM），无独立前端工程 |
| **构建系统** | **PlatformIO** | CLI：`pio run` / `pio run -t upload` / `pio device monitor` |
| **硬件平台包** | `platform = espressif32` | PlatformIO Espressif 32 平台 |
| **应用框架** | **Arduino Core for ESP32** | `framework = arduino` |
| **开发板** | `seeed_xiao_esp32c3` | Seeed Studio XIAO ESP32-C3 |
| **芯片架构** | ESP32-C3 · RISC-V 160 MHz | 4 MB Flash · Wi-Fi / BLE |
| **串口调试** | USB CDC | `ARDUINO_USB_CDC_ON_BOOT=1`，波特率 **115200** |

### 依赖库（`platformio.ini` → `lib_deps`）

| 库 | 版本 | 用途 |
|----|------|------|
| ArduinoJson | ^7.0.0 | `/config.json` 读写（模块已写，待 `begin()` 接入） |

### 内置 / 框架自带组件

| 组件 | 用途 |
|------|------|
| WiFi | SoftAP 热点 `TrackedRobot-JJ` |
| WebServer | HTTP 服务（端口 80） |
| Preferences (NVS) | 标定距离持久化 |
| LittleFS | 计划用于 `/config.json` |
| LEDC | 电机 PWM（20 kHz，8-bit） |

### 编码与运行约束（项目规范）

1. **非阻塞**：`loop()` 中禁止 `delay()`；用 `millis()` 状态机 / 定时器（状态灯心跳、电池采样、电机 PWM 渐变均如此）。  
2. **内存**：OLED/页面文本优先 `char[]` + `snprintf`，少用 `String`。  
3. **I2C**：规划 OLED；硬件 I2C，更新不得阻塞电机环。  

---

## 1. 项目功能点清单

### 1.1 网络与 Web 控制

| 功能 | 说明 | 状态 |
|------|------|------|
| Wi-Fi AP | SSID `TrackedRobot-JJ` / 密码 `12345678`，访问 http://192.168.4.1 | ✅ |
| 双页标签导航 | **标定校准** / **自由模式** 顶栏切换 | ✅ |
| 内嵌网页 | 单页 `WEB_PAGE` 存 Flash，无需 SPIFFS 发静态资源 | ✅ |
| 客户端日志 | 连接 MAC/IP、打开页面 User-Agent；探测请求 204 静默 | ✅ |

### 1.2 标定校准（开环计时跑法）

| 功能 | 说明 | 状态 |
|------|------|------|
| 固定 PWM 前进 | `CALIBRATION_PWM = 190` 双轮同步前进 | ✅ |
| 启动 / 停止计时 | `millis()` 记录耗时（ms） | ✅ |
| 可配标定距离 | 10~100 cm，NVS 持久化，运行中不可改 | ✅ |
| 平均速度 | `cm/s = 距离 × 1000 / 耗时(ms)`，页面并排显示 | ✅ |
| 输入校验 | 前后端：数字、小数位、范围；未保存不可启动 | ✅ |

### 1.3 自由模式（遥控）

| 功能 | 说明 | 状态 |
|------|------|------|
| 方向按键 | 前进 / 后退 / 左转 / 右转；**按住运动，松开停止** | ✅ |
| PWM 滑块 | 范围 **170~250**，默认 190 | ✅ |
| 履带差速转向 | 原地左转：右前+左后；右转相反 | ✅ |
| 左轮极性补偿 | `MOTOR_B_DIRECTION_INVERT` 修正接线反向 | ✅ |
| PWM 渐变 | `motor_smooth`：加减速与换向先归零，运动更丝滑 | ✅ |
| 与标定互斥 | 标定运行中不可自由驾驶，反之亦然 | ✅ |

### 1.4 电机驱动

| 功能 | 说明 | 状态 |
|------|------|------|
| DRV8833 双 H 桥 | D0~D3 控制；D4 STBY（成品模块多用 EEP 接 3V3） | ✅ |
| 前进 / 后退 / 停 | `motorForward` / `motorBackward` / `motorStop` | ✅ |
| 左右独立驱动 | `motorDrive(right, left)` | ✅ |
| 电池供电注意 | 纯电池时 VCC 须接 **BAT+**，不可仅依赖 XIAO 5V | ⚠️ 接线 |

### 1.5 电源与状态显示

| 功能 | 说明 | 状态 |
|------|------|------|
| 锂电池电量条 | 网页顶部：百分比、电压、状态色 | ✅ 固件 |
| 分压 ADC | BAT+ → 200k/200k → A2(D2)，电机停时采样 | ⚠️ 需硬件 |
| 外接状态 LED | D10：上电快闪 + 运行心跳（板载红灯不可编程） | ✅ 代码 |

### 1.6 配置与存储

| 功能 | 说明 | 状态 |
|------|------|------|
| NVS 标定距离 | `calibration` 模块 | ✅ |
| LittleFS config.json | `configJson` 模块 | ⚠️ 未 `begin()` 接入 |
| Flash 分区 | 默认 `default.csv`：双 OTA 1.25MB + SPIFFS 1.375MB | ✅ |

### 1.7 规划中（未实现）

| 功能 | 说明 |
|------|------|
| OLED SH1106 | 1.3" I2C 显示 |
| OTA 升级 | 分区已预留 app1，逻辑未写 |
| 编码器闭环 | 当前 GA12-N20 无编码器，纯开环 |
| PWM 软上限 220 | 代码可设 0~255，自由模式另限 170~250 |

---

## 2. 项目演进概览

从 **「杜邦线遥控验证」** 演进为具备 Wi-Fi Web 双模式控制、开环标定、电池监测与丝滑差速遥控的微型履带系统，目标走向 **30×30 mm PCB** 集成。

```mermaid
flowchart LR
  subgraph proto [当前验证阶段]
    Breadboard[面包板 / 杜邦线]
    XIAO[XIAO ESP32C3]
    DRV[DRV8833]
    Motor[GA12-N20 ×2]
    Breadboard --> XIAO --> DRV --> Motor
  end
  subgraph target [目标阶段]
    PCB[30x30mm 定制 PCB]
    XIAO2[XIAO 邮票孔焊接]
    DRV2[DRV8833 TSSOP-16]
    PCB --> XIAO2 --> DRV2
  end
  proto --> target
```

---

## 3. 硬件架构（走向 PCB 集成化）

### 3.1 主控：Seeed Studio XIAO ESP32-C3

| 属性 | 规格 |
|------|------|
| 封装 | 邮票孔，可焊接至母 PCB |
| 内核 | RISC-V 32-bit，160 MHz |
| 无线 | Wi-Fi 2.4 GHz / BLE 5.0 |
| 存储 | 4 MB Flash（默认分区见上） |
| 逻辑电平 | **3.3 V** |
| 调试 | USB-C CDC 串口（115200） |

### 3.2 驱动：DRV8833 模块 / 未来 TSSOP-16

| 属性 | 说明 |
|------|------|
| 架构 | 双 H 桥，独立控制两路电机 |
| 模块接线 | VCC = BAT+ 或 USB 5V；EEP = 3V3；GND 共地 |
| PCB 目标 | VM **5 V**、VCC **3.3 V** 分区供电 |

### 3.3 电机：2× GA12-N20

| 参数 | 值 |
|------|-----|
| 额定 | 约 6 V / 满载约 150 RPM |
| 反馈 | **无编码器**，开环 PWM |

### 3.4 引脚分配

| XIAO | DRV8833 / 用途 | 固件符号 |
|------|----------------|----------|
| D0 | 右轮 IN1（PWM） | `MOTOR_A_IN1` |
| D1 | 右轮 IN2 | `MOTOR_A_IN2` |
| D2 | 左轮 IN3（PWM）/ 电池 ADC 复用 | `MOTOR_B_IN1` / `A2` |
| D3 | 左轮 IN4 | `MOTOR_B_IN2` |
| D4 | STBY（可选） | `MOTOR_STBY` |
| D10 | 外接状态 LED | `STATUS_LED_PIN` |

详见 [zhijia.md](zhijia.md) 接线表与框图。

---

## 4. 软件架构

### 4.1 模块划分

```
Tracked-Robot/
├── platformio.ini
├── include/
│   ├── config.h           # 引脚、PWM、WiFi、渐变、电池常量
│   ├── motor.h / motor_smooth.h
│   ├── calibration.h
│   ├── battery.h
│   ├── status_led.h
│   ├── client_log.h
│   ├── configJson.h
│   └── web_page.h         # 标定 + 自由模式 HTML/CSS/JS
├── src/
│   ├── main.cpp           # WiFi AP、HTTP API、模式互斥
│   ├── motor.cpp
│   ├── motor_smooth.cpp
│   ├── calibration.cpp
│   ├── battery.cpp
│   ├── status_led.cpp
│   ├── client_log.cpp
│   └── configJson.cpp
└── DOC/
    ├── Project-Blueprint.md
    ├── zhijia.md
    └── images/
```

### 4.2 HTTP API

| 方法 | 路径 | 功能 |
|------|------|------|
| GET | `/` | 控制网页（双标签页） |
| GET | `/api/status` | 标定状态、距离、PWM、电池 JSON |
| GET/POST | `/api/distance` | 标定距离读写 |
| POST | `/api/start` | 标定启动 |
| POST | `/api/stop` | 标定停止 |
| POST | `/api/drive` | 自由模式：`direction` + `pwm` |
| GET | `/api/free` | 自由模式 PWM 范围与当前值 |

### 4.3 关键参数

| 参数 | 值 |
|------|-----|
| 标定 PWM | 190 |
| 自由模式 PWM | 170~250（默认 190） |
| PWM 频率 | 20 kHz · 8-bit |
| 渐变 | `MOTOR_RAMP_STEP=3` / `INTERVAL=12 ms` |

---

## 5. PCB 设计检查清单

- [ ] XIAO 邮票孔与天线净空  
- [ ] DRV8833 动力/逻辑分区，VM 就近大电容  
- [ ] 电池供电时 VCC 接 BAT+（勿仅依赖 5V 焊盘）  
- [ ] 丝印 R/L 与 D0~D3 对应  
- [ ] 预留 I2C（OLED）与电量分压网络  
- [ ] 可选 D10 状态 LED 焊点  

---

## 6. 已知差距与后续路线

| 项目 | 现状 | 下一步 |
|------|------|--------|
| `configMgrJson.begin()` | 未接入 `setup()` | 统一配置源 |
| OLED | 未实现 | I2C 非阻塞刷新 |
| ADC 与左轮同脚 | 停驶时采样 | PCB 单独 ADC 脚 |
| OTA | 分区闲置 | 可选升级逻辑 |

---

## 7. 快速上手

```bash
pio run
pio run -t upload
pio device monitor
```

1. 连 WiFi：`TrackedRobot-JJ` / `12345678`  
2. 打开 http://192.168.4.1  
3. **标定校准**：设距离 → 保存 → 启动 → 到地标停止  
4. **自由模式**：调 PWM 滑块 → 按住方向键驾驶  

---

## 8. 文档索引

| 文档 | 用途 |
|------|------|
| [Project-Blueprint.md](Project-Blueprint.md) | 全局蓝图（本文）：框架、语言、功能点 |
| [zhijia.md](zhijia.md) | PWM / 接线专题 |
| [CHANGELOG.md](../CHANGELOG.md) | 固件变更记录 |

---

## 9. 修订记录

| 版本 | 日期 | 说明 |
|------|------|------|
| V2.0 | 2026-06-29 | 硬件 PCB 化、引脚蓝图、软件架构、标定、API |
| V2.1 | 2026-07-08 | 增补框架与语言总览、完整功能点清单；同步自由模式/电池/渐变/双页 Web |

---

*本文档随硬件迭代表与固件配置同步更新。*
