#pragma once

#include <cstddef>
#include <memory>

class Activity;
class GfxRenderer;
class MappedInputManager;

// Static descriptor for a compiled-in standalone app (enabled via CROSSPOINT_APPS).
struct AppDescriptor {
  const char* id;         // Stable identifier, e.g. "todos"
  const char* title;      // Display title in AppsLauncherActivity
  const char* subtitle;   // Optional one-line summary (may be nullptr)
  bool (*isAvailable)();  // Optional capability check (nullptr = always available)
  std::unique_ptr<Activity> (*create)(GfxRenderer&, MappedInputManager&);
};

// Returns a pointer to the static table of compiled-in apps and sets `count`.
// When empty, returns nullptr and sets `count` to 0.
const AppDescriptor* getRegisteredApps(size_t& count);

// True when `descriptor` can be shown and launched on the current device.
inline bool isAppLaunchable(const AppDescriptor& descriptor) {
  return descriptor.id && descriptor.title && descriptor.create &&
         (!descriptor.isAvailable || descriptor.isAvailable());
}
