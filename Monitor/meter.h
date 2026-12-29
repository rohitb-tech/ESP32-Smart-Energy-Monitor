#pragma once
#include <stdint.h>
struct Meter {
  double wh=0;
  float v=0, a=0, w=0;
  bool valid=false;
  uint32_t lastMs=0;

  void update(uint32_t now, uint16_t bus, int16_t shunt, bool ok) {
    uint32_t dt=now-lastMs;
    lastMs=now;
    bool previous=valid;
    valid=ok && !(bus & 1) && shunt>=0 && (bus>>3)<=1375;
    if (!valid) return;
    v=(bus>>3)*0.004f;
    a=shunt*0.0001f; // 10 uV per count with a 0.100 ohm shunt
    w=v*a;
    if (previous && dt<=3000) wh+=w*dt/3600000.0;
  }
};
