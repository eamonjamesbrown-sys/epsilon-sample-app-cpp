
#include "wm.h"
#include "wallpapers.h"
#include "apps.h"

namespace OS {

void WindowManager::init(SystemConfig* cfg) {
    m_cfg = cfg;
    m_currentWs = 0;
    m_focusedWin = -1;
    m_layoutMode = LAYOUT_MASTER_STACK;
    m_fullscreen = false;
    m_bgDirtyRect = Rect(0, 0, 0, 0);

    for (int i = 0; i < MAX_WINDOWS; ++i) {
        m_windows[i].active = false;
        m_windows[i].dirty = false;
        m_windows[i].borderDirty = false;
    }
    for (int w = 0; w < MAX_WORKSPACES; ++w) {
        m_wsCount[w] = 0;
        for (int j = 0; j < MAX_WINDOWS_PER_WS; ++j) {
            m_wsOrder[w][j] = -1;
        }
    }
}

WindowNode* WindowManager::getWindow(int idx) {
    if (idx < 0 || idx >= MAX_WINDOWS || !m_windows[idx].active) return nullptr;
    return &m_windows[idx];
}

const WindowNode* WindowManager::getWindow(int idx) const {
    if (idx < 0 || idx >= MAX_WINDOWS || !m_windows[idx].active) return nullptr;
    return &m_windows[idx];
}

int WindowManager::countWindowsOnWorkspace(uint8_t ws) const {
    if (ws >= MAX_WORKSPACES) return 0;
    return m_wsCount[ws];
}

bool WindowManager::isWorkspaceOccupied(uint8_t ws) const {
    return countWindowsOnWorkspace(ws) > 0;
}

int WindowManager::totalOpenWindows() const {
    int total = 0;
    for (int i = 0; i < MAX_WINDOWS; ++i) {
        if (m_windows[i].active) ++total;
    }
    return total;
}

int WindowManager::openWindowOnCurrent(AppType type, const char* title, uint8_t appSlot) {
    return openWindow(type, title, m_currentWs, appSlot);
}

int WindowManager::openWindow(AppType type, const char* title, uint8_t workspace, uint8_t appSlot) {
    if (workspace >= MAX_WORKSPACES) workspace = m_currentWs;
    if (m_wsCount[workspace] >= MAX_WINDOWS_PER_WS) {
        // Workspace full: focus existing last window instead of overflowing
        int lastIdx = m_wsOrder[workspace][m_wsCount[workspace] - 1];
        if (workspace == m_currentWs) focusWindow(lastIdx);
        return lastIdx;
    }

    int freeIdx = -1;
    for (int i = 0; i < MAX_WINDOWS; ++i) {
        if (!m_windows[i].active) {
            freeIdx = i;
            break;
        }
    }
    if (freeIdx < 0) return -1;

    WindowNode& w = m_windows[freeIdx];
    w.active = true;
    w.workspace = workspace;
    w.appType = type;
    w.appSlot = appSlot;
    strCopy(w.title, title, sizeof(w.title));
    w.dirty = true;
    w.borderDirty = true;

    m_wsOrder[workspace][m_wsCount[workspace]++] = freeIdx;

    if (workspace == m_currentWs) {
        m_fullscreen = false;
        m_focusedWin = freeIdx;
        relayout(true);
    }
    return freeIdx;
}

void WindowManager::removeFromWsOrder(uint8_t ws, int winIdx) {
    if (ws >= MAX_WORKSPACES) return;
    int count = m_wsCount[ws];
    int pos = -1;
    for (int i = 0; i < count; ++i) {
        if (m_wsOrder[ws][i] == winIdx) {
            pos = i;
            break;
        }
    }
    if (pos < 0) return;
    for (int i = pos; i + 1 < count; ++i) {
        m_wsOrder[ws][i] = m_wsOrder[ws][i + 1];
    }
    m_wsOrder[ws][count - 1] = -1;
    m_wsCount[ws] = count - 1;
}

void WindowManager::closeWindow(int winIdx) {
    if (winIdx < 0 || winIdx >= MAX_WINDOWS || !m_windows[winIdx].active) return;

    uint8_t ws = m_windows[winIdx].workspace;
    Rect oldBounds = m_windows[winIdx].bounds;

    AppManager::onWindowClosed(m_windows[winIdx].appType, m_windows[winIdx].appSlot);
    m_windows[winIdx].active = false;
    m_windows[winIdx].dirty = false;
    m_windows[winIdx].borderDirty = false;

    removeFromWsOrder(ws, winIdx);

    if (ws == m_currentWs) {
        m_bgDirtyRect = m_bgDirtyRect.united(oldBounds);
        if (m_focusedWin == winIdx) {
            m_focusedWin = (m_wsCount[ws] > 0) ? m_wsOrder[ws][m_wsCount[ws] - 1] : -1;
        }
        if (m_wsCount[ws] == 0) {
            m_fullscreen = false;
        }
        relayout(true);
    }
}

void WindowManager::closeFocused() {
    if (m_focusedWin >= 0) {
        closeWindow(m_focusedWin);
    }
}

void WindowManager::switchWorkspace(uint8_t ws) {
    if (ws >= MAX_WORKSPACES || ws == m_currentWs) return;
    m_currentWs = ws;
    m_fullscreen = false;
    m_bgDirtyRect = m_bgDirtyRect.united(Rect(0, WORKAREA_Y, SCREEN_W, WORKAREA_H));

    if (m_wsCount[ws] > 0) {
        m_focusedWin = m_wsOrder[ws][0];
    } else {
        m_focusedWin = -1;
    }
    relayout(true);
}

void WindowManager::focusWindow(int winIdx) {
    if (winIdx < 0 || winIdx >= MAX_WINDOWS || !m_windows[winIdx].active) return;
    if (m_windows[winIdx].workspace != m_currentWs) return;
    if (m_focusedWin == winIdx) return;

    if (m_focusedWin >= 0 && m_focusedWin < MAX_WINDOWS && m_windows[m_focusedWin].active) {
        m_windows[m_focusedWin].borderDirty = true;
    }
    m_focusedWin = winIdx;
    m_windows[winIdx].borderDirty = true;

    if (m_fullscreen || m_layoutMode == LAYOUT_MONOCLE) {
        relayout(true);
    }
}

void WindowManager::focusNext() {
    int count = m_wsCount[m_currentWs];
    if (count <= 1) return;
    int curPos = 0;
    for (int i = 0; i < count; ++i) {
        if (m_wsOrder[m_currentWs][i] == m_focusedWin) {
            curPos = i;
            break;
        }
    }
    int nextWin = m_wsOrder[m_currentWs][(curPos + 1) % count];
    focusWindow(nextWin);
}

void WindowManager::swapMaster() {
    int count = m_wsCount[m_currentWs];
    if (count <= 1 || m_focusedWin < 0) return;

    int curPos = -1;
    for (int i = 0; i < count; ++i) {
        if (m_wsOrder[m_currentWs][i] == m_focusedWin) {
            curPos = i;
            break;
        }
    }
    if (curPos <= 0) {
        // Already master: swap master with first stack window
        int tmp = m_wsOrder[m_currentWs][0];
        m_wsOrder[m_currentWs][0] = m_wsOrder[m_currentWs][1];
        m_wsOrder[m_currentWs][1] = tmp;
    } else {
        int tmp = m_wsOrder[m_currentWs][0];
        m_wsOrder[m_currentWs][0] = m_wsOrder[m_currentWs][curPos];
        m_wsOrder[m_currentWs][curPos] = tmp;
    }
    relayout(true);
}

void WindowManager::toggleFullscreen() {
    if (m_wsCount[m_currentWs] == 0) return;
    m_fullscreen = !m_fullscreen;
    m_bgDirtyRect = m_bgDirtyRect.united(Rect(0, WORKAREA_Y, SCREEN_W, WORKAREA_H));
    relayout(true);
}

void WindowManager::cycleLayout() {
    m_layoutMode = (m_layoutMode == LAYOUT_MASTER_STACK) ? LAYOUT_MONOCLE : LAYOUT_MASTER_STACK;
    m_fullscreen = false;
    m_bgDirtyRect = m_bgDirtyRect.united(Rect(0, WORKAREA_Y, SCREEN_W, WORKAREA_H));
    relayout(true);
}

void WindowManager::relayout(bool markAllDirty) {
    int count = m_wsCount[m_currentWs];
    int16_t outGap = m_cfg ? m_cfg->outerGap : 4;
    int16_t inGap = m_cfg ? m_cfg->innerGap : 4;
    int16_t border = m_cfg ? m_cfg->borderSize : 2;

    // Ensure gap regions get refreshed cleanly when layout shifts
    m_bgDirtyRect = m_bgDirtyRect.united(Rect(0, WORKAREA_Y, SCREEN_W, WORKAREA_H));

    if (count == 0) return;

    Rect area(
        outGap,
        static_cast<int16_t>(WORKAREA_Y + outGap),
        static_cast<int16_t>(SCREEN_W - 2 * outGap),
        static_cast<int16_t>(WORKAREA_H - 2 * outGap)
    );

    auto assignRect = [&](WindowNode& w, const Rect& r) {
        w.bounds = r;
        int16_t innerX = static_cast<int16_t>(r.x + border);
        int16_t innerY = static_cast<int16_t>(r.y + border + TITLE_BAR_H);
        int16_t innerW = static_cast<int16_t>(r.w - 2 * border);
        int16_t innerH = static_cast<int16_t>(r.h - 2 * border - TITLE_BAR_H);
        if (innerW < 0) innerW = 0;
        if (innerH < 0) innerH = 0;

        w.contentBounds = Rect(innerX, innerY, innerW, innerH);
        w.closeBtnBounds = Rect(
            static_cast<int16_t>(r.x + r.w - border - 14),
            static_cast<int16_t>(r.y + border + 1),
            12,
            12
        );
        if (markAllDirty) {
            w.dirty = true;
            w.borderDirty = true;
        }
    };

    // Single window, Fullscreen, or Monocle mode
    if (count == 1 || m_fullscreen || m_layoutMode == LAYOUT_MONOCLE) {
        int targetIdx = (m_focusedWin >= 0) ? m_focusedWin : m_wsOrder[m_currentWs][0];
        for (int i = 0; i < count; ++i) {
            int idx = m_wsOrder[m_currentWs][i];
            if (idx == targetIdx) {
                assignRect(m_windows[idx], area);
            } else {
                m_windows[idx].bounds = Rect(0, 0, 0, 0);
                m_windows[idx].dirty = false;
                m_windows[idx].borderDirty = false;
            }
        }
        return;
    }

    // Master-Stack Split (Master on Left, Stack on Right)
    int16_t masterW = static_cast<int16_t>((area.w - inGap) / 2);
    int16_t stackW = static_cast<int16_t>(area.w - inGap - masterW);
    int16_t stackX = static_cast<int16_t>(area.x + masterW + inGap);

    int masterIdx = m_wsOrder[m_currentWs][0];
    assignRect(m_windows[masterIdx], Rect(area.x, area.y, masterW, area.h));

    int stackCount = count - 1;
    int16_t totalStackGaps = static_cast<int16_t>((stackCount - 1) * inGap);
    int16_t eachStackH = static_cast<int16_t>((area.h - totalStackGaps) / stackCount);

    int16_t curY = area.y;
    for (int s = 0; s < stackCount; ++s) {
        int winIdx = m_wsOrder[m_currentWs][s + 1];
        int16_t h = (s == stackCount - 1)
            ? static_cast<int16_t>((area.y + area.h) - curY)
            : eachStackH;
        assignRect(m_windows[winIdx], Rect(stackX, curY, stackW, h));
        curY = static_cast<int16_t>(curY + h + inGap);
    }
}

int WindowManager::windowAt(int16_t x, int16_t y) const {
    int count = m_wsCount[m_currentWs];
    if (count == 0) return -1;

    if (m_fullscreen || m_layoutMode == LAYOUT_MONOCLE) {
        int target = (m_focusedWin >= 0) ? m_focusedWin : m_wsOrder[m_currentWs][0];
        if (target >= 0 && m_windows[target].active && m_windows[target].bounds.contains(x, y)) {
            return target;
        }
        return -1;
    }

for (int i = 0; i < count; ++i) {
int idx = m_wsOrder[m_currentWs][i];
if (m_windows[idx].active && m_windows[idx].bounds.contains(x, y)) {
return idx;
}
}
return -1;
}
bool WindowManager::handlePointerMove(int16_t x, int16_t y) {
// Hyprland-style focus-follows-mouse on tiled panes
int hovered = windowAt(x, y);
if (hovered >= 0 && hovered != m_focusedWin) {
focusWindow(hovered);
return true;
}
return false;
}
bool WindowManager::handlePointerClick(int16_t x, int16_t y) {
int hit = windowAt(x, y);
if (hit < 0) return false;
focusWindow(hit);
WindowNode& w = m_windows[hit];
// Check [X] close button in titlebar
if (w.closeBtnBounds.contains(x, y)) {
closeWindow(hit);
return true;
}
// Forward click into client area if inside contentBounds
if (w.contentBounds.contains(x, y)) {
AppManager::handleClick(
w.appType,
w.appSlot,
static_cast<int16_t>(x - w.contentBounds.x),
static_cast<int16_t>(y - w.contentBounds.y),
w.contentBounds.w,
w.contentBounds.h
);
w.dirty = true;
return true;
}
return true;
}
void WindowManager::markAllVisibleDirty() {
int count = m_wsCount[m_currentWs];
for (int i = 0; i < count; ++i) {
int idx = m_wsOrder[m_currentWs][i];
if (m_windows[idx].active && !m_windows[idx].bounds.isEmpty()) {
m_windows[idx].dirty = true;
m_windows[idx].borderDirty = true;
}
}
}
void WindowManager::markRegionDirty(const Rect& area) {
if (area.isEmpty()) return;
// Restore wallpaper for any uncovered gap portion in this area
m_bgDirtyRect = m_bgDirtyRect.united(area);
int count = m_wsCount[m_currentWs];
for (int i = 0; i < count; ++i) {
int idx = m_wsOrder[m_currentWs][i];
if (m_windows[idx].active && !m_windows[idx].bounds.isEmpty()) {
if (!m_windows[idx].bounds.intersected(area).isEmpty()) {
m_windows[idx].dirty = true;
m_windows[idx].borderDirty = true;
}
}
}
}
void WindowManager::drawWindowFrame(WindowNode& win, bool isFocused) {
if (win.bounds.isEmpty()) return;
const ThemePalette& pal = THEMES[m_cfg ? m_cfg->theme : THEME_MOCHA];
int16_t border = m_cfg ? m_cfg->borderSize : 2;
uint16_t borderColor = isFocused ? pal.borderActive : pal.borderInactive;
uint16_t titleBg = isFocused ? pal.bgOverlay : pal.bgSurface;
uint16_t titleFg = isFocused ? pal.textPrimary : pal.textMuted;
// 1. Hyprland outer border
if (border > 0) {
drawRoundedBorder(win.bounds, border, borderColor);
}
// 2. Slim title bar
Rect titleRect(
static_cast<int16_t>(win.bounds.x + border),
static_cast<int16_t>(win.bounds.y + border),
static_cast<int16_t>(win.bounds.w - 2 * border),
TITLE_BAR_H
);
fillRectSafe(titleRect, titleBg);
// Focus dot indicator
uint16_t dotColor = isFocused ? pal.accentPrimary : pal.textMuted;
fillRectSafe(Rect(titleRect.x + 4, titleRect.y + 5, 4, 4), dotColor);
// Window title (clipped to fit before close button)
char shortTitle[20];
int maxChars = (titleRect.w - 26) / 7;
if (maxChars < 3) maxChars = 3;
if (maxChars > 19) maxChars = 19;
strCopy(shortTitle, win.title, static_cast<size_t>(maxChars + 1));
drawSmallText(shortTitle, static_cast<int16_t>(titleRect.x + 11), static_cast<int16_t>(titleRect.y + 1), titleFg, titleBg);
// Close [X] button pill
fillRoundedRect(win.closeBtnBounds, isFocused ? pal.danger : pal.bgBase);
drawSmallText("x", static_cast<int16_t>(win.closeBtnBounds.x + 3), static_cast<int16_t>(win.closeBtnBounds.y - 1),
isFocused ? pal.bgBase : pal.textMuted,
isFocused ? pal.danger : pal.bgBase);
}
void WindowManager::render(bool forceAll) {
// 1. Repaint dirty wallpaper regions (gaps / closed windows)
if (forceAll) {
WallpaperRenderer::drawRect(
Rect(0, WORKAREA_Y, SCREEN_W, WORKAREA_H),
m_cfg ? m_cfg->wallpaper : WP_IOS27,
m_cfg ? m_cfg->theme : THEME_MOCHA
);
m_bgDirtyRect = Rect(0, 0, 0, 0);
} else if (hasBgDirty()) {
Rect dirtyBg = consumeBgDirty().intersected(Rect(0, WORKAREA_Y, SCREEN_W, WORKAREA_H));
if (!dirtyBg.isEmpty()) {
WallpaperRenderer::drawRect(
dirtyBg,
m_cfg ? m_cfg->wallpaper : WP_IOS27,
m_cfg ? m_cfg->theme : THEME_MOCHA
);
}
}
// 2. Render visible windows on current workspace
int count = m_wsCount[m_currentWs];
for (int i = 0; i < count; ++i) {
int idx = m_wsOrder[m_currentWs][i];
WindowNode& w = m_windows[idx];
if (!w.active || w.bounds.isEmpty()) continue;
bool isFocused = (idx == m_focusedWin);
if (forceAll || w.dirty || w.borderDirty) {
drawWindowFrame(w, isFocused);
w.borderDirty = false;
}
if (forceAll || w.dirty) {
AppManager::renderApp(
w.appType,
w.appSlot,
w.contentBounds,
isFocused,
m_cfg ? *m_cfg : SystemConfig()
);
w.dirty = false;
}
}
}
} // namespace OS
