#if defined(CROSSPOINT_APPS) && CROSSPOINT_APPS

#include "AppsLauncherActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Logging.h>

#include <algorithm>

#include "activities/ActivityManager.h"
#include "components/UiAppHelpers.h"

namespace fui = freeink::ui;

AppsLauncherActivity::AppsLauncherActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : UiListActivity("AppsLauncher", renderer, mappedInput) {}

const char* AppsLauncherActivity::headerTitle() const { return tr(STR_APPS); }

void AppsLauncherActivity::onEnter() {
  // Populate row storage before UiListActivity::onEnter() triggers requestUpdate(),
  // so the render task never reads rowItems_ while this task mutates it.
  appCount_ = 0;

  size_t count = 0;
  const AppDescriptor* registered = getRegisteredApps(count);
  if (registered && count > 0) {
    for (size_t i = 0; i < count; ++i) {
      if (!isAppLaunchable(registered[i])) continue;
      if (appCount_ >= MAX_APPS) {
        LOG_ERR("APPS", "App registry exceeds MAX_APPS (%zu); truncating", MAX_APPS);
        break;
      }
      const auto index = static_cast<int16_t>(appCount_);
      apps_[appCount_] = &registered[i];
      fui::ListItem item{};
      item.label = registered[i].title;
      item.subtitle = registered[i].subtitle;
      item.icon = fui::bitmapFromIcon(icon_blocks_32);
      item.actionValue = index;
      rowItems_[appCount_] = item;
      ++appCount_;
    }
  }

  UiListActivity::onEnter();
}

void AppsLauncherActivity::buildScreen(UiScreen& screen) {
  screen.setContentMarginFromScreen(safeAreaContentMargin(renderer));

  if (appCount_ == 0) {
    const auto& theme = screen.theme();
    const auto body = screen.body();
    auto textStyle = theme.bodyText;
    textStyle.align = fui::TextAlign::Center;
    const int16_t lineH = screen.target().lineHeight(textStyle.font);
    const int16_t y = static_cast<int16_t>(body.y + std::max(0, (body.height - lineH) / 2));
    screen.target().text(fui::Rect{body.x, y, body.width, lineH}, tr(STR_NO_APPS_AVAILABLE), textStyle);
    return;
  }

  fui::ListProps props = makeListProps();
  props.items = rowItems_.data();
  props.count = static_cast<uint16_t>(appCount_);
  props.action = ACTION_ROW;
  props.labelText = screen.theme().bodyText;
  props.labelText.maxLines = 1;
  props.subtitleText = screen.theme().smallText;
  props.subtitleText.maxLines = 1;
  syncListViewport(screen, props);
  screen.list(props);
}

void AppsLauncherActivity::activateIndex(const int index) {
  if (index < 0 || index >= static_cast<int>(appCount_)) return;
  const AppDescriptor* desc = apps_[index];
  app.clearTapFlash();
  auto activity = desc->create(renderer, mappedInput);
  if (!activity) {
    LOG_ERR("APPS", "Failed to create app: %s", desc->id);
    return;
  }
  activityManager.replaceActivity(std::move(activity));
}

void AppsLauncherActivity::onBackButton() { activityManager.goHome(HomeMenuItem::APPS); }

#endif  // defined(CROSSPOINT_APPS) && CROSSPOINT_APPS
