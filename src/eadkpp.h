#ifndef EADKPP_H
#define EADKPP_H

extern "C" {
#include "eadk.h"
}

namespace EADK {

class Color {
public:
    constexpr Color(uint16_t value = 0) : m_value(value) {}
    constexpr operator uint16_t() const { return m_value; }
private:
    uint16_t m_value;
};

struct Point {
    uint16_t x;
    uint16_t y;
    constexpr Point(uint16_t x_, uint16_t y_) : x(x_), y(y_) {}
    constexpr operator eadk_point_t() const { return eadk_point_t{x, y}; }
};

struct Rect {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    constexpr Rect(uint16_t x_, uint16_t y_, uint16_t w_, uint16_t h_)
        : x(x_), y(y_), width(w_), height(h_) {}
    constexpr operator eadk_rect_t() const { return eadk_rect_t{x, y, width, height}; }
};

namespace Display {
    inline void pushRect(Rect rect, const Color* pixels) {
        eadk_display_push_rect(rect, reinterpret_cast<const eadk_color_t*>(pixels));
    }
    inline void pushRectUniform(Rect rect, Color color) {
        eadk_display_push_rect_uniform(rect, static_cast<eadk_color_t>(color));
    }
    inline void pullRect(Rect rect, Color* pixels) {
        eadk_display_pull_rect(rect, reinterpret_cast<eadk_color_t*>(pixels));
    }
    inline void drawString(const char* text, Point point, bool largeFont, Color textColor, Color backgroundColor) {
        eadk_display_draw_string(text, point, largeFont, static_cast<eadk_color_t>(textColor), static_cast<eadk_color_t>(backgroundColor));
    }
} // namespace Display

namespace Keyboard {
    enum class Key : uint8_t {
        Left = eadk_key_left,
        Up = eadk_key_up,
        Down = eadk_key_down,
        Right = eadk_key_right,
        OK = eadk_key_ok,
        Back = eadk_key_back,
        Home = eadk_key_home,
        OnOff = eadk_key_on_off,
        Shift = eadk_key_shift,
        Alpha = eadk_key_alpha,
        XNT = eadk_key_xnt,
        Var = eadk_key_var,
        Toolbox = eadk_key_toolbox,
        Backspace = eadk_key_backspace,
        Exp = eadk_key_exp,
        Ln = eadk_key_ln,
        Log = eadk_key_log,
        Imaginary = eadk_key_imaginary,
        Comma = eadk_key_comma,
        Power = eadk_key_power,
        Sine = eadk_key_sine,
        Cosine = eadk_key_cosine,
        Tangent = eadk_key_tangent,
        Pi = eadk_key_pi,
        Sqrt = eadk_key_sqrt,
        Square = eadk_key_square,
        Seven = eadk_key_seven,
        Eight = eadk_key_eight,
        Nine = eadk_key_nine,
        LeftParenthesis = eadk_key_left_parenthesis,
        RightParenthesis = eadk_key_right_parenthesis,
        Four = eadk_key_four,
        Five = eadk_key_five,
        Six = eadk_key_six,
        Multiplication = eadk_key_multiplication,
        Division = eadk_key_division,
        One = eadk_key_one,
        Two = eadk_key_two,
        Three = eadk_key_three,
        Plus = eadk_key_plus,
        Minus = eadk_key_minus,
        Zero = eadk_key_zero,
        Dot = eadk_key_dot,
        Ee = eadk_key_ee,
        Ans = eadk_key_ans,
        EXE = eadk_key_exe
    };

    class State {
    public:
        constexpr State(eadk_keyboard_state_t s = 0) : m_state(s) {}
        inline bool keyDown(Key k) const {
            return eadk_keyboard_key_down(m_state, static_cast<eadk_key_t>(k));
        }
    private:
        eadk_keyboard_state_t m_state;
    };

    inline State scan() {
        return State(eadk_keyboard_scan());
    }
} // namespace Keyboard

namespace Timing {
    inline void msleep(uint32_t ms) {
        eadk_timing_msleep(ms);
    }
} // namespace Timing

} // namespace EADK

#endif // EADKPP_H
