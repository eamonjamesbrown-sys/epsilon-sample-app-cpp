
#ifndef UI_H
#define UI_H

#include "config.h"
#include "wm.h"

namespace OS {

enum ActivePopup : uint8_t {
    POPUP_NONE = 0,
    POPUP_CALENDAR = 1,
    POPUP_QUICK_SETTINGS = 2
};

class DesktopUI {
public:
    void init(SystemConfig* cfg, WindowManager* wm);

    // Cursor management (backing-store save/restore for zero flicker)
    void showCursor();
    void hideCursor();
    void moveCursor(int16_t dx, int16_t dy);
    int16_t cursorX() const { return m_cursorX; }
    int16_t cursorY() const { return m_cursorY; }

    // Click dispatch: returns true if UI consumed the click
    bool handleClick(int16_t x, int16_t y, bool& requestExit);

    // Clock tick update (advances simulated clock every ~60 frames)
    void tickClock();

    // Dirty tracking & rendering
    void markTopBarDirty() { m_topBarDirty = true; }
    void markOverlayDirty() { m_overlayDirty = true; }
    void render(bool forceAll = false);

private:
    SystemConfig* m_cfg = nullptr;
    WindowManager* m_wm = nullptr;

    // Cursor state & backing buffer (12x16 RGB565 = 384 bytes)
    static constexpr int16_t CURSOR_W = 12;
    static constexpr int16_t CURSOR_H = 16;
    int16_t m_cursorX = 160;
    int16_t m_cursorY = 120;
    bool m_cursorVisible = false;
    Rect m_savedCursorRect;
    uint16_t m_cursorBackup[CURSOR_W * CURSOR_H];

    // Popups & edge-hover docks
    ActivePopup m_popup = POPUP_NONE;
    bool m_leftDockOpen = false;
    bool m_rightDockOpen = false;

    bool m_topBarDirty = true;
    bool m_overlayDirty = false;

    // Simulated system clock (Dec 13, 2026 13:20)
    uint8_t m_hour = 13;
    uint8_t m_minute = 20;
    uint8_t m_second = 0;
    uint8_t m_frameCounter = 0;

    // Overlay geometries
    Rect getCalendarRect() const { return Rect(92, TOP_BAR_H + 2, 136, 114); }
    Rect getQuickSettingsRect() const { return Rect(176, TOP_BAR_H + 2, 140, 134); }
    Rect getLeftDockRect() const { return Rect(0, TOP_BAR_H + 6, LEFT_DOCK_W, 198); }
    Rect getRightDockRect() const { return Rect(SCREEN_W - RIGHT_DOCK_W, TOP_BAR_H + 6, RIGHT_DOCK_W, 198); }

    void closePopupAndRepaint();
    void closeLeftDockAndRepaint();
    void closeRightDockAndRepaint();

    // Rendering helpers
    void drawTopBar();
    void drawCalendarPopup();
    void drawQuickSettingsPopup();
    void drawLeftDock();
    void drawRightDock();
    void drawAppIcon(AppType type, int16_t x, int16_t y, const ThemePalette& pal);
    void drawCursorSprite();
};

} // namespace OS

#endif // UI_H
