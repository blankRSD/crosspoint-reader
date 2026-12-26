#pragma once

#include <array>
#include <cstddef>

#include "AppRegistry.h"
#include "activities/UiListActivity.h"

// Lists all compiled-in standalone apps and launches the selected one.
// Uses replaceActivity() on launch so the launcher does not remain resident
// in RAM while an app is open.
class AppsLauncherActivity final : public UiListActivity {
 public:
  AppsLauncherActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;

 private:
  static constexpr size_t MAX_APPS = 16;

  int listCount() const override { return static_cast<int>(appCount_); }
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int index) override;
  void onBackButton() override;
  const char* headerTitle() const override;

  std::array<const AppDescriptor*, MAX_APPS> apps_{};
  std::array<freeink::ui::ListItem, MAX_APPS> rowItems_{};
  size_t appCount_ = 0;
};
