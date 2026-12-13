
#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <stddef.h>
#include "eadkpp.h"

extern "C" inline void* memset(void* dst, int val, size_t len) {
    unsigned char* p = static_cast<unsigned char*>(dst);
    for (size_t i = 0; i < len; ++i) {
        p[i] = static_cast<unsigned char>(val);
    }
    return dst;
}


namespace OS {

// ============================================================================
// Display & Layout Constants
// ============================================================================
constexpr int16_t SCREEN_W = 320;
constexpr int16_t SCREEN_H = 240;

constexpr int16_t TOP_BAR_H = 18;
constexpr int16_t WORKAREA_Y = TOP_BAR_H;
constexpr int16_t WORKAREA_H = SCREEN_H - TOP_BAR_H;

constexpr int16_t TITLE_BAR_H = 14;
constexpr int16_t CORNER_R = 4;

constexpr int16_t HOVER_EDGE_MARGIN = 6;
constexpr int16_t LEFT_DOCK_W = 92;
constexpr int16_t RIGHT_DOCK_W = 78;

constexpr int MAX_WORKSPACES = 4;
constexpr int MAX_WINDOWS = 12;
constexpr int MAX_WINDOWS_PER_WS = 4;

// ============================================================================
// RGB565 Color Utilities
// ============================================================================
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

inline EADK::Color toColor(uint16_t c) {
    return EADK::Color(c);
}

inline uint16_t lerpColor(uint16_t c1, uint16_t c2, uint8_t t) {
    // t in [0..255]
    uint32_t r1 = (c1 >> 11) & 0x1F;
    uint32_t g1 = (c1 >> 5) & 0x3F;
    uint32_t b1 = c1 & 0x1F;

    uint32_t r2 = (c2 >> 11) & 0x1F;
    uint32_t g2 = (c2 >> 5) & 0x3F;
    uint32_t b2 = c2 & 0x1F;

    uint32_t r = r1 + (((int32_t)r2 - (int32_t)r1) * t >> 8);
    uint32_t g = g1 + (((int32_t)g2 - (int32_t)g1) * t >> 8);
    uint32_t b = b1 + (((int32_t)b2 - (int32_t)b1) * t >> 8);

    return static_cast<uint16_t>((r << 11) | (g << 5) | b);
}

// ============================================================================
// Themes & Palettes
// ============================================================================
enum ThemeId : uint8_t {
    THEME_MOCHA = 0,
    THEME_NORD = 1,
    THEME_SAKURA = 2,
    THEME_GRUVBOX = 3,
    THEME_COUNT = 4
};

enum WallpaperId : uint8_t {
    WP_IOS27 = 0,
    WP_FOREST = 1,
    WP_MOUNTAIN = 2,
    WP_SOLID_GRAD = 3,
    WP_COUNT = 4
};

struct ThemePalette {
    const char* name;
    uint16_t bgBase;
    uint16_t bgSurface;
    uint16_t bgOverlay;
    uint16_t textPrimary;
    uint16_t textMuted;
    uint16_t accentPrimary;
    uint16_t accentSecondary;
    uint16_t borderActive;
    uint16_t borderInactive;
    uint16_t danger;
    uint16_t success;
};

constexpr ThemePalette THEMES[THEME_COUNT] = {
    // 0: Catppuccin Mocha
    {
        "Mocha",
        rgb565(30, 30, 46),     // bgBase (#1e1e2e)
        rgb565(49, 50, 68),     // bgSurface (#313244)
        rgb565(69, 71, 90),     // bgOverlay (#45475a)
        rgb565(205, 214, 244),  // textPrimary (#cdd6f4)
        rgb565(147, 153, 178),  // textMuted (#9399b2)
        rgb565(203, 166, 247),  // accentPrimary (#cba6f7 Mauve)
        rgb565(137, 180, 250),  // accentSecondary (#89b4fa Blue)
        rgb565(203, 166, 247),  // borderActive
        rgb565(69, 71, 90),     // borderInactive
        rgb565(243, 139, 168),  // danger (#f38ba8)
        rgb565(166, 227, 161)   // success (#a6e3a1)
    },
    // 1: Nord
    {
        "Nord",
        rgb565(46, 52, 64),     // bgBase (#2e3440)
        rgb565(59, 66, 82),     // bgSurface (#3b4252)
        rgb565(76, 86, 106),    // bgOverlay (#4c566a)
        rgb565(236, 239, 244),  // textPrimary (#eceff4)
        rgb565(163, 174, 194),  // textMuted
        rgb565(136, 192, 208),  // accentPrimary (#88c0d0 Frost)
        rgb565(129, 161, 193),  // accentSecondary (#81a1c1)
        rgb565(136, 192, 208),  // borderActive
        rgb565(67, 76, 94),     // borderInactive
        rgb565(191, 97, 106),   // danger (#bf616a)
        rgb565(163, 190, 140)   // success (#a3be8c)
    },
    // 2: Sakura
    {
        "Sakura",
        rgb565(36, 24, 34),     // bgBase
        rgb565(58, 38, 54),     // bgSurface
        rgb565(84, 55, 78),     // bgOverlay
        rgb565(255, 236, 244),  // textPrimary
        rgb565(196, 156, 174),  // textMuted
        rgb565(255, 145, 185),  // accentPrimary
        rgb565(255, 198, 218),  // accentSecondary
        rgb565(255, 145, 185),  // borderActive
        rgb565(84, 55, 78),     // borderInactive
        rgb565(255, 92, 118),   // danger
        rgb565(152, 224, 178)   // success
    },
    // 3: Gruvbox
    {
        "Gruvbox",
        rgb565(40, 40, 40),     // bgBase (#282828)
        rgb565(60, 56, 54),     // bgSurface (#3c3836)
        rgb565(80, 73, 69),     // bgOverlay (#504945)
        rgb565(235, 219, 178),  // textPrimary (#ebdbb2)
        rgb565(168, 153, 132),  // textMuted (#a89984)
        rgb565(254, 128, 25),   // accentPrimary (#fe8019 Orange)
        rgb565(250, 189, 47),   // accentSecondary (#fabd2f Yellow)
        rgb565(254, 128, 25),   // borderActive
        rgb565(80, 73, 69),     // borderInactive
        rgb565(251, 73, 52),    // danger (#fb4934)
        rgb565(184, 187, 38)    // success (#b8bb26)
    }
};

// ============================================================================
// Geometry & Dirty-Rectangle Helpers
// ============================================================================
struct Rect {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;

    constexpr Rect() : x(0), y(0), w(0), h(0) {}
    constexpr Rect(int16_t x_, int16_t y_, int16_t w_, int16_t h_)
        : x(x_), y(y_), w(w_), h(h_) {}

    bool isEmpty() const { return w <= 0 || h <= 0; }

    bool contains(int16_t px, int16_t py) const {
        return px >= x && px < (x + w) && py >= y && py < (y + h);
    }

    Rect intersected(const Rect& other) const {
        int16_t x1 = x > other.x ? x : other.x;
        int16_t y1 = y > other.y ? y : other.y;
        int16_t x2 = (x + w) < (other.x + other.w) ? (x + w) : (other.x + other.w);
        int16_t y2 = (y + h) < (other.y + other.h) ? (y + h) : (other.y + other.h);
        if (x2 <= x1 || y2 <= y1) return Rect(0, 0, 0, 0);
        return Rect(x1, y1, static_cast<int16_t>(x2 - x1), static_cast<int16_t>(y2 - y1));
    }

    Rect united(const Rect& other) const {
        if (isEmpty()) return other;
        if (other.isEmpty()) return *this;
        int16_t x1 = x < other.x ? x : other.x;
        int16_t y1 = y < other.y ? y : other.y;
        int16_t x2 = (x + w) > (other.x + other.w) ? (x + w) : (other.x + other.w);
        int16_t y2 = (y + h) > (other.y + other.h) ? (y + h) : (other.y + other.h);
        return Rect(x1, y1, static_cast<int16_t>(x2 - x1), static_cast<int16_t>(y2 - y1));
    }
};

// ============================================================================
// Global Runtime Settings
// ============================================================================
struct SystemConfig {
    ThemeId theme = THEME_MOCHA;
    WallpaperId wallpaper = WP_IOS27;
    int16_t outerGap = 4;
    int16_t innerGap = 4;
    int16_t borderSize = 2;
    uint8_t cursorSpeed = 2; // 1=Slow, 2=Normal, 3=Fast
    uint8_t brightness = 85;
};

// ============================================================================
// Zero-Heap String, Math & PRNG Utilities
// ============================================================================
inline int strLen(const char* s) {
    int n = 0;
    while (s && s[n] != '\0') ++n;
    return n;
}

inline void strCopy(char* dst, const char* src, size_t dstSize) {
    if (!dst || dstSize == 0) return;
    size_t i = 0;
    if (src) {
        while (i + 1 < dstSize && src[i] != '\0') {
            dst[i] = src[i];
            ++i;
        }
    }
    dst[i] = '\0';
}

inline void strAppend(char* dst, const char* src, size_t dstSize) {
    if (!dst || !src || dstSize == 0) return;
    size_t len = static_cast<size_t>(strLen(dst));
    size_t i = 0;
    while (len + i + 1 < dstSize && src[i] != '\0') {
        dst[len + i] = src[i];
        ++i;
    }
    if (len + i < dstSize) {
        dst[len + i] = '\0';
    }
}

inline int intToStr(int32_t val, char* buf, size_t bufSize, int minDigits = 1) {
    if (!buf || bufSize < 2) return 0;
    char tmp[16];
    int idx = 0;
    bool neg = val < 0;
    uint32_t uval = neg ? static_cast<uint32_t>(-(val + 1)) + 1u : static_cast<uint32_t>(val);

    do {
        tmp[idx++] = static_cast<char>('0' + (uval % 10));
        uval /= 10;
    } while (uval > 0 && idx < 15);

    while (idx < minDigits && idx < 15) {
        tmp[idx++] = '0';
    }

    int out = 0;
    if (neg && out + 1 < static_cast<int>(bufSize)) {
        buf[out++] = '-';
    }
    while (idx > 0 && out + 1 < static_cast<int>(bufSize)) {
        buf[out++] = tmp[--idx];
    }
    buf[out] = '\0';
    return out;
}

// Fast 16-bit fixed-point sine approximation: angle in [0..255] -> [-127..127]
inline int16_t fastSin8(uint8_t angle) {
    // Quarter-wave lookup table (65 entries for 0..90 deg)
    static constexpr uint8_t SIN_LUT[65] = {
          0,   3,   6,   9,  12,  16,  19,  22,  25,  28,  31,  34,  37,  40,  43,  46,
         49,  51,  54,  57,  60,  63,  65,  68,  71,  73,  76,  78,  81,  83,  85,  88,
         90,  92,  94,  96,  98, 100, 102, 104, 106, 107, 109, 111, 112, 114, 115, 117,
        118, 119, 120, 121, 122, 123, 124, 125, 125, 126, 126, 127, 127, 127, 127, 127,
        127
    };
    uint8_t quad = angle >> 6;
    uint8_t idx = angle & 0x3F;
    switch (quad) {
        case 0: return static_cast<int16_t>(SIN_LUT[idx]);
        case 1: return static_cast<int16_t>(SIN_LUT[64 - idx]);
        case 2: return static_cast<int16_t>(-SIN_LUT[idx]);
        default: return static_cast<int16_t>(-SIN_LUT[64 - idx]);
    }
}

// Zero-heap Xorshift32 PRNG
struct FastRng {
    uint32_t state;
    explicit FastRng(uint32_t seed = 0x12345678u) : state(seed ? seed : 0x12345678u) {}

    uint32_t next() {
        uint32_t x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
        return x;
    }
    int32_t range(int32_t minVal, int32_t maxVal) {
    if (maxVal <= minVal) return minVal;
    uint32_t span = static_cast<uint32_t>(maxVal - minVal + 1);
    return minVal + static_cast<int32_t>(next() % span);
  }
};
// ============================================================================
// Low-Level Drawing Primitives (Stack-Buffered, Zero-Heap)
// ============================================================================
inline void fillRectSafe(const Rect& r, uint16_t color) {
Rect clipped = r.intersected(Rect(0, 0, SCREEN_W, SCREEN_H));
if (clipped.isEmpty()) return;
EADK::Display::pushRectUniform(
EADK::Rect(clipped.x, clipped.y, clipped.w, clipped.h),
EADK::Color(color)
);
}
inline void drawHLine(int16_t x, int16_t y, int16_t w, uint16_t color) {
fillRectSafe(Rect(x, y, w, 1), color);
}
inline void drawVLine(int16_t x, int16_t y, int16_t h, uint16_t color) {
fillRectSafe(Rect(x, y, 1, h), color);
}
inline void drawRectOutline(const Rect& r, int16_t thickness, uint16_t color) {
if (r.isEmpty() || thickness <= 0) return;
fillRectSafe(Rect(r.x, r.y, r.w, thickness), color);
fillRectSafe(Rect(r.x, r.y + r.h - thickness, r.w, thickness), color);
fillRectSafe(Rect(r.x, r.y + thickness, thickness, r.h - 2 * thickness), color);
fillRectSafe(Rect(r.x + r.w - thickness, r.y + thickness, thickness, r.h - 2 * thickness), color);
}
// Hyprland-style rounded rectangle border (2px crisp corners)
inline void drawRoundedBorder(const Rect& r, int16_t thickness, uint16_t color) {
if (r.w < 8 || r.h < 8 || thickness <= 0) {
drawRectOutline(r, thickness, color);
return;
}
// Straight edges inset by 2px at corners
fillRectSafe(Rect(r.x + 2, r.y, r.w - 4, thickness), color);
fillRectSafe(Rect(r.x + 2, r.y + r.h - thickness, r.w - 4, thickness), color);
fillRectSafe(Rect(r.x, r.y + 2, thickness, r.h - 4), color);
fillRectSafe(Rect(r.x + r.w - thickness, r.y + 2, thickness, r.h - 4), color);
// 1px corner bevel pixels
fillRectSafe(Rect(r.x + 1, r.y + 1, 1, 1), color);
fillRectSafe(Rect(r.x + r.w - 2, r.y + 1, 1, 1), color);
fillRectSafe(Rect(r.x + 1, r.y + r.h - 2, 1, 1), color);
fillRectSafe(Rect(r.x + r.w - 2, r.y + r.h - 2, 1, 1), color);
}
// Filled rounded pill/card
inline void fillRoundedRect(const Rect& r, uint16_t fillColor) {
if (r.w < 6 || r.h < 6) {
fillRectSafe(r, fillColor);
return;
}
fillRectSafe(Rect(r.x + 2, r.y, r.w - 4, 1), fillColor);
fillRectSafe(Rect(r.x + 1, r.y + 1, r.w - 2, 1), fillColor);
fillRectSafe(Rect(r.x, r.y + 2, r.w, r.h - 4), fillColor);
fillRectSafe(Rect(r.x + 1, r.y + r.h - 2, r.w - 2, 1), fillColor);
fillRectSafe(Rect(r.x + 2, r.y + r.h - 1, r.w - 4, 1), fillColor);
}
inline void drawSmallText(const char* text, int16_t x, int16_t y, uint16_t fg, uint16_t bg) {
if (!text || text[0] == '\0') return;
EADK::Display::drawString(text, EADK::Point(x, y), false, EADK::Color(fg), EADK::Color(bg));
}
inline void drawLargeText(const char* text, int16_t x, int16_t y, uint16_t fg, uint16_t bg) {
if (!text || text[0] == '\0') return;
EADK::Display::drawString(text, EADK::Point(x, y), true, EADK::Color(fg), EADK::Color(bg));
}
} // namespace OS
#endif // CONFIG_H
