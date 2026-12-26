#include <gtest/gtest.h>

#include <string>

#include "SevenSegment.h"

TEST(SevenSegmentTest, DigitMasksMatchClassicLayout) {
  EXPECT_EQ(sevenseg::digitMask('0'), sevenseg::SEG_ALL & ~sevenseg::SEG_G);
  EXPECT_EQ(sevenseg::digitMask('1'), sevenseg::SEG_B | sevenseg::SEG_C);
  EXPECT_EQ(sevenseg::digitMask('8'), sevenseg::SEG_ALL);
  EXPECT_EQ(sevenseg::digitMask(':'), 0);
  EXPECT_EQ(sevenseg::digitMask('x'), 0);
}

TEST(SevenSegmentTest, LayoutFitsPortraitAndLandscapeBounds) {
  const auto portrait = sevenseg::computeLayout("12:59", 480 * 88 / 100, 800 * 42 / 100, 48);
  EXPECT_GT(portrait.digitH, 0);
  EXPECT_LE(portrait.totalW + 48, 480 * 88 / 100);
  EXPECT_LE(portrait.totalH, 800 * 42 / 100);
  EXPECT_EQ(portrait.thickness % 2, 1);

  const auto landscape = sevenseg::computeLayout("23:59", 800 * 88 / 100, 480 * 42 / 100, 0);
  EXPECT_GT(landscape.digitH, 0);
  EXPECT_LE(landscape.totalW, 800 * 88 / 100);
  EXPECT_LE(landscape.totalH, 480 * 42 / 100);
  EXPECT_EQ(landscape.thickness % 2, 1);
}

TEST(SevenSegmentTest, ActiveAndGhostPixelsStayInsideBox) {
  const auto layout = sevenseg::computeLayout("18:40", 420, 200, 0);
  int activeCount = 0;
  int ghostCount = 0;
  const int ox = 10;
  const int oy = 20;

  sevenseg::drawText(
      "18:40", ox, oy, layout, true,
      [&](int x, int y, int w, int h) {
        EXPECT_GE(x, ox);
        EXPECT_GE(y, oy);
        EXPECT_LE(x + w, ox + layout.totalW);
        EXPECT_LE(y + h, oy + layout.totalH);
        activeCount += w * h;
      },
      [&](int x, int y) {
        EXPECT_GE(x, ox);
        EXPECT_GE(y, oy);
        EXPECT_LT(x, ox + layout.totalW);
        EXPECT_LT(y, oy + layout.totalH);
        ++ghostCount;
      });

  EXPECT_GT(activeCount, 0);
  EXPECT_GT(ghostCount, 0);
}
