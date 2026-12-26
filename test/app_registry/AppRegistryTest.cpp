#include <gtest/gtest.h>

#include <memory>

#include "AppRegistry.h"

class Activity {};

namespace {

std::unique_ptr<::Activity> dummyCreate(GfxRenderer&, MappedInputManager&) { return nullptr; }
bool alwaysTrue() { return true; }
bool alwaysFalse() { return false; }

}  // namespace

TEST(AppRegistryTest, RejectsMissingRequiredFields) {
  AppDescriptor missingId{nullptr, "Title", nullptr, nullptr, &dummyCreate};
  AppDescriptor missingTitle{"id", nullptr, nullptr, nullptr, &dummyCreate};
  AppDescriptor missingCreate{"id", "Title", nullptr, nullptr, nullptr};

  EXPECT_FALSE(isAppLaunchable(missingId));
  EXPECT_FALSE(isAppLaunchable(missingTitle));
  EXPECT_FALSE(isAppLaunchable(missingCreate));
}

TEST(AppRegistryTest, RespectsAvailabilityGate) {
  AppDescriptor defaultAvailable{"a", "A", "sub", nullptr, &dummyCreate};
  AppDescriptor enabled{"b", "B", nullptr, &alwaysTrue, &dummyCreate};
  AppDescriptor disabled{"c", "C", nullptr, &alwaysFalse, &dummyCreate};

  EXPECT_TRUE(isAppLaunchable(defaultAvailable));
  EXPECT_TRUE(isAppLaunchable(enabled));
  EXPECT_FALSE(isAppLaunchable(disabled));
}
