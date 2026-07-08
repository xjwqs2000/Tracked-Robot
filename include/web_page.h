#pragma once

/**
 * @file web_page.h
 * @brief 内嵌标定控制网页（HTML/CSS/JS），通过 PROGMEM 存储于 Flash。
 * @note WEB_PAGE 为只读字符串常量，由 handleRoot 以 text/html 返回给浏览器。
 */

// 标定校准控制页（内嵌于固件，无需 SPIFFS）
constexpr const char WEB_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>履带车控制</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
      background: #0f172a;
      color: #e2e8f0;
      min-height: 100vh;
      display: flex;
      align-items: center;
      justify-content: center;
      padding: 20px;
    }
    .card {
      width: 100%;
      max-width: 420px;
      background: #1e293b;
      border-radius: 16px;
      padding: 28px 24px;
      box-shadow: 0 10px 40px rgba(0,0,0,.35);
    }
    h1 { font-size: 1.35rem; margin-bottom: 6px; }
    .sub { color: #94a3b8; font-size: .9rem; margin-bottom: 24px; line-height: 1.5; }
    .distance-box {
      background: #0f172a;
      border-radius: 12px;
      padding: 16px;
      margin-bottom: 20px;
    }
    .distance-box label {
      display: block;
      font-size: .85rem;
      color: #94a3b8;
      margin-bottom: 8px;
    }
    .distance-row {
      display: flex;
      gap: 10px;
      align-items: center;
    }
    #distanceInput {
      flex: 1;
      border: 1px solid #334155;
      border-radius: 10px;
      background: #1e293b;
      color: #f8fafc;
      font-size: 1.1rem;
      padding: 12px 14px;
      outline: none;
    }
    #distanceInput:focus { border-color: #38bdf8; }
    #distanceInput:disabled { opacity: .55; }
    .unit { color: #64748b; font-size: .95rem; white-space: nowrap; }
    .distance-error {
      color: #ef4444;
      font-size: .85rem;
      margin-top: 8px;
      min-height: 1.2em;
      line-height: 1.4;
    }
    #saveDistanceBtn {
      margin-top: 12px;
      width: 100%;
      border: none;
      border-radius: 10px;
      padding: 12px;
      font-size: .95rem;
      font-weight: 600;
      cursor: pointer;
      background: #334155;
      color: #e2e8f0;
    }
    #saveDistanceBtn:disabled { opacity: .55; cursor: not-allowed; }
    .info {
      background: #0f172a;
      border-radius: 12px;
      padding: 16px;
      margin-bottom: 20px;
    }
    .info-row {
      display: flex;
      justify-content: space-between;
      padding: 6px 0;
      font-size: .95rem;
    }
    .info-row span:last-child { color: #38bdf8; font-weight: 600; }
    .timer-box {
      text-align: center;
      margin: 24px 0;
    }
    .timer-label { color: #94a3b8; font-size: .85rem; margin-bottom: 12px; }
    .metrics-row {
      display: flex;
      justify-content: center;
      align-items: flex-start;
      gap: 20px;
    }
    .metric-item {
      flex: 1;
      min-width: 0;
      max-width: 48%;
    }
    .metric-sub-label,
    .speed-label {
      color: #94a3b8;
      font-size: .85rem;
      margin-bottom: 6px;
    }
    .timer-value {
      font-size: 1.6rem;
      font-weight: 600;
      font-variant-numeric: tabular-nums;
      color: #94a3b8;
      line-height: 1.2;
    }
    .timer-unit { font-size: .85rem; color: #64748b; margin-top: 4px; }
    .speed-value {
      font-size: 3.2rem;
      font-weight: 700;
      font-variant-numeric: tabular-nums;
      color: #38bdf8;
      line-height: 1.1;
    }
    .speed-unit { font-size: .9rem; color: #64748b; margin-top: 4px; }
    #actionBtn {
      width: 100%;
      border: none;
      border-radius: 12px;
      padding: 18px;
      font-size: 1.15rem;
      font-weight: 700;
      cursor: pointer;
      transition: transform .1s, opacity .15s;
    }
    #actionBtn:active { transform: scale(.98); }
    #actionBtn.start { background: #22c55e; color: #052e16; }
    #actionBtn.stop { background: #ef4444; color: #450a0a; }
    #actionBtn:disabled { opacity: .55; cursor: not-allowed; }
    .hint {
      margin-top: 18px;
      font-size: .82rem;
      color: #64748b;
      line-height: 1.6;
    }
    .status { margin-top: 12px; text-align: center; font-size: .85rem; color: #94a3b8; min-height: 1.2em; }
    .field-hint { margin-top: 8px; font-size: .78rem; color: #64748b; }
    .battery-bar {
      display: flex;
      align-items: center;
      gap: 10px;
      background: #0f172a;
      border-radius: 12px;
      padding: 12px 14px;
      margin-bottom: 18px;
      border: 1px solid #334155;
    }
    .battery-bar.ok { border-color: #166534; }
    .battery-bar.low { border-color: #a16207; }
    .battery-bar.critical { border-color: #b91c1c; }
    .battery-bar.unwired { border-color: #475569; }
    #batteryIcon { font-size: 1.2rem; line-height: 1; flex-shrink: 0; }
    .battery-track {
      flex: 1;
      height: 10px;
      background: #334155;
      border-radius: 999px;
      overflow: hidden;
    }
    #batteryFill {
      height: 100%;
      width: 0%;
      background: linear-gradient(90deg, #22c55e, #4ade80);
      border-radius: 999px;
      transition: width .35s ease;
    }
    .battery-bar.low #batteryFill {
      background: linear-gradient(90deg, #eab308, #facc15);
    }
    .battery-bar.critical #batteryFill {
      background: linear-gradient(90deg, #ef4444, #f87171);
    }
    .battery-bar.unwired #batteryFill {
      background: #64748b;
      width: 0% !important;
    }
    #batteryText {
      font-size: .78rem;
      color: #cbd5e1;
      white-space: nowrap;
      text-align: right;
      min-width: 5.5em;
      line-height: 1.3;
    }
    .tabs {
      display: flex;
      gap: 8px;
      margin-bottom: 20px;
      background: #0f172a;
      padding: 6px;
      border-radius: 12px;
    }
    .tab-btn {
      flex: 1;
      border: none;
      border-radius: 8px;
      padding: 10px 8px;
      font-size: .9rem;
      font-weight: 600;
      cursor: pointer;
      background: transparent;
      color: #94a3b8;
      transition: background .15s, color .15s;
    }
    .tab-btn.active {
      background: #334155;
      color: #f8fafc;
    }
    .page-panel { display: none; }
    .page-panel.active { display: block; }
    .pwm-slider-box {
      background: #0f172a;
      border-radius: 12px;
      padding: 16px;
      margin-bottom: 20px;
    }
    .pwm-slider-box label {
      display: flex;
      justify-content: space-between;
      font-size: .85rem;
      color: #94a3b8;
      margin-bottom: 12px;
    }
    #pwmSlider {
      width: 100%;
      height: 8px;
      accent-color: #38bdf8;
      cursor: pointer;
    }
    .pwm-range-hint {
      display: flex;
      justify-content: space-between;
      font-size: .75rem;
      color: #64748b;
      margin-top: 8px;
    }
    .dpad {
      display: grid;
      grid-template-columns: 1fr 1fr 1fr;
      grid-template-rows: 1fr 1fr 1fr;
      gap: 10px;
      max-width: 280px;
      margin: 0 auto 20px;
    }
    .dpad-spacer { visibility: hidden; }
    .dir-btn {
      border: none;
      border-radius: 14px;
      padding: 18px 8px;
      font-size: 1rem;
      font-weight: 700;
      cursor: pointer;
      background: #334155;
      color: #e2e8f0;
      user-select: none;
      touch-action: manipulation;
      transition: transform .08s, background .12s;
    }
    .dir-btn:active, .dir-btn.pressed {
      transform: scale(.96);
      background: #38bdf8;
      color: #0f172a;
    }
    .dir-btn.forward { grid-column: 2; grid-row: 1; }
    .dir-btn.left { grid-column: 1; grid-row: 2; }
    .dir-btn.stop {
      grid-column: 2;
      grid-row: 2;
      background: #475569;
      font-size: .85rem;
    }
    .dir-btn.right { grid-column: 3; grid-row: 2; }
    .dir-btn.backward { grid-column: 2; grid-row: 3; }
    .free-status {
      text-align: center;
      font-size: .85rem;
      color: #94a3b8;
      min-height: 1.4em;
      margin-bottom: 8px;
    }
    .free-hint {
      font-size: .82rem;
      color: #64748b;
      line-height: 1.6;
      text-align: center;
    }
  </style>
</head>
<body>
  <div class="card">
    <div class="battery-bar unwired" id="batteryBar">
      <span id="batteryIcon" aria-hidden="true">🔋</span>
      <div class="battery-track"><div id="batteryFill"></div></div>
      <div id="batteryText">读取中…</div>
    </div>

    <nav class="tabs" role="tablist">
      <button type="button" class="tab-btn active" id="tabCalib" role="tab" aria-selected="true">标定校准</button>
      <button type="button" class="tab-btn" id="tabFree" role="tab" aria-selected="false">自由模式</button>
    </nav>

    <div id="pageCalib" class="page-panel active" role="tabpanel">
    <h1>标定校准</h1>
    <p class="sub">恒定 PWM 计时跑法：从起点启动，小车到达设定距离地标后停止，记录耗时。</p>

    <div class="distance-box">
      <label for="distanceInput">标定距离</label>
      <div class="distance-row">
        <input id="distanceInput" type="text" inputmode="decimal" autocomplete="off" placeholder="10" maxlength="6">
        <span class="unit">cm</span>
      </div>
      <div id="distanceError" class="distance-error"></div>
      <button id="saveDistanceBtn" type="button">保存距离</button>
      <div class="field-hint">仅数字，最多两位小数，范围 10 ~ 100</div>
    </div>

    <div class="info">
      <div class="info-row"><span>当前标定距离</span><span id="distanceDisplay">-- cm</span></div>
      <div class="info-row"><span>PWM 占空比</span><span id="pwmVal">--</span></div>
      <div class="info-row"><span>运行状态</span><span id="runState">待机</span></div>
    </div>

    <div class="timer-box">
      <div class="timer-label" id="timerLabel">上次标定耗时</div>
      <div class="metrics-row">
        <div class="metric-item">
          <div class="metric-sub-label">耗时</div>
          <div class="timer-value" id="timerDisplay">--</div>
          <div class="timer-unit">毫秒 (ms)</div>
        </div>
        <div id="speedBox" class="metric-item" hidden>
          <div class="speed-label" id="speedLabel">平均速度</div>
          <div class="speed-value" id="speedDisplay">--</div>
          <div class="speed-unit">cm/s</div>
        </div>
      </div>
    </div>

    <button id="actionBtn" class="start" hidden>启动</button>
    <div class="status" id="statusMsg"></div>

    <p class="hint" id="hintText">
      1. 设置标定距离并保存<br>
      2. 将小车放在 0cm 起点<br>
      3. 点击「启动」，双电机前进<br>
      4. 到达地标时点击「停止」，记录毫秒数
    </p>
    </div>

    <div id="pageFree" class="page-panel" role="tabpanel">
      <h1>自由模式</h1>
      <p class="sub">按住方向键控制履带；松开自动停止。PWM 范围 170 ~ 250。</p>

      <div class="pwm-slider-box">
        <label for="pwmSlider">
          <span>PWM 占空比</span>
          <span id="freePwmVal">190</span>
        </label>
        <input type="range" id="pwmSlider" min="170" max="250" value="190" step="1">
        <div class="pwm-range-hint"><span>170</span><span>250</span></div>
      </div>

      <div class="free-status" id="freeStatusMsg">待机</div>

      <div class="dpad">
        <button type="button" class="dir-btn forward" data-dir="forward">前进 ▲</button>
        <button type="button" class="dir-btn left" data-dir="left">◀ 左转</button>
        <button type="button" class="dir-btn stop" data-dir="stop">停止</button>
        <button type="button" class="dir-btn right" data-dir="right">右转 ▶</button>
        <button type="button" class="dir-btn backward" data-dir="backward">后退 ▼</button>
      </div>

      <p class="free-hint">按住方向键行驶，松开即停。<br>标定运行中无法使用本模式。</p>
    </div>
  </div>

  <script>
    const btn = document.getElementById('actionBtn');
    const timerDisplay = document.getElementById('timerDisplay');
    const timerLabel = document.getElementById('timerLabel');
    const runState = document.getElementById('runState');
    const pwmVal = document.getElementById('pwmVal');
    const statusMsg = document.getElementById('statusMsg');
    const distanceInput = document.getElementById('distanceInput');
    const saveDistanceBtn = document.getElementById('saveDistanceBtn');
    const distanceDisplay = document.getElementById('distanceDisplay');
    const distanceError = document.getElementById('distanceError');
    const speedBox = document.getElementById('speedBox');
    const speedDisplay = document.getElementById('speedDisplay');
    const speedLabel = document.getElementById('speedLabel');
    const batteryBar = document.getElementById('batteryBar');
    const batteryFill = document.getElementById('batteryFill');
    const batteryText = document.getElementById('batteryText');
    const batteryIcon = document.getElementById('batteryIcon');
    const tabCalib = document.getElementById('tabCalib');
    const tabFree = document.getElementById('tabFree');
    const pageCalib = document.getElementById('pageCalib');
    const pageFree = document.getElementById('pageFree');
    const pwmSlider = document.getElementById('pwmSlider');
    const freePwmVal = document.getElementById('freePwmVal');
    const freeStatusMsg = document.getElementById('freeStatusMsg');
    const dirButtons = document.querySelectorAll('.dir-btn[data-dir]');

    let running = false;
    let pollTimer = null;
    let currentDistance = '10';
    let activeTab = 'calib';
    let freePwm = 190;
    let freeDriving = false;
    const PWM_MIN = 170;
    const PWM_MAX = 250;
    const dirLabels = {
      forward: '前进',
      backward: '后退',
      left: '左转',
      right: '右转',
      stop: '停止'
    };

    /**
     * 格式化毫秒数为本地化数字字符串。
     * @param {number} ms - 毫秒数
     * @returns {string} 格式化后的文本（如 "1,234"）
     */
    function formatMs(ms) {
      return ms.toLocaleString('zh-CN');
    }

    /**
     * 根据标定距离与耗时计算平均速度（cm/s）。
     * @param {string|number} distanceCm - 标定距离（cm）
     * @param {number} elapsedMs - 耗时（毫秒）
     * @returns {number|null} 速度；无法计算时返回 null
     */
    function calcSpeedCmS(distanceCm, elapsedMs) {
      if (!elapsedMs || elapsedMs <= 0) return null;
      const dist = Number(distanceCm);
      if (!Number.isFinite(dist) || dist <= 0) return null;
      return dist * 1000 / elapsedMs;
    }

    /**
     * 格式化速度显示。
     * @param {number|null} speed - cm/s
     * @returns {string} 格式化文本
     */
    function formatSpeed(speed) {
      if (speed === null) return '--';
      return speed.toFixed(2);
    }

    /**
     * 更新毫秒与速度显示区域。
     * @param {number} elapsedMs - 耗时（毫秒）
     * @param {string} distanceCm - 标定距离（cm）
     * @param {boolean} showSpeed - 是否显示速度区域
     * @returns {void}
     */
    function updateTimerDisplay(elapsedMs, distanceCm, showSpeed) {
      timerDisplay.textContent = formatMs(elapsedMs);
      if (!showSpeed) {
        speedBox.hidden = true;
        speedDisplay.textContent = '--';
        return;
      }
      speedBox.hidden = false;
      speedLabel.textContent = running ? '当前平均速度' : '上次平均速度';
      speedDisplay.textContent = formatSpeed(calcSpeedCmS(distanceCm, elapsedMs));
    }

    /**
     * 比较两个距离字符串是否表示相同数值。
     * @param {string} a - 距离 A
     * @param {string} b - 距离 B
     * @returns {boolean} 数值相等或文本完全相同则 true
     */
    function distanceValuesEqual(a, b) {
      const errorA = validateDistanceInput(a);
      const errorB = validateDistanceInput(b);
      if (errorA || errorB) {
        return a.trim() === b.trim();
      }
      return Number(a.trim()) === Number(b.trim());
    }

    /**
     * 校验距离输入是否合法（10~100，最多两位小数）。
     * @param {string} value - 输入框原始文本
     * @returns {string|null} 错误信息；null 表示校验通过
     */
    function validateDistanceInput(value) {
      const text = value.trim();
      if (!text) return '请输入距离';
      if (!/^\d+(\.\d{1,2})?$/.test(text)) return '只能输入数字，最多两位小数';
      const val = Number(text);
      if (!Number.isFinite(val)) return '输入格式无效';
      if (val < 10) return '距离不能小于 10';
      if (val > 100) return '距离不能超过 100';
      return null;
    }

    /**
     * 过滤非法字符并限制整数/小数位数。
     * @param {string} value - 输入框当前文本
     * @returns {string} 清洗后的文本
     */
    function sanitizeDistanceInput(value) {
      let text = value.replace(/[^\d.]/g, '');
      const firstDot = text.indexOf('.');
      if (firstDot !== -1) {
        text = text.slice(0, firstDot + 1) + text.slice(firstDot + 1).replace(/\./g, '');
      }
      const parts = text.split('.');
      if (parts[0].length > 3) parts[0] = parts[0].slice(0, 3);
      if (parts[1] && parts[1].length > 2) parts[1] = parts[1].slice(0, 2);
      return parts.join('.');
    }

    /**
     * 根据校验结果更新红色错误提示与启动按钮显隐。
     * @returns {void}
     */
    function updateDistanceValidation() {
      if (running) {
        distanceError.textContent = '';
        btn.hidden = false;
        btn.disabled = false;
        return;
      }

      const value = distanceInput.value.trim();
      const validationError = validateDistanceInput(value);
      const unsaved = !distanceValuesEqual(value, currentDistance);

      if (validationError) {
        distanceError.textContent = validationError;
        btn.hidden = true;
        return;
      }

      if (unsaved) {
        distanceError.textContent = '请先保存距离后再启动';
        btn.hidden = true;
        return;
      }

      distanceError.textContent = '';
      btn.hidden = false;
      btn.disabled = false;
    }

    /**
     * 同步距离相关 UI（显示值、输入框、可编辑状态）。
     * @param {string} distanceCm - 服务端返回的距离文本（cm）
     * @param {boolean} editable - 是否允许编辑与保存
     * @returns {void}
     */
    function updateDistanceUi(distanceCm, editable) {
      currentDistance = distanceCm;
      distanceDisplay.textContent = distanceCm + ' cm';
      distanceInput.value = distanceCm;
      distanceInput.disabled = !editable;
      saveDistanceBtn.disabled = !editable;
      updateDistanceValidation();
    }

    /**
     * 切换启动/停止按钮样式与运行状态文案。
     * @param {boolean} isRunning - true 运行中；false 待机
     * @returns {void}
     */
    function setButtonState(isRunning) {
      running = isRunning;
      btn.textContent = isRunning ? '停止' : '启动';
      btn.className = isRunning ? 'stop' : 'start';
      runState.textContent = isRunning ? '运行中' : '待机';
      timerLabel.textContent = isRunning ? '当前耗时' : '上次标定耗时';
      updateDistanceUi(currentDistance, !isRunning);
    }

    /**
     * 更新页面顶部的锂电池状态条。
     * @param {object|null} battery - /api/status 返回的 battery 字段
     * @returns {void}
     */
    function updateBatteryUi(battery) {
      const status = battery && battery.status ? battery.status : 'unwired';
      batteryBar.className = 'battery-bar ' + status;

      if (!battery || !battery.available) {
        batteryFill.style.width = '0%';
        batteryIcon.textContent = '🔋';
        batteryText.textContent = (battery && battery.label) ? battery.label : '未检测';
        return;
      }

      const pct = Math.max(0, Math.min(100, battery.percent));
      batteryFill.style.width = pct + '%';
      batteryIcon.textContent = pct <= 10 ? '🪫' : '🔋';
      batteryText.textContent = pct + '% · ' + battery.voltage_v.toFixed(2) + 'V';
    }

    /**
     * 拉取 /api/status 并刷新页面状态。
     * @returns {Promise<object>} 服务端状态 JSON
     */
    async function fetchStatus() {
      const res = await fetch('/api/status');
      const data = await res.json();
      pwmVal.textContent = data.pwm;
      updateDistanceUi(data.distance_cm, !data.running);
      setButtonState(data.running);
      const showSpeed = data.running || data.last_elapsed_ms > 0;
      updateTimerDisplay(data.elapsed_ms, data.distance_cm, showSpeed);
      updateBatteryUi(data.battery);
      return data;
    }

    /**
     * 校验并 POST 保存距离到 /api/distance。
     * @returns {Promise<void>}
     */
    async function saveDistance() {
      const value = distanceInput.value.trim();
      const error = validateDistanceInput(value);
      if (error) {
        distanceError.textContent = error;
        btn.hidden = true;
        return;
      }

      saveDistanceBtn.disabled = true;
      statusMsg.textContent = '';
      try {
        const res = await fetch('/api/distance', {
          method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body: 'distance=' + encodeURIComponent(value)
        });
        const data = await res.json();
        if (!res.ok || !data.ok) throw new Error(data.error || '保存失败');
        updateDistanceUi(data.distance_cm, true);
        statusMsg.textContent = '标定距离已保存：' + data.distance_cm + ' cm';
      } catch (e) {
        distanceError.textContent = e.message;
        btn.hidden = true;
      } finally {
        if (!running) saveDistanceBtn.disabled = false;
        updateDistanceValidation();
      }
    }

    /**
     * 开始每 100ms 轮询标定状态（运行中刷新计时）。
     * @returns {void}
     */
    function startPolling() {
      stopPolling();
      pollTimer = setInterval(fetchStatus, 100);
    }

    /**
     * 停止状态轮询定时器。
     * @returns {void}
     */
    function stopPolling() {
      if (pollTimer) {
        clearInterval(pollTimer);
        pollTimer = null;
      }
    }

    distanceInput.addEventListener('input', () => {
      distanceInput.value = sanitizeDistanceInput(distanceInput.value);
      updateDistanceValidation();
    });

    saveDistanceBtn.addEventListener('click', saveDistance);

    btn.addEventListener('click', async () => {
      btn.disabled = true;
      statusMsg.textContent = '';
      try {
        if (!running) {
          const res = await fetch('/api/start', { method: 'POST' });
          const data = await res.json();
          if (!data.ok) throw new Error(data.error || '启动失败');
          setButtonState(true);
          updateTimerDisplay(0, currentDistance, true);
          startPolling();
        } else {
          const res = await fetch('/api/stop', { method: 'POST' });
          const data = await res.json();
          if (!data.ok) throw new Error(data.error || '停止失败');
          stopPolling();
          setButtonState(false);
          const speed = calcSpeedCmS(data.distance_cm, data.elapsed_ms);
          updateTimerDisplay(data.elapsed_ms, data.distance_cm, true);
          statusMsg.textContent = '已记录：' + data.distance_cm + ' cm，耗时 ' +
            formatMs(data.elapsed_ms) + ' ms，速度 ' + formatSpeed(speed) + ' cm/s';
        }
      } catch (e) {
        statusMsg.textContent = e.message;
      } finally {
        updateDistanceValidation();
      }
    });

    fetchStatus().then(data => {
      if (data.running) startPolling();
      else updateDistanceValidation();
    });

    /**
     * 切换顶部标签页。
     * @param {'calib'|'free'} tab - 目标页
     * @returns {void}
     */
    function switchTab(tab) {
      activeTab = tab;
      const isCalib = tab === 'calib';
      tabCalib.classList.toggle('active', isCalib);
      tabFree.classList.toggle('active', !isCalib);
      tabCalib.setAttribute('aria-selected', isCalib ? 'true' : 'false');
      tabFree.setAttribute('aria-selected', !isCalib ? 'true' : 'false');
      pageCalib.classList.toggle('active', isCalib);
      pageFree.classList.toggle('active', !isCalib);
      if (isCalib) {
        freeStopDrive();
      }
    }

    tabCalib.addEventListener('click', () => switchTab('calib'));
    tabFree.addEventListener('click', () => switchTab('free'));

    /**
     * 更新自由模式 PWM 显示。
     * @param {number} pwm - PWM 值
     * @returns {void}
     */
    function updateFreePwmUi(pwm) {
      freePwm = pwm;
      pwmSlider.value = String(pwm);
      freePwmVal.textContent = String(pwm);
    }

    /**
     * POST 自由模式驱动指令。
     * @param {string} direction - forward|backward|left|right|stop
     * @returns {Promise<void>}
     */
    async function sendDrive(direction) {
      const res = await fetch('/api/drive', {
        method: 'POST',
        headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
        body: 'direction=' + encodeURIComponent(direction) + '&pwm=' + encodeURIComponent(freePwm)
      });
      const data = await res.json();
      if (!res.ok || !data.ok) throw new Error(data.error || '驱动失败');
      if (data.pwm) updateFreePwmUi(data.pwm);
    }

    /**
     * 停止自由模式驱动。
     * @returns {Promise<void>}
     */
    async function freeStopDrive() {
      dirButtons.forEach(b => b.classList.remove('pressed'));
      if (!freeDriving) {
        freeStatusMsg.textContent = '待机';
        return;
      }
      try {
        await sendDrive('stop');
      } catch (e) {
        freeStatusMsg.textContent = e.message;
      }
      freeDriving = false;
      freeStatusMsg.textContent = '待机';
    }

    /**
     * 开始指定方向驱动。
     * @param {string} direction - 方向
     * @returns {Promise<void>}
     */
    async function freeStartDrive(direction) {
      if (direction === 'stop') {
        await freeStopDrive();
        return;
      }
      try {
        await sendDrive(direction);
        freeDriving = true;
        freeStatusMsg.textContent = dirLabels[direction] + ' · PWM ' + freePwm;
      } catch (e) {
        freeStatusMsg.textContent = e.message;
        freeDriving = false;
      }
    }

    pwmSlider.addEventListener('input', () => {
      const val = Math.max(PWM_MIN, Math.min(PWM_MAX, Number(pwmSlider.value)));
      updateFreePwmUi(val);
      if (freeDriving) {
        sendDrive(document.querySelector('.dir-btn.pressed')?.dataset.dir || 'forward').catch(() => {});
      }
    });

    dirButtons.forEach(btn => {
      const dir = btn.dataset.dir;

      const onPress = (e) => {
        e.preventDefault();
        if (dir === 'stop') {
          freeStopDrive();
          return;
        }
        btn.classList.add('pressed');
        freeStartDrive(dir);
      };

      const onRelease = (e) => {
        e.preventDefault();
        if (dir === 'stop') return;
        btn.classList.remove('pressed');
        freeStopDrive();
      };

      btn.addEventListener('mousedown', onPress);
      btn.addEventListener('mouseup', onRelease);
      btn.addEventListener('mouseleave', onRelease);
      btn.addEventListener('touchstart', onPress, { passive: false });
      btn.addEventListener('touchend', onRelease, { passive: false });
      btn.addEventListener('touchcancel', onRelease, { passive: false });
    });

    fetch('/api/free').then(r => r.json()).then(data => {
      if (data.ok && data.pwm) updateFreePwmUi(data.pwm);
    }).catch(() => {});
  </script>
</body>
</html>
)rawliteral";
