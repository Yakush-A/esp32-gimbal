#ifndef SRC_WEBPAGE_H
#define SRC_WEBPAGE_H

static constexpr char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="ru">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Стабилизатор камеры</title>
  <style>
    :root {
      color-scheme: light dark;
      --bg: #f1f1f0;
      --surface: #ffffff;
      --text: #181816;
      --muted: #706f6b;
      --line: #d6d5d1;
      --accent: #1f5eff;
      --accent-text: #ffffff;
      --ok: #1d7a45;
      --error: #b42318;
    }

    @media (prefers-color-scheme: dark) {
      :root {
        --bg: #121211;
        --surface: #1c1c1a;
        --text: #f2f1ed;
        --muted: #a3a19a;
        --line: #373733;
        --accent: #6f95ff;
        --accent-text: #0d0d0c;
        --ok: #62c98a;
        --error: #ff8a80;
      }
    }

    * {
      box-sizing: border-box;
    }

    body {
      margin: 0;
      background: var(--bg);
      color: var(--text);
      font: 16px/1.45 system-ui, -apple-system, "Segoe UI", sans-serif;
    }

    main {
      width: min(100% - 32px, 560px);
      margin: 0 auto;
      padding: 24px 0 40px;
    }

    header {
      display: flex;
      align-items: baseline;
      justify-content: space-between;
      gap: 16px;
      margin-bottom: 20px;
    }

    h1 {
      margin: 0;
      font-size: 20px;
      font-weight: 600;
      letter-spacing: -0.01em;
    }

    #connection {
      font-size: 13px;
      color: var(--muted);
      white-space: nowrap;
    }

    #connection.online {
      color: var(--ok);
    }

    #connection.offline {
      color: var(--error);
    }

    .panel {
      background: var(--surface);
      border: 1px solid var(--line);
      border-radius: 8px;
      padding: 16px;
      margin-bottom: 12px;
    }

    .segmented {
      display: grid;
      grid-template-columns: 1fr 1fr;
      border: 1px solid var(--line);
      border-radius: 6px;
      overflow: hidden;
    }

    .segmented button {
      appearance: none;
      border: 0;
      padding: 10px 12px;
      background: transparent;
      color: var(--text);
      font: inherit;
      cursor: pointer;
    }

    .segmented button + button {
      border-left: 1px solid var(--line);
    }

    .segmented button[aria-pressed="true"] {
      background: var(--accent);
      color: var(--accent-text);
    }

    .segmented button:focus-visible,
    .action:focus-visible,
    input[type="range"]:focus-visible {
      outline: 2px solid var(--accent);
      outline-offset: 2px;
    }

    .control {
      display: block;
      margin-top: 16px;
    }

    .control:first-child {
      margin-top: 0;
    }

    .control-head {
      display: flex;
      align-items: baseline;
      justify-content: space-between;
      gap: 12px;
      margin-bottom: 8px;
    }

    .control-head label {
      font-weight: 500;
    }

    .control-head output {
      color: var(--muted);
      font-variant-numeric: tabular-nums;
    }

    input[type="range"] {
      width: 100%;
      margin: 0;
      accent-color: var(--accent);
    }

    input[type="range"]:disabled {
      opacity: 0.4;
    }

    .readouts {
      display: grid;
      grid-template-columns: repeat(2, minmax(0, 1fr));
      gap: 12px 16px;
    }

    .readout {
      border-top: 1px solid var(--line);
      padding-top: 8px;
      min-width: 0;
    }

    .readout span {
      display: block;
      color: var(--muted);
      font-size: 13px;
    }

    .readout strong {
      display: block;
      margin-top: 2px;
      font-size: 18px;
      font-weight: 600;
      font-variant-numeric: tabular-nums;
    }

    .actions {
      display: flex;
      flex-wrap: wrap;
      gap: 8px;
    }

    .action {
      appearance: none;
      border: 1px solid var(--line);
      border-radius: 6px;
      padding: 10px 12px;
      background: var(--surface);
      color: var(--text);
      font: inherit;
      cursor: pointer;
    }

    .action:hover:not(:disabled) {
      border-color: var(--accent);
    }

    .action:disabled {
      opacity: 0.45;
      cursor: default;
    }

    footer {
      min-height: 20px;
      color: var(--muted);
      font-size: 13px;
      text-align: center;
    }
  </style>
</head>
<body>
  <main>
    <section class="panel" aria-label="Режим работы">
      <div class="segmented" role="group" aria-label="Режим работы">
        <button id="mode-stabilize" type="button" aria-pressed="true">Стабилизация</button>
        <button id="mode-manual" type="button" aria-pressed="false">Ручной</button>
      </div>
    </section>

    <section class="panel" id="controls" aria-label="Задание углов">
      <div class="control">
        <div class="control-head">
          <label for="roll">Крен</label>
          <output id="roll-out" for="roll">0°</output>
        </div>
        <input id="roll" type="range" min="-45" max="45" step="1" value="0" disabled>
      </div>

      <div class="control">
        <div class="control-head">
          <label for="pitch">Тангаж</label>
          <output id="pitch-out" for="pitch">0°</output>
        </div>
        <input id="pitch" type="range" min="-45" max="45" step="1" value="0" disabled>
      </div>
    </section>

    <section class="panel" aria-label="Текущее состояние">
      <div class="readouts">
        <div class="readout">
          <span>Текущий крен</span>
          <strong id="angle-roll">—</strong>
        </div>
        <div class="readout">
          <span>Текущий тангаж</span>
          <strong id="angle-pitch">—</strong>
        </div>
        <div class="readout">
          <span>Серво крен</span>
          <strong id="servo-roll">—</strong>
        </div>
        <div class="readout">
          <span>Серво тангаж</span>
          <strong id="servo-pitch">—</strong>
        </div>
      </div>
    </section>

    <section class="panel" aria-label="Действия">
      <div class="actions">
        <button id="center" class="action" type="button" disabled>В центр</button>
        <button id="calibrate" class="action" type="button">Калибровать гироскоп</button>
      </div>
    </section>

    <footer id="hint">Стабилизация: платформа удерживает горизонт.</footer>
  </main>

  <script>
    const $ = (id) => document.getElementById(id);

    let state = {
      mode: "stabilize",
      roll: 0,
      pitch: 0,
      targetRoll: 0,
      targetPitch: 0,
      servoRoll: 90,
      servoPitch: 90
    };

    let dragging = false;
    let controlTimer = 0;
    let calibrating = false;
    let lastMode = null;

    function formatAngle(value) {
      const number = Number(value);
      if (!Number.isFinite(number)) return "—";
      return (number > 0 ? "+" : "") + number.toFixed(1) + "°";
    }

    function formatServo(value) {
      const number = Number(value);
      if (!Number.isFinite(number)) return "—";
      return number.toFixed(0) + "°";
    }

    function updateSliderOutputs() {
      $("roll-out").textContent = formatAngle($("roll").value);
      $("pitch-out").textContent = formatAngle($("pitch").value);
    }

    function setModeUI(mode) {
      const manual = mode === "manual";

      $("mode-stabilize").setAttribute("aria-pressed", String(!manual));
      $("mode-manual").setAttribute("aria-pressed", String(manual));
      $("roll").disabled = !manual;
      $("pitch").disabled = !manual;
      $("center").disabled = !manual;

      if (!calibrating && mode !== lastMode) {
        $("hint").textContent = manual
          ? "Ручной режим: слайдеры задают положение платформы."
          : "Стабилизация: платформа удерживает горизонт.";
      }

      lastMode = mode;
    }

    function render(data) {
      state = data;
      $("angle-roll").textContent = formatAngle(data.roll);
      $("angle-pitch").textContent = formatAngle(data.pitch);
      $("servo-roll").textContent = formatServo(data.servoRoll);
      $("servo-pitch").textContent = formatServo(data.servoPitch);

      const mode = data.mode === "manual" ? "manual" : "stabilize";
      setModeUI(mode);

      if (!dragging) {
        const targetRoll = mode === "manual" ? Number(data.targetRoll) : 0;
        const targetPitch = mode === "manual" ? Number(data.targetPitch) : 0;
        $("roll").value = String(Number.isFinite(targetRoll) ? targetRoll : 0);
        $("pitch").value = String(Number.isFinite(targetPitch) ? targetPitch : 0);
        updateSliderOutputs();
      }
    }

    async function fetchState() {
      try {
        const response = await fetch("/api/state", { cache: "no-store" });
        if (!response.ok) throw new Error("HTTP " + response.status);
        render(await response.json());
        $("connection").textContent = "связь";
        $("connection").className = "online";
      } catch (error) {
        $("connection").textContent = "нет связи";
        $("connection").className = "offline";
      }
    }

    async function sendControl(params) {
      const query = new URLSearchParams(params);
      try {
        const response = await fetch("/api/control?" + query.toString(), { cache: "no-store" });
        if (!response.ok) throw new Error("HTTP " + response.status);
      } catch (error) {
        $("connection").textContent = "нет связи";
        $("connection").className = "offline";
      }
    }

    function setMode(mode) {
      setModeUI(mode);
      sendControl({
        mode,
        roll: $("roll").value,
        pitch: $("pitch").value
      });
    }

    function onSliderInput() {
      updateSliderOutputs();
      if (state.mode !== "manual") return;

      clearTimeout(controlTimer);
      controlTimer = setTimeout(() => {
        sendControl({
          mode: "manual",
          roll: $("roll").value,
          pitch: $("pitch").value
        });
      }, 60);
    }

    function center() {
      $("roll").value = "0";
      $("pitch").value = "0";
      updateSliderOutputs();

      if (state.mode === "manual") {
        sendControl({ mode: "manual", roll: 0, pitch: 0 });
      }
    }

    async function calibrate() {
      if (calibrating) return;

      calibrating = true;
      $("calibrate").disabled = true;
      $("hint").textContent = "Калибровка гироскопа…";

      try {
        const response = await fetch("/api/calibrate", { cache: "no-store" });
        if (!response.ok) throw new Error("HTTP " + response.status);
        $("hint").textContent = "Калибровка запущена…";
        await new Promise((resolve) => setTimeout(resolve, 900));
        $("hint").textContent = "Калибровка завершена.";
      } catch (error) {
        $("hint").textContent = "Не удалось выполнить калибровку.";
      } finally {
        calibrating = false;
        $("calibrate").disabled = false;
        fetchState();
      }
    }

    $("mode-stabilize").addEventListener("click", () => setMode("stabilize"));
    $("mode-manual").addEventListener("click", () => setMode("manual"));
    $("roll").addEventListener("input", onSliderInput);
    $("pitch").addEventListener("input", onSliderInput);
    $("center").addEventListener("click", center);
    $("calibrate").addEventListener("click", calibrate);

    ["pointerdown", "touchstart"].forEach((eventName) => {
      $("controls").addEventListener(eventName, () => { dragging = true; }, { passive: true });
    });

    ["pointerup", "pointercancel", "touchend"].forEach((eventName) => {
      document.addEventListener(eventName, () => { dragging = false; }, { passive: true });
    });

    setModeUI("stabilize");
    updateSliderOutputs();
    fetchState();
    setInterval(fetchState, 250);
  </script>
</body>
</html>
)HTML";

#endif
