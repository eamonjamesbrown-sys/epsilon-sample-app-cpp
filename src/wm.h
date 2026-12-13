
#ifndef WM_H
#define WM_H

#include "config.h"

namespace OS {

enum AppType : uint8_t {
    APP_NONE = 0,
    APP_EDITOR = 1,
    APP_FILES = 2,
    APP_VIEWER = 3,
    APP_TERMINAL = 4
};

enum LayoutMode : uint8_t {
    LAYOUT_MASTER_STACK = 0,
    LAYOUT_MONOCLE = 1
};

struct WindowNode {
    bool active = false;
    uint8_t workspace = 0;
    AppType appType = APP_NONE;
    uint8_t appSlot = 0;       // Index into per-app state pool
    char title[24] = {0};

    Rect bounds;               // Outer window rectangle including border
    Rect contentBounds;        // Inner app client rectangle
    Rect closeBtnBounds;       // Top-right [X] button hit target

    bool dirty = true;         // Needs full window + app content redraw
    bool borderDirty = true;   // Needs only border/titlebar focus refresh
};

class WindowManager {
public:
    void init(SystemConfig* cfg);

    // Window lifecycle
    int openWindow(AppType type, const char* title, uint8_t workspace, uint8_t appSlot = 0);
    int openWindowOnCurrent(AppType type, const char* title, uint8_t appSlot = 0);
    void closeWindow(int winIdx);
    void closeFocused();

    // Workspace & Layout actions
    void switchWorkspace(uint8_t ws);
    uint8_t currentWorkspace() const { return m_currentWs; }
    bool isWorkspaceOccupied(uint8_t ws) const;

    void focusWindow(int winIdx);
    void focusNext();
    void swapMaster();
    void toggleFullscreen();
    void cycleLayout();
    LayoutMode layoutMode() const { return m_layoutMode; }
    bool isFullscreen() const { return m_fullscreen; }

    // Recalculate tile geometries for the active workspace
    void relayout(bool markAllDirty = true);

    // Hit-testing & pointer interaction
    int windowAt(int16_t x, int16_t y) const;
    bool handlePointerMove(int16_t x, int16_t y);
    bool handlePointerClick(int16_t x, int16_t y);

    // Rendering
    void render(bool forceAll = false);
    void markAllVisibleDirty();
    void markRegionDirty(const Rect& area);

    // Accessors
    int focusedWindow() const { return m_focusedWin; }
    WindowNode* getWindow(int idx);
    const WindowNode* getWindow(int idx) const;
    int countWindowsOnWorkspace(uint8_t ws) const;
    int totalOpenWindows() const;

    // Background dirty rect accumulator (for gaps & closed windows)
    bool hasBgDirty() const { return !m_bgDirtyRect.isEmpty(); }
    Rect consumeBgDirty() {
        Rect r = m_bgDirtyRect;
        m_bgDirtyRect = Rect(0, 0, 0, 0);
        return r;
    }

private:
    SystemConfig* m_cfg = nullptr;
    WindowNode m_windows[MAX_WINDOWS];

    // Ordered list of window indices per workspace (index 0 = Master)
    int m_wsOrder[MAX_WORKSPACES][MAX_WINDOWS_PER_WS];
    int m_wsCount[MAX_WORKSPACES];

    uint8_t m_currentWs = 0;
    int m_focusedWin = -1;
    LayoutMode m_layoutMode = LAYOUT_MASTER_STACK;
    bool m_fullscreen = false;
    Rect m_bgDirtyRect;

    void drawWindowFrame(WindowNode& win, bool isFocused);
    void removeFromWsOrder(uint8_t ws, int winIdx);
};

} // namespace OS

#endif // WM_H
