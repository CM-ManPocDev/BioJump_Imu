#pragma once
#include <stddef.h>
#include <stdint.h>

#ifndef BATT_PIN
#define BATT_PIN -1            
#endif

namespace cfg {
// --- I2C / sensor ---
constexpr uint8_t  PIN_SDA = 21;
constexpr uint8_t  PIN_SCL = 22;
constexpr int8_t   PIN_RST = 4; 
constexpr uint8_t  IMU_ADDRS[2] = {0x4B, 0x4A}; 
constexpr uint32_t I2C_FAST_HZ = 400000;
constexpr uint32_t I2C_SAFE_HZ = 100000;
constexpr uint32_t REPORT_INTERVAL_US = 10000;  
constexpr uint32_t SENSOR_TIMEOUT_MS  = 500; 
constexpr uint32_t REINIT_PERIOD_MS   = 1000;
// --- Serial ---
constexpr uint32_t SERIAL_BAUD = 115200;
// --- Sesión ---
constexpr size_t   MAX_SAMPLES = 1000; 
// --- Red ---
constexpr size_t   STREAM_QUEUE_LEN = 128;
constexpr const char* AP_SSID = "BioJump_IMU";
constexpr const char* AP_PASS = "biojump123";            // mínimo 8 caracteres
constexpr uint16_t HTTP_PORT = 80;
constexpr uint16_t WS_PORT   = 81;
} 
