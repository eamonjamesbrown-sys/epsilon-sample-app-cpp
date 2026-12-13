
#include "wallpapers.h"

namespace OS {

const char* WallpaperRenderer::getName(WallpaperId wp) {
    switch (wp) {
        case WP_IOS27:      return "iOS 27 Gold";
        case WP_FOREST:     return "Deep Forest";
        case WP_MOUNTAIN:   return "Sunset Peaks";
        case WP_SOLID_GRAD: return "Theme Grad";
        default:            return "Wallpaper";
    }
}

void WallpaperRenderer::drawRect(const Rect& dirtyRect, WallpaperId wp, ThemeId theme) {
    Rect r = dirtyRect.intersected(Rect(0, 0, SCREEN_W, SCREEN_H));
    if (r.isEmpty()) return;

    const ThemePalette& pal = THEMES[theme < THEME_COUNT ? theme : THEME_MOCHA];

    // Stack scanline buffer: max 320 pixels * 2 bytes = 640 bytes
    uint16_t lineBuf[SCREEN_W];

    for (int16_t row = 0; row < r.h; ++row) {
        int16_t y = static_cast<int16_t>(r.y + row);
        for (int16_t col = 0; col < r.w; ++col) {
            int16_t x = static_cast<int16_t>(r.x + col);
            lineBuf[col] = evalPixel(x, y, wp, pal);
        }
        EADK::Display::pushRect(
            EADK::Rect(r.x, y, r.w, 1),
            reinterpret_cast<const EADK::Color*>(lineBuf)
        );
    }
}

uint16_t WallpaperRenderer::evalPixel(int16_t x, int16_t y, WallpaperId wp, const ThemePalette& pal) {
    switch (wp) {
        case WP_IOS27:      return evalIos27(x, y);
        case WP_FOREST:     return evalForest(x, y, pal);
        case WP_MOUNTAIN:   return evalMountain(x, y, pal);
        case WP_SOLID_GRAD:
        default:            return evalGradient(x, y, pal);
    }
}

// ============================================================================
// 1. iOS 27 Style Fluid Gold & Obsidian Waves
// ============================================================================
uint16_t WallpaperRenderer::evalIos27(int16_t x, int16_t y) {
    // Rich obsidian base with subtle warm vignette
    uint16_t obsidian = rgb565(10, 10, 14);
    uint16_t deepBronze = rgb565(36, 26, 12);
    uint16_t warmGold = rgb565(218, 168, 68);
    uint16_t brightGold = rgb565(255, 224, 130);

    // Dual overlapping harmonic ribbons across the diagonal
    uint8_t a1 = static_cast<uint8_t>((x * 2 + y) >> 1);
    uint8_t a2 = static_cast<uint8_t>((x * 3 - y * 2) >> 2);
    int16_t wave1 = 115 + (fastSin8(a1) * 38) / 127 + (fastSin8(a2) * 18) / 127;

    uint8_t a3 = static_cast<uint8_t>((x + y * 2 + 64) >> 1);
    int16_t wave2 = 148 + (fastSin8(a3) * 32) / 127;

    int16_t d1 = y - wave1;
    if (d1 < 0) d1 = -d1;

    int16_t d2 = y - wave2;
    if (d2 < 0) d2 = -d2;

    // Primary golden silk crest
    if (d1 < 4) {
        return brightGold;
    } else if (d1 < 14) {
        uint8_t t = static_cast<uint8_t>(255 - ((d1 - 4) * 25));
        return lerpColor(warmGold, brightGold, t);
    } else if (d1 < 38) {
        uint8_t t = static_cast<uint8_t>(255 - ((d1 - 14) * 10));
        return lerpColor(deepBronze, warmGold, t);
    }

    // Secondary lower gold fold
    if (d2 < 3) {
        return warmGold;
    } else if (d2 < 24) {
        uint8_t t = static_cast<uint8_t>(255 - ((d2 - 3) * 12));
        return lerpColor(obsidian, deepBronze, t);
    }

    // Subtle ambient shimmer in dark regions
    uint8_t grad = static_cast<uint8_t>((x + y) >> 3);
    return lerpColor(obsidian, rgb565(22, 18, 14), grad);
}

// ============================================================================
// 2. Layered Misty Forest Silhouettes
// ============================================================================
uint16_t WallpaperRenderer::evalForest(int16_t x, int16_t y, const ThemePalette& pal) {
    // Sky gradient tinted by active theme
    uint16_t skyTop = lerpColor(rgb565(14, 24, 32), pal.bgBase, 90);
    uint16_t skyHorizon = lerpColor(rgb565(42, 78, 74), pal.accentPrimary, 65);
    uint8_t skyT = static_cast<uint8_t>((y * 255) / SCREEN_H);
    uint16_t color = lerpColor(skyTop, skyHorizon, skyT);

    // Soft moon glow in upper right
    int32_t dx = x - 252;
    int32_t dy = y - 54;
    int32_t distSq = dx * dx + dy * dy;
    if (distSq < 196) {
        return lerpColor(color, rgb565(245, 248, 235), 220);
    } else if (distSq < 900) {
        uint8_t glow = static_cast<uint8_t>(110 - ((distSq - 196) * 110) / 704);
        color = lerpColor(color, rgb565(210, 235, 220), glow);
    }

    // Helper lambda for pine tree sawtooth profile
    auto ridgeHeight = [](int16_t px, int16_t baseY, int16_t period, int16_t treeH, uint8_t phase) -> int16_t {
        int16_t hill = (fastSin8(static_cast<uint8_t>((px >> 1) + phase)) * 10) / 127;
        int16_t localX = (px + phase * 3) % period;
        if (localX < 0) localX += period;
        int16_t half = period >> 1;
        int16_t distFromCenter = localX < half ? (half - localX) : (localX - half);
        int16_t spike = ((half - distFromCenter) * treeH) / (half > 0 ? half : 1);
        return static_cast<int16_t>(baseY + hill - spike);
    };

    // Layer 1: Distant misty ridge
    int16_t h1 = ridgeHeight(x, 142, 14, 16, 12);
    if (y >= h1) {
        color = lerpColor(skyHorizon, rgb565(26, 48, 48), 160);
    }

    // Layer 2: Mid-ground pine canopy
    int16_t h2 = ridgeHeight(x, 174, 18, 24, 77);
    if (y >= h2) {
        color = rgb565(18, 34, 34);
    }

    // Layer 3: Foreground dark pines
    int16_t h3 = ridgeHeight(x, 208, 22, 32, 145);
    if (y >= h3) {
        color = rgb565(10, 18, 20);
    }

    return color;
}

// ============================================================================
// 3. Geometric Mountain Sunset Peaks
// ============================================================================
uint16_t WallpaperRenderer::evalMountain(int16_t x, int16_t y, const ThemePalette& pal) {
    // Warm sunset sky blended with theme accent
    uint16_t zenith = lerpColor(rgb565(26, 20, 48), pal.bgBase, 110);
    uint16_t horizon = lerpColor(rgb565(245, 130, 85), pal.accentPrimary, 80);
    uint8_t t = static_cast<uint8_t>((y * 255) / SCREEN_H);
    uint16_t color = lerpColor(zenith, horizon, t);

    // Setting sun disc behind peaks
    int32_t dx = x - 160;
    int32_t dy = y - 118;
    int32_t d2 = dx * dx + dy * dy;
    if (d2 < 676) { // radius 26
        uint8_t sunGrad = static_cast<uint8_t>((y > 92 ? (y - 92) * 4 : 0));
        color = lerpColor(rgb565(255, 232, 150), rgb565(255, 140, 75), sunGrad);
    }

    // Helper for sharp angular mountain peaks with lit left slope & shaded right slope
    auto evalPeak = [](int16_t px, int16_t peakX, int16_t peakY, int16_t slopeNum, int16_t slopeDen, bool& leftSide) -> int16_t {
        int16_t dxp = px - peakX;
        leftSide = (dxp < 0);
        int16_t adx = leftSide ? -dxp : dxp;
        return static_cast<int16_t>(peakY + (adx * slopeNum) / slopeDen);
    };

    // Far mountain range (2 peaks)
    bool left1 = false, left2 = false;
    int16_t m1 = evalPeak(x, 85, 96, 5, 6, left1);
    int16_t m2 = evalPeak(x, 235, 88, 4, 5, left2);
    if (y >= m1 || y >= m2) {
        bool isLeft = (m1 < m2) ? left1 : left2;
        uint16_t lit = lerpColor(rgb565(92, 68, 108), pal.accentSecondary, 70);
        uint16_t shade = lerpColor(rgb565(54, 42, 72), pal.bgSurface, 90);
        color = isLeft ? lit : shade;
    }

    // Foreground sharp central peak
    bool left3 = false;
    int16_t m3 = evalPeak(x, 165, 118, 6, 7, left3);
    if (y >= m3) {
        uint16_t fgLit = lerpColor(rgb565(58, 40, 66), pal.accentPrimary, 55);
        uint16_t fgShade = rgb565(24, 18, 32);
        color = left3 ? fgLit : fgShade;
    }

    return color;
}

// ============================================================================
// 4. Clean Theme Diagonal Gradient
// ============================================================================
uint16_t WallpaperRenderer::evalGradient(int16_t x, int16_t y, const ThemePalette& pal) {
    uint16_t cStart = lerpColor(pal.bgBase, pal.accentSecondary, 48);
    uint16_t cEnd = lerpColor(pal.bgBase, pal.accentPrimary, 64);
    uint8_t factor = static_cast<uint8_t>(((x * 128) / SCREEN_W) + ((y * 127) / SCREEN_H));
    return lerpColor(cStart, cEnd, factor);
}

} // namespace OS
