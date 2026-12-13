
#include "ui.h"
#include "wallpapers.h"
#include "apps.h"

namespace OS {

void DesktopUI::init(SystemConfig* cfg, WindowManager* wm) {
    m_cfg = cfg;
    m_wm = wm;
    m_cursorX = SCREEN_W / 2;
    m_cursorY = SCREEN_H / 2;
    m_cursorVisible = false;
    m_popup = POPUP_NONE;
    m_leftDockOpen = false;
    m_rightDockOpen = false;
    m_topBarDirty = true;
    m_overlayDirty = false;
}

// ============================================================================
// Backing-Store Virtual Mouse Cursor (Zero-Flicker)
// ============================================================================
void DesktopUI::showCursor() {
    if (m_cursorVisible) return;
    Rect r(m_cursorX, m_cursorY, CURSOR_W, CURSOR_H);
    m_savedCursorRect = r.intersected(Rect(0, 0, SCREEN_W, SCREEN_H));
    if (!m_savedCursorRect.isEmpty()) {
        EADK::Display::pullRect(
            EADK::Rect(m_savedCursorRect.x, m_savedCursorRect.y, m_savedCursorRect.w, m_savedCursorRect.h),
            reinterpret_cast<EADK::Color*>(m_cursorBackup)
        );
        drawCursorSprite();
    }
    m_cursorVisible = true;
}

void DesktopUI::hideCursor() {
    if (!m_cursorVisible) return;
    if (!m_savedCursorRect.isEmpty()) {
        EADK::Display::pushRect(
            EADK::Rect(m_savedCursorRect.x, m_savedCursorRect.y, m_savedCursorRect.w, m_savedCursorRect.h),
            reinterpret_cast<const EADK::Color*>(m_cursorBackup)
        );
    }
    m_cursorVisible = false;
}

void DesktopUI::drawCursorSprite() {
    // 12x16 crisp pointer bitmap: 0=transparent, 1=dark outline, 2=white fill, 3=accent core
    static constexpr uint8_t POINTER_BMP[CURSOR_H][CURSOR_W] = {
        {1,0,0,0,0,0,0,0,0,0,0,0},
        {1,1,0,0,0,0,0,0,0,0,0,0},
        {1,2,1,0,0,0,0,0,0,0,0,0},
        {1,2,2,1,0,0,0,0,0,0,0,0},
        {1,2,2,2,1,0,0,0,0,0,0,0},
        {1,2,3,2,2,1,0,0,0,0,0,0},
        {1,2,3,3,2,2,1,0,0,0,0,0},
        {1,2,3,3,3,2,2,1,0,0,0,0},
        {1,2,3,3,2,2,2,2,1,0,0,0},
        {1,2,2,2,2,1,1,1,1,1,0,0},
        {1,2,2,1,2,2,1,0,0,0,0,0},
        {1,2,1,0,1,2,1,0,0,0,0,0},
        {1,1,0,0,1,2,2,1,0,0,0,0},
        {1,0,0,0,0,1,2,1,0,0,0,0},
        {0,0,0,0,0,1,1,0,0,0,0,0},
        {0,0,0,0,0,0,0,0,0,0,0,0}
    };

    const ThemePalette& pal = THEMES[m_cfg ? m_cfg->theme : THEME_MOCHA];
    uint16_t outlineCol = rgb565(12, 12, 18);
    uint16_t fillCol = rgb565(250, 250, 255);
    uint16_t coreCol = pal.accentPrimary;

    for (int16_t row = 0; row < m_savedCursorRect.h; ++row) {
        for (int16_t col = 0; col < m_savedCursorRect.w; ++col) {
            uint8_t px = POINTER_BMP[row][col];
            if (px == 0) continue;
            uint16_t c = (px == 1) ? outlineCol : ((px == 2) ? fillCol : coreCol);
            EADK::Display::pushRectUniform(
                EADK::Rect(m_savedCursorRect.x + col, m_savedCursorRect.y + row, 1, 1),
                EADK::Color(c)
            );
        }
    }
}

void DesktopUI::moveCursor(int16_t dx, int16_t dy) {
    int16_t nx = static_cast<int16_t>(m_cursorX + dx);
    int16_t ny = static_cast<int16_t>(m_cursorY + dy);
    if (nx < 0) nx = 0;
    if (nx >= SCREEN_W - 2) nx = SCREEN_W - 2;
    if (ny < 0) ny = 0;
    if (ny >= SCREEN_H - 2) ny = SCREEN_H - 2;

    if (nx == m_cursorX && ny == m_cursorY) return;

    bool wasVisible = m_cursorVisible;
    if (wasVisible) hideCursor();

    m_cursorX = nx;
    m_cursorY = ny;

    // Edge-hover triggers for Left & Right slide-out docks (only below top bar)
    if (m_cursorY >= TOP_BAR_H) {
        if (!m_leftDockOpen && m_cursorX <= HOVER_EDGE_MARGIN) {
            if (m_popup != POPUP_NONE) closePopupAndRepaint();
            if (m_rightDockOpen) closeRightDockAndRepaint();
            m_leftDockOpen = true;
            m_overlayDirty = true;
        } else if (m_leftDockOpen && !getLeftDockRect().contains(m_cursorX, m_cursorY)) {
            closeLeftDockAndRepaint();
        }

        if (!m_rightDockOpen && m_cursorX >= (SCREEN_W - 1 - HOVER_EDGE_MARGIN)) {
            if (m_popup != POPUP_NONE) closePopupAndRepaint();
            if (m_leftDockOpen) closeLeftDockAndRepaint();
            m_rightDockOpen = true;
            m_overlayDirty = true;
        } else if (m_rightDockOpen && !getRightDockRect().contains(m_cursorX, m_cursorY)) {
            closeRightDockAndRepaint();
        }
    }

    // Focus-follows-mouse on tiled windows when no popup/dock covers cursor
    if (m_wm && m_popup == POPUP_NONE && !m_leftDockOpen && !m_rightDockOpen && m_cursorY >= TOP_BAR_H) {
        m_wm->handlePointerMove(m_cursorX, m_cursorY);
    }

    if (wasVisible) showCursor();
}

// ============================================================================
// Popup & Dock Dismissal with Partial Dirty-Rect Restoration
// ============================================================================
void DesktopUI::closePopupAndRepaint() {
    if (m_popup == POPUP_NONE) return;
    Rect dirty = (m_popup == POPUP_CALENDAR) ? getCalendarRect() : getQuickSettingsRect();
    m_popup = POPUP_NONE;
    m_topBarDirty = true;
    if (m_wm) m_wm->markRegionDirty(dirty);
}

void DesktopUI::closeLeftDockAndRepaint() {
    if (!m_leftDockOpen) return;
    Rect dirty = getLeftDockRect();
    m_leftDockOpen = false;
    if (m_wm) m_wm->markRegionDirty(dirty);
}

void DesktopUI::closeRightDockAndRepaint() {
    if (!m_rightDockOpen) return;
    Rect dirty = getRightDockRect();
    m_rightDockOpen = false;
    if (m_wm) m_wm->markRegionDirty(dirty);
}

void DesktopUI::tickClock() {
    ++m_frameCounter;
    if (m_frameCounter >= 50) {
        m_frameCounter = 0;
        ++m_second;
        if (m_second >= 60) {
            m_second = 0;
            ++m_minute;
            if (m_minute >= 60) {
                m_minute = 0;
                m_hour = static_cast<uint8_t>((m_hour + 1) % 24);
            }
            m_topBarDirty = true;
        }
    }
}

// ============================================================================
// Click Handling for Top Bar, Popups, and Side Docks
// ============================================================================
bool DesktopUI::handleClick(int16_t x, int16_t y, bool& requestExit) {
    requestExit = false;

    // 1. Top Bar Clicks (y: 0..17)
    if (y < TOP_BAR_H) {
        // Left: Workspace pills [1] [2] [3] [4] at x = 4..84
        if (x >= 4 && x < 84) {
            uint8_t ws = static_cast<uint8_t>((x - 4) / 20);
            if (ws < MAX_WORKSPACES && m_wm) {
                if (m_popup != POPUP_NONE) closePopupAndRepaint();
                m_wm->switchWorkspace(ws);
                m_topBarDirty = true;
            }
            return true;
        }

        // Center: Clock pill at x = 122..198
        if (x >= 122 && x <= 198) {
            if (m_popup == POPUP_CALENDAR) {
                closePopupAndRepaint();
            } else {
                if (m_popup != POPUP_NONE) closePopupAndRepaint();
                if (m_leftDockOpen) closeLeftDockAndRepaint();
                if (m_rightDockOpen) closeRightDockAndRepaint();
                m_popup = POPUP_CALENDAR;
                m_overlayDirty = true;
                m_topBarDirty = true;
            }
            return true;
        }

        // Right: Quick Settings pill at x = 228..316
        if (x >= 228 && x <= 316) {
            if (m_popup == POPUP_QUICK_SETTINGS) {
                closePopupAndRepaint();
            } else {
                if (m_popup != POPUP_NONE) closePopupAndRepaint();
                if (m_leftDockOpen) closeLeftDockAndRepaint();
                if (m_rightDockOpen) closeRightDockAndRepaint();
                m_popup = POPUP_QUICK_SETTINGS;
                m_overlayDirty = true;
                m_topBarDirty = true;
            }
            return true;
        }
        return true;
    }

    // 2. Active Popup Clicks
    if (m_popup == POPUP_CALENDAR) {
        Rect r = getCalendarRect();
        if (!r.contains(x, y)) {
            closePopupAndRepaint();
            return false; // Let click pass through to window below
        }
        return true;
    }

    if (m_popup == POPUP_QUICK_SETTINGS && m_cfg && m_wm) {
        Rect r = getQuickSettingsRect();
        if (!r.contains(x, y)) {
            closePopupAndRepaint();
            return false;
        }
        int16_t ly = static_cast<int16_t>(y - r.y);
        int16_t lx = static_cast<int16_t>(x - r.x);

        if (ly >= 18 && ly < 36) {
            // Cycle Wallpaper
            m_cfg->wallpaper = static_cast<WallpaperId>((m_cfg->wallpaper + 1) % WP_COUNT);
            m_wm->relayout(true);
            m_overlayDirty = true;
        } else if (ly >= 38 && ly < 56) {
            // Cycle Cursor Speed (1 -> 2 -> 3)
            m_cfg->cursorSpeed = static_cast<uint8_t>((m_cfg->cursorSpeed % 3) + 1);
            m_overlayDirty = true;
        } else if (ly >= 58 && ly < 76) {
            // Cycle Gaps (0 -> 4 -> 8)
            m_cfg->outerGap = (m_cfg->outerGap == 0) ? 4 : ((m_cfg->outerGap == 4) ? 8 : 0);
            m_cfg->innerGap = m_cfg->outerGap;
            m_wm->relayout(true);
            m_overlayDirty = true;
        } else if (ly >= 78 && ly < 96) {
            // Toggle Border (1 -> 2 -> 3)
            m_cfg->borderSize = (m_cfg->borderSize == 1) ? 2 : ((m_cfg->borderSize == 2) ? 3 : 1);
            m_wm->relayout(true);
            m_overlayDirty = true;
        } else if (ly >= 98 && ly < 114) {
            // Left half: Cycle Layout | Right half: Swap Master
            if (lx < r.w / 2) m_wm->cycleLayout();
            else m_wm->swapMaster();
            m_topBarDirty = true;
            m_overlayDirty = true;
        } else if (ly >= 116 && ly < 132) {
            // Exit OS Shell
            requestExit = true;
        }
        return true;
    }

    // 3. Left Edge Dock (Theme & Wallpaper Picker)
    if (m_leftDockOpen && m_cfg && m_wm) {
        Rect r = getLeftDockRect();
if (r.contains(x, y)) {
int16_t ly = static_cast<int16_t>(y - r.y);
// Themes section (y: 16..92)
if (ly >= 16 && ly < 92) {
int idx = (ly - 16) / 19;
if (idx >= 0 && idx < THEME_COUNT) {
m_cfg->theme = static_cast<ThemeId>(idx);
m_topBarDirty = true;
m_overlayDirty = true;
m_wm->relayout(true);
}
}
// Wallpapers section (y: 112..188)
else if (ly >= 112 && ly < 188) {
int wpIdx = (ly - 112) / 19;
if (wpIdx >= 0 && wpIdx < WP_COUNT) {
m_cfg->wallpaper = static_cast<WallpaperId>(wpIdx);
m_overlayDirty = true;
m_wm->relayout(true);
}
}
return true;
} else {
closeLeftDockAndRepaint();
}
}
// 4. Right Edge Dock (App Launcher)
if (m_rightDockOpen && m_wm) {
Rect r = getRightDockRect();
if (r.contains(x, y)) {
int16_t ly = static_cast<int16_t>(y - r.y);
if (ly >= 18) {
int appIdx = (ly - 18) / 42;
AppType chosen = APP_NONE;
const char* title = "";
if (appIdx == 0) { chosen = APP_EDITOR; title = "Editor"; }
else if (appIdx == 1) { chosen = APP_FILES; title = "Files"; }
else if (appIdx == 2) { chosen = APP_VIEWER; title = "Viewer"; }
else if (appIdx == 3) { chosen = APP_TERMINAL; title = "Terminal"; }
if (chosen != APP_NONE) {
closeRightDockAndRepaint();
uint8_t slot = AppManager::createInstance(chosen, 0);
m_wm->openWindowOnCurrent(chosen, title, slot);
m_topBarDirty = true;
}
}
return true;
} else {
closeRightDockAndRepaint();
}
}
return false;
}
// ============================================================================
// Top Status Bar Rendering
// ============================================================================
void DesktopUI::drawTopBar() {
const ThemePalette& pal = THEMES[m_cfg ? m_cfg->theme : THEME_MOCHA];
fillRectSafe(Rect(0, 0, SCREEN_W, TOP_BAR_H), pal.bgBase);
drawHLine(0, TOP_BAR_H - 1, SCREEN_W, pal.bgOverlay);
// 1. Left: Workspace Pills 1..4
uint8_t activeWs = m_wm ? m_wm->currentWorkspace() : 0;
for (uint8_t i = 0; i < MAX_WORKSPACES; ++i) {
int16_t px = static_cast<int16_t>(4 + i * 20);
Rect pill(px, 2, 17, 13);
bool isCur = (i == activeWs);
bool isOcc = m_wm ? m_wm->isWorkspaceOccupied(i) : false;
uint16_t bg = isCur ? pal.accentPrimary : (isOcc ? pal.bgOverlay : pal.bgSurface);
uint16_t fg = isCur ? pal.bgBase : (isOcc ? pal.textPrimary : pal.textMuted);
fillRoundedRect(pill, bg);
char num[2] = { static_cast<char>('1' + i), '\0' };
drawSmallText(num, static_cast<int16_t>(px + 5), 2, fg, bg);
}
// 2. Center: Clock Pill
Rect clockPill(124, 2, 72, 13);
uint16_t clkBg = (m_popup == POPUP_CALENDAR) ? pal.accentSecondary : pal.bgSurface;
uint16_t clkFg = (m_popup == POPUP_CALENDAR) ? pal.bgBase : pal.textPrimary;
fillRoundedRect(clockPill, clkBg);
char timeStr[12];
char hBuf[4], mBuf[4];
intToStr(m_hour, hBuf, sizeof(hBuf), 2);
intToStr(m_minute, mBuf, sizeof(mBuf), 2);
strCopy(timeStr, hBuf, sizeof(timeStr));
strAppend(timeStr, ":", sizeof(timeStr));
strAppend(timeStr, mBuf, sizeof(timeStr));
strAppend(timeStr, " Dec13", sizeof(timeStr));
drawSmallText(timeStr, 128, 2, clkFg, clkBg);
// 3. Right: Quick Settings Status Pill
Rect qsPill(230, 2, 86, 13);
uint16_t qsBg = (m_popup == POPUP_QUICK_SETTINGS) ? pal.accentPrimary : pal.bgSurface;
uint16_t qsFg = (m_popup == POPUP_QUICK_SETTINGS) ? pal.bgBase : pal.textPrimary;
fillRoundedRect(qsPill, qsBg);
const char* layTag = (m_wm && m_wm->layoutMode() == LAYOUT_MONOCLE) ? "MON" : "TIL";
char qsStr[16];
strCopy(qsStr, layTag, sizeof(qsStr));
strAppend(qsStr, " 98% *", sizeof(qsStr));
drawSmallText(qsStr, 235, 2, qsFg, qsBg);
}
// ============================================================================
// Calendar Dropdown Popup
// ============================================================================
void DesktopUI::drawCalendarPopup() {
const ThemePalette& pal = THEMES[m_cfg ? m_cfg->theme : THEME_MOCHA];
Rect r = getCalendarRect();
fillRoundedRect(r, pal.bgSurface);
drawRoundedBorder(r, 2, pal.accentSecondary);
drawSmallText("Sun, Dec 13, 2026", static_cast<int16_t>(r.x + 8), static_cast<int16_t>(r.y + 5), pal.accentSecondary, pal.bgSurface);
drawHLine(r.x + 4, r.y + 19, r.w - 8, pal.bgOverlay);
drawSmallText("Su Mo Tu We Th Fr Sa", static_cast<int16_t>(r.x + 6), static_cast<int16_t>(r.y + 22), pal.textMuted, pal.bgSurface);
// Dec 2026 starts on Tuesday (offset = 2), 31 days
int startOffset = 2;
for (int d = 1; d <= 31; ++d) {
int slot = startOffset + (d - 1);
int col = slot % 7;
int row = slot / 7;
int16_t dx = static_cast<int16_t>(r.x + 6 + col * 18);
int16_t dy = static_cast<int16_t>(r.y + 36 + row * 14);
char dStr[4];
intToStr(d, dStr, sizeof(dStr), 2);
if (d == 13) {
fillRoundedRect(Rect(dx - 1, dy, 16, 12), pal.accentPrimary);
drawSmallText(dStr, dx, dy, pal.bgBase, pal.accentPrimary);
} else {
drawSmallText(dStr, dx, dy, pal.textPrimary, pal.bgSurface);
}
}
}
// ============================================================================
// Quick Settings Control Center Popup
// ============================================================================
void DesktopUI::drawQuickSettingsPopup() {
const ThemePalette& pal = THEMES[m_cfg ? m_cfg->theme : THEME_MOCHA];
Rect r = getQuickSettingsRect();
fillRoundedRect(r, pal.bgSurface);
drawRoundedBorder(r, 2, pal.accentPrimary);
drawSmallText("Quick Settings", static_cast<int16_t>(r.x + 8), static_cast<int16_t>(r.y + 4), pal.accentPrimary, pal.bgSurface);
auto drawRowBtn = [&](int16_t rowY, const char* label, const char* val, uint16_t valCol) {
Rect btn(r.x + 5, rowY, r.w - 10, 16);
fillRoundedRect(btn, pal.bgOverlay);
drawSmallText(label, static_cast<int16_t>(btn.x + 4), static_cast<int16_t>(btn.y + 2), pal.textPrimary, pal.bgOverlay);
drawSmallText(val, static_cast<int16_t>(btn.x + btn.w - strLen(val) * 7 - 4), static_cast<int16_t>(btn.y + 2), valCol, pal.bgOverlay);
};
// Row 1: Wallpaper
drawRowBtn(r.y + 19, "WP:", WallpaperRenderer::getName(m_cfg ? m_cfg->wallpaper : WP_IOS27), pal.accentSecondary);
// Row 2: Cursor Speed
char spd[4] = { static_cast<char>('0' + (m_cfg ? m_cfg->cursorSpeed : 2)), 'x', '\0' };
drawRowBtn(r.y + 39, "Cursor Speed", spd, pal.success);
// Row 3: Gaps
char gapStr[6];
intToStr(m_cfg ? m_cfg->outerGap : 4, gapStr, sizeof(gapStr));
strAppend(gapStr, "px", sizeof(gapStr));
drawRowBtn(r.y + 59, "Hypr Gaps", gapStr, pal.accentPrimary);
// Row 4: Border
char brdStr[6];
intToStr(m_cfg ? m_cfg->borderSize : 2, brdStr, sizeof(brdStr));
strAppend(brdStr, "px", sizeof(brdStr));
drawRowBtn(r.y + 79, "Border Size", brdStr, pal.accentPrimary);
// Row 5: Split actions [Layout] [Swap]
int16_t halfW = static_cast<int16_t>((r.w - 14) / 2);
Rect bLeft(r.x + 5, r.y + 99, halfW, 14);
Rect bRight(r.x + 9 + halfW, r.y + 99, halfW, 14);
fillRoundedRect(bLeft, pal.bgOverlay);
fillRoundedRect(bRight, pal.bgOverlay);
drawSmallText("Layout", bLeft.x + 8, bLeft.y + 1, pal.textPrimary, pal.bgOverlay);
drawSmallText("Swap", bRight.x + 14, bRight.y + 1, pal.textPrimary, pal.bgOverlay);
// Row 6: Exit OS button
Rect bExit(r.x + 5, r.y + 116, r.w - 10, 14);
fillRoundedRect(bExit, pal.danger);
drawSmallText("Exit to NumWorks", bExit.x + 12, bExit.y + 1, pal.bgBase, pal.danger);
}
// ============================================================================
// Left Edge-Hover Dock (Theme & Wallpaper Picker)
// ============================================================================
void DesktopUI::drawLeftDock() {
const ThemePalette& pal = THEMES[m_cfg ? m_cfg->theme : THEME_MOCHA];
Rect r = getLeftDockRect();
fillRoundedRect(r, pal.bgSurface);
drawRoundedBorder(r, 2, pal.accentPrimary);
drawSmallText("THEMES", r.x + 6, r.y + 3, pal.accentPrimary, pal.bgSurface);
for (int i = 0; i < THEME_COUNT; ++i) {
int16_t iy = static_cast<int16_t>(r.y + 16 + i * 19);
bool active = (m_cfg && m_cfg->theme == i);
uint16_t bg = active ? pal.bgOverlay : pal.bgBase;
fillRoundedRect(Rect(r.x + 4, iy, r.w - 8, 16), bg);
// Swatch dot
fillRectSafe(Rect(r.x + 7, iy + 4, 8, 8), THEMES[i].accentPrimary);
drawSmallText(THEMES[i].name, r.x + 18, iy + 2, active ? pal.textPrimary : pal.textMuted, bg);
}
drawSmallText("WALLPAPERS", r.x + 6, r.y + 97, pal.accentSecondary, pal.bgSurface);
const char* shortWp[WP_COUNT] = { "iOS 27", "Forest", "Peaks", "Gradient" };
for (int i = 0; i < WP_COUNT; ++i) {
int16_t wy = static_cast<int16_t>(r.y + 112 + i * 19);
bool active = (m_cfg && m_cfg->wallpaper == i);
uint16_t bg = active ? pal.bgOverlay : pal.bgBase;
fillRoundedRect(Rect(r.x + 4, wy, r.w - 8, 16), bg);
drawSmallText(shortWp[i], r.x + 8, wy + 2, active ? pal.accentSecondary : pal.textMuted, bg);
}
}
// ============================================================================
// Right Edge-Hover Dock (App Launcher with Procedural Icons)
// ============================================================================
void DesktopUI::drawAppIcon(AppType type, int16_t x, int16_t y, const ThemePalette& pal) {
// 20x20 custom vector-style icon card
fillRoundedRect(Rect(x, y, 20, 20), pal.bgBase);
if (type == APP_EDITOR) {
fillRectSafe(Rect(x + 4, y + 4, 12, 2), pal.accentPrimary);
fillRectSafe(Rect(x + 4, y + 8, 9, 2), pal.textPrimary);
fillRectSafe(Rect(x + 4, y + 12, 11, 2), pal.textMuted);
fillRectSafe(Rect(x + 14, y + 14, 3, 3), pal.success);
} else if (type == APP_FILES) {
fillRectSafe(Rect(x + 3, y + 5, 6, 2), pal.accentSecondary);
fillRectSafe(Rect(x + 3, y + 7, 14, 9), pal.accentSecondary);
fillRectSafe(Rect(x + 5, y + 9, 10, 5), pal.bgBase);
} else if (type == APP_VIEWER) {
fillRectSafe(Rect(x + 3, y + 4, 14, 12), pal.bgOverlay);
fillRectSafe(Rect(x + 11, y + 6, 3, 3), pal.danger);
fillRectSafe(Rect(x + 5, y + 11, 5, 4), pal.success);
fillRectSafe(Rect(x + 9, y + 9, 6, 6), pal.accentPrimary);
} else if (type == APP_TERMINAL) {
fillRectSafe(Rect(x + 3, y + 4, 14, 12), rgb565(15, 15, 22));
fillRectSafe(Rect(x + 5, y + 7, 3, 2), pal.success);
fillRectSafe(Rect(x + 7, y + 9, 3, 2), pal.success);
fillRectSafe(Rect(x + 5, y + 11, 3, 2), pal.success);
fillRectSafe(Rect(x + 11, y + 12, 4, 2), pal.accentPrimary);
}
}
void DesktopUI::drawRightDock() {
const ThemePalette& pal = THEMES[m_cfg ? m_cfg->theme : THEME_MOCHA];
Rect r = getRightDockRect();
fillRoundedRect(r, pal.bgSurface);
drawRoundedBorder(r, 2, pal.accentSecondary);
drawSmallText("APPS", r.x + 22, r.y + 3, pal.accentSecondary, pal.bgSurface);
struct DockEntry { AppType type; const char* label; };
const DockEntry entries[4] = {
{ APP_EDITOR,   "Editor" },
{ APP_FILES,    "Files" },
{ APP_VIEWER,   "Viewer" },
{ APP_TERMINAL, "Term" }
};
for (int i = 0; i < 4; ++i) {
int16_t ey = static_cast<int16_t>(r.y + 18 + i * 42);
fillRoundedRect(Rect(r.x + 5, ey, r.w - 10, 38), pal.bgOverlay);
drawAppIcon(entries[i].type, static_cast<int16_t>(r.x + r.w / 2 - 10), static_cast<int16_t>(ey + 3), pal);
int16_t tx = static_cast<int16_t>(r.x + (r.w - strLen(entries[i].label) * 7) / 2);
drawSmallText(entries[i].label, tx, static_cast<int16_t>(ey + 24), pal.textPrimary, pal.bgOverlay);
}
}
// ============================================================================
// Master UI Render Pass (Cursor-Safe)
// ============================================================================
void DesktopUI::render(bool forceAll) {
bool needsCursorRestore = false;
if (forceAll || m_topBarDirty || m_overlayDirty) {
if (m_cursorVisible) {
hideCursor();
needsCursorRestore = true;
}
}
if (forceAll || m_topBarDirty) {
drawTopBar();
m_topBarDirty = false;
}
if (forceAll || m_overlayDirty) {
if (m_popup == POPUP_CALENDAR) drawCalendarPopup();
else if (m_popup == POPUP_QUICK_SETTINGS) drawQuickSettingsPopup();
if (m_leftDockOpen) drawLeftDock();
if (m_rightDockOpen) drawRightDock();
m_overlayDirty = false;
}
if (needsCursorRestore || !m_cursorVisible) {
showCursor();
}
}
} // namespace OS
