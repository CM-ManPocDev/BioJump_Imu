#include "imu_manager.h"
#include "../main/config.h"
#include <Wire.h>

namespace {
constexpr uint8_t kMaxEventsPerPoll = 24;
}

ImuManager::ImuManager() : bno_(cfg::PIN_RST) {}

void ImuManager::begin() {
  ready_ = tryInit();
  lastTryMs_ = lastEventMs_ = winStartMs_ = millis();
}

bool ImuManager::enableReports() {
  const bool ok = bno_.enableReport(SH2_LINEAR_ACCELERATION, cfg::REPORT_INTERVAL_US) &&
                  bno_.enableReport(SH2_GYROSCOPE_CALIBRATED, cfg::REPORT_INTERVAL_US) &&
                  bno_.enableReport(SH2_GAME_ROTATION_VECTOR, cfg::REPORT_INTERVAL_US);
  if (!ok) {
    Serial.println(F("# ERROR: no se pudieron habilitar los reportes del BNO085"));
  }
  return ok;
}

bool ImuManager::tryInit() {
  if (!wireStarted_) {
    Wire.begin(cfg::PIN_SDA, cfg::PIN_SCL);
    wireStarted_ = true;
  }
  Wire.setClock(cfg::I2C_SAFE_HZ);  // arranque seguro a 100 kHz
  Wire.setTimeOut(50);

  for (uint8_t addr : cfg::IMU_ADDRS) {
    if (!bno_.begin_I2C(addr, &Wire)) continue;
    addr_ = addr;
    haveSeq_ = false;
    lastUs_ = 0;
    winCount_ = 0;
    winStartMs_ = millis();
    if (!enableReports()) return false;

    i2cHz_ = useSafeClock_ ? cfg::I2C_SAFE_HZ : cfg::I2C_FAST_HZ;
    Wire.setClock(i2cHz_);
    lastEventMs_ = millis();
    Serial.printf("# INFO: BNO085 OK addr=0x%02X i2c=%lu Hz\n", addr, static_cast<unsigned long>(i2cHz_));
    Serial.println(F("TEST_I2C: SUCCESS"));
    return true;
  }

  Serial.println(F("TEST_I2C: FAIL (BNO085 no responde en 0x4B ni 0x4A; revisar cableado, PS0/PS1 a GND)"));
  return false;
}

bool ImuManager::poll(ImuSample& out) {
  const uint32_t nowMs = millis();

  if (!ready_) {
    rateHz_ = 0.0f;
    if (nowMs - lastTryMs_ >= cfg::REINIT_PERIOD_MS) {
      lastTryMs_ = nowMs;
      ready_ = tryInit();
    }
    return false;
  }

  if (bno_.wasReset()) {
    ++resets_;
    pendingFlags_ |= FLAG_RESET;
    haveSeq_ = false;
    lastUs_ = 0;
    Serial.println(F("# WARN: BNO085 se reinició, reconfigurando reportes"));
    if (!enableReports()) {
      ready_ = false;
      return false;
    }
    lastEventMs_ = nowMs;
  }

  bool produced = false;
  for (uint8_t i = 0; i < kMaxEventsPerPoll; ++i) {
    if (!bno_.getSensorEvent(&ev_)) break;
    lastEventMs_ = nowMs;

    if (ev_.sensorId == SH2_GYROSCOPE_CALIBRATED) {
      gx_ = ev_.un.gyroscope.x;
      gy_ = ev_.un.gyroscope.y;
      gz_ = ev_.un.gyroscope.z;
    } else if (ev_.sensorId == SH2_GAME_ROTATION_VECTOR) {
      qw_ = ev_.un.gameRotationVector.real;
      qi_ = ev_.un.gameRotationVector.i;
      qj_ = ev_.un.gameRotationVector.j;
      qk_ = ev_.un.gameRotationVector.k;
    } else if (ev_.sensorId == SH2_LINEAR_ACCELERATION && !produced) {
      const uint32_t sampleUs = micros();
      out.idx = total_++;
      out.t_us = sampleUs;
      out.ax = ev_.un.linearAcceleration.x;
      out.ay = ev_.un.linearAcceleration.y;
      out.az = ev_.un.linearAcceleration.z;
      out.gx = gx_;
      out.gy = gy_;
      out.gz = gz_;
      out.qw = qw_;
      out.qi = qi_;
      out.qj = qj_;
      out.qk = qk_;

      uint8_t flags = pendingFlags_;
      pendingFlags_ = 0;
      if (haveSeq_) {
        const uint8_t expected = static_cast<uint8_t>(lastSeq_ + 1);
        if (ev_.sequence != expected) {
          const uint8_t delta = static_cast<uint8_t>(ev_.sequence - expected);
          if (delta < 128) {
            lost_ += delta;
            flags |= FLAG_GAP;
          }
        }
      }
      lastSeq_ = ev_.sequence;
      haveSeq_ = true;
      out.flags = flags;

      if (lastUs_ != 0) {
        const uint32_t dt = sampleUs - lastUs_;
        ++intervals_;
        if (dt < 9000 || dt > 11000) ++outOfRange_;
      }
      lastUs_ = sampleUs;

      ++winCount_;
      const uint32_t winElapsed = nowMs - winStartMs_;
      if (winElapsed >= 1000) {
        rateHz_ = (winCount_ * 1000.0f) / static_cast<float>(winElapsed);
        winCount_ = 0;
        winStartMs_ = nowMs;
      }
      produced = true;
    }
  }

  if (nowMs - lastEventMs_ > cfg::SENSOR_TIMEOUT_MS) {
    Serial.println(F("# ERROR: sin datos del BNO085; se reintentará la inicialización"));
    if (i2cHz_ == cfg::I2C_FAST_HZ) useSafeClock_ = true;
    ready_ = false;
    rateHz_ = 0.0f;
    lastUs_ = 0;
  }

  return produced;
}