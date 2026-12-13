
#include "apps.h"

namespace OS {

WindowManager* AppManager::s_wm = nullptr;
SystemConfig* AppManager::s_cfg = nullptr;

AppManager::EditorState AppManager::s_editors[4];
AppManager::FileManagerState AppManager::s_files[2];
AppManager::ViewerState AppManager::s_viewers[2];
AppManager::TermState AppManager::s_terms[4];

void AppManager::init(WindowManager* wm, SystemConfig* cfg) {
    s_wm = wm;
    s_cfg = cfg;
    for (int i = 0; i < 4; ++i) s_editors[i].inUse = false;
    for (int i = 0; i < 2; ++i) s_files[i].inUse = false;
    for (int i = 0; i < 2; ++i) s_viewers[i].inUse = false;
    for (int i = 0; i < 4; ++i) s_terms[i].inUse = false;
}

uint8_t AppManager::createInstance(AppType type, int presetId) {
    switch (type) {
        case APP_EDITOR: {
            for (uint8_t i = 0; i < 4; ++i) {
                if (!s_editors[i].inUse) {
                    s_editors[i].inUse = true;
                    s_editors[i].scrollLine = 0;
                    s_editors[i].alphaMode = true;
                    loadEditorPreset(s_editors[i], presetId);
                    return i;
                }
            }
            return 0;
        }
        case APP_FILES: {
            for (uint8_t i = 0; i < 2; ++i) {
                if (!s_files[i].inUse) {
                    s_files[i].inUse = true;
                    s_files[i].selectedIdx = 0;
                    return i;
                }
            }
            return 0;
        }
        case APP_VIEWER: {
            for (uint8_t i = 0; i < 2; ++i) {
                if (!s_viewers[i].inUse) {
                    s_viewers[i].inUse = true;
                    s_viewers[i].artId = presetId % 3;
                    s_viewers[i].zoom = 2;
                    s_viewers[i].panX = 0;
                    s_viewers[i].panY = 0;
                    return i;
                }
            }
            return 0;
        }
        case APP_TERMINAL: {
            for (uint8_t i = 0; i < 4; ++i) {
                if (!s_terms[i].inUse) {
                    s_terms[i].inUse = true;
                    s_terms[i].lineCount = 0;
                    s_terms[i].inputLen = 0;
                    s_terms[i].input[0] = '\0';
                    termPushLine(s_terms[i], "CaelestiaOS v1.0");
                    termPushLine(s_terms[i], "Type math or 'help'");
                    return i;
                }
            }
            return 0;
        }
        default:
            return 0;
    }
}

void AppManager::onWindowClosed(AppType type, uint8_t slot) {
    switch (type) {
        case APP_EDITOR:   if (slot < 4) s_editors[slot].inUse = false; break;
        case APP_FILES:    if (slot < 2) s_files[slot].inUse = false; break;
        case APP_VIEWER:   if (slot < 2) s_viewers[slot].inUse = false; break;
        case APP_TERMINAL: if (slot < 4) s_terms[slot].inUse = false; break;
        default: break;
    }
}

void AppManager::renderApp(AppType type, uint8_t slot, const Rect& bounds, bool isFocused, const SystemConfig& cfg) {
    if (bounds.isEmpty()) return;
    const ThemePalette& pal = THEMES[cfg.theme < THEME_COUNT ? cfg.theme : THEME_MOCHA];
    fillRectSafe(bounds, pal.bgBase);

    switch (type) {
        case APP_EDITOR:
            if (slot < 4) renderEditor(s_editors[slot], bounds, isFocused, pal);
            break;
        case APP_FILES:
            if (slot < 2) renderFiles(s_files[slot], bounds, isFocused, pal);
            break;
        case APP_VIEWER:
            if (slot < 2) renderViewer(s_viewers[slot], bounds, isFocused, pal);
            break;
        case APP_TERMINAL:
            if (slot < 4) renderTerm(s_terms[slot], bounds, isFocused, pal);
            break;
        default:
            break;
    }
}

void AppManager::handleClick(AppType type, uint8_t slot, int16_t lx, int16_t ly, int16_t w, int16_t h) {
    switch (type) {
        case APP_EDITOR:
            if (slot < 4 && ly < 14) {
                s_editors[slot].alphaMode = !s_editors[slot].alphaMode;
            }
            break;
        case APP_FILES:
            if (slot < 2) clickFiles(s_files[slot], lx, ly, w, h);
            break;
        case APP_VIEWER:
            if (slot < 2) clickViewer(s_viewers[slot], lx, ly, w, h);
            break;
        case APP_TERMINAL:
            if (slot < 4) clickTerm(s_terms[slot], lx, ly, w, h);
            break;
        default:
            break;
    }
}

bool AppManager::handleKey(AppType type, uint8_t slot, EADK::Keyboard::State keys, EADK::Keyboard::State prevKeys) {
    switch (type) {
        case APP_EDITOR:
            return (slot < 4) ? keyEditor(s_editors[slot], keys, prevKeys) : false;
        case APP_FILES:
            return (slot < 2) ? keyFiles(s_files[slot], keys, prevKeys) : false;
        case APP_VIEWER:
            return (slot < 2) ? keyViewer(s_viewers[slot], keys, prevKeys) : false;
        case APP_TERMINAL:
            return (slot < 4) ? keyTerm(s_terms[slot], keys, prevKeys) : false;
        default:
            return false;
    }
}

// ============================================================================
// Keypad Character Mapping Helper (NumWorks Keypad)
// ============================================================================
static char mapKeypadChar(EADK::Keyboard::State keys, EADK::Keyboard::State prevKeys, bool alphaMode) {
    auto justPressed = [&](EADK::Keyboard::Key k) {
        return keys.keyDown(k) && !prevKeys.keyDown(k);
    };

    if (justPressed(EADK::Keyboard::Key::Zero))  return alphaMode ? ' ' : '0';
    if (justPressed(EADK::Keyboard::Key::One))   return alphaMode ? 'w' : '1';
    if (justPressed(EADK::Keyboard::Key::Two))   return alphaMode ? 'x' : '2';
    if (justPressed(EADK::Keyboard::Key::Three)) return alphaMode ? 'y' : '3';
    if (justPressed(EADK::Keyboard::Key::Four))  return alphaMode ? 'r' : '4';
    if (justPressed(EADK::Keyboard::Key::Five))  return alphaMode ? 's' : '5';
    if (justPressed(EADK::Keyboard::Key::Six))   return alphaMode ? 't' : '6';
    if (justPressed(EADK::Keyboard::Key::Seven)) return alphaMode ? 'm' : '7';
    if (justPressed(EADK::Keyboard::Key::Eight)) return alphaMode ? 'n' : '8';
    if (justPressed(EADK::Keyboard::Key::Nine))  return alphaMode ? 'o' : '9';

    if (justPressed(EADK::Keyboard::Key::Plus))           return '+';
    if (justPressed(EADK::Keyboard::Key::Minus))          return '-';
    if (justPressed(EADK::Keyboard::Key::Multiplication)) return '*';
    if (justPressed(EADK::Keyboard::Key::Division))       return '/';
    if (justPressed(EADK::Keyboard::Key::LeftParenthesis))  return '(';
    if (justPressed(EADK::Keyboard::Key::RightParenthesis)) return ')';
    if (justPressed(EADK::Keyboard::Key::Dot))            return '.';
    if (justPressed(EADK::Keyboard::Key::Exp))            return 'a';
    if (justPressed(EADK::Keyboard::Key::Ln))             return 'b';
    if (justPressed(EADK::Keyboard::Key::Log))            return 'c';
    if (justPressed(EADK::Keyboard::Key::Imaginary))      return 'd';
    if (justPressed(EADK::Keyboard::Key::Comma))          return 'e';
    if (justPressed(EADK::Keyboard::Key::Power))          return 'f';
    if (justPressed(EADK::Keyboard::Key::Sine))           return 'g';
    if (justPressed(EADK::Keyboard::Key::Cosine))         return 'h';
    if (justPressed(EADK::Keyboard::Key::Tangent))        return 'i';
    if (justPressed(EADK::Keyboard::Key::Pi))             return 'p';
    if (justPressed(EADK::Keyboard::Key::Sqrt))           return 'q';
    if (justPressed(EADK::Keyboard::Key::Square))         return 'u';
    if (justPressed(EADK::Keyboard::Key::Ee))             return 'z';

    return '\0';
}

// ============================================================================
// 1. Text Editor Implementation
// ============================================================================
void AppManager::loadEditorPreset(EditorState& ed, int presetId) {
    if (presetId == 1) {
        strCopy(ed.fileName, "hyprland.conf", sizeof(ed.fileName));
        strCopy(ed.buffer,
            "# Hyprland Config\n"
            "gaps_in = 4\n"
            "gaps_out = 4\n"
            "border_size = 2\n"
            "layout = dwindle\n"
            "focus_on_hover = 1",
            sizeof(ed.buffer));
    } else if (presetId == 2) {
        strCopy(ed.fileName, "todo.txt", sizeof(ed.fileName));
        strCopy(ed.buffer,
            "Mission Checklist:\n"
            "- Build .nwa shell\n"
            "- Test tiling WM\n"
            "- Zero heap leaks\n"
            "- Orbit ready!",
            sizeof(ed.buffer));
    } else {
        strCopy(ed.fileName, "notes.txt", sizeof(ed.fileName));
        strCopy(ed.buffer,
            "Welcome to Editor!\n"
            "Use keypad to type.\n"
            "ALPHA toggles 123/abc\n"
            "EXE inserts newline.",
            sizeof(ed.buffer));
    }
    ed.length = strLen(ed.buffer);
    ed.cursor = ed.length;
}

void AppManager::renderEditor(EditorState& ed, const Rect& r, bool focused, const ThemePalette& pal) {
    // Sub-toolbar
    Rect bar(r.x, r.y, r.w, 13);
    fillRectSafe(bar, pal.bgSurface);
    drawSmallText(ed.fileName, static_cast<int16_t>(r.x + 3), static_cast<int16_t>(r.y + 1), pal.textPrimary, pal.bgSurface);

    const char* modeStr = ed.alphaMode ? "[ABC]" : "[123]";
    int16_t modeX = static_cast<int16_t>(r.x + r.w - 38);
    if (modeX > r.x + 40) {
        drawSmallText(modeStr, modeX, static_cast<int16_t>(r.y + 1), pal.accentPrimary, pal.bgSurface);
    }

    int16_t textY = static_cast<int16_t>(r.y + 15);
    int16_t maxH = static_cast<int16_t>(r.h - 16);
    int maxCols = (r.w - 6) / 7;
    int maxRows = maxH / 12;
    if (maxCols < 4 || maxRows < 1) return;

    char lineBuf[48];
    int col = 0;
    int row = 0;
    int curLine = 0;

    for (int i = 0; i <= ed.length; ++i) {
        bool isCursorPos = (i == ed.cursor);
        char ch = (i < ed.length) ? ed.buffer[i] : '\0';

if (ch == '\n' || col >= maxCols || ch == '\0') {
lineBuf[col] = '\0';
if (curLine >= ed.scrollLine && row < maxRows) {
int16_t drawY = static_cast<int16_t>(textY + row * 12);
drawSmallText(lineBuf, static_cast<int16_t>(r.x + 3), drawY, pal.textPrimary, pal.bgBase);
if (focused && isCursorPos) {
int16_t cx = static_cast<int16_t>(r.x + 3 + col * 7);
fillRectSafe(Rect(cx, drawY, 2, 10), pal.accentPrimary);
}
++row;
}
if (ch == '\0') break;
++curLine;
col = 0;
if (ch == '\n') continue;
}
if (focused && isCursorPos && curLine >= ed.scrollLine && row < maxRows) {
int16_t cx = static_cast<int16_t>(r.x + 3 + col * 7);
int16_t cy = static_cast<int16_t>(textY + row * 12);
fillRectSafe(Rect(cx, cy, 2, 10), pal.accentPrimary);
}
if (col < 46) {
lineBuf[col++] = ch;
}
}
}
bool AppManager::keyEditor(EditorState& ed, EADK::Keyboard::State keys, EADK::Keyboard::State prevKeys) {
auto justPressed = [&](EADK::Keyboard::Key k) {
return keys.keyDown(k) && !prevKeys.keyDown(k);
};
if (justPressed(EADK::Keyboard::Key::Alpha)) {
ed.alphaMode = !ed.alphaMode;
return true;
}
if (justPressed(EADK::Keyboard::Key::Backspace)) {
if (ed.cursor > 0 && ed.length > 0) {
for (int i = ed.cursor - 1; i < ed.length; ++i) {
ed.buffer[i] = ed.buffer[i + 1];
}
--ed.cursor;
--ed.length;
return true;
}
return false;
}
char ins = '\0';
if (justPressed(EADK::Keyboard::Key::EXE)) {
ins = '\n';
} else {
ins = mapKeypadChar(keys, prevKeys, ed.alphaMode);
}
if (ins != '\0' && ed.length + 1 < static_cast<int>(sizeof(ed.buffer))) {
for (int i = ed.length; i >= ed.cursor; --i) {
ed.buffer[i + 1] = ed.buffer[i];
}
ed.buffer[ed.cursor] = ins;
++ed.cursor;
++ed.length;
return true;
}
return false;
}
// ============================================================================
// 2. Virtual File Manager Implementation
// ============================================================================
struct VirtualFileEntry {
const char* name;
const char* sizeStr;
AppType targetApp;
int presetId;
};
static constexpr int VFS_COUNT = 6;
static constexpr VirtualFileEntry VFS_FILES[VFS_COUNT] = {
{ "notes.txt",     "112B", APP_EDITOR, 0 },
{ "hyprland.conf", " 98B", APP_EDITOR, 1 },
{ "todo.txt",      " 84B", APP_EDITOR, 2 },
{ "prism.art",     " 2KB", APP_VIEWER, 0 },
{ "rocket.art",    " 3KB", APP_VIEWER, 1 },
{ "grid.art",      " 2KB", APP_VIEWER, 2 }
};
void AppManager::openVirtualFile(int fileIdx) {
if (!s_wm || fileIdx < 0 || fileIdx >= VFS_COUNT) return;
const VirtualFileEntry& f = VFS_FILES[fileIdx];
uint8_t slot = createInstance(f.targetApp, f.presetId);
s_wm->openWindowOnCurrent(f.targetApp, f.name, slot);
}
void AppManager::renderFiles(FileManagerState& fm, const Rect& r, bool focused, const ThemePalette& pal) {
Rect hdr(r.x, r.y, r.w, 13);
fillRectSafe(hdr, pal.bgSurface);
drawSmallText("/home/user", static_cast<int16_t>(r.x + 3), static_cast<int16_t>(r.y + 1), pal.accentSecondary, pal.bgSurface);
int16_t y = static_cast<int16_t>(r.y + 15);
for (int i = 0; i < VFS_COUNT; ++i) {
if (y + 13 > r.y + r.h) break;
bool sel = (i == fm.selectedIdx);
uint16_t rowBg = sel ? pal.bgOverlay : pal.bgBase;
uint16_t rowFg = sel ? pal.textPrimary : pal.textMuted;
if (sel) {
fillRectSafe(Rect(r.x + 2, y, r.w - 4, 13), rowBg);
}
// File type badge color
uint16_t iconCol = (VFS_FILES[i].targetApp == APP_EDITOR) ? pal.accentPrimary : pal.success;
fillRectSafe(Rect(r.x + 4, y + 3, 6, 7), iconCol);
drawSmallText(VFS_FILES[i].name, static_cast<int16_t>(r.x + 13), static_cast<int16_t>(y + 1), rowFg, rowBg);
if (r.w >= 135) {
drawSmallText(VFS_FILES[i].sizeStr, static_cast<int16_t>(r.x + r.w - 32), static_cast<int16_t>(y + 1), pal.textMuted, rowBg);
}
y = static_cast<int16_t>(y + 14);
}
if (focused && r.h > 110) {
drawSmallText("Click or EXE to open", static_cast<int16_t>(r.x + 4), static_cast<int16_t>(r.y + r.h - 13), pal.textMuted, pal.bgBase);
}
}
void AppManager::clickFiles(FileManagerState& fm, int16_t lx, int16_t ly, int16_t w, int16_t h) {
(void)lx; (void)w; (void)h;
if (ly < 15) return;
int idx = (ly - 15) / 14;
if (idx >= 0 && idx < VFS_COUNT) {
fm.selectedIdx = idx;
openVirtualFile(idx);
}
}
bool AppManager::keyFiles(FileManagerState& fm, EADK::Keyboard::State keys, EADK::Keyboard::State prevKeys) {
auto justPressed = [&](EADK::Keyboard::Key k) {
return keys.keyDown(k) && !prevKeys.keyDown(k);
};
if (justPressed(EADK::Keyboard::Key::EXE)) {
openVirtualFile(fm.selectedIdx);
return true;
}
if (justPressed(EADK::Keyboard::Key::Plus)) {
fm.selectedIdx = (fm.selectedIdx + 1) % VFS_COUNT;
return true;
}
if (justPressed(EADK::Keyboard::Key::Minus)) {
fm.selectedIdx = (fm.selectedIdx + VFS_COUNT - 1) % VFS_COUNT;
return true;
}
return false;
}
// ============================================================================
// 3. Procedural Image Viewer Implementation
// ============================================================================
void AppManager::renderViewer(ViewerState& vw, const Rect& r, bool focused, const ThemePalette& pal) {
(void)focused;
// Toolbar
Rect bar(r.x, r.y, r.w, 14);
fillRectSafe(bar, pal.bgSurface);
const char* names[3] = { "Prism", "Rocket", "Grid" };
drawSmallText(names[vw.artId % 3], static_cast<int16_t>(r.x + 3), static_cast<int16_t>(r.y + 1), pal.textPrimary, pal.bgSurface);
char zoomStr[8] = "x1";
zoomStr[1] = static_cast<char>('0' + vw.zoom);
if (r.w >= 95) {
drawSmallText("[<] [>] [-][+]", static_cast<int16_t>(r.x + r.w - 98), static_cast<int16_t>(r.y + 1), pal.accentPrimary, pal.bgSurface);
} else {
drawSmallText(zoomStr, static_cast<int16_t>(r.x + r.w - 18), static_cast<int16_t>(r.y + 1), pal.accentPrimary, pal.bgSurface);
}
Rect canvas(r.x, static_cast<int16_t>(r.y + 14), r.w, static_cast<int16_t>(r.h - 14));
if (canvas.isEmpty()) return;
int16_t cx = static_cast<int16_t>(canvas.x + canvas.w / 2 + vw.panX);
int16_t cy = static_cast<int16_t>(canvas.y + canvas.h / 2 + vw.panY);
int16_t s = static_cast<int16_t>(vw.zoom * 6);
if (vw.artId == 0) {
// Procedural Hyprland Diamond Prism
for (int16_t dy = -s * 2; dy <= s * 2; ++dy) {
int16_t halfW = static_cast<int16_t>((s * 2) - (dy < 0 ? -dy : dy));
uint8_t grad = static_cast<uint8_t>(((dy + s * 2) * 255) / (s * 4 + 1));
uint16_t col = lerpColor(pal.accentPrimary, pal.accentSecondary, grad);
Rect scan(static_cast<int16_t>(cx - halfW), static_cast<int16_t>(cy + dy), static_cast<int16_t>(halfW * 2), 1);
fillRectSafe(scan.intersected(canvas), col);
}
// Inner core cutout
int16_t inner = s / 2;
fillRectSafe(Rect(cx - inner, cy - inner, inner * 2, inner * 2).intersected(canvas), pal.bgBase);
} else if (vw.artId == 1) {
// Procedural Orbital Rocket Sprite
int16_t bodyW = s;
int16_t bodyH = s * 2;
// Nose cone
for (int16_t i = 0; i < bodyW; ++i) {
int16_t wRow = i + 1;
Rect nose(cx - wRow / 2, cy - bodyH / 2 - bodyW + i, wRow, 1);
fillRectSafe(nose.intersected(canvas), pal.danger);
}
// Fuselage
fillRectSafe(Rect(cx - bodyW / 2, cy - bodyH / 2, bodyW, bodyH).intersected(canvas), pal.textPrimary);
// Porthole window
fillRectSafe(Rect(cx - bodyW / 4, cy - bodyH / 4, bodyW / 2, bodyW / 2).intersected(canvas), pal.accentSecondary);
// Fins
fillRectSafe(Rect(cx - bodyW, cy + bodyH / 4, bodyW / 2, bodyH / 3).intersected(canvas), pal.accentPrimary);
fillRectSafe(Rect(cx + bodyW / 2, cy + bodyH / 4, bodyW / 2, bodyH / 3).intersected(canvas), pal.accentPrimary);
// Exhaust flame
fillRectSafe(Rect(cx - bodyW / 3, cy + bodyH / 2, (bodyW * 2) / 3, s).intersected(canvas), rgb565(255, 190, 50));
} else {
// Procedural Neon Perspective Grid
int16_t step = static_cast<int16_t>(vw.zoom * 8);
for (int16_t gx = canvas.x; gx < canvas.x + canvas.w; gx = static_cast<int16_t>(gx + step)) {
fillRectSafe(Rect(gx, canvas.y, 1, canvas.h), pal.bgOverlay);
}
for (int16_t gy = canvas.y; gy < canvas.y + canvas.h; gy = static_cast<int16_t>(gy + step)) {
fillRectSafe(Rect(canvas.x, gy, canvas.w, 1), pal.accentPrimary);
}
}
}
void AppManager::clickViewer(ViewerState& vw, int16_t lx, int16_t ly, int16_t w, int16_t h) {
if (ly < 15) {
if (lx > w - 25) {
if (vw.zoom < 4) ++vw.zoom;
} else if (lx > w - 50) {
if (vw.zoom > 1) --vw.zoom;
} else {
vw.artId = (vw.artId + 1) % 3;
vw.panX = 0;
vw.panY = 0;
}
return;
}
// Clicking canvas pans toward clicked quadrant
vw.panX = static_cast<int16_t>(vw.panX + (w / 2 - lx) / 3);
vw.panY = static_cast<int16_t>(vw.panY + (h / 2 - ly) / 3);
}
bool AppManager::keyViewer(ViewerState& vw, EADK::Keyboard::State keys, EADK::Keyboard::State prevKeys) {
auto justPressed = [&](EADK::Keyboard::Key k) {
return keys.keyDown(k) && !prevKeys.keyDown(k);
};
if (justPressed(EADK::Keyboard::Key::Plus)) {
if (vw.zoom < 4) ++vw.zoom;
return true;
}
if (justPressed(EADK::Keyboard::Key::Minus)) {
if (vw.zoom > 1) --vw.zoom;
return true;
}
if (justPressed(EADK::Keyboard::Key::EXE)) {
vw.artId = (vw.artId + 1) % 3;
vw.panX = 0;
vw.panY = 0;
return true;
}
return false;
}
// ============================================================================
// 4. Terminal & Math Evaluator Implementation
// ============================================================================
void AppManager::termPushLine(TermState& tm, const char* text) {
if (tm.lineCount < 10) {
strCopy(tm.lines[tm.lineCount++], text, 36);
} else {
for (int i = 0; i < 9; ++i) {
strCopy(tm.lines[i], tm.lines[i + 1], 36);
}
strCopy(tm.lines[9], text, 36);
}
}
// Recursive descent integer calculator (zero-heap)
struct ExprParser {
const char* s;
int pos;
bool ok;
void skipSpaces() {
while (s[pos] == ' ') ++pos;
}
int32_t parseExpr() {
int32_t v = parseTerm();
while (ok) {
skipSpaces();
char op = s[pos];
if (op == '+' || op == '-') {
++pos;
int32_t rhs = parseTerm();
v = (op == '+') ? (v + rhs) : (v - rhs);
} else {
break;
}
}
return v;
}
int32_t parseTerm() {
int32_t v = parseFactor();
while (ok) {
skipSpaces();
char op = s[pos];
if (op == '*' || op == '/') {
++pos;
int32_t rhs = parseFactor();
if (op == '*') {
v *= rhs;
} else {
if (rhs == 0) { ok = false; return 0; }
v /= rhs;
}
} else {
break;
}
}
return v;
}
int32_t parseFactor() {
skipSpaces();
if (s[pos] == '-') {
++pos;
return -parseFactor();
}
if (s[pos] == '(') {
++pos;
int32_t v = parseExpr();
skipSpaces();
if (s[pos] == ')') ++pos;
else ok = false;
return v;
}
if (s[pos] >= '0' && s[pos] <= '9') {
int32_t num = 0;
while (s[pos] >= '0' && s[pos] <= '9') {
num = num * 10 + (s[pos] - '0');
++pos;
}
return num;
}
ok = false;
return 0;
}
};
int32_t AppManager::evalMathExpr(const char* expr, bool& ok) {
ExprParser p{expr, 0, true};
int32_t res = p.parseExpr();
p.skipSpaces();
if (p.s[p.pos] != '\0') p.ok = false;
ok = p.ok;
return res;
}
static bool strEq(const char* a, const char* b) {
int i = 0;
while (a[i] != '\0' && b[i] != '\0') {
if (a[i] != b[i]) return false;
++i;
}
return a[i] == b[i];
}
void AppManager::termExec(TermState& tm, const char* cmd) {
char promptLine[36] = "> ";
strAppend(promptLine, cmd, sizeof(promptLine));
termPushLine(tm, promptLine);
if (cmd[0] == '\0') return;
if (strEq(cmd, "help")) {
termPushLine(tm, "cmds: sys clear 2+2*5");
} else if (strEq(cmd, "clear")) {
tm.lineCount = 0;
} else if (strEq(cmd, "sys")) {
char info[36] = "Wins: ";
char num[8];
intToStr(s_wm ? s_wm->totalOpenWindows() : 0, num, sizeof(num));
strAppend(info, num, sizeof(info));
strAppend(info, "/12 Heap: 0B", sizeof(info));
termPushLine(tm, info);
} else {
bool ok = false;
int32_t ans = evalMathExpr(cmd, ok);
if (ok) {
char out[36] = "= ";
char num[16];
intToStr(ans, num, sizeof(num));
strAppend(out, num, sizeof(out));
termPushLine(tm, out);
} else {
termPushLine(tm, "Unknown cmd/expr");
}
}
}
void AppManager::renderTerm(TermState& tm, const Rect& r, bool focused, const ThemePalette& pal) {
int maxLines = (r.h - 16) / 12;
if (maxLines < 1) maxLines = 1;
int start = (tm.lineCount > maxLines) ? (tm.lineCount - maxLines) : 0;
int16_t y = static_cast<int16_t>(r.y + 2);
for (int i = start; i < tm.lineCount; ++i) {
uint16_t col = (tm.lines[i][0] == '=') ? pal.success : pal.textPrimary;
drawSmallText(tm.lines[i], static_cast<int16_t>(r.x + 3), y, col, pal.bgBase);
y = static_cast<int16_t>(y + 12);
}
// Active prompt line at bottom
int16_t promptY = static_cast<int16_t>(r.y + r.h - 13);
fillRectSafe(Rect(r.x, promptY - 1, r.w, 14), pal.bgSurface);
char pLine[36] = "$ ";
strAppend(pLine, tm.input, sizeof(pLine));
drawSmallText(pLine, static_cast<int16_t>(r.x + 3), promptY, pal.accentPrimary, pal.bgSurface);
if (focused) {
int16_t cx = static_cast<int16_t>(r.x + 3 + strLen(pLine) * 7);
if (cx + 4 < r.x + r.w) {
fillRectSafe(Rect(cx, promptY + 1, 4, 9), pal.accentPrimary);
}
}
}
void AppManager::clickTerm(TermState& tm, int16_t lx, int16_t ly, int16_t w, int16_t h) {
(void)lx; (void)ly; (void)w; (void)h;
// Clicking terminal runs quick 'sys' diagnostic if input is empty
if (tm.inputLen == 0) {
termExec(tm, "sys");
}
}
bool AppManager::keyTerm(TermState& tm, EADK::Keyboard::State keys, EADK::Keyboard::State prevKeys) {
auto justPressed = [&](EADK::Keyboard::Key k) {
return keys.keyDown(k) && !prevKeys.keyDown(k);
};
if (justPressed(EADK::Keyboard::Key::EXE)) {
termExec(tm, tm.input);
tm.inputLen = 0;
tm.input[0] = '\0';
return true;
}
if (justPressed(EADK::Keyboard::Key::Backspace)) {
if (tm.inputLen > 0) {
tm.input[--tm.inputLen] = '\0';
return true;
}
return false;
}
// Alpha key acts as quick command helper in terminal
if (justPressed(EADK::Keyboard::Key::Alpha)) {
strCopy(tm.input, "sys", sizeof(tm.input));
tm.inputLen = 3;
return true;
}
char c = mapKeypadChar(keys, prevKeys, false);
if (c != '\0' && tm.inputLen + 1 < static_cast<int>(sizeof(tm.input))) {
tm.input[tm.inputLen++] = c;
tm.input[tm.inputLen] = '\0';
return true;
}
return false;
}
} // namespace OS
