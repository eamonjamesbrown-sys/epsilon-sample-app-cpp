#include "config.h"
#include "wallpapers.h"
#include "wm.h"
#include "apps.h"
#include "ui.h"

// ============================================================================
// NumWorks External App Metadata (.rodata symbols required by nwlink / web installer)
// ============================================================================
extern "C" {
    extern const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name")));
    const char eadk_app_name[] = "CaelestiaOS";

    extern const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level")));
    const uint32_t eadk_api_level = 0;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    using namespace OS;

    SystemConfig cfg;
    WindowManager wm;
    DesktopUI ui;

    wm.init(&cfg);
    AppManager::init(&wm, &cfg);
    ui.init(&cfg, &wm);

    // Spawn two starter tiled windows on Workspace 1 (Master-Stack 50/50 split)
    uint8_t termSlot = AppManager::createInstance(APP_TERMINAL, 0);
    wm.openWindow(APP_TERMINAL, "Terminal", 0, termSlot);

    uint8_t fileSlot = AppManager::createInstance(APP_FILES, 0);
    wm.openWindow(APP_FILES, "Files", 0, fileSlot);

    // Initial full draw (only happens once at boot)
    wm.render(true);
    ui.render(true);

    EADK::Keyboard::State prevKeys = EADK::Keyboard::scan();
    uint8_t dpadHoldTicks = 0;
    bool running = true;

    while (running) {
        EADK::Keyboard::State keys = EADK::Keyboard::scan();

        auto justPressed = [&](EADK::Keyboard::Key k) {
            return keys.keyDown(k) && !prevKeys.keyDown(k);
        };

        // --------------------------------------------------------------------
        // 1. Directional Pad Virtual Mouse Movement with Hold Acceleration
        // --------------------------------------------------------------------
        int16_t dirX = 0;
        int16_t dirY = 0;
        if (keys.keyDown(EADK::Keyboard::Key::Left))  dirX -= 1;
        if (keys.keyDown(EADK::Keyboard::Key::Right)) dirX += 1;
        if (keys.keyDown(EADK::Keyboard::Key::Up))    dirY -= 1;
        if (keys.keyDown(EADK::Keyboard::Key::Down))  dirY += 1;

        if (dirX != 0 || dirY != 0) {
            if (dpadHoldTicks < 30) ++dpadHoldTicks;
            int16_t accel = (dpadHoldTicks > 14) ? 3 : ((dpadHoldTicks > 6) ? 2 : 1);
            int16_t step = static_cast<int16_t>(cfg.cursorSpeed * accel);
            ui.moveCursor(static_cast<int16_t>(dirX * step), static_cast<int16_t>(dirY * step));
        } else {
            dpadHoldTicks = 0;
        }

        // --------------------------------------------------------------------
        // 2. Left Click via OK Button
        // --------------------------------------------------------------------
        if (justPressed(EADK::Keyboard::Key::OK)) {
            int16_t cx = ui.cursorX();
            int16_t cy = ui.cursorY();

            bool requestExit = false;
            bool consumed = ui.handleClick(cx, cy, requestExit);
            if (requestExit) {
                running = false;
            } else if (!consumed && cy >= WORKAREA_Y) {
                if (wm.handlePointerClick(cx, cy)) {
                    ui.markTopBarDirty();
                }
            }
        }

        // --------------------------------------------------------------------
        // 3. Hyprland WM Keyboard Shortcuts (Toolbox / Shift / Var / Back)
        // --------------------------------------------------------------------
        // Toolbox: Swap active window with Master
        if (justPressed(EADK::Keyboard::Key::Toolbox)) {
            wm.swapMaster();
            ui.markOverlayDirty();
        }
        // Shift: Cycle focus to next tiled window
        if (justPressed(EADK::Keyboard::Key::Shift)) {
            wm.focusNext();
            ui.markOverlayDirty();
        }
        // Var: Toggle Fullscreen / Monocle on focused tile
        if (justPressed(EADK::Keyboard::Key::Var)) {
            wm.toggleFullscreen();
            ui.markTopBarDirty();
            ui.markOverlayDirty();
        }
        // Back: Close focused window (or exit if no windows are open)
        if (justPressed(EADK::Keyboard::Key::Back)) {
            if (wm.focusedWindow() >= 0) {
                wm.closeFocused();
                ui.markTopBarDirty();
                ui.markOverlayDirty();
            } else {
                running = false;
            }
        }
        // Home / OnOff: Cleanly exit back to NumWorks launcher
        if (justPressed(EADK::Keyboard::Key::Home)) {
            running = false;
        }

        // --------------------------------------------------------------------
        // 4. Forward Keypad Typing to Focused Window's App
        // --------------------------------------------------------------------
        int fIdx = wm.focusedWindow();
        if (fIdx >= 0) {
            WindowNode* fw = wm.getWindow(fIdx);
            if (fw && AppManager::handleKey(fw->appType, fw->appSlot, keys, prevKeys)) {
                fw->dirty = true;
                ui.markOverlayDirty();
            }
        }

        // --------------------------------------------------------------------
        // 5. Dirty-Rectangle Render Pass (Cursor-Safe, Zero Flicker)
        // --------------------------------------------------------------------
        ui.tickClock();

        // Hide cursor only if background or window tiles actually need repainting
        bool wmHasWork = wm.hasBgDirty();
        for (int i = 0; i < MAX_WINDOWS && !wmHasWork; ++i) {
            const WindowNode* w = wm.getWindow(i);
            if (w && (w->dirty || w->borderDirty)) {
                wmHasWork = true;
            }
        }

        if (wmHasWork) {
            ui.hideCursor();
            wm.render(false);
            ui.markOverlayDirty();
        }

        ui.render(false);

        prevKeys = keys;
        EADK::Timing::msleep(20);
    }

    return 0;
}
