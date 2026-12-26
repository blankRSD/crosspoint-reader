#if defined(CROSSPOINT_APPS) && CROSSPOINT_APPS

#include "AppRegistry.h"

#include <HalClock.h>
#include <Memory.h>

#include "clock/ClockActivity.h"

namespace {

bool isClockAvailable() { return halClock.isAvailable(); }

std::unique_ptr<Activity> createClockApp(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return makeUniqueNoThrow<ClockActivity>(renderer, mappedInput);
}

const AppDescriptor REGISTERED_APPS[] = {
    {"clock", "Clock", "Full-screen clock", &isClockAvailable, &createClockApp},
};

}  // namespace

const AppDescriptor* getRegisteredApps(size_t& count) {
  count = sizeof(REGISTERED_APPS) / sizeof(REGISTERED_APPS[0]);
  return REGISTERED_APPS;
}

#endif  // defined(CROSSPOINT_APPS) && CROSSPOINT_APPS
