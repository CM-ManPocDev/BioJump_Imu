#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "../imu/imu_manager.h"
#include "../session/session_recorder.h"

class TelemetryServer {
 public:
  TelemetryServer(ImuManager& imu, SessionRecorder& rec);
  void begin();
  void enqueue(const ImuSample& s);        
  uint32_t dropped() const { return dropped_.load(); }

 private:
  static void taskEntry(void* self) { static_cast<TelemetryServer*>(self)->loopNet(); }
  void loopNet();
  void handleStatus();
  void handleStart();
  void handleStop();
  void handleDownload();
  void handleSessionJson();
  void replyJson(int code, const char* body);

  ImuManager& imu_;
  SessionRecorder& rec_;
  WebServer http_;
  WebSocketsServer ws_;
  QueueHandle_t q_ = nullptr;
  std::atomic<uint8_t>  streamClients_{0};
  std::atomic<uint32_t> dropped_{0};
  char participantName_[48] = "";
};