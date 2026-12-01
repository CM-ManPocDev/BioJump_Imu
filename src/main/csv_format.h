#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "types.h"

namespace csv {
inline const char* header() {
  return "idx,t_us,ax,ay,az,gx,gy,gz,qw,qi,qj,qk,flags\n";
}

// Sanitiza cadenas de metadatos para evitar saltos de línea o caracteres de control.
inline void sanitizeMetaValue(const char* src, char* dst, size_t cap) {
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

// Escribe el bloque de metadatos estructurados del CSV. Devuelve longitud o -1 si no cabe.
inline int formatMeta(char* buf, size_t cap,
                      const char* participantId,
                      const char* participantName,
                      uint16_t jump,
                      size_t samples,
                      float effectiveRateHz,
                      uint32_t gaps,
                      uint32_t faults,
                      bool overflowed,
                      uint8_t imuAddr,
                      uint32_t i2cHz) {
  char cleanId[32];
  char cleanName[64];
  sanitizeMetaValue(participantId, cleanId, sizeof cleanId);
  sanitizeMetaValue(participantName, cleanName, sizeof cleanName);

  const int n = snprintf(
      buf, cap,
      "# --- BIOJUMP-IMU SESSION METADATA ---\n"
      "# participant_id=%s\n"
      "# participant_name=%s\n"
      "# jump=%u\n"
      "# samples=%u\n"
      "# effective_rate_hz=%.2f\n"
      "# gaps=%lu\n"
      "# faults=%lu\n"
      "# overflow=%d\n"
      "# imu_addr=0x%02X i2c_hz=%lu\n"
      "# units: accel m/s^2 (lineal, sin gravedad), gyro rad/s, quat=game rotation vector (w,i,j,k), t_us relativo al inicio\n"      
      "# --- SAMPLES ---\n",
      cleanId,
      cleanName,
      static_cast<unsigned>(jump),
      static_cast<unsigned>(samples),
      effectiveRateHz,
      static_cast<unsigned long>(gaps),
      static_cast<unsigned long>(faults),
      overflowed ? 1 : 0,
      static_cast<unsigned>(imuAddr),
      static_cast<unsigned long>(i2cHz));
  if (n < 0 || static_cast<size_t>(n) >= cap) return -1;
  return n;
}

// Devuelve la longitud escrita, o -1 si no cabe en el buffer. t0 se resta a t_us.
inline int formatLine(char* buf, size_t cap, const ImuSample& s, uint32_t t0) {
  int n = snprintf(buf, cap, "%lu,%lu,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f,%u\n",
                   (unsigned long)s.idx, (unsigned long)(s.t_us - t0),
                   s.ax, s.ay, s.az, s.gx, s.gy, s.gz, s.qw, s.qi, s.qj, s.qk, (unsigned)s.flags);
  if (n < 0 || (size_t)n >= cap) return -1;
  return n;
}
} 