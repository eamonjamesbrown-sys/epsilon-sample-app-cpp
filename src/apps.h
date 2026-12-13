
#ifndef APPS_H
#define APPS_H

#include "config.h"
#include "wm.h"

namespace OS {

class AppManager {
public:
    static void init(WindowManager* wm, SystemConfig* cfg);

    // Allocates an available state slot for the given app type and returns its slot index
    static uint8_t createInstance(AppType type, int presetId = 0);
    static void onWindowClosed(AppType type, uint8_t slot);

    // Renders the app inside its tiled content rectangle
    static void renderApp(AppType type, uint8_t slot, const Rect& bounds, bool isFocused, const SystemConfig& cfg);

    // Pointer click inside contentBounds (local coordinates lx, ly)
    static void handleClick(AppType type, uint8_t slot, int16_t lx, int16_t ly, int16_t w, int16_t h);

    // Keyboard / keypad input when this window is focused; returns true if window needs redraw
    static bool handleKey(AppType type, uint8_t slot, EADK::Keyboard::State keys, EADK::Keyboard::State prevKeys);

private:
    static WindowManager* s_wm;
    static SystemConfig* s_cfg;

    // ------------------------------------------------------------------------
    // 1. Text Editor State (up to 4 instances)
    // ------------------------------------------------------------------------
    struct EditorState {
        bool inUse = false;
        char fileName[20] = {0};
        char buffer[512] = {0};
        int length = 0;
        int cursor = 0;
        int scrollLine = 0;
        bool alphaMode = true;
    };
    static EditorState s_editors[4];

    static void loadEditorPreset(EditorState& ed, int presetId);
    static void renderEditor(EditorState& ed, const Rect& r, bool focused, const ThemePalette& pal);
    static bool keyEditor(EditorState& ed, EADK::Keyboard::State keys, EADK::Keyboard::State prevKeys);

    // ------------------------------------------------------------------------
    // 2. File Manager State (up to 2 instances)
    // ------------------------------------------------------------------------
    struct FileManagerState {
        bool inUse = false;
        int selectedIdx = 0;
    };
    static FileManagerState s_files[2];

    static void renderFiles(FileManagerState& fm, const Rect& r, bool focused, const ThemePalette& pal);
    static void clickFiles(FileManagerState& fm, int16_t lx, int16_t ly, int16_t w, int16_t h);
    static bool keyFiles(FileManagerState& fm, EADK::Keyboard::State keys, EADK::Keyboard::State prevKeys);
    static void openVirtualFile(int fileIdx);

    // ------------------------------------------------------------------------
    // 3. Image Viewer State (up to 2 instances)
    // ------------------------------------------------------------------------
    struct ViewerState {
        bool inUse = false;
        int artId = 0; // 0: Hyprland Prism, 1: Orbital Rocket, 2: Cyber Grid
        int zoom = 2;  // 1..4
        int16_t panX = 0;
        int16_t panY = 0;
    };
    static ViewerState s_viewers[2];

    static void renderViewer(ViewerState& vw, const Rect& r, bool focused, const ThemePalette& pal);
    static void clickViewer(ViewerState& vw, int16_t lx, int16_t ly, int16_t w, int16_t h);
    static bool keyViewer(ViewerState& vw, EADK::Keyboard::State keys, EADK::Keyboard::State prevKeys);

    // ------------------------------------------------------------------------
    // 4. Terminal / Calc State (up to 4 instances)
    // ------------------------------------------------------------------------
    struct TermState {
        bool inUse = false;
        char lines[10][36];
        int lineCount = 0;
        char input[32] = {0};
        int inputLen = 0;
    };
    static TermState s_terms[4];

    static void termPushLine(TermState& tm, const char* text);
    static void termExec(TermState& tm, const char* cmd);
    static void renderTerm(TermState& tm, const Rect& r, bool focused, const ThemePalette& pal);
    static void clickTerm(TermState& tm, int16_t lx, int16_t ly, int16_t w, int16_t h);
    static bool keyTerm(TermState& tm, EADK::Keyboard::State keys, EADK::Keyboard::State prevKeys);
    static int32_t evalMathExpr(const char* expr, bool& ok);
};

} // namespace OS

#endif // APPS_H
