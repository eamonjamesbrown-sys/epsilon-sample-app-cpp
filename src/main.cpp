#include "eadkpp.h"
#include <stdint.h>

extern "C" {
  extern const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Caelestia";
  extern const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;
}

// Fast zero-heap PRNG
static uint32_t rngState = 0x12345678u;
static uint32_t nextRand() {
  rngState ^= rngState << 13;
  rngState ^= rngState >> 17;
  rngState ^= rngState << 5;
  return rngState;
}

static void appendStr(char* dst, int& pos, int maxLen, const char* src) {
  while (*src && pos < maxLen - 1) dst[pos++] = *src++;
  dst[pos] = '\0';
}

static void appendUint(char* dst, int& pos, int maxLen, uint32_t val, int minDigits = 1) {
  char tmp[12];
  int len = 0;
  do {
    tmp[len++] = char('0' + (val % 10));
    val /= 10;
  } while (val > 0 || len < minDigits);
  while (len > 0 && pos < maxLen - 1) dst[pos++] = tmp[--len];
  dst[pos] = '\0';
}

struct Theme {
  const char* name;
  EADK::Color crust;      // Outer shell background (darkest)
  EADK::Color base;       // Inner desktop wallpaper base
  EADK::Color surface0;   // Floating bar & card background
  EADK::Color surface1;   // Elevated pills & borders
  EADK::Color mauve;      // Primary Caelestia accent
  EADK::Color pink;       // Secondary accent
  EADK::Color blue;       // Tertiary accent
  EADK::Color text;       // High-contrast foreground
  EADK::Color subtext;    // Muted label text
};

// Authentic Caelestia Material / Catppuccin RGB565 Palettes
const Theme THEMES[4] = {
  // 0: Caelestia Mocha (Signature Lavender/Mauve + Deep Crust)
  {"Mocha",     0x0841, 0x18E5, 0x2127, 0x31A9, 0xC5DF, 0xF5D9, 0x8DBB, 0xCDD6, 0x7BCF},
  // 1: Material Sakura (Rose / Peach)
  {"Sakura",    0x1042, 0x18A4, 0x2926, 0x39A9, 0xF5D9, 0xF696, 0xC5DF, 0xF7BE, 0x9CD3},
  // 2: Nord Polar
  {"Nord",      0x18E4, 0x29A8, 0x320A, 0x428C, 0x8E1F, 0xB596, 0x867D, 0xECEF, 0x8471},
  // 3: Gruvbox Material
  {"Gruvbox",   0x1082, 0x18E3, 0x2965, 0x3A07, 0xD433, 0xF5C5, 0x85F3, 0xEF59, 0x9490}
};

// Smooth rounded rectangle (r=4)
void fillRoundRect(int x, int y, int w, int h, EADK::Color c) {
  if (w <= 0 || h <= 0) return;
  if (w < 8 || h < 8) {
    EADK::Display::pushRectUniform(EADK::Rect(x, y, w, h), c);
    return;
  }
  EADK::Display::pushRectUniform(EADK::Rect(x + 4, y, w - 8, h), c);
  EADK::Display::pushRectUniform(EADK::Rect(x, y + 4, w, h - 8), c);
  EADK::Display::pushRectUniform(EADK::Rect(x + 2, y + 1, w - 4, h - 2), c);
  EADK::Display::pushRectUniform(EADK::Rect(x + 1, y + 2, w - 2, h - 4), c);
}

// 1px rounded outline card
void drawCard(int x, int y, int w, int h, EADK::Color fill, EADK::Color border) {
  fillRoundRect(x, y, w, h, border);
  fillRoundRect(x + 1, y + 1, w - 2, h - 2, fill);
}

// Caelestia Left Vertical Dock / Bar (x: 6..38, y: 6..234)
void drawCaelestiaBar(const Theme& t, int workspace, uint32_t sec) {
  drawCard(6, 6, 32, 228, t.surface0, t.surface1);

  // Top Caelestia Crescent Emblem
  fillRoundRect(11, 12, 22, 22, t.mauve);
  fillRoundRect(15, 15, 14, 16, t.crust);
  fillRoundRect(18, 17, 11, 12, t.mauve);

  // Hyprland Workspaces (Vertical Pill Stack)
  int wy = 44;
  for (int i = 0; i < 5; i++) {
    if (i == workspace) {
      // Active workspace expands into tall glowing pill
      fillRoundRect(14, wy, 16, 24, t.mauve);
      char num[2] = {char('1' + i), '\0'};
      EADK::Display::drawString(num, EADK::Point(19, wy + 5), true, t.crust, t.mauve);
      wy += 28;
    } else {
      // Inactive workspaces are clean centered dots
      fillRoundRect(18, wy, 8, 8, t.surface1);
      wy += 13;
    }
  }

  // Bottom System Tray (Network dot, Battery bar, Clock)
  fillRoundRect(12, 162, 20, 18, t.surface1);
  fillRoundRect(19, 168, 6, 6, t.blue); // Online indicator

  // Vertical Clock Pill (HH over MM)
  fillRoundRect(11, 185, 22, 28, t.surface1);
  char hh[4], mm[4];
  int p1 = 0, p2 = 0;
  appendUint(hh, p1, sizeof(hh), (12 + (sec / 3600)) % 24, 2);
  appendUint(mm, p2, sizeof(mm), (sec / 60) % 60, 2);
  EADK::Display::drawString(hh, EADK::Point(15, 187), true, t.text, t.surface1);
  EADK::Display::drawString(mm, EADK::Point(15, 199), true, t.mauve, t.surface1);

  // Power / Exit Badge
  fillRoundRect(12, 217, 20, 12, t.pink);
}

// Desktop Wallpaper + App Dock (x: 44..314, y: 6..234)
void drawDesktop(const Theme& t, int workspace, int appSel) {
  // Framed desktop screen with rounded corners
  drawCard(44, 6, 270, 228, t.base, t.surface1);

  // Minimalist Caelestia Geometric Wallpaper Art (shifts subtly per workspace)
  int ox = (workspace - 2) * 10;
  fillRoundRect(68 + ox, 92, 120, 86, t.surface0);
  fillRoundRect(145 - ox, 112, 130, 74, t.surface1);
  // Accent glow ring
  fillRoundRect(156, 76, 46, 46, t.mauve);
  fillRoundRect(162, 82, 34, 34, t.base);

  // Bottom Floating App Launcher Dock (4 Calculator Applets)
  drawCard(64, 192, 230, 34, t.surface0, t.surface1);
  const char* apps[4] = {"CALC", "PLOT", "TERM", "NOTE"};
  EADK::Color appCols[4] = {t.mauve, t.blue, t.pink, t.mauve};

  for (int i = 0; i < 4; i++) {
    int ax = 72 + i * 55;
    bool sel = (appSel == i);
    EADK::Color bg = sel ? appCols[i] : t.surface1;
    EADK::Color fg = sel ? t.crust : t.text;
    fillRoundRect(ax, 198, 48, 22, bg);
    EADK::Display::drawString(apps[i], EADK::Point(ax + 10, 202), true, fg, bg);
  }
}

// Top-Center Morphing Caelestia Island / Notch (with inverted corner ears)
void drawTopNotch(const Theme& t, int notchH, int tab, int themeIdx,
                  uint32_t sec, bool playing, uint8_t* bars, bool onlyBars) {
  int nx = 66;
  int nw = 226;

  // Fast partial update when only animating equalizer bars
  if (onlyBars) {
    EADK::Display::pushRectUniform(EADK::Rect(80, 62, 196, 44), t.surface0);
    for (int b = 0; b < 16; b++) {
      int bh = bars[b];
      int bx = 82 + b * 12;
      int by = 104 - bh;
      EADK::Color col = (b % 2 == 0) ? t.mauve : t.pink;
      EADK::Display::pushRectUniform(EADK::Rect(bx, by, 8, bh), col);
    }
    return;
  }

  // Notch Body connected seamlessly to top frame (y: 6)
  EADK::Display::pushRectUniform(EADK::Rect(nx, 6, nw, notchH - 6), t.surface0);
  fillRoundRect(nx, 6, nw, notchH, t.surface0);
  // Left & Right borders + bottom accent border
  EADK::Display::pushRectUniform(EADK::Rect(nx, 6, 1, notchH - 4), t.surface1);
  EADK::Display::pushRectUniform(EADK::Rect(nx + nw - 1, 6, 1, notchH - 4), t.surface1);
  EADK::Display::pushRectUniform(EADK::Rect(nx + 4, 6 + notchH - 1, nw - 8, 2), t.mauve);

  // Inverted corner "ears" connecting notch to top desktop border
  EADK::Display::pushRectUniform(EADK::Rect(nx - 4, 7, 4, 4), t.surface0);
  EADK::Display::pushRectUniform(EADK::Rect(nx + nw, 7, 4, 4), t.surface0);

  // COLLAPSED STATE: Sleek Dynamic Island Pill
  if (notchH <= 28) {
    char pill[32];
    int p = 0;
    appendStr(pill, p, sizeof(pill), "caelestia  |  ");
    appendStr(pill, p, sizeof(pill), t.name);
    appendStr(pill, p, sizeof(pill), "  |  [OK]");
    EADK::Display::drawString(pill, EADK::Point(86, 11), true, t.text, t.surface0);
    return;
  }

  // EXPANDED STATE: 4 Clean Pill Tabs
  const char* tabs[4] = {"DASH", "CAVA", "SYS", "THEME"};
  for (int i = 0; i < 4; i++) {
    int tx = 75 + i * 53;
    bool active = (tab == i);
    EADK::Color bg = active ? t.mauve : t.surface1;
    EADK::Color fg = active ? t.crust : t.subtext;
    fillRoundRect(tx, 12, 48, 18, bg);
    EADK::Display::drawString(tabs[i], EADK::Point(tx + 8, 14), true, fg, bg);
  }

  if (notchH < 126) return;

  // Tab 0: Caelestia Dashboard
  if (tab == 0) {
    char up[32];
    int p = 0;
    appendStr(up, p, sizeof(up), "Uptime: ");
    appendUint(up, p, sizeof(up), sec / 60);
    appendStr(up, p, sizeof(up), "m ");
    appendUint(up, p, sizeof(up), sec % 60);
    appendStr(up, p, sizeof(up), "s");

    EADK::Display::drawString("madeline @ numworks-n0120", EADK::Point(80, 40), true, t.text, t.surface0);
    EADK::Display::drawString("WM: Hyprland // Quickshell", EADK::Point(80, 58), true, t.blue, t.surface0);
    EADK::Display::drawString(up, EADK::Point(80, 76), true, t.mauve, t.surface0);
    EADK::Display::drawString("[OK] Close   [<>] Tabs", EADK::Point(80, 102), true, t.subtext, t.surface0);
  }
  // Tab 1: Cava Audio Visualizer
  else if (tab == 1) {
    EADK::Display::drawString(playing ? "Playing: Lena Raine - Awake" : "Paused  [EXE] Resume",
                              EADK::Point(80, 38), true, t.text, t.surface0);
    for (int b = 0; b < 16; b++) {
      int bh = bars[b];
      int bx = 82 + b * 12;
      int by = 104 - bh;
      EADK::Color col = (b % 2 == 0) ? t.mauve : t.pink;
      EADK::Display::pushRectUniform(EADK::Rect(bx, by, 8, bh), col);
    }
    EADK::Display::drawString("[EXE] Play/Pause", EADK::Point(80, 110), true, t.subtext, t.surface0);
  }
  // Tab 2: Hardware Telemetry
  else if (tab == 2) {
    EADK::Display::drawString("CPU: STM32F730 216MHz", EADK::Point(80, 38), true, t.text, t.surface0);
    fillRoundRect(80, 54, 196, 10, t.crust);
    fillRoundRect(80, 54, 64 + (sec % 30), 10, t.mauve);

    EADK::Display::drawString("MEM: Epsilon NWA Heap", EADK::Point(80, 74), true, t.text, t.surface0);
    fillRoundRect(80, 90, 196, 10, t.crust);
    fillRoundRect(80, 90, 92, 10, t.blue);

    EADK::Display::drawString("Status: Nominal (0 Flicker)", EADK::Point(80, 108), true, t.subtext, t.surface0);
  }
  // Tab 3: Live >scheme Switcher
  else if (tab == 3) {
    EADK::Display::drawString("caelestia scheme set:", EADK::Point(80, 40), true, t.subtext, t.surface0);
    fillRoundRect(80, 58, 196, 26, t.surface1);
    EADK::Display::drawString(THEMES[themeIdx].name, EADK::Point(92, 64), true, t.mauve, t.surface1);
    EADK::Display::drawString("Press [EXE] to apply theme", EADK::Point(80, 98), true, t.text, t.surface0);
  }
}

int main(int argc, char* argv[]) {
  int themeIdx = 0;
  int workspace = 0;
  int appSel = 0;
  int tab = 0;
  bool notchOpen = true;
  int notchH = 130;
  bool playing = true;
  uint32_t ms = 0;
  uint32_t lastSec = 9999;
  uint8_t bars[16] = {10, 22, 34, 18, 40, 26, 14, 36, 30, 20, 42, 24, 12, 32, 22, 14};
  bool fullRedraw = true;
  while (true) {
  EADK::Keyboard::State keys = EADK::Keyboard::scan();
  if (keys.keyDown(EADK::Keyboard::Key::Home)) break;
  if (keys.keyDown(EADK::Keyboard::Key::OK)) {
  notchOpen = !notchOpen;
  fullRedraw = true;
  EADK::Timing::msleep(150);
  }
  if (keys.keyDown(EADK::Keyboard::Key::Down)) {
  workspace = (workspace + 1) % 5;
  fullRedraw = true;
  EADK::Timing::msleep(130);
  }
  if (keys.keyDown(EADK::Keyboard::Key::Up)) {
  workspace = (workspace + 4) % 5;
  fullRedraw = true;
  EADK::Timing::msleep(130);
  }
  if (keys.keyDown(EADK::Keyboard::Key::Right)) {
  if (notchOpen) {
  tab = (tab + 1) % 4;
  } else {
  appSel = (appSel + 1) % 4;
  }
fullRedraw = true;
EADK::Timing::msleep(130);
}
if (keys.keyDown(EADK::Keyboard::Key::Left)) {
if (notchOpen) {
tab = (tab + 3) % 4;
} else {
appSel = (appSel + 3) % 4;
}
fullRedraw = true;
EADK::Timing::msleep(130);
}
if (keys.keyDown(EADK::Keyboard::Key::EXE)) {
if (notchOpen && tab == 1) {
playing = !playing;
} else if (notchOpen && tab == 3) {
themeIdx = (themeIdx + 1) % 4;
} else if (!notchOpen) {
// Launch selected dock applet by opening its matching dash tab
tab = appSel;
notchOpen = true;
}
fullRedraw = true;
EADK::Timing::msleep(150);
}
// Check if notch is mid-animation
int targetH = notchOpen ? 130 : 24;
if (notchH != targetH) {
if (notchH < targetH) {
notchH += 22;
if (notchH > targetH) notchH = targetH;
} else {
notchH -= 22;
if (notchH < targetH) notchH = targetH;
}
fullRedraw = true;
}
uint32_t curSec = ms / 1000;
const Theme& t = THEMES[themeIdx];
// ONLY redraw the whole screen when state actually changes (Eliminates 100% of flashing!)
if (fullRedraw) {
EADK::Display::pushRectUniform(EADK::Rect(0, 0, 320, 240), t.crust);
drawCaelestiaBar(t, workspace, curSec);
drawDesktop(t, workspace, appSel);
drawTopNotch(t, notchH, tab, themeIdx, curSec, playing, bars, false);
fullRedraw = false;
lastSec = curSec;
} else {
// Partial, flicker-free updates for live clock & Cava visualizer
if (curSec != lastSec) {
drawCaelestiaBar(t, workspace, curSec);
if (notchOpen && tab == 0 && notchH >= 126) {
drawTopNotch(t, notchH, tab, themeIdx, curSec, playing, bars, false);
}
lastSec = curSec;
}
if (notchOpen && tab == 1 && notchH >= 126) {
for (int b = 0; b < 16; b++) {
if (playing) {
int delta = (int)(nextRand() % 15) - 7;
int nh = (int)bars[b] + delta;
if (nh < 4) nh = 4;
if (nh > 42) nh = 42;
bars[b] = (uint8_t)nh;
} else if (bars[b] > 4) {
bars[b] -= 2;
}
}
drawTopNotch(t, notchH, tab, themeIdx, curSec, playing, bars, true);
}
}
EADK::Timing::msleep(40);
ms += 40;
}
return 0;
}
