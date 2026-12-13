#include "eadkpp.h"
#include <stdint.h>

extern "C" {
  extern const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Caelestia";
  extern const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;
}

// Fast zero-heap PRNG (replaces rand() so newlib heap isn't pulled in)
static uint32_t rngState = 0x12345678u;
static uint32_t nextRand() {
  rngState ^= rngState << 13;
  rngState ^= rngState >> 17;
  rngState ^= rngState << 5;
  return rngState;
}

// Zero-heap string builder helpers (replaces snprintf)
static void appendStr(char* dst, int& pos, int maxLen, const char* src) {
  while (*src && pos < maxLen - 1) {
    dst[pos++] = *src++;
  }
  dst[pos] = '\0';
}

static void appendUint(char* dst, int& pos, int maxLen, uint32_t val, int minDigits = 1) {
  char tmp[12];
  int len = 0;
  do {
    tmp[len++] = char('0' + (val % 10));
    val /= 10;
  } while (val > 0 || len < minDigits);
  while (len > 0 && pos < maxLen - 1) {
    dst[pos++] = tmp[--len];
  }
  dst[pos] = '\0';
}

struct Theme {
  const char* name;
  EADK::Color base;      // Deep background
  EADK::Color surface;   // Sidebar & card surface
  EADK::Color surfaceHi; // Elevated pill / active card
  EADK::Color accent;    // Primary Material/Caelestia accent
  EADK::Color accent2;   // Secondary accent
  EADK::Color text;      // Primary foreground text
  EADK::Color subtext;   // Muted text
};

// Authentic Caelestia / Quickshell Color Schemes (RGB565)
const Theme THEMES[4] = {
  // 0: Catppuccin Mocha (Default Caelestia vibe)
  {"Catppuccin", 0x18E5, 0x2127, 0x31A9, 0xC5DF, 0x96BF, 0xCDD6, 0x8C74},
  // 1: Material Dynamic (Lavender / Rose)
  {"Dynamic",    0x10A3, 0x1905, 0x2988, 0xE5DF, 0x8F7F, 0xF7BE, 0x9CD3},
  // 2: Nord Frost
  {"Nord",       0x29A8, 0x320A, 0x428C, 0x8E1F, 0xA699, 0xECEF, 0x8C92},
  // 3: Gruvbox Dark
  {"Gruvbox",    0x18E3, 0x2965, 0x3A07, 0xF5C5, 0xB5E4, 0xEF59, 0xA4F0}
};

// Helper for rounded-corner look on 320x240 LCD
void drawPill(int x, int y, int w, int h, EADK::Color col) {
  EADK::Display::pushRectUniform(EADK::Rect(x + 2, y, w - 4, h), col);
  EADK::Display::pushRectUniform(EADK::Rect(x, y + 2, w, h - 4), col);
  EADK::Display::pushRectUniform(EADK::Rect(x + 1, y + 1, w - 2, h - 2), col);
}

void drawLeftSidebar(const Theme& t, int workspace, uint32_t uptimeSec) {
  // Floating vertical left bar (Caelestia signature)
  drawPill(6, 6, 34, 228, t.surface);

  // Top Arch/Caelestia Logo Badge
  drawPill(11, 12, 24, 22, t.accent);
  EADK::Display::drawString("C", EADK::Point(19, 15), false, t.base, t.accent);

  // Hyprland Workspaces (1 - 5)
  for (int i = 0; i < 5; i++) {
    int wy = 44 + (i * 22);
    bool active = (workspace == i);
    if (active) {
      drawPill(12, wy, 22, 18, t.accent);
      char num[2] = {char('1' + i), '\0'};
      EADK::Display::drawString(num, EADK::Point(19, wy + 1), false, t.base, t.accent);
    } else {
      drawPill(18, wy + 5, 10, 8, t.surfaceHi);
    }
  }

  // Bottom Status Pills (Wi-Fi / Battery / Power)
  drawPill(12, 166, 22, 16, t.surfaceHi);
  EADK::Display::drawString("W", EADK::Point(19, 167), false, t.accent2, t.surfaceHi);

  // Live Uptime Minutes
  char minBuf[8];
  int p = 0;
  appendUint(minBuf, p, sizeof(minBuf), (uptimeSec / 60) % 100, 2);
  drawPill(12, 188, 22, 18, t.surfaceHi);
  EADK::Display::drawString(minBuf, EADK::Point(15, 190), false, t.text, t.surfaceHi);

  // Power Icon (Press HOME to exit)
  drawPill(12, 211, 22, 17, 0xE38E);
  EADK::Display::drawString("X", EADK::Point(19, 212), false, t.base, 0xE38E);
}

void drawWallpaperCanvas(const Theme& t, int workspace) {
  // Subtle geometric wallpaper waves in the main desktop area
  int shift = workspace * 18;
  drawPill(54, 28, 252, 198, t.surface);
  drawPill(64 + (shift % 40), 140, 180, 74, t.surfaceHi);
  drawPill(120 - (shift % 30), 165, 175, 50, t.base);

  // Center Desktop Clock (Hyprlock / Caelestia style)
  EADK::Display::drawString("caelestia // nwa", EADK::Point(116, 178), false, t.accent, t.base);
  EADK::Display::drawString("[OK] Dash  [<>] Tab  [EXE] Act", EADK::Point(74, 200), false, t.subtext, t.base);
}

void drawMorphingDash(const Theme& t, int dashHeight, int dashTab, int themeIdx,
                      uint32_t uptimeSec, bool mediaPlaying, uint8_t* bars) {
  // Top-center morphing notch/drawer
  int dashX = 52;
  int dashW = 256;
  drawPill(dashX, 0, dashW, dashHeight, t.surfaceHi);
  // Accent bottom rim
  EADK::Display::pushRectUniform(EADK::Rect(dashX + 12, dashHeight - 2, dashW - 24, 2), t.accent);

  // Collapsed Pill View
  if (dashHeight <= 26) {
    char topStr[32];
    int p = 0;
    appendStr(topStr, p, sizeof(topStr), "DASH | ");
    appendStr(topStr, p, sizeof(topStr), t.name);
    appendStr(topStr, p, sizeof(topStr), " | ");
    appendUint(topStr, p, sizeof(topStr), (uptimeSec / 60) % 60, 2);
    appendStr(topStr, p, sizeof(topStr), ":");
    appendUint(topStr, p, sizeof(topStr), uptimeSec % 60, 2);
    EADK::Display::drawString(topStr, EADK::Point(68, 5), false, t.text, t.surfaceHi);
    return;
  }

  // Expanded Dash Tabs Header
  const char* tabs[4] = {"DASH", "MEDIA", "PERF", "SCHEME"};
  for (int i = 0; i < 4; i++) {
    int tx = 60 + (i * 61);
    bool sel = (dashTab == i);
    EADK::Color bg = sel ? t.accent : t.surface;
    EADK::Color fg = sel ? t.base : t.subtext;
    drawPill(tx, 8, 56, 20, bg);
    EADK::Display::drawString(tabs[i], EADK::Point(tx + 7, 11), false, fg, bg);
  }

  if (dashHeight < 115) return; // Wait until drawer finishes opening before drawing body

  // Tab 0: Dashboard Overview
  if (dashTab == 0) {
    char upBuf[32];
    int p = 0;
    appendStr(upBuf, p, sizeof(upBuf), "Uptime: ");
    appendUint(upBuf, p, sizeof(upBuf), uptimeSec / 60);
    appendStr(upBuf, p, sizeof(upBuf), "m ");
    appendUint(upBuf, p, sizeof(upBuf), uptimeSec % 60);
    appendStr(upBuf, p, sizeof(upBuf), "s");

    EADK::Display::drawString("User: madeline@numworks", EADK::Point(66, 40), false, t.text, t.surfaceHi);
    EADK::Display::drawString("WM:   Hyprland (320x240)", EADK::Point(66, 60), false, t.accent2, t.surfaceHi);
    EADK::Display::drawString(upBuf, EADK::Point(66, 80), false, t.accent, t.surfaceHi);
    EADK::Display::drawString("Shell: Quickshell-NWA", EADK::Point(66, 100), false, t.subtext, t.surfaceHi);
  }
  // Tab 1: Cava Media Visualizer
  else if (dashTab == 1) {
    EADK::Display::drawString(mediaPlaying ? "Now Playing: Resurrections" : "Paused: Lena Raine",
                              EADK::Point(66, 38), false, t.text, t.surfaceHi);
    // Visualizer Bars
    for (int b = 0; b < 16; b++) {
      int bh = bars[b];
      int bx = 68 + (b * 14);
      int by = 112 - bh;
      EADK::Color bCol = (b % 2 == 0) ? t.accent : t.accent2;
      EADK::Display::pushRectUniform(EADK::Rect(bx, by, 10, bh), bCol);
    }
    EADK::Display::drawString("[EXE] Play / Pause", EADK::Point(66, 118), false, t.subtext, t.surfaceHi);
  }
  // Tab 2: Performance Gauges
  else if (dashTab == 2) {
    EADK::Display::drawString("CPU  [STM32F730 @ 216MHz]", EADK::Point(66, 38), false, t.text, t.surfaceHi);
    drawPill(66, 56, 224, 12, t.base);
    drawPill(66, 56, 68 + (uptimeSec % 25), 12, t.accent);

    EADK::Display::drawString("SRAM [Nwagra Enlarged]", EADK::Point(66, 78), false, t.text, t.surfaceHi);
    drawPill(66, 96, 224, 12, t.base);
    drawPill(66, 96, 110, 12, t.accent2);

    EADK::Display::drawString("Temp: 34.2 C   FPS: 30", EADK::Point(66, 116), false, t.subtext, t.surfaceHi);
  }
  // Tab 3: Live >scheme Switcher
  else if (dashTab == 3) {
    EADK::Display::drawString(">scheme palette switcher", EADK::Point(66, 38), false, t.accent, t.surfaceHi);
    char schBuf[32];
    int p = 0;
    appendStr(schBuf, p, sizeof(schBuf), "Active: ");
    appendStr(schBuf, p, sizeof(schBuf), THEMES[themeIdx].name);
    EADK::Display::drawString(schBuf, EADK::Point(66, 64), true, t.text, t.surfaceHi);
    EADK::Display::drawString("Press [EXE] to cycle scheme", EADK::Point(66, 100), false, t.subtext, t.surfaceHi);
  }
}

int main(int argc, char* argv[]) {
  int themeIdx = 0;
  int workspace = 0;
  int dashTab = 0;
  bool dashOpen = true;
  int dashHeight = 138;
  bool mediaPlaying = true;
  uint32_t msElapsed = 0;
  uint8_t bars[16] = {12, 24, 38, 20, 44, 30, 18, 40, 35, 22, 46, 28, 16, 34, 26, 14};

  while (true) {
    EADK::Keyboard::State keys = EADK::Keyboard::scan();

    if (keys.keyDown(EADK::Keyboard::Key::Home)) {
      break;
    }

    // Toggle Top Dash Drawer
    if (keys.keyDown(EADK::Keyboard::Key::OK)) {
      dashOpen = !dashOpen;
      EADK::Timing::msleep(140);
    }

    // Switch Workspaces (Up / Down)
    if (keys.keyDown(EADK::Keyboard::Key::Down)) {
      workspace = (workspace + 1) % 5;
      EADK::Timing::msleep(120);
    }
    if (keys.keyDown(EADK::Keyboard::Key::Up)) {
      workspace = (workspace + 4) % 5;
      EADK::Timing::msleep(120);
    }

    // Switch Dash Tabs (Left / Right)
    if (keys.keyDown(EADK::Keyboard::Key::Right)) {
      dashTab = (dashTab + 1) % 4;
      dashOpen = true;
      EADK::Timing::msleep(120);
    }
    if (keys.keyDown(EADK::Keyboard::Key::Left)) {
      dashTab = (dashTab + 3) % 4;
      dashOpen = true;
      EADK::Timing::msleep(120);
    }

    // Context Action (EXE)
    if (keys.keyDown(EADK::Keyboard::Key::EXE)) {
      if (dashTab == 1) {
        mediaPlaying = !mediaPlaying;
      } else if (dashTab == 3) {
        themeIdx = (themeIdx + 1) % 4;
      }
      EADK::Timing::msleep(140);
    }

    // Smooth Drawer Morph Animation
    int targetH = dashOpen ? 138 : 24;
    if (dashHeight < targetH) {
      dashHeight += 18;
      if (dashHeight > targetH) dashHeight = targetH;
    } else if (dashHeight > targetH) {
      dashHeight -= 18;
      if (dashHeight < targetH) dashHeight = targetH;
    }

    // Animate Cava Visualizer Bars
    for (int b = 0; b < 16; b++) {
      if (mediaPlaying) {
      int delta = (int)(nextRand() % 17) - 8;
      int nextH = (int)bars[b] + delta;
      if (nextH < 6) nextH = 6;
      if (nextH > 48) nextH = 48;
      bars[b] = (uint8_t)nextH;
    }
    else if (bars[b] > 6) {
    bars[b] -= 2;
  }
}
// Render Frame
const Theme& t = THEMES[themeIdx];
EADK::Display::pushRectUniform(EADK::Rect(0, 0, 320, 240), t.base);
drawLeftSidebar(t, workspace, msElapsed / 1000);
drawWallpaperCanvas(t, workspace);
drawMorphingDash(t, dashHeight, dashTab, themeIdx, msElapsed / 1000, mediaPlaying, bars);
EADK::Timing::msleep(33);
msElapsed += 33;
}
return 0;
}
