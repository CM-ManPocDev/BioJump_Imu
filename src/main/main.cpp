/**
 * BioJump-IMU firmware (modular)
 *  - imu_manager      : BNO085 @100 Hz (aceleración lineal + giroscopio + cuaternión), reintentos y watchdog
 *  - session_recorder : buffer de una sesión (participante, salto, marcas de tiempo)
 *  - telemetry_server : WiFi AP + HTTP (/status /start /stop /download) + WebSocket en el núcleo 0
 */
#include <Arduino.h>
#include "config.h"
#include "../imu/imu_manager.h"
#include "../session/session_recorder.h"
#include "../telemetry/telemetry_server.h"

static ImuManager imu;
static SessionRecorder recorder;
static TelemetryServer telemetry(imu, recorder);

static bool prevReady = false;
static bool timerTestDone = false;
static uint32_t lastDiagMs = 0;
static uint32_t bootMs = 0;

void setup() {
  Serial.begin(cfg::SERIAL_BAUD);
  delay(300);
  Serial.println(F("# BOOT BioJump-IMU fw v3 modular"));
  imu.begin();
  telemetry.begin();
  bootMs = millis();
}

void loop() {
  ImuSample s;
  const bool gotSample = imu.poll(s);
  if (gotSample) {
    recorder.push(s);
    telemetry.enqueue(s);
  }

  if (prevReady && !imu.isReady() && recorder.state() == SessionRecorder::State::Recording) {
    recorder.noteFault();
  }
  prevReady = imu.isReady();

  const uint32_t now = millis();
  if (now - lastDiagMs >= 1000) {                       // diagnóstico: tasa real por segundo
    lastDiagMs = now;
    Serial.printf("# rate_hz=%.1f lost=%lu ready=%d state=%d heap=%u\n", imu.rateHz(),
                  static_cast<unsigned long>(imu.lostPackets()), imu.isReady(),
                  static_cast<int>(recorder.state()), ESP.getFreeHeap());
  }
  if (!timerTestDone && imu.isReady() && imu.intervals() >= 500) {   // TEST_TIMER tras ~5 s de datos
    timerTestDone = true;
    const float pct = imu.outOfRangePct();
    Serial.printf("TEST_TIMER: %s (%.1f %% de intervalos fuera de 9-11 ms; tasa %.1f Hz)\n",
                  (pct <= 5.0f && imu.rateHz() > 98 && imu.rateHz() < 102) ? "PASS" : "FAIL", pct, imu.rateHz());
  }

  if (!gotSample && recorder.state() != SessionRecorder::State::Recording) {
    delayMicroseconds(1500);
  }
}