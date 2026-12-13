
#ifndef WALLPAPERS_H
#define WALLPAPERS_H

#include "config.h"

namespace OS {

class WallpaperRenderer {
public:
    // Renders the active wallpaper strictly inside `dirtyRect` (clipped to screen).
    // Uses a single stack scanline buffer (640 bytes) for zero-heap speed and zero flicker.
    static void drawRect(const Rect& dirtyRect, WallpaperId wp, ThemeId theme);

    // Convenience helper to draw the full screen
    static void drawFull(WallpaperId wp, ThemeId theme) {
        drawRect(Rect(0, 0, SCREEN_W, SCREEN_H), wp, theme);
    }

    // Human-readable name for UI menus
    static const char* getName(WallpaperId wp);

private:
    static uint16_t evalPixel(int16_t x, int16_t y, WallpaperId wp, const ThemePalette& pal);
    static uint16_t evalIos27(int16_t x, int16_t y);
    static uint16_t evalForest(int16_t x, int16_t y, const ThemePalette& pal);
    static uint16_t evalMountain(int16_t x, int16_t y, const ThemePalette& pal);
    static uint16_t evalGradient(int16_t x, int16_t y, const ThemePalette& pal);
};

} // namespace OS

#endif // WALLPAPERS_H
