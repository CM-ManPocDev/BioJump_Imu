#include "session_recorder.h"
#include <string.h>

namespace {
void copyCleanText(const char* src, char* dst, size_t cap) {
  if (!dst || cap == 0) return;
  if (!src) {
    dst[0] = '\0';
    return;
  }
  size_t w = 0;
  for (size_t i = 0; src[i] != '\0' && w + 1 < cap; ++i) {
    const unsigned char c = static_cast<unsigned char>(src[i]);
    if (c == '\r' || c == '\n' || c < 32) {
      dst[w++] = ' ';
    } else {
      dst[w++] = static_cast<char>(c);
    }
  }
  while (w > 0 && dst[w - 1] == ' ') --w;
  dst[w] = '\0';
}
} 

void SessionRecorder::resetSessionState(const char* participant, uint16_t jump, const char* participantName) {
  strncpy(participant_, participant ? participant : "", sizeof(participant_) - 1);
  participant_[sizeof(participant_) - 1] = '\0';

  copyCleanText(participantName, participantName_, sizeof(participantName_));

  jump_ = jump;
  t0_ = 0;
  gaps_ = 0;
  faults_ = 0;
  overflow_ = false;
  count_.store(0, std::memory_order_release);
}

bool SessionRecorder::start(const char* participant, uint16_t jump, const char* participantName) {
  if (state() == State::Recording) return false;
  resetSessionState(participant, jump, participantName);
  state_.store(static_cast<uint8_t>(State::Recording), std::memory_order_release);
  return true;
}

void SessionRecorder::stop() {
  if (state() == State::Recording) {
    state_.store(static_cast<uint8_t>(State::Ready), std::memory_order_release);
  }
}

void SessionRecorder::push(const ImuSample& s) {
  if (state() != State::Recording) return;
  const size_t n = count_.load(std::memory_order_relaxed);
  if (n >= cfg::MAX_SAMPLES) {
    overflow_ = true;
    state_.store(static_cast<uint8_t>(State::Ready), std::memory_order_release);
    return;
  }
  if (n == 0) t0_ = s.t_us;
  buf_[n] = s;
  buf_[n].idx = static_cast<uint32_t>(n);
  if (s.flags & FLAG_GAP) ++gaps_;
  count_.store(n + 1, std::memory_order_release);
}

float SessionRecorder::effectiveRateHz() const {
  const size_t n = count();
  if (n < 2) return 0.0f;
  const float dt = (buf_[n - 1].t_us - buf_[0].t_us) / 1.0e6f;
  return dt > 0.0f ? static_cast<float>(n - 1) / dt : 0.0f;
}