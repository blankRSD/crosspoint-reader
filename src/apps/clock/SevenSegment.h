#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

// Procedural beveled hexagonal 7-segment clock renderer (zero font/heap overhead).
// Segments are laid out with parallel 45-degree bevels separated by a uniform gap:
//   bit 0 = A (top), 1 = B (upper-right), 2 = C (lower-right),
//   bit 3 = D (bottom), 4 = E (lower-left), 5 = F (upper-left), 6 = G (middle).
namespace sevenseg {

inline constexpr uint8_t SEG_A = 1u << 0;
inline constexpr uint8_t SEG_B = 1u << 1;
inline constexpr uint8_t SEG_C = 1u << 2;
inline constexpr uint8_t SEG_D = 1u << 3;
inline constexpr uint8_t SEG_E = 1u << 4;
inline constexpr uint8_t SEG_F = 1u << 5;
inline constexpr uint8_t SEG_G = 1u << 6;
inline constexpr uint8_t SEG_ALL = 0x7Fu;

inline constexpr uint8_t DIGIT_MASKS[10] = {
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F,          // 0
    SEG_B | SEG_C,                                          // 1
    SEG_A | SEG_B | SEG_D | SEG_E | SEG_G,                  // 2
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_G,                  // 3
    SEG_B | SEG_C | SEG_F | SEG_G,                          // 4
    SEG_A | SEG_C | SEG_D | SEG_F | SEG_G,                  // 5
    SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,          // 6
    SEG_A | SEG_B | SEG_C,                                  // 7
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,  // 8
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G,          // 9
};

inline uint8_t digitMask(const char ch) {
  if (ch < '0' || ch > '9') return 0;
  return DIGIT_MASKS[ch - '0'];
}

// Sparse staggered 1-in-8 lattice (12.5% ink) for inactive ghost segments on 1bpp e-ink.
inline bool isGhostPixel(const int x, const int y) {
  return (x & 1) == 0 && (y & 1) == 0 && (((x + y) >> 1) & 1) == 0;
}

struct Layout {
  int digitW = 0;
  int digitH = 0;
  int halfT = 0;      // thickness = 2 * halfT + 1 (odd for symmetric pointed tips)
  int thickness = 0;
  int gap = 0;
  int digitGap = 0;
  int colonW = 0;
  int totalW = 0;
  int totalH = 0;
};

// Width factor of a string in hundredths of digitH, matching computeLayout() below.
inline int widthUnitsHundredths(const char* text) {
  constexpr int kDigitW = 54;
  constexpr int kColonW = 22;
  constexpr int kGap = 14;
  int units = 0;
  bool first = true;
  for (const char* p = text; *p != '\0'; ++p) {
    if (!first) units += kGap;
    first = false;
    units += (*p == ':') ? kColonW : kDigitW;
  }
  return units;
}

inline Layout computeLayout(const char* text, const int maxWidth, const int maxHeight, const int reserveRightPx = 0) {
  Layout out{};
  if (!text || *text == '\0' || maxWidth <= 0 || maxHeight <= 0) return out;

  const int availW = std::max(1, maxWidth - std::max(0, reserveRightPx));
  const int units = widthUnitsHundredths(text);
  if (units <= 0) return out;

  const int hFromW = (availW * 100) / units;
  const int digitH = std::max(24, std::min(maxHeight, hFromW));

  int digitW = std::max(14, (digitH * 54) / 100);
  int halfT = std::max(2, (digitW * 9) / 100);
  int thickness = 2 * halfT + 1;
  int gap = std::max(1, thickness / 7);

  // Ensure vertical segments keep positive span inside each half.
  const int midY = (digitH - 1) / 2;
  while (halfT > 1 && (midY - halfT - 2 * gap + 1) < (2 * halfT + 1)) {
    --halfT;
    thickness = 2 * halfT + 1;
    gap = std::max(1, thickness / 7);
  }

  out.digitW = digitW;
  out.digitH = digitH;
  out.halfT = halfT;
  out.thickness = thickness;
  out.gap = gap;
  out.digitGap = std::max(3, (digitH * 14) / 100);
  out.colonW = std::max(thickness, (digitH * 22) / 100);

  int totalW = 0;
  bool first = true;
  for (const char* p = text; *p != '\0'; ++p) {
    if (!first) totalW += out.digitGap;
    first = false;
    totalW += (*p == ':') ? out.colonW : out.digitW;
  }
  out.totalW = totalW;
  out.totalH = digitH;
  return out;
}

template <typename FillRectFn, typename PlotPixelFn>
void drawHorizontalHex(const int xLeftTip, const int centerY, const int length, const int halfT, const bool ghost,
                       FillRectFn&& fillRect, PlotPixelFn&& plotPixel) {
  if (length < 2 * halfT + 1) return;
  const int xRightTip = xLeftTip + length - 1;
  for (int dy = -halfT; dy <= halfT; ++dy) {
    const int inset = std::abs(dy);
    const int py = centerY + dy;
    const int x0 = xLeftTip + inset;
    const int x1 = xRightTip - inset;
    if (x1 < x0) continue;
    if (!ghost) {
      fillRect(x0, py, x1 - x0 + 1, 1);
    } else {
      for (int px = x0; px <= x1; ++px) {
        if (isGhostPixel(px, py)) plotPixel(px, py);
      }
    }
  }
}

template <typename FillRectFn, typename PlotPixelFn>
void drawVerticalHex(const int centerX, const int yTopTip, const int length, const int halfT, const bool ghost,
                     FillRectFn&& fillRect, PlotPixelFn&& plotPixel) {
  if (length < 2 * halfT + 1) return;
  const int yBottomTip = yTopTip + length - 1;
  for (int dx = -halfT; dx <= halfT; ++dx) {
    const int inset = std::abs(dx);
    const int px = centerX + dx;
    const int y0 = yTopTip + inset;
    const int y1 = yBottomTip - inset;
    if (y1 < y0) continue;
    if (!ghost) {
      fillRect(px, y0, 1, y1 - y0 + 1);
    } else {
      for (int py = y0; py <= y1; ++py) {
        if (isGhostPixel(px, py)) plotPixel(px, py);
      }
    }
  }
}

template <typename FillRectFn, typename PlotPixelFn>
void drawDigit(const int x, const int y, const uint8_t mask, const Layout& l, const bool drawGhost,
               FillRectFn&& fillRect, PlotPixelFn&& plotPixel) {
  const int h = l.halfT;
  const int g = l.gap;
  const int midY = (l.digitH - 1) / 2;

  const int hLeft = x + h + g;
  const int hLen = l.digitW - 2 * (h + g);
  const int vUpperTop = y + h + g;
  const int vUpperLen = midY - h - 2 * g + 1;
  const int vLowerTop = y + midY + g;
  const int vLowerLen = (l.digitH - 1 - midY) - h - 2 * g + 1;

  const int leftCx = x + h;
  const int rightCx = x + l.digitW - 1 - h;

  const auto drawH = [&](const uint8_t bit, const int cy) {
    const bool active = (mask & bit) != 0;
    if (!active && !drawGhost) return;
    drawHorizontalHex(hLeft, cy, hLen, h, !active, fillRect, plotPixel);
  };
  const auto drawV = [&](const uint8_t bit, const int cx, const int top, const int len) {
    const bool active = (mask & bit) != 0;
    if (!active && !drawGhost) return;
    drawVerticalHex(cx, top, len, h, !active, fillRect, plotPixel);
  };

  drawH(SEG_A, y + h);
  drawH(SEG_G, y + midY);
  drawH(SEG_D, y + l.digitH - 1 - h);
  drawV(SEG_F, leftCx, vUpperTop, vUpperLen);
  drawV(SEG_B, rightCx, vUpperTop, vUpperLen);
  drawV(SEG_E, leftCx, vLowerTop, vLowerLen);
  drawV(SEG_C, rightCx, vLowerTop, vLowerLen);
}

template <typename FillRectFn, typename PlotPixelFn>
void drawColon(const int x, const int y, const Layout& l, FillRectFn&& fillRect, PlotPixelFn&& plotPixel) {
  const int cx = x + l.colonW / 2;
  const int dotLen = l.thickness;
  const int dotTop1 = y + (l.digitH * 33) / 100 - dotLen / 2;
  const int dotTop2 = y + (l.digitH * 67) / 100 - dotLen / 2;
  drawVerticalHex(cx, dotTop1, dotLen, l.halfT, false, fillRect, plotPixel);
  drawVerticalHex(cx, dotTop2, dotLen, l.halfT, false, fillRect, plotPixel);
}

template <typename FillRectFn, typename PlotPixelFn>
void drawText(const char* text, const int x, const int y, const Layout& l, const bool drawGhost, FillRectFn&& fillRect,
              PlotPixelFn&& plotPixel) {
  if (!text) return;
  int cursorX = x;
  for (const char* p = text; *p != '\0'; ++p) {
    if (*p == ':') {
      drawColon(cursorX, y, l, fillRect, plotPixel);
      cursorX += l.colonW + l.digitGap;
    } else if (*p >= '0' && *p <= '9') {
      drawDigit(cursorX, y, digitMask(*p), l, drawGhost, fillRect, plotPixel);
      cursorX += l.digitW + l.digitGap;
    }
  }
}

}  // namespace sevenseg
