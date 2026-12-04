#pragma once

#include <Arduino.h>

constexpr uint16_t BELL_ICON_W = 36;
constexpr uint16_t BELL_ICON_H = 36;
constexpr uint16_t BELL_ICON_X = 320 - BELL_ICON_W - 8;  // 276 (top-right)
constexpr uint16_t BELL_ICON_Y = 8;

constexpr uint16_t BELL_TRANSPARENT = 0x0001;
constexpr uint16_t BELL_TRANSPARENT_BE = 0x0100;
constexpr uint16_t BELL_COLOR_WHITE = 0xFFFF;
constexpr uint16_t BELL_COLOR_RED = 0xE0C3;
constexpr uint16_t BELL_COLOR_YELLOW = 0xFFE0;
constexpr uint16_t BELL_COLOR_AMBER = 0xFBE0;

// 36x36 circular red notification badge with golden yellow bell & white border
inline const char* const BELL_ICON_MAP[BELL_ICON_H] = {
    ".............WWWWWWWWWW.............",
    "..........WWWWWWWWWWWWWWWW..........",
    "........WWWWWRRRRRRRRRRWWWWW........",
    "......WWWWRRRRRRRRRRRRRRRRWWWW......",
    ".....WWWRRRRRRRRRRRRRRRRRRRRWWW.....",
    "....WWWRRRRRRRRRRRRRRRRRRRRRRWWW....",
    "...WWWRRRRRRRRRRRYYRRRRRRRRRRRWWW...",
    "..WWWRRRRRRRRRRYYYYYYRRRRRRRRRRWWW..",
    "..WWRRRRRRRRRRYYYYYYYYRRRRRRRRRRWW..",
    ".WWWRRRRRRRRRYYYYYYYYYYRRRRRRRRRWWW.",
    ".WWRRRRRRRRRYYYYYYYYYYYARRRRRRRRRWW.",
    ".WWRRRRRRRRYYYYYYYYYYYYAARRRRRRRRWW.",
    "WWWRRRRRRRRYYYYYYYYYYYYAARRRRRRRRWWW",
    "WWRRRRRRRRYYYYYYYYYYYYYYAARRRRRRRRWW",
    "WWRRRRRRRRYYYYYYYYYYYYYYAARRRRRRRRWW",
    "WWRRRRRRRRYYYYYYYYYYYYYYAARRRRRRRRWW",
    "WWRRRRRRRRYYYYYYYYYYYYYYAARRRRRRRRWW",
    "WWRRRRRRRRYYYYYYYYYYYYYYAARRRRRRRRWW",
    "WWRRRRRRRRYYYYYYYYYYYYYYAARRRRRRRRWW",
    "WWRRRRRRRYYYYYYYYYYYYYYYYAARRRRRRRWW",
    "WWRRRRRRRYYYYYYYYYYYYYYYYAARRRRRRRWW",
    "WWRRRRRRYYYYYYYYYYYYYYYYYYAARRRRRRWW",
    "WWRRRRRYYYYYYYYYYYYYYYYYYYYAARRRRRWW",
    "WWRRRRRYYYYYYYYYYYYYYYYYYYYAARRRRRWW",
    ".WWRRRRYYYYYYYYYYYYYYYYYYYYAARRRRWW.",
    ".WWRRRRAAAAAAAAAAAAAAAAAAAAAARRRRWW.",
    ".WWWRRRRRRRRRRRRRRRRRRRRRRRRRRRRWWW.",
    "..WWRRRRRRRRRRRRRYYAARRRRRRRRRRRWW..",
    "..WWWRRRRRRRRRRRRYYAARRRRRRRRRRWWW..",
    "...WWWRRRRRRRRRRRRAAARRRRRRRRRWWW...",
    "....WWWRRRRRRRRRRRRRRRRRRRRRRWWW....",
    ".....WWWRRRRRRRRRRRRRRRRRRRRWWW.....",
    "......WWWWRRRRRRRRRRRRRRRRWWWW......",
    "........WWWWWRRRRRRRRRRWWWWW........",
    "..........WWWWWWWWWWWWWWWW..........",
    ".............WWWWWWWWWW.............",
};

inline uint16_t bellIconPixels[BELL_ICON_W * BELL_ICON_H];
inline uint16_t bellIconPixelsBE[BELL_ICON_W * BELL_ICON_H];

inline void initBellIcon() {
  for (uint16_t y = 0; y < BELL_ICON_H; ++y) {
    const char* row = BELL_ICON_MAP[y];
    for (uint16_t x = 0; x < BELL_ICON_W; ++x) {
      uint16_t color = BELL_TRANSPARENT;
      switch (row[x]) {
        case 'W':
          color = BELL_COLOR_WHITE;
          break;
        case 'R':
          color = BELL_COLOR_RED;
          break;
        case 'Y':
          color = BELL_COLOR_YELLOW;
          break;
        case 'A':
          color = BELL_COLOR_AMBER;
          break;
        default:
          color = BELL_TRANSPARENT;
          break;
      }
      size_t idx = static_cast<size_t>(y) * BELL_ICON_W + x;
      bellIconPixels[idx] = color;
      bellIconPixelsBE[idx] =
          static_cast<uint16_t>((color << 8) | (color >> 8));
    }
  }
}
