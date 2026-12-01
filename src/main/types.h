#pragma once
#include <stdint.h>

enum SampleFlags : uint8_t {
  FLAG_GAP   = 0x01,   
  FLAG_RESET = 0x02    
};

struct ImuSample {
  uint32_t idx;        // índice de muestra
  uint32_t t_us;       // micros() del host al recibir la muestra
  float ax, ay, az;    // aceleración lineal (sin gravedad) [m/s^2]
  float gx, gy, gz;    // velocidad angular [rad/s]
  float qw, qi, qj, qk;// cuaternión (game rotation vector)
  uint8_t flags;
};
