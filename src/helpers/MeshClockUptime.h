#pragma once

#include <Arduino.h>

// mups: monotonic uptime in seconds for mesh clock sync.
//
// Dutch-MeshCore feeds MeshClock from the repeater's `uptime_millis` counter.
// The mups build replaces that counter (port of meshcore-dev PR #3595), so mesh
// clock sync keeps its own one and does not depend on either. On nRF52 millis()
// is derived from the tick counter and does not wrap at 2^32, so the ticks are
// accumulated there instead.
//
// Seconds count from the first call. It must be called at least once per counter
// wrap (more than 48 days), which the once-a-minute check while enabled does.
inline uint32_t meshClockUptimeSecs() {
#if defined(NRF52_PLATFORM)
  const uint32_t per_sec = configTICK_RATE_HZ;
  const uint32_t now = xTaskGetTickCount();
#else
  const uint32_t per_sec = 1000;
  const uint32_t now = millis();
#endif
  static uint32_t prev = now;
  static uint64_t total = 0;
  total += (uint32_t)(now - prev);   // both counters wrap at exactly 2^32
  prev = now;
  return (uint32_t)(total / per_sec);
}
