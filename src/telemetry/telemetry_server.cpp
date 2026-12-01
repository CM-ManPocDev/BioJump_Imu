#include "telemetry_server.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <math.h>
#include "../main/config.h"
#include "../main/csv_format.h"

namespace {
const char PAGE[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="es">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
  <title>BioJump-IMU</title>
  <style>
    :root {
      --bg: #0f172a;
      --card: #1e293b;
      --input: #0b1220;
      --text: #f8fafc;
      --muted: #94a3b8;
      --border: #334155;
      --ok: #22c55e;
      --danger: #ef4444;
      --info: #3b82f6;
      --warn: #f59e0b;
      --violet: #8b5cf6;
    }
    * { box-sizing: border-box; }
    body {
      margin: 0;
      padding: 14px;
      font-family: system-ui, -apple-system, Segoe UI, Roboto, sans-serif;
      background: var(--bg);
      color: var(--text);
    }
    .wrap {
      max-width: 460px;
      margin: 0 auto;
      display: flex;
      flex-direction: column;
      gap: 12px;
    }
    .top {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 8px;
    }
    h2 {
      margin: 0;
      font-size: 1.3rem;
    }
    .badge {
      padding: 6px 12px;
      border-radius: 999px;
      font-size: 0.78rem;
      font-weight: 700;
      letter-spacing: 0.04em;
      text-transform: uppercase;
      background: var(--border);
      color: #e2e8f0;
    }
    .badge.recording {
      background: rgba(239, 68, 68, 0.2);
      color: #fca5a5;
      border: 1px solid var(--danger);
    }
    .badge.ready {
      background: rgba(34, 197, 94, 0.2);
      color: #86efac;
      border: 1px solid var(--ok);
    }
    .card {
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 14px;
      padding: 14px;
      display: flex;
      flex-direction: column;
      gap: 10px;
    }
    .field {
      display: flex;
      flex-direction: column;
      gap: 5px;
    }
    label {
      font-size: 0.85rem;
      color: var(--muted);
      font-weight: 600;
    }
    input {
      width: 100%;
      min-height: 46px;
      padding: 10px 12px;
      font-size: 1rem;
      border-radius: 10px;
      border: 1px solid var(--border);
      background: var(--input);
      color: var(--text);
    }
    .grid2 {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
    }
    .btns {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
      margin-top: 2px;
    }
    button {
      width: 100%;
      min-height: 50px;
      padding: 11px 12px;
      font-size: 0.96rem;
      font-weight: 700;
      border: none;
      border-radius: 12px;
      cursor: pointer;
      color: #fff;
    }
    button:disabled {
      opacity: 0.45;
      cursor: not-allowed;
    }
    .b-start { background: var(--ok); color: #052e16; }
    .b-stop { background: var(--danger); }
    .b-dl { background: var(--info); }
    .b-img { background: var(--violet); }
    .metrics {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 8px;
    }
    .m-box {
      background: var(--input);
      border-radius: 10px;
      padding: 9px 6px;
      text-align: center;
    }
    .m-val {
      font-size: 1rem;
      font-weight: 700;
    }
    .m-lbl {
      font-size: 0.72rem;
      color: var(--muted);
      margin-top: 2px;
    }
    .chart-head {
      display: flex;
      justify-content: space-between;
      align-items: center;
      font-size: 0.82rem;
      color: var(--muted);
      gap: 8px;
    }
    .legend {
      display: flex;
      gap: 10px;
      font-size: 0.78rem;
    }
    .lg-a { color: #38bdf8; font-weight: 700; }
    .lg-g { color: #4ade80; font-weight: 700; }
    canvas {
      width: 100%;
      height: 220px;
      background: var(--input);
      border: 1px solid var(--border);
      border-radius: 10px;
      display: block;
    }
    .msg {
      background: var(--input);
      border-left: 4px solid var(--info);
      border-radius: 10px;
      padding: 10px 12px;
      font-size: 0.88rem;
      line-height: 1.35;
    }
    .msg.warn { border-left-color: var(--warn); }
    .msg.err { border-left-color: var(--danger); }
    .msg.ok { border-left-color: var(--ok); }
    details summary {
      cursor: pointer;
      font-size: 0.82rem;
      color: var(--muted);
      user-select: none;
    }
    pre {
      margin: 8px 0 0;
      background: var(--input);
      padding: 10px;
      border-radius: 10px;
      font-size: 0.72rem;
      overflow-x: auto;
      white-space: pre-wrap;
      word-break: break-word;
    }
  </style>
</head>
<body>
  <div class="wrap">
    <div class="top">
      <h2>BioJump-IMU</h2>
      <span id="badge" class="badge">ESPERA</span>
    </div>

    <div class="card">
      <div class="field">
        <label for="n">Nombre del participante</label>
        <input id="n" type="text" placeholder="Ej. Carlos Pérez" autocomplete="off">
      </div>
      <div class="grid2">
        <div class="field">
          <label for="p">ID participante</label>
          <input id="p" type="text" value="P01" placeholder="Ej. P01" autocomplete="off">
        </div>
        <div class="field">
          <label for="j">N.° de salto</label>
          <input id="j" type="number" value="1" min="1" max="999">
        </div>
      </div>

      <div class="btns">
        <button id="btnStart" class="b-start" onclick="go('start')">INICIAR salto</button>
        <button id="btnStop" class="b-stop" onclick="go('stop')" disabled>DETENER</button>
        <button id="btnDl" class="b-dl" onclick="dlCsv()">DESCARGAR CSV</button>
        <button id="btnImg" class="b-img" onclick="dlChartPng()">DESCARGAR PNG</button>
      </div>
    </div>

    <div class="card">
      <div class="chart-head">
        <span id="chartTitle">Gráfico del salto</span>
        <div class="legend">
          <span class="lg-a">|a| m/s²</span>
          <span class="lg-g">|g| rad/s</span>
        </div>
      </div>
      <canvas id="cv" width="460" height="240"></canvas>
    </div>

    <div class="card">
      <div class="metrics">
        <div class="m-box">
          <div id="mRate" class="m-val">-- Hz</div>
          <div class="m-lbl">Frecuencia</div>
        </div>
        <div class="m-box">
          <div id="mImu" class="m-val">--</div>
          <div class="m-lbl">Sensor IMU</div>
        </div>
        <div class="m-box">
          <div id="mSamples" class="m-val">0</div>
          <div class="m-lbl">Muestras</div>
        </div>
      </div>

      <div id="msg" class="msg">Conectado a 192.168.4.1. Listo para grabar.</div>

      <details>
        <summary>Ver JSON técnico (/status)</summary>
        <pre id="s">cargando...</pre>
      </details>
    </div>
  </div>

  <script>
    const elN = document.getElementById('n');
    const elP = document.getElementById('p');
    const elJ = document.getElementById('j');
    const elS = document.getElementById('s');
    const elMsg = document.getElementById('msg');
    const elBadge = document.getElementById('badge');
    const elChartTitle = document.getElementById('chartTitle');
    const btnStart = document.getElementById('btnStart');
    const btnStop = document.getElementById('btnStop');
    const cv = document.getElementById('cv');

    let curState = 'idle';
    let lastChartLoaded = false;

    function setMsg(text, type = '') {
      elMsg.textContent = text;
      elMsg.className = 'msg' + (type ? ' ' + type : '');
    }

    function applyState(st) {
      curState = st || 'idle';
      elBadge.className = 'badge';
      if (curState === 'recording') {
        elBadge.textContent = 'GRABANDO';
        elBadge.classList.add('recording');
        btnStart.disabled = true;
        btnStop.disabled = false;
        lastChartLoaded = false;
      } else if (curState === 'ready') {
        elBadge.textContent = 'LISTO CSV';
        elBadge.classList.add('ready');
        btnStart.disabled = false;
        btnStop.disabled = true;
      } else {
        elBadge.textContent = 'ESPERA';
        btnStart.disabled = false;
        btnStop.disabled = true;
      }
    }

    function drawPlaceholder(texto) {
      const ctx = cv.getContext('2d');
      ctx.fillStyle = '#0b1220';
      ctx.fillRect(0, 0, cv.width, cv.height);
      ctx.fillStyle = '#94a3b8';
      ctx.font = '14px system-ui, sans-serif';
      ctx.textAlign = 'center';
      ctx.fillText(texto, cv.width / 2, cv.height / 2);
      ctx.textAlign = 'left';
    }

    function renderChart(payload) {
      const rows = (payload && payload.data) || [];
      if (rows.length < 2) {
        drawPlaceholder('Sin suficientes muestras para graficar');
        return;
      }
      const ctx = cv.getContext('2d');
      const W = cv.width;
      const H = cv.height;
      const padL = 38, padR = 14, padT = 26, padB = 26;
      const pw = W - padL - padR;
      const ph = H - padT - padB;

      ctx.fillStyle = '#0b1220';
      ctx.fillRect(0, 0, W, H);

      let maxA = 1, maxG = 1, pkA = 0, tPk = 0, maxT = rows[rows.length - 1][0] || 1;
      for (let i = 0; i < rows.length; i++) {
        const t = rows[i][0];
        const a = rows[i][1];
        const g = rows[i][2];
        if (a > maxA) maxA = a;
        if (g > maxG) maxG = g;
        if (a > pkA) { pkA = a; tPk = t; }
        if (t > maxT) maxT = t;
      }

      const pname = (elN.value || '').trim();
      const labelWho = pname ? (pname + ' (' + (payload.participant_id || '') + ')') : (payload.participant_id || 'Participante');
      elChartTitle.textContent = labelWho + ' — Salto #' + (payload.jump || '?') + ' | Pico |a|=' + pkA.toFixed(1);

      ctx.fillStyle = '#e2e8f0';
      ctx.font = 'bold 12px system-ui, sans-serif';
      ctx.fillText(labelWho + ' · Salto #' + (payload.jump || '?') + ' · Pico |a|=' + pkA.toFixed(1) + ' m/s² (' + tPk.toFixed(2) + 's)', padL, 16);

      ctx.strokeStyle = '#1e293b';
      ctx.lineWidth = 1;
      for (let k = 0; k <= 4; k++) {
        const y = padT + (ph * k) / 4;
        ctx.beginPath();
        ctx.moveTo(padL, y);
        ctx.lineTo(padL + pw, y);
        ctx.stroke();
      }

      ctx.fillStyle = '#64748b';
      ctx.font = '10px system-ui, sans-serif';
      ctx.fillText(maxA.toFixed(0), 6, padT + 4);
      ctx.fillText('0', 18, padT + ph + 3);
      ctx.fillText('0s', padL, H - 8);
      ctx.fillText(maxT.toFixed(1) + 's', padL + pw - 28, H - 8);

      ctx.beginPath();
      ctx.strokeStyle = '#38bdf8';
      ctx.lineWidth = 2;
      for (let i = 0; i < rows.length; i++) {
        const x = padL + (rows[i][0] / maxT) * pw;
        const y = padT + ph - (rows[i][1] / maxA) * ph;
        if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.stroke();

      ctx.beginPath();
      ctx.strokeStyle = '#4ade80';
      ctx.lineWidth = 1.8;
      for (let i = 0; i < rows.length; i++) {
        const x = padL + (rows[i][0] / maxT) * pw;
        const y = padT + ph - (rows[i][2] / maxG) * ph;
        if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.stroke();

      const px = padL + (tPk / maxT) * pw;
      const py = padT + ph - (pkA / maxA) * ph;
      ctx.beginPath();
      ctx.fillStyle = '#f87171';
      ctx.arc(px, py, 4, 0, Math.PI * 2);
      ctx.fill();
    }

    async function loadChart(force = false) {
      if (!force && lastChartLoaded) return;
      try {
        const res = await fetch('/session.json', { cache: 'no-store' });
        if (!res.ok) return;
        const payload = await res.json();
        renderChart(payload);
        lastChartLoaded = true;
      } catch (_) {}
    }

    function dlChartPng() {
      if (!lastChartLoaded) {
        setMsg('Primero detén una sesión con datos para generar y descargar el PNG.', 'warn');
        return;
      }
      const pid = (elP.value || 'P01').trim() || 'P01';
      const jnum = (elJ.value || '1').trim() || '1';
      const link = document.createElement('a');
      link.download = pid + '_salto' + jnum + '_resumen.png';
      link.href = cv.toDataURL('image/png');
      document.body.appendChild(link);
      link.click();
      link.remove();
      setMsg('Imagen ' + link.download + ' descargada.', 'ok');
    }

    async function go(a) {
      const pid = elP.value.trim();
      const jnum = elJ.value.trim();
      const pname = elN.value.trim();
      if (a === 'start') {
        if (!pname) {
          setMsg('Ingresa el nombre del participante antes de iniciar.', 'warn');
          return;
        }
        if (!pid) {
          setMsg('Ingresa un ID de participante válido (ej. P01).', 'warn');
          return;
        }
      }
      const u = '/' + a
        + '?participant=' + encodeURIComponent(pid)
        + '&jump=' + encodeURIComponent(jnum)
        + '&name=' + encodeURIComponent(pname);
      try {
        const res = await fetch(u);
        const txt = await res.text();
        elS.textContent = txt;
        let data = {};
        try { data = JSON.parse(txt); } catch (_) {}
        if (a === 'start') {
          if (res.ok && data.ok !== false) {
            applyState('recording');
            drawPlaceholder('Grabando salto en curso...');
            setMsg('Grabando a ' + pname + ' (' + pid + ') — Salto #' + jnum + '...', 'ok');
          } else {
            setMsg(data.error || 'No se pudo iniciar la grabación.', 'err');
          }
        } else if (a === 'stop') {
          if (res.ok && data.ok !== false) {
            applyState('ready');
            const cnt = (data.session && data.session.samples !== undefined) ? data.session.samples : '';
            setMsg('Grabación detenida' + (cnt !== '' ? ' (' + cnt + ' muestras)' : '') + '. Gráfico listo.', 'ok');
            await loadChart(true);
          } else {
            setMsg(data.error || 'No se pudo detener la grabación.', 'err');
          }
        }
      } catch (e) {
        setMsg('Error de conexión con el ESP32.', 'err');
      }
    }

    async function dlCsv() {
      if (curState === 'recording') {
        setMsg('Primero pulsa DETENER antes de descargar el CSV.', 'warn');
        return;
      }
      try {
        const res = await fetch('/download');
        const ct = res.headers.get('content-type') || '';
        if (!res.ok || ct.includes('application/json')) {
          const err = await res.json().catch(() => ({}));
          setMsg(
            err.error === 'grabando'
              ? 'Sigue grabando. Pulsa DETENER para descargar el CSV.'
              : (err.error || 'No hay sesión lista para descargar.'),
            'warn'
          );
          return;
        }
        const blob = await res.blob();
        const pid = (elP.value || 'P01').trim() || 'P01';
        const pname = ((elN.value || '').trim()).replace(/\s+/g, '_');
        const jnum = (elJ.value || '1').trim() || '1';
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = pid + (pname ? '_' + pname : '') + '_salto' + jnum + '.csv';
        document.body.appendChild(a);
        a.click();
        a.remove();
        URL.revokeObjectURL(url);
        setMsg('Descargando ' + a.download + '...', 'ok');
      } catch (e) {
        setMsg('Error al descargar el CSV.', 'err');
      }
    }

    async function pollStatus() {
      try {
        const res = await fetch('/status', { cache: 'no-store' });
        if (!res.ok) return;
        const txt = await res.text();
        elS.textContent = txt;
        const d = JSON.parse(txt);
        applyState(d.state);
        document.getElementById('mRate').textContent =
          typeof d.rate_hz === 'number' ? d.rate_hz.toFixed(1) + ' Hz' : '--';
        document.getElementById('mImu').textContent = d.sensor_ready ? 'OK' : 'FALLO';
        const cnt = (d.session && d.session.samples !== undefined) ? d.session.samples : 0;
        document.getElementById('mSamples').textContent = cnt;
        if (d.state === 'ready' && cnt > 0 && !lastChartLoaded) {
          await loadChart(false);
        }
      } catch (e) {
        elS.textContent = 'sin conexion';
      }
    }

    drawPlaceholder('Detén una sesión para ver el gráfico');
    pollStatus();
    setInterval(pollStatus, 1500);
  </script>
</body>
</html>)rawliteral";

bool validId(const String& s) {
  if (s.length() < 1 || s.length() > 16) return false;
  for (size_t i = 0; i < s.length(); ++i) {
    const char c = s[i];
    if (!(isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-')) return false;
  }
  return true;
}
const char* stateName(SessionRecorder::State s) {
  switch (s) {
    case SessionRecorder::State::Recording: return "recording";
    case SessionRecorder::State::Ready:     return "ready";
    default:                                return "idle";
  }
}
}  // namespace

TelemetryServer::TelemetryServer(ImuManager& imu, SessionRecorder& rec)
    : imu_(imu), rec_(rec), http_(cfg::HTTP_PORT), ws_(cfg::WS_PORT) {}

void TelemetryServer::begin() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(cfg::AP_SSID, cfg::AP_PASS);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_11dBm);

  http_.on("/", HTTP_GET, [this]() { http_.send_P(200, "text/html", PAGE); });
  http_.on("/status", HTTP_GET, [this]() { handleStatus(); });
  http_.on("/start", HTTP_GET, [this]() { handleStart(); });
  http_.on("/stop", HTTP_GET, [this]() { handleStop(); });
  http_.on("/download", HTTP_GET, [this]() { handleDownload(); });
  http_.on("/session.json", HTTP_GET, [this]() { handleSessionJson(); });
  http_.begin();
  ws_.begin();
  ws_.onEvent([](uint8_t, WStype_t, uint8_t*, size_t) {});

  q_ = xQueueCreate(cfg::STREAM_QUEUE_LEN, sizeof(ImuSample));
  xTaskCreatePinnedToCore(taskEntry, "net", 8192, this, 1, nullptr, 0);
  Serial.printf("# INFO: WiFi '%s' (clave %s) -> http://%s  | WebSocket puerto %u\n",
                cfg::AP_SSID, cfg::AP_PASS, WiFi.softAPIP().toString().c_str(), cfg::WS_PORT);
}

void TelemetryServer::enqueue(const ImuSample& s) {
  if (streamClients_.load() == 0 || q_ == nullptr) return;
  if (xQueueSend(q_, &s, 0) != pdTRUE) ++dropped_;
}

void TelemetryServer::loopNet() {
  char line[160];
  ImuSample s;
  for (;;) {
    http_.handleClient();
    ws_.loop();
    streamClients_.store(ws_.connectedClients());
    for (uint8_t n = 0; n < 16 && xQueueReceive(q_, &s, 0) == pdTRUE; ++n) {
      const int len = csv::formatLine(line, sizeof line, s, 0);
      if (len > 0 && streamClients_.load() > 0) ws_.broadcastTXT(line, static_cast<size_t>(len));
    }
    vTaskDelay(pdMS_TO_TICKS(streamClients_.load() > 0 ? 1 : 5));
  }
}

void TelemetryServer::replyJson(int code, const char* body) { http_.send(code, "application/json", body); }

void TelemetryServer::handleStatus() {
  JsonDocument doc;
  doc["state"] = stateName(rec_.state());
  doc["sensor_ready"] = imu_.isReady();
  char addr[8];
  snprintf(addr, sizeof addr, "0x%02X", imu_.address());
  doc["imu_addr"] = String(addr);
  doc["i2c_hz"] = imu_.i2cHz();
  doc["rate_hz"] = imu_.rateHz();
  doc["lost_packets"] = imu_.lostPackets();
  doc["sensor_resets"] = imu_.resets();
  doc["jitter_out_of_9_11ms_pct"] = imu_.outOfRangePct();
  doc["stream_dropped"] = dropped_.load();
  doc["uptime_s"] = millis() / 1000;
  doc["free_heap"] = ESP.getFreeHeap();
#if BATT_PIN >= 0
  doc["battery_mv"] = analogReadMilliVolts(BATT_PIN) * 2;
#endif
  JsonObject s = doc["session"].to<JsonObject>();
  s["participant_id"] = String(rec_.participant());
  s["participant_name"] = String(participantName_);
  s["jump"] = rec_.jump();
  s["samples"] = rec_.count();
  s["gaps"] = rec_.gaps();
  s["faults"] = rec_.faults();
  s["overflow"] = rec_.overflowed();
  s["effective_rate_hz"] = rec_.effectiveRateHz();
  String out;
  serializeJson(doc, out);
  http_.send(200, "application/json", out);
}

void TelemetryServer::handleStart() {
  const String p = http_.arg("participant");
  const String n = http_.arg("name");
  const int j = http_.arg("jump").toInt();
  if (!validId(p) || j < 1 || j > 999) {
    replyJson(400, "{\"ok\":false,\"error\":\"participant (1-16 letras, numeros, _ o -) y jump (1-999) son obligatorios\"}");
    return;
  }
  if (!imu_.isReady()) { replyJson(409, "{\"ok\":false,\"error\":\"sensor_no_listo\"}"); return; }
  if (!rec_.start(p.c_str(), static_cast<uint16_t>(j))) { replyJson(409, "{\"ok\":false,\"error\":\"ya_grabando\"}"); return; }
  csv::sanitizeMetaValue(n.c_str(), participantName_, sizeof participantName_);
  replyJson(200, "{\"ok\":true,\"state\":\"recording\"}");
}

void TelemetryServer::handleStop() {
  rec_.stop();
  replyJson(200, "{\"ok\":true,\"state\":\"ready\"}");
}

void TelemetryServer::handleSessionJson() {
  if (rec_.state() == SessionRecorder::State::Recording) {
    replyJson(409, "{\"ok\":false,\"error\":\"grabando\"}");
    return;
  }
  const size_t n = rec_.count();
  if (n == 0) {
    replyJson(404, "{\"ok\":false,\"error\":\"sin_datos\"}");
    return;
  }

  http_.setContentLength(CONTENT_LENGTH_UNKNOWN);
  http_.send(200, "application/json; charset=utf-8", "");

  char hdr[180];
  snprintf(hdr, sizeof hdr,
           "{\"ok\":true,\"participant_id\":\"%s\",\"jump\":%u,\"samples\":%u,\"data\":[",
           rec_.participant(), rec_.jump(), static_cast<unsigned>(n));
  http_.sendContent(hdr);

  const uint32_t t0 = rec_.t0();
  char item[96];
  for (size_t i = 0; i < n; ++i) {
    const ImuSample& s = rec_.at(i);
    const float tSec = (s.t_us - t0) / 1000000.0f;
    const float aNorm = sqrtf(s.ax * s.ax + s.ay * s.ay + s.az * s.az);
    const float gNorm = sqrtf(s.gx * s.gx + s.gy * s.gy + s.gz * s.gz);
    const int len = snprintf(item, sizeof item, "%s[%.3f,%.2f,%.2f]",
                             (i == 0 ? "" : ","), tSec, aNorm, gNorm);
    if (len > 0) http_.sendContent(item, static_cast<size_t>(len));
  }

  http_.sendContent("]}");
  http_.sendContent("");
}

void TelemetryServer::handleDownload() {
  if (rec_.state() == SessionRecorder::State::Recording) {
    replyJson(409, "{\"ok\":false,\"error\":\"grabando\"}");
    return;
  }
  const size_t n = rec_.count();
  if (n == 0) {
    replyJson(404, "{\"ok\":false,\"error\":\"sin_datos\"}");
    return;
  }

  char cleanName[48];
  csv::sanitizeMetaValue(participantName_, cleanName, sizeof cleanName);
  for (size_t i = 0; cleanName[i] != '\0'; ++i) {
    if (cleanName[i] == ' ') cleanName[i] = '_';
  }

  const String fname = String(rec_.participant()) + "_" +
                       (cleanName[0] ? String(cleanName) + "_" : String("")) +
                       "salto" + String(rec_.jump()) + ".csv";
  http_.sendHeader("Content-Disposition", "attachment; filename=\"" + fname + "\"");
  http_.setContentLength(CONTENT_LENGTH_UNKNOWN);
  http_.send(200, "text/csv; charset=utf-8", "");

  char buf[1200];
  size_t used = 0;
  auto put = [&](const char* data, size_t len) {
    if (used + len > sizeof buf) {
      http_.sendContent(buf, used);
      used = 0;
    }
    memcpy(buf + used, data, len);
    used += len;
  };

  const char* tblHeader =
      "idx,t_us,ax,ay,az,gx,gy,gz,qw,qi,qj,qk,flags,participant_id,participant_name,jump\n";
  put(tblHeader, strlen(tblHeader));

  char line[260];
  const uint32_t t0 = rec_.t0();
  for (size_t i = 0; i < n; ++i) {
    const ImuSample& s = rec_.at(i);
    const int l = snprintf(
        line, sizeof line,
        "%lu,%lu,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f,%u,%s,%s,%u\n",
        static_cast<unsigned long>(i),
        static_cast<unsigned long>(s.t_us - t0),
        s.ax, s.ay, s.az,
        s.gx, s.gy, s.gz,
        s.qw, s.qi, s.qj, s.qk,
        static_cast<unsigned>(s.flags),
        rec_.participant(),
        cleanName,
        static_cast<unsigned>(rec_.jump()));
    if (l > 0 && static_cast<size_t>(l) < sizeof line) {
      put(line, static_cast<size_t>(l));
    }
  }
  if (used) http_.sendContent(buf, used);
  http_.sendContent("");
}