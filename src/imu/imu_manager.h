#pragma once
#include <Arduino.h>
#include <Adafruit_BNO08x.h>
#include "../main/types.h"

class ImuManager {
 public:
  ImuManager();
  void begin();
  bool poll(ImuSample& out);

  bool     isReady() const { return ready_; }
  uint8_t  address() const { return addr_; }
  uint32_t i2cHz() const { return i2cHz_; }
  float    rateHz() const { return rateHz_; }
  uint32_t lostPackets() const { return lost_; }
  uint32_t resets() const { return resets_; }
  uint32_t intervals() const { return intervals_; }
  float    outOfRangePct() const { return intervals_ ? 100.0f * outOfRange_ / intervals_ : 0.0f; }

 private:
  bool tryInit();
  bool enableReports();

  Adafruit_BNO08x   bno_;
  sh2_SensorValue_t ev_{};
  bool     ready_ = false, wireStarted_ = false, useSafeClock_ = false, haveSeq_ = false;
  uint8_t  addr_ = 0, lastSeq_ = 0, pendingFlags_ = 0;
  uint32_t i2cHz_ = 0, lastTryMs_ = 0, lastEventMs_ = 0, winStartMs_ = 0, winCount_ = 0;
  uint32_t lost_ = 0, resets_ = 0, total_ = 0, lastUs_ = 0, intervals_ = 0, outOfRange_ = 0;
  float    rateHz_ = 0;
  float    gx_ = 0, gy_ = 0, gz_ = 0, qw_ = 1, qi_ = 0, qj_ = 0, qk_ = 0;
};
