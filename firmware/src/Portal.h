#pragma once
#include <cstdint>
struct PortalTimer {
  static constexpr uint32_t timeoutMs=120000;
  uint32_t started=0;
  bool active=false;
  void start(uint32_t now){started=now;active=true;}
  void touch(uint32_t now){if(active)started=now;}
  void stop(){active=false;}
  bool expired(uint32_t now) const {
    if(!active)return false;
    uint32_t elapsed=now-started;
    return elapsed<0x80000000u&&elapsed>=timeoutMs;
  }
};
