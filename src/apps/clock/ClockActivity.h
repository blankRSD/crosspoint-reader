#pragma once

#include <cstdint>
#include <ctime>

#include "activities/Activity.h"

// Full-screen desk clock showing large scaled time digits with weekday and date below.
// Updates only when the minute changes and keeps the device awake while open.
class ClockActivity final : public Activity {
 public:
  ClockActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool preventAutoSleep() override { return true; }

 private:
  void refreshSnapshot(bool forceRender, bool resetRenderState = false);
  void rotateClock();

  // Guarded by RenderLock when updated from loop() / read from render().
  struct tm displayedTime_{};
  bool hasTime_ = false;
  bool rtcAvailable_ = false;
  int64_t lastMinuteKey_ = -1;
  int lastDay_ = -1;
  int lastHour_ = -1;
  GfxRenderer::Orientation savedOrientation_ = GfxRenderer::Orientation::Portrait;
  GfxRenderer::Orientation clockOrientation_ = GfxRenderer::Orientation::Portrait;
  GfxRenderer::Orientation lastRenderedOrientation_ = GfxRenderer::Orientation::Portrait;
  bool firstRenderDone_ = false;

  unsigned long lastCheckMs_ = 0;
  static constexpr unsigned long CHECK_INTERVAL_MS = 1000;
};
