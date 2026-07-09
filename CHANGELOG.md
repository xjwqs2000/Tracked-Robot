# Changelog

## 2026-06-29 — 10cm 距离标定 Web 控制

### Modified Files
- `include/config.h` (新增)
- `include/motor.h` (新增)
- `include/web_page.h` (新增)
- `src/motor.cpp` (新增)
- `src/main.cpp` (重写)

### What Changed
- 新增 WiFi AP 热点与内嵌 Web 控制页，提供启动/停止按钮。
- 启动时双电机以固定 PWM 前进；停止时记录并显示毫秒耗时。
- 新增 DRV8833 双电机 PWM 驱动（A/B 通道 + STBY 待机控制）。
- 提供 `/api/status`、`/api/start`、`/api/stop` HTTP 接口。

### Why
- 用 10cm 尺子作对标，通过恒定速度计时跑法标定距离，为后续里程计/速度控制提供基准数据。

## 2026-06-29 — WiFi 客户端连接日志

### Modified Files
- `include/client_log.h` (新增)
- `src/client_log.cpp` (新增)
- `src/main.cpp` (修改)

### What Changed
- WiFi 客户端连上 AP 时，串口打印 MAC 与分配到的 IP。
- 客户端首次打开网页时，打印 IP、解析后的浏览器名称及完整 User-Agent。

### Why
- 便于调试标定页连接情况，确认是哪台设备在访问控制界面。

## 2026-06-29 — 页面可配置标定距离

### Modified Files
- `include/calibration.h` (新增)
- `src/calibration.cpp` (新增)
- `include/web_page.h` (修改)
- `src/main.cpp` (修改)

### What Changed
- 标定距离可由网页输入保存，默认 10.00 cm。
- 前端与后端均校验：仅数字、最多两位小数、最大 100、必须大于 0。
- 距离写入 NVS 持久化；运行中禁止修改距离。
- `/api/distance` 提供 GET/POST；`/api/status` 与停止结果返回当前距离。

### Why
- 标定不局限于 10cm，用户可按实际地标长度灵活设置。

## 2026-06-29 — 修复 Web 探测请求报错与空 User-Agent 日志

### Modified Files
- `src/main.cpp` (修改)
- `src/client_log.cpp` (修改)

### What Changed
- 为 favicon、系统连通性探测等常见路径注册静默 204 响应，消除 `request handler not found` 错误。
- 无 User-Agent 的系统探测记为 `[wifi-client] probe`，不占用客户端记录名额；真实浏览器访问时才记录完整 UA。

### Why
- 手机连上 AP 后会自动请求 favicon/连通性检测 URL，原先无路由匹配导致库内错误日志，且空 UA 请求会挡住后续真实浏览器日志。

## 2026-06-29 — 标定距离范围校验 10~100

### Modified Files
- `include/calibration.h` (修改)
- `src/calibration.cpp` (修改)
- `include/web_page.h` (修改)

### What Changed
- 保存距离时前后端均校验：不能小于 10，不能超过 100。
- 前端修正 API 错误响应处理（`res.ok` + `data.ok`）。
- 输入格式要求小数位 1~2 位或整数（拒绝 `10.` 等不完整小数）。

### Why
- 标定距离应在合理量程内，避免误输入过小或超大值。

## 2026-06-29 — 距离校验失败禁用启动与红色提示

### Modified Files
- `include/web_page.h` (修改)

### What Changed
- 距离校验失败时隐藏「启动」按钮，校验通过且已保存后才显示。
- 红色错误提示显示在输入框与「保存距离」按钮之间。
- 输入时实时校验；未保存有效距离时亦隐藏启动按钮。
- 运行中始终显示「停止」按钮。

### Why
- 防止无效或未保存的距离配置下误启动标定。

## 2026-06-29 — 打开页面时打印完整 User-Agent

### Modified Files
- `include/client_log.h` (修改)
- `src/client_log.cpp` (修改)
- `src/main.cpp` (修改)

### What Changed
- 每次打开标定页（`GET /`）均在串口打印完整 User-Agent。
- 解析并输出 product/name/version 及括号内 comment 的分号字段。

### Why
- 便于调试不同设备/浏览器的访问情况。

## 2026-06-29 — 标定距离默认值显示为 10

### Modified Files
- `include/calibration.h` (修改)
- `src/calibration.cpp` (修改)
- `include/web_page.h` (修改)

### What Changed
- 标定距离默认值保持 10 cm，页面占位符与初始值改为 `10`。
- 整数距离格式化时不再显示多余的 `.00`（如 `10` 而非 `10.00`）。

### Why
- 与默认标定尺长度 10cm 一致，界面更简洁。

## 2026-06-29 — 为全部方法补充中文注释

### Modified Files
- `include/config.h`、`include/motor.h`、`include/calibration.h`、`include/client_log.h`、`include/web_page.h`
- `src/motor.cpp`、`src/calibration.cpp`、`src/client_log.cpp`、`src/main.cpp`

### What Changed
- 为所有 C++ 公开/内部方法补充作用、入参、出参（返回值）说明。
- 为网页内 JavaScript 函数补充 JSDoc 风格注释。

### Why
- 提升代码可读性与后续维护效率。

## 2026-06-29 — 标定页显示平均速度 cm/s

### Modified Files
- `include/web_page.h` (修改)

### What Changed
- 启动标定后，在毫秒下方实时显示平均速度（cm/s）。
- 停止后保留上次速度；计算公式：标定距离 ÷ 耗时。

### Why
- 标定同时得到时间与速度，便于记录与调试。

## 2026-06-29 — 标定页速度字号突出显示

### Modified Files
- `include/web_page.h` (修改)

### What Changed
- 平均速度字号加大为 3.2rem；毫秒字号缩小为 1.6rem（为速度一半）。

### Why
- 突出标定结果中的速度信息。

## 2026-06-29 — 毫秒与平均速度并排显示

### Modified Files
- `include/web_page.h` (修改)

### What Changed
- 毫秒与平均速度改为左右并排布局（flex 双列）。

### Why
- 标定结果一屏对照查看更方便。

## 2026-06-29 — 文案「距离标定」改为「标定校准」

### Modified Files
- `include/web_page.h`、`src/main.cpp`、`src/client_log.cpp` (修改)

### What Changed
- 页面标题、h1、浏览器 title 及串口日志中的「距离标定」统一为「标定校准」。

### Why
- 与产品命名一致。

## 2026-06-29 — 新增 PWM 设定说明文档 DOC/zhijia.md

### Modified Files
- `DOC/zhijia.md` (新增)
- `DOC/images/hardware-block-diagram.png` (新增)
- `DOC/images/pwm-duty-cycle.png` (新增)

### What Changed
- 汇总硬件平台、PWM 配置、影响范围、修改后果及标定校准关系。
- 附硬件链路与 PWM 占空比示意图。

### Why
- 固化今日讨论成果，便于后续调试与维护参考。

## 2026-06-29 — 新增项目全局蓝图 V2.0

### Modified Files
- `DOC/Project-Blueprint.md` (新增)

### What Changed
- 整合硬件 PCB 化方向、引脚分配、软件模块、标定体系、API 与 PCB 检查清单。

### Why
- 作为项目总览与 PCB/固件开发的终极参考。

## 2026-07-09 — 框图改用手绘硬件接线原图

### Modified Files
- `DOC/zhijia.md` (修改)
- `DOC/images/hardware-block-diagram.png` (替换)
- `DOC/images/hardware-block-diagram-zh.png` (替换)
- `DOC/images/reference/hardware-wiring-actual.png` (更新)

### What Changed
- 用用户提供的 **硬件接线** 手绘图替代原 AI 生成的电机控制框图。
- `zhijia.md` §2.2 改为单张原图 + 要点表 + 文字摘要；移除中/英/泰三语生成图引用。

### Why
- 手绘原图与实物接线完全一致，避免生成图细节偏差。

## 2026-07-09 — 更正 EEP 接 3V3（非 5V）

### Modified Files
- `DOC/zhijia.md` (修改)
- `DOC/images/hardware-block-diagram.png` (更新)
- `DOC/images/hardware-block-diagram-zh.png` (更新)
- `DOC/images/hardware-block-diagram-en.png` (更新)
- `DOC/images/hardware-block-diagram-th.png` (更新)
- `CHANGELOG.md` (修改)

### What Changed
- DRV8833 **EEP** 接线更正为接 XIAO **3V3**；**VCC** 仍接 **5V**（或电池 BAT+）。
- 重绘三语框图：紫色线 3V3→EEP，红色线 5V→VCC，两者分开。

### Why
- EEP 为逻辑使能脚，应接 3.3 V 保持唤醒；与电机动力 VCC（5V/BAT+）不可混接。

## 2026-07-09 — 按实物接线图重绘电机控制框图（仅文档/图片）

### Modified Files
- `DOC/zhijia.md` (修改)
- `DOC/images/hardware-block-diagram.png` (更新)
- `DOC/images/hardware-block-diagram-zh.png` (更新)
- `DOC/images/hardware-block-diagram-en.png` (更新)
- `DOC/images/hardware-block-diagram-th.png` (更新)
- `DOC/images/reference/hardware-wiring-actual.png` (新增)

### What Changed
- 框图与实物一致：D3→IN1、D2→IN2、D1→IN3、D0→IN4；5V→VCC、**3V3→EEP**；电池经开关接 BAT+；BAT+ 虚线可接 VCC。
- 文档 §2 描述实物接线；§3 固件引脚表保持 `config.h` 不变（D0~D3 = MOTOR_A/B）。
- **未修改** `include/config.h`、`src/motor.cpp` 等固件代码。

### Why
- 原框图引脚映射与实物不符；用户要求只更正图示与文档，不改动已验证的固件。

## 2026-07-08 — 蓝图 V2.1：框架/语言与功能点总览

### Modified Files
- `DOC/Project-Blueprint.md` (更新)

### What Changed
- 新增「框架与语言总览」：PlatformIO、Arduino/ESP32、C++、内嵌 HTML/CSS/JS、依赖与编码约束。
- 新增完整「项目功能点清单」：Wi-Fi Web、标定校准、自由模式、电机、电池、存储及规划项；同步 API 与模块树。

### Why
- 汇总迭代后的工程全貌，便于换机续作或对外说明技术栈与能力边界。
