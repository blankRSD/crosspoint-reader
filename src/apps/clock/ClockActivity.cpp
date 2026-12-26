#if defined(CROSSPOINT_APPS) && CROSSPOINT_APPS

#include "ClockActivity.h"

#include <Arduino.h>
#include <GfxRenderer.h>
#include <HalClock.h>
#include <HalDisplay.h>
#include <I18n.h>

#include <algorithm>
#include <cstdint>
#include <cstring>

#include "ClockFormat.h"
#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "SevenSegment.h"
#include "activities/ActivityManager.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {

constexpr int kMeridiemGapPx = 14;

GfxRenderer::Orientation nextOrientation(const GfxRenderer::Orientation current) {
  switch (current) {
    case GfxRenderer::Orientation::Portrait:
      return GfxRenderer::Orientation::LandscapeClockwise;
    case GfxRenderer::Orientation::LandscapeClockwise:
      return GfxRenderer::Orientation::PortraitInverted;
    case GfxRenderer::Orientation::PortraitInverted:
      return GfxRenderer::Orientation::LandscapeCounterClockwise;
    case GfxRenderer::Orientation::LandscapeCounterClockwise:
      return GfxRenderer::Orientation::Portrait;
  }
  return GfxRenderer::Orientation::Portrait;
}

}  // namespace

ClockActivity::ClockActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity("Clock", renderer, mappedInput) {}

void ClockActivity::onEnter() {
  Activity::onEnter();
  {
    RenderLock lock(*this);
    savedOrientation_ = renderer.getOrientation();
    clockOrientation_ = savedOrientation_;
    lastRenderedOrientation_ = savedOrientation_;
  }
  lastCheckMs_ = millis();
  refreshSnapshot(/*forceRender=*/true, /*resetRenderState=*/true);
}

void ClockActivity::onExit() {
  // ActivityManager::exitActivity() calls onExit() while holding RenderLock.
  renderer.setOrientation(savedOrientation_);
  Activity::onExit();
}

void ClockActivity::rotateClock() {
  {
    RenderLock lock(*this);
    clockOrientation_ = nextOrientation(clockOrientation_);
    renderer.setOrientation(clockOrientation_);
  }
  requestUpdate();
}

void ClockActivity::refreshSnapshot(const bool forceRender, const bool resetRenderState) {
  const bool available = halClock.isAvailable();
  time_t utc = 0;
  struct tm now{};
  // utcNow() advances by elapsed millis() between 10 s RTC reads and returns
  // false after 30 s of read failures, preventing rollover lag and silent freezes.
  const bool ok = available && halClock.utcNow(utc) && localtime_r(&utc, &now) != nullptr;
  const int64_t key = ok ? clockformat::minuteKey(now) : -1;

  bool changed = forceRender;
  {
    RenderLock lock(*this);
    if (resetRenderState) {
      firstRenderDone_ = false;
      lastMinuteKey_ = -1;
      lastDay_ = -1;
      lastHour_ = -1;
    }
    if (available != rtcAvailable_ || ok != hasTime_ || key != lastMinuteKey_) {
      rtcAvailable_ = available;
      hasTime_ = ok;
      if (ok) displayedTime_ = now;
      lastMinuteKey_ = key;
      changed = true;
    }
  }
  if (changed) requestUpdate();
}

void ClockActivity::loop() {
  int tx = 0;
  int ty = 0;
  if (mappedInput.wasReleased(MappedInputManager::Button::Back) || mappedInput.wasScreenLongPress(tx, ty)) {
    activityManager.goToApps();
    return;
  }
  if (mappedInput.wasScreenTapped(tx, ty) || mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    rotateClock();
    return;
  }

  const unsigned long nowMs = millis();
  if ((nowMs - lastCheckMs_) >= CHECK_INTERVAL_MS) {
    lastCheckMs_ = nowMs;
    refreshSnapshot(/*forceRender=*/false);
  }
}

void ClockActivity::render(RenderLock&&) {
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, /*hasFrontButtonHints=*/false,
                                                             /*hasSideButtonHints=*/false);
  renderer.clearScreen();

  if (!rtcAvailable_ || !hasTime_) {
    const int midY = safe.y + safe.height / 2;
    const int lineH = renderer.getLineHeight(UI_12_FONT_ID);
    UITheme::drawCenteredText(renderer, safe, UI_12_FONT_ID, midY - lineH / 2, tr(STR_CLOCK_UNAVAILABLE), true,
                              EpdFontFamily::BOLD);
    renderer.displayBuffer(HalDisplay::HALF_REFRESH);
    firstRenderDone_ = true;
    return;
  }

  const bool use12Hour = SETTINGS.clockFormat == 1;
  char digits[8] = {};
  const char* meridiem = nullptr;
  char weekday[16] = {};
  char dateLine[32] = {};

  if (!clockformat::formatTimeDigits(displayedTime_, use12Hour, digits, sizeof(digits), &meridiem) ||
      !clockformat::formatWeekday(displayedTime_, weekday, sizeof(weekday)) ||
      !clockformat::formatDate(displayedTime_, dateLine, sizeof(dateLine))) {
    const int midY = safe.y + safe.height / 2;
    const int lineH = renderer.getLineHeight(UI_12_FONT_ID);
    UITheme::drawCenteredText(renderer, safe, UI_12_FONT_ID, midY - lineH / 2, tr(STR_CLOCK_UNAVAILABLE), true,
                              EpdFontFamily::BOLD);
    renderer.displayBuffer(HalDisplay::HALF_REFRESH);
    firstRenderDone_ = true;
    return;
  }

  const int meridiemW =
      meridiem ? (renderer.getTextWidth(UI_12_FONT_ID, meridiem, EpdFontFamily::BOLD) + kMeridiemGapPx) : 0;
  const int targetW = safe.width * 88 / 100;
  const int targetH = safe.height * 42 / 100;
  const sevenseg::Layout layout = sevenseg::computeLayout(digits, targetW, targetH, meridiemW);

  const int weekdayH = renderer.getLineHeight(UI_12_FONT_ID);
  const int dateH = renderer.getLineHeight(UI_12_FONT_ID);
  const int gapAfterTime = std::max(18, safe.height / 14);
  const int gapBetweenDateLines = std::max(6, safe.height / 64);

  const int blockH = layout.totalH + gapAfterTime + weekdayH + gapBetweenDateLines + dateH;
  const int blockTop = safe.y + std::max(0, (safe.height - blockH) / 2);

  const int totalRowW = layout.totalW + meridiemW;
  const int timeX = safe.x + (safe.width - totalRowW) / 2;

  sevenseg::drawText(
      digits, timeX, blockTop, layout, /*drawGhost=*/true,
      [&](const int x, const int y, const int w, const int h) { renderer.fillRect(x, y, w, h, true); },
      [&](const int x, const int y) { renderer.drawPixel(x, y, true); });

  if (meridiem) {
    const int meridiemH = renderer.getLineHeight(UI_12_FONT_ID);
    renderer.drawText(UI_12_FONT_ID, timeX + layout.totalW + kMeridiemGapPx, blockTop + layout.totalH - meridiemH,
                      meridiem, true, EpdFontFamily::BOLD);
  }

  const int weekdayY = blockTop + layout.totalH + gapAfterTime;
  UITheme::drawCenteredText(renderer, safe, UI_12_FONT_ID, weekdayY, weekday, true, EpdFontFamily::BOLD);
  const int dateY = weekdayY + weekdayH + gapBetweenDateLines;
  UITheme::drawCenteredText(renderer, safe, UI_12_FONT_ID, dateY, dateLine, true, EpdFontFamily::REGULAR);

  if (!SETTINGS.clockHasBeenSynced) {
    const int hintH = renderer.getLineHeight(UI_10_FONT_ID);
    const int hintY = safe.y + safe.height - hintH - std::max(12, safe.height / 32);
    UITheme::drawCenteredText(renderer, safe, UI_10_FONT_ID, hintY, tr(STR_CLOCK_SYNC_HINT), true,
                              EpdFontFamily::REGULAR);
  }

  // Use a cleaner refresh on entry, rotation, and at the top of each hour / midnight to clear ghosting.
  const bool cleanRefresh = !firstRenderDone_ || clockOrientation_ != lastRenderedOrientation_ ||
                            displayedTime_.tm_yday != lastDay_ || displayedTime_.tm_hour != lastHour_;
  lastRenderedOrientation_ = clockOrientation_;
  lastDay_ = displayedTime_.tm_yday;
  lastHour_ = displayedTime_.tm_hour;
  firstRenderDone_ = true;

  renderer.displayBuffer(cleanRefresh ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH);
}

#endif  // defined(CROSSPOINT_APPS) && CROSSPOINT_APPS
