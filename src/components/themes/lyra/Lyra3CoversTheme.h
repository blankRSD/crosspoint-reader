

#pragma once

#include "components/themes/lyra/LyraTheme.h"

class GfxRenderer;

namespace Lyra3CoversMetrics {
constexpr ThemeMetrics values = [] {
  ThemeMetrics v = LyraMetrics::values;
  v.homeCoverTileHeight = 300;
  v.homeRecentBooksCount = 3;
#if defined(CROSSPOINT_APPS) && CROSSPOINT_APPS
  // Tightened so 6 Home rows clear bottom button hints on X3 (792px) and X4 (800px).
  v.menuRowHeight = 56;
  v.menuSpacing = 6;
#endif
  return v;
}();
}  // namespace Lyra3CoversMetrics

class Lyra3CoversTheme : public LyraTheme {
 public:
  void drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                           const int selectorIndex, bool& coverRendered, bool& coverBufferStored, bool& bufferRestored,
                           std::function<bool()> storeCoverBuffer, int) const override;
  int homeCoverThumbHeight(const GfxRenderer& renderer) const override;
};
