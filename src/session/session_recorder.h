#pragma once
#include <atomic>
#include <stddef.h>
#include <stdint.h>
#include "../main/config.h"
#include "../main/types.h"

class SessionRecorder {
 public:
  enum class State : uint8_t { Idle = 0, Recording = 1, Ready = 2 };

  bool start(const char* participant, uint16_t jump, const char* participantName = "");
  void stop();
  void push(const ImuSample& s);
  void noteFault() { ++faults_; }

  State  state() const { return static_cast<State>(state_.load(std::memory_order_acquire)); }
  size_t count() const { return count_.load(std::memory_order_acquire); }
  const ImuSample& at(size_t i) const { return buf_[i]; }
  const char* participant() const { return participant_; }
  const char* participantName() const { return participantName_; }
  uint16_t jump() const { return jump_; }
  uint32_t t0() const { return t0_; }
  uint32_t gaps() const { return gaps_; }
  uint32_t faults() const { return faults_; }
  bool overflowed() const { return overflow_; }
  float effectiveRateHz() const;

 private:
  void resetSessionState(const char* participant, uint16_t jump, const char* participantName);

  ImuSample buf_[cfg::MAX_SAMPLES];
  std::atomic<uint8_t> state_{0};
  std::atomic<size_t>  count_{0};
  char participant_[17] = "";
  char participantName_[48] = "";
  uint16_t jump_ = 0;
  uint32_t t0_ = 0, gaps_ = 0, faults_ = 0;
  bool overflow_ = false;
};