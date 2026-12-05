#include <Windows.h>
#include <Xinput.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>

#include <uevr/Plugin.hpp>

namespace {
constexpr float SHORT_MAX_F = 32767.0f;
constexpr uint8_t TRIGGER_THRESHOLD = 30;
constexpr size_t BUTTON_COUNT = 16;
constexpr size_t AXIS_COUNT = 8;
constexpr float DEFAULT_MOUSE_SENSITIVITY_X = 10.0f;
constexpr float DEFAULT_MOUSE_SENSITIVITY_Y = 10.0f;
constexpr float DEFAULT_LEFT_DEADZONE = 0.24f;
constexpr float DEFAULT_RIGHT_DEADZONE = 0.12f;
constexpr float DEFAULT_MOVEMENT_PRESS_THRESHOLD = 0.38f;
constexpr float DEFAULT_MOVEMENT_RELEASE_THRESHOLD = 0.24f;
constexpr float DEFAULT_MOVEMENT_STRAIGHT_ASSIST = 0.0f;
constexpr float AXIS_REPEAT_INITIAL_DELAY = 0.22f;
constexpr float AXIS_REPEAT_INTERVAL = 0.09f;
constexpr std::wstring_view CONFIG_RELATIVE_PATH = L"scripts\\mapper_config.cfg";
constexpr std::wstring_view RUYN_CONFIG_RELATIVE_PATH = L"scripts\\ruyn_game_helper.cfg";
constexpr std::string_view LUA_CONFIG_EVENT = "InputMapper.Config";
constexpr std::string_view RUYN_LUA_CONFIG_EVENT = "RuynGameHelper.Config";

enum class ActionType : uint8_t {
    None,
    MouseDirection,
    Key,
    MouseLeft,
    MouseRight,
    MouseMiddle,
    MouseBack,
    MouseForward,
    MouseWheelUp,
    MouseWheelDown,
};

struct Action {
    ActionType type{ActionType::None};
    uint16_t vk{0};
};

enum ButtonIndex : size_t {
    ButtonA = 0,
    ButtonB,
    ButtonX,
    ButtonY,
    ButtonLB,
    ButtonRB,
    ButtonBack,
    ButtonStart,
    ButtonL3,
    ButtonR3,
    ButtonDPadUp,
    ButtonDPadDown,
    ButtonDPadLeft,
    ButtonDPadRight,
    ButtonLT,
    ButtonRT,
};

enum AxisIndex : size_t {
    AxisLStickUp = 0,
    AxisLStickDown,
    AxisLStickLeft,
    AxisLStickRight,
    AxisRStickUp,
    AxisRStickDown,
    AxisRStickLeft,
    AxisRStickRight,
};

constexpr std::array<std::string_view, BUTTON_COUNT> BUTTON_NAMES{
    "A", "B", "X", "Y",
    "LB", "RB", "Back", "Start",
    "L3", "R3", "DPad Up", "DPad Down",
    "DPad Left", "DPad Right", "LT", "RT"
};

constexpr std::array<std::string_view, AXIS_COUNT> AXIS_NAMES{
    "LStick Up", "LStick Down", "LStick Left", "LStick Right",
    "RStick Up", "RStick Down", "RStick Left", "RStick Right"
};

constexpr std::array<uint16_t, BUTTON_COUNT> BUTTON_MASKS{
    XINPUT_GAMEPAD_A,
    XINPUT_GAMEPAD_B,
    XINPUT_GAMEPAD_X,
    XINPUT_GAMEPAD_Y,
    XINPUT_GAMEPAD_LEFT_SHOULDER,
    XINPUT_GAMEPAD_RIGHT_SHOULDER,
    XINPUT_GAMEPAD_BACK,
    XINPUT_GAMEPAD_START,
    XINPUT_GAMEPAD_LEFT_THUMB,
    XINPUT_GAMEPAD_RIGHT_THUMB,
    XINPUT_GAMEPAD_DPAD_UP,
    XINPUT_GAMEPAD_DPAD_DOWN,
    XINPUT_GAMEPAD_DPAD_LEFT,
    XINPUT_GAMEPAD_DPAD_RIGHT,
    0,
    0
};

constexpr std::array<Action, BUTTON_COUNT> DEFAULT_BUTTON_BINDINGS{
    Action{ActionType::Key, VK_SPACE},     // A
    Action{ActionType::Key, VK_TAB},       // B
    Action{ActionType::Key, 'R'},           // X
    Action{ActionType::Key, 'F'},           // Y
    Action{ActionType::Key, VK_LSHIFT},     // LB
    Action{ActionType::Key, 'E'},           // RB
    Action{ActionType::Key, VK_TAB},       // Back
    Action{ActionType::Key, VK_ESCAPE},    // Start
    Action{ActionType::Key, VK_LCONTROL},  // L3
    Action{ActionType::Key, 'Q'},           // R3
    Action{ActionType::Key, '1'},           // DPad Up
    Action{ActionType::Key, '2'},           // DPad Down
    Action{ActionType::MouseWheelUp, 0},    // DPad Left
    Action{ActionType::MouseWheelDown, 0},  // DPad Right
    Action{ActionType::MouseRight, 0},      // LT
    Action{ActionType::MouseLeft, 0},       // RT
};

constexpr std::array<Action, AXIS_COUNT> DEFAULT_AXIS_BINDINGS{
    Action{ActionType::Key, 'W'},
    Action{ActionType::Key, 'S'},
    Action{ActionType::Key, 'A'},
    Action{ActionType::Key, 'D'},
    Action{ActionType::MouseDirection, 0},
    Action{ActionType::MouseDirection, 0},
    Action{ActionType::MouseDirection, 0},
    Action{ActionType::MouseDirection, 0},
};

struct Config {
    std::array<Action, BUTTON_COUNT> button_bindings{DEFAULT_BUTTON_BINDINGS};
    std::array<Action, AXIS_COUNT> axis_bindings{DEFAULT_AXIS_BINDINGS};
    float mouse_sensitivity_x{DEFAULT_MOUSE_SENSITIVITY_X};
    float mouse_sensitivity_y{DEFAULT_MOUSE_SENSITIVITY_Y};
    float left_deadzone{DEFAULT_LEFT_DEADZONE};
    float right_deadzone{DEFAULT_RIGHT_DEADZONE};
    float movement_press_threshold{DEFAULT_MOVEMENT_PRESS_THRESHOLD};
    float movement_release_threshold{DEFAULT_MOVEMENT_RELEASE_THRESHOLD};
    float movement_straight_assist{DEFAULT_MOVEMENT_STRAIGHT_ASSIST};
    bool enabled{true};
    bool block_gamepad{true};
    bool left_handed_mode{false};
};

struct RuntimeState {
    std::array<bool, BUTTON_COUNT> buttons_down{};
    std::array<bool, AXIS_COUNT> axes_down{};
    std::array<bool, BUTTON_COUNT> button_action_down{};
    std::array<bool, AXIS_COUNT> axis_action_down{};
    std::array<float, AXIS_COUNT> axis_repeat_timers{};
    float mouse_stick_x{0.0f};
    float mouse_stick_y{0.0f};
    bool mouse_direction_enabled{false};
};

struct RuynHelperConfig {
    float speed_scale{0.60f};
};

float normalize_axis(const SHORT value) {
    const auto clamped = std::clamp<float>(static_cast<float>(value), -SHORT_MAX_F, SHORT_MAX_F);
    return clamped / SHORT_MAX_F;
}

float apply_deadzone(float value, float deadzone) {
    const float abs_value = std::fabs(value);
    if (abs_value <= deadzone) {
        return 0.0f;
    }

    const float scaled = (abs_value - deadzone) / (1.0f - deadzone);
    return value < 0.0f ? -scaled : scaled;
}

bool axis_is_active(float value, bool currently_down, float press_threshold, float release_threshold) {
    const float threshold = currently_down ? release_threshold : press_threshold;
    return std::fabs(value) >= threshold;
}

bool action_uses_axis_repeat(const Action& action) {
    return action.type == ActionType::Key &&
        (action.vk == VK_UP || action.vk == VK_DOWN || action.vk == VK_LEFT || action.vk == VK_RIGHT);
}

void stabilize_movement_axes(float& x, float& y, float straight_assist) {
    const float abs_x = std::fabs(x);
    const float abs_y = std::fabs(y);
    const float assist = std::clamp(straight_assist, 0.0f, 0.60f);

    if (abs_x == 0.0f || abs_y == 0.0f) {
        return;
    }

    const float diagonal_unlock_ratio = std::clamp(0.45f + assist, 0.45f, 0.95f);

    if (abs_y >= abs_x) {
        if (abs_x < abs_y * diagonal_unlock_ratio) {
            x = 0.0f;
        }
        return;
    }

    if (abs_y < abs_x * diagonal_unlock_ratio) {
        y = 0.0f;
    }
}
 
void clamp_movement_tuning(Config& config) {
    config.movement_press_threshold = std::clamp(config.movement_press_threshold, 0.10f, 0.95f);
    config.movement_release_threshold = std::clamp(config.movement_release_threshold, 0.05f, 0.90f);
    config.movement_release_threshold = std::min(config.movement_release_threshold, config.movement_press_threshold - 0.01f);
    config.movement_release_threshold = std::max(config.movement_release_threshold, 0.05f);
    config.movement_straight_assist = std::clamp(config.movement_straight_assist, 0.0f, 0.60f);
}

bool should_use_virtual_key_input(uint16_t vk) {
    switch (vk) {
    case VK_UP:
    case VK_DOWN:
    case VK_LEFT:
    case VK_RIGHT:
    case VK_INSERT:
    case VK_DELETE:
    case VK_HOME:
    case VK_END:
    case VK_PRIOR:
    case VK_NEXT:
        return true;
    default:
        return false;
    }
}

bool is_extended_virtual_key(uint16_t vk) {
    switch (vk) {
    case VK_UP:
    case VK_DOWN:
    case VK_LEFT:
    case VK_RIGHT:
    case VK_INSERT:
    case VK_DELETE:
    case VK_HOME:
    case VK_END:
    case VK_PRIOR:
    case VK_NEXT:
    case VK_RCONTROL:
    case VK_RMENU:
    case VK_DIVIDE:
    case VK_SNAPSHOT:
        return true;
    default:
        return false;
    }
}

void send_keyboard(uint16_t vk, bool down) {
    INPUT input{};
    input.type = INPUT_KEYBOARD;

    if (should_use_virtual_key_input(vk)) {
        input.ki.wVk = vk;
        input.ki.wScan = 0;
        input.ki.dwFlags = (down ? 0 : KEYEVENTF_KEYUP) | (is_extended_virtual_key(vk) ? KEYEVENTF_EXTENDEDKEY : 0);
        ::SendInput(1, &input, sizeof(INPUT));
        return;
    }

    const UINT scan_with_flags = ::MapVirtualKeyW(vk, MAPVK_VK_TO_VSC_EX);
    const WORD scan = static_cast<WORD>(scan_with_flags & 0xFF);
    const bool is_extended = ((scan_with_flags & 0xFF00) == 0xE000);

    input.ki.wVk = 0;
    input.ki.wScan = scan;
    input.ki.dwFlags = KEYEVENTF_SCANCODE | (down ? 0 : KEYEVENTF_KEYUP) | (is_extended ? KEYEVENTF_EXTENDEDKEY : 0);
    ::SendInput(1, &input, sizeof(INPUT));
}

void send_mouse_button(ActionType type, bool down) {
    DWORD flag = 0;
    DWORD mouse_data = 0;

    switch (type) {
    case ActionType::MouseLeft:
        flag = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
        break;
    case ActionType::MouseRight:
        flag = down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP;
        break;
    case ActionType::MouseMiddle:
        flag = down ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP;
        break;
    case ActionType::MouseBack:
        flag = down ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP;
        mouse_data = XBUTTON1;
        break;
    case ActionType::MouseForward:
        flag = down ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP;
        mouse_data = XBUTTON2;
        break;
    default:
        return;
    }

    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.mouseData = mouse_data;
    input.mi.dwFlags = flag;
    ::SendInput(1, &input, sizeof(INPUT));
}

void send_mouse_wheel(int wheel_delta) {
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.mouseData = static_cast<DWORD>(wheel_delta);
    input.mi.dwFlags = MOUSEEVENTF_WHEEL;
    ::SendInput(1, &input, sizeof(INPUT));
}

void send_mouse_move(LONG dx, LONG dy) {
    if (dx == 0 && dy == 0) {
        return;
    }

    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dx = dx;
    input.mi.dy = dy;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    ::SendInput(1, &input, sizeof(INPUT));
}

std::string trim_copy(std::string value) {
    const auto is_ws = [](unsigned char ch) {
        return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
    };

    while (!value.empty() && is_ws(static_cast<unsigned char>(value.front()))) {
        value.erase(value.begin());
    }

    while (!value.empty() && is_ws(static_cast<unsigned char>(value.back()))) {
        value.pop_back();
    }

    return value;
}

bool parse_bool(const std::string& value) {
    return value == "1" || value == "true" || value == "TRUE" || value == "True";
}

bool try_parse_float(const std::string& value, float& out_value) {
    try {
        size_t consumed = 0;
        const float parsed = std::stof(value, &consumed);
        if (consumed == 0) {
            return false;
        }

        out_value = parsed;
        return true;
    } catch (...) {
        return false;
    }
}

Action action_from_label(const std::string& label) {
    static const std::unordered_map<std::string, Action> action_map{
        {"None", {ActionType::None, 0}},
        {"Mouse Direction", {ActionType::MouseDirection, 0}},
        {"Mouse Left", {ActionType::MouseLeft, 0}},
        {"Left Mouse", {ActionType::MouseLeft, 0}},
        {"Mouse Right", {ActionType::MouseRight, 0}},
        {"Right Mouse", {ActionType::MouseRight, 0}},
        {"Mouse Middle", {ActionType::MouseMiddle, 0}},
        {"Middle Mouse", {ActionType::MouseMiddle, 0}},
        {"Mouse Back", {ActionType::MouseBack, 0}},
        {"Mouse Forward", {ActionType::MouseForward, 0}},
        {"Mouse Wheel Up", {ActionType::MouseWheelUp, 0}},
        {"Mouse Wheel Down", {ActionType::MouseWheelDown, 0}},
        {"Space", {ActionType::Key, VK_SPACE}},
        {"Enter", {ActionType::Key, VK_RETURN}},
        {"Escape", {ActionType::Key, VK_ESCAPE}},
        {"Tab", {ActionType::Key, VK_TAB}},
        {"Backspace", {ActionType::Key, VK_BACK}},
        {"Left Shift", {ActionType::Key, VK_LSHIFT}},
        {"Right Shift", {ActionType::Key, VK_RSHIFT}},
        {"Left Ctrl", {ActionType::Key, VK_LCONTROL}},
        {"Right Ctrl", {ActionType::Key, VK_RCONTROL}},
        {"Left Alt", {ActionType::Key, VK_LMENU}},
        {"Right Alt", {ActionType::Key, VK_RMENU}},
        {"Caps Lock", {ActionType::Key, VK_CAPITAL}},
        {"A", {ActionType::Key, 'A'}},
        {"B", {ActionType::Key, 'B'}},
        {"C", {ActionType::Key, 'C'}},
        {"D", {ActionType::Key, 'D'}},
        {"E", {ActionType::Key, 'E'}},
        {"F", {ActionType::Key, 'F'}},
        {"G", {ActionType::Key, 'G'}},
        {"H", {ActionType::Key, 'H'}},
        {"I", {ActionType::Key, 'I'}},
        {"J", {ActionType::Key, 'J'}},
        {"K", {ActionType::Key, 'K'}},
        {"L", {ActionType::Key, 'L'}},
        {"M", {ActionType::Key, 'M'}},
        {"N", {ActionType::Key, 'N'}},
        {"O", {ActionType::Key, 'O'}},
        {"P", {ActionType::Key, 'P'}},
        {"Q", {ActionType::Key, 'Q'}},
        {"R", {ActionType::Key, 'R'}},
        {"S", {ActionType::Key, 'S'}},
        {"T", {ActionType::Key, 'T'}},
        {"U", {ActionType::Key, 'U'}},
        {"V", {ActionType::Key, 'V'}},
        {"W", {ActionType::Key, 'W'}},
        {"X", {ActionType::Key, 'X'}},
        {"Y", {ActionType::Key, 'Y'}},
        {"Z", {ActionType::Key, 'Z'}},
        {"0", {ActionType::Key, '0'}},
        {"1", {ActionType::Key, '1'}},
        {"2", {ActionType::Key, '2'}},
        {"3", {ActionType::Key, '3'}},
        {"4", {ActionType::Key, '4'}},
        {"5", {ActionType::Key, '5'}},
        {"6", {ActionType::Key, '6'}},
        {"7", {ActionType::Key, '7'}},
        {"8", {ActionType::Key, '8'}},
        {"9", {ActionType::Key, '9'}},
        {"- Minus", {ActionType::Key, VK_OEM_MINUS}},
        {"= Equals", {ActionType::Key, VK_OEM_PLUS}},
        {"+ Plus", {ActionType::Key, VK_OEM_PLUS}},
        {"= Plus", {ActionType::Key, VK_OEM_PLUS}},
        {"^ Caret", {ActionType::Key, VK_OEM_3}},
        {"[ Left Bracket", {ActionType::Key, VK_OEM_4}},
        {"] Right Bracket", {ActionType::Key, VK_OEM_6}},
        {"\\ Backslash", {ActionType::Key, VK_OEM_5}},
        {"; Semicolon", {ActionType::Key, VK_OEM_1}},
        {"' Apostrophe", {ActionType::Key, VK_OEM_7}},
        {"` Grave", {ActionType::Key, VK_OEM_3}},
        {", Comma", {ActionType::Key, VK_OEM_COMMA}},
        {". Period", {ActionType::Key, VK_OEM_PERIOD}},
        {"/ Slash", {ActionType::Key, VK_OEM_2}},
        {"Insert", {ActionType::Key, VK_INSERT}},
        {"Delete", {ActionType::Key, VK_DELETE}},
        {"Home", {ActionType::Key, VK_HOME}},
        {"End", {ActionType::Key, VK_END}},
        {"Page Up", {ActionType::Key, VK_PRIOR}},
        {"Page Down", {ActionType::Key, VK_NEXT}},
        {"Up Arrow", {ActionType::Key, VK_UP}},
        {"Down Arrow", {ActionType::Key, VK_DOWN}},
        {"Left Arrow", {ActionType::Key, VK_LEFT}},
        {"Right Arrow", {ActionType::Key, VK_RIGHT}},
        {"F1", {ActionType::Key, VK_F1}},
        {"F2", {ActionType::Key, VK_F2}},
        {"F3", {ActionType::Key, VK_F3}},
        {"F4", {ActionType::Key, VK_F4}},
        {"F5", {ActionType::Key, VK_F5}},
        {"F6", {ActionType::Key, VK_F6}},
        {"F7", {ActionType::Key, VK_F7}},
        {"F8", {ActionType::Key, VK_F8}},
        {"F9", {ActionType::Key, VK_F9}},
        {"F10", {ActionType::Key, VK_F10}},
        {"F11", {ActionType::Key, VK_F11}},
        {"F12", {ActionType::Key, VK_F12}},
        {"Print Screen", {ActionType::Key, VK_SNAPSHOT}},
        {"Scroll Lock", {ActionType::Key, VK_SCROLL}},
        {"Pause", {ActionType::Key, VK_PAUSE}},
        {"Numpad 0", {ActionType::Key, VK_NUMPAD0}},
        {"Numpad 1", {ActionType::Key, VK_NUMPAD1}},
        {"Numpad 2", {ActionType::Key, VK_NUMPAD2}},
        {"Numpad 3", {ActionType::Key, VK_NUMPAD3}},
        {"Numpad 4", {ActionType::Key, VK_NUMPAD4}},
        {"Numpad 5", {ActionType::Key, VK_NUMPAD5}},
        {"Numpad 6", {ActionType::Key, VK_NUMPAD6}},
        {"Numpad 7", {ActionType::Key, VK_NUMPAD7}},
        {"Numpad 8", {ActionType::Key, VK_NUMPAD8}},
        {"Numpad 9", {ActionType::Key, VK_NUMPAD9}},
        {"Numpad . Decimal", {ActionType::Key, VK_DECIMAL}},
        {"Numpad / Divide", {ActionType::Key, VK_DIVIDE}},
        {"Numpad * Multiply", {ActionType::Key, VK_MULTIPLY}},
        {"Numpad - Subtract", {ActionType::Key, VK_SUBTRACT}},
        {"Numpad + Add", {ActionType::Key, VK_ADD}},
        {"Numpad Enter", {ActionType::Key, VK_RETURN}},
    };

    const auto it = action_map.find(label);
    if (it != action_map.end()) {
        return it->second;
    }

    return {};
}

size_t button_index_from_name(const std::string& name) {
    for (size_t i = 0; i < BUTTON_NAMES.size(); ++i) {
        if (BUTTON_NAMES[i] == name) {
            return i;
        }
    }

    return BUTTON_COUNT;
}

size_t axis_index_from_name(const std::string& name) {
    for (size_t i = 0; i < AXIS_NAMES.size(); ++i) {
        if (AXIS_NAMES[i] == name) {
            return i;
        }
    }

    return AXIS_COUNT;
}

class InputMapperPlugin final : public uevr::Plugin {
public:
    void on_initialize() override {
        apply_defaults();
        load_config_from_disk();
        load_ruyn_config_from_disk();
        m_pending_lua_sync = true;
        m_pending_ruyn_lua_sync = true;
    }

    void on_custom_event(const char* event_name, const char* event_data) override {
        if (event_name == nullptr) {
            return;
        }

        const std::string_view name{event_name};
        if (name == "RuynGameHelper.RequestConfig") {
            std::scoped_lock lock{m_state_mutex};
            m_pending_ruyn_lua_sync = true;
            return;
        }

        if (name == "RuynGameHelper.Reset") {
            std::scoped_lock lock{m_state_mutex};
            m_ruyn_config = RuynHelperConfig{};
            save_ruyn_config_to_disk_locked();
            m_pending_ruyn_lua_sync = true;
            return;
        }

        if (name == "RuynGameHelper.Sync" && event_data != nullptr) {
            RuynHelperConfig next = m_ruyn_config;

            std::istringstream stream{event_data};
            std::string line;
            while (std::getline(stream, line)) {
                line = trim_copy(line);
                if (line.empty()) {
                    continue;
                }

                const auto eq = line.find('=');
                if (eq == std::string::npos) {
                    continue;
                }

                const std::string key = trim_copy(line.substr(0, eq));
                const std::string value = trim_copy(line.substr(eq + 1));

                if (key == "speed_scale") {
                    float parsed = next.speed_scale;
                    if (try_parse_float(value, parsed)) {
                        next.speed_scale = std::clamp(parsed, 0.10f, 2.00f);
                    }
                }
            }

            std::scoped_lock lock{m_state_mutex};
            m_ruyn_config = next;
            save_ruyn_config_to_disk_locked();
            m_pending_ruyn_lua_sync = true;
            return;
        }

        if (name == "InputMapper.RequestConfig") {
            std::scoped_lock lock{m_state_mutex};
            m_pending_lua_sync = true;
            return;
        }

        if (name == "InputMapper.Reset") {
            std::scoped_lock lock{m_state_mutex};
            release_all_locked();
            m_config = Config{};
            save_config_to_disk_locked();
            m_pending_lua_sync = true;
            return;
        }

        if (name != "InputMapper.Sync" || event_data == nullptr) {
            return;
        }

        Config next = m_config;

        std::istringstream stream{event_data};
        std::string line;
        while (std::getline(stream, line)) {
            line = trim_copy(line);
            if (line.empty()) {
                continue;
            }

            const auto eq = line.find('=');
            if (eq == std::string::npos) {
                continue;
            }

            const std::string key = trim_copy(line.substr(0, eq));
            const std::string value = trim_copy(line.substr(eq + 1));

            if (key == "mouse_sensitivity") {
                float parsed = next.mouse_sensitivity_x;
                if (try_parse_float(value, parsed)) {
                    next.mouse_sensitivity_x = std::clamp(parsed, 1.0f, 60.0f);
                    next.mouse_sensitivity_y = std::clamp(parsed, 1.0f, 60.0f);
                }
                continue;
            }

            if (key == "mouse_sensitivity_x") {
                float parsed = next.mouse_sensitivity_x;
                if (try_parse_float(value, parsed)) {
                    next.mouse_sensitivity_x = std::clamp(parsed, 1.0f, 60.0f);
                }
                continue;
            }

            if (key == "mouse_sensitivity_y") {
                float parsed = next.mouse_sensitivity_y;
                if (try_parse_float(value, parsed)) {
                    next.mouse_sensitivity_y = std::clamp(parsed, 1.0f, 60.0f);
                }
                continue;
            }

            if (key == "left_deadzone") {
                float parsed = next.left_deadzone;
                if (try_parse_float(value, parsed)) {
                    next.left_deadzone = std::clamp(parsed, 0.0f, 0.75f);
                }
                continue;
            }

            if (key == "right_deadzone") {
                float parsed = next.right_deadzone;
                if (try_parse_float(value, parsed)) {
                    next.right_deadzone = std::clamp(parsed, 0.0f, 0.75f);
                }
                continue;
            }

            if (key == "movement_press_threshold") {
                float parsed = next.movement_press_threshold;
                if (try_parse_float(value, parsed)) {
                    next.movement_press_threshold = std::clamp(parsed, 0.10f, 0.95f);
                }
                continue;
            }

            if (key == "movement_release_threshold") {
                float parsed = next.movement_release_threshold;
                if (try_parse_float(value, parsed)) {
                    next.movement_release_threshold = std::clamp(parsed, 0.05f, 0.90f);
                }
                continue;
            }

            if (key == "movement_straight_assist") {
                float parsed = next.movement_straight_assist;
                if (try_parse_float(value, parsed)) {
                    next.movement_straight_assist = std::clamp(parsed, 0.0f, 0.60f);
                }
                continue;
            }

            if (key == "enable_mapper") {
                next.enabled = parse_bool(value);
                continue;
            }

            if (key == "block_gamepad") {
                next.block_gamepad = parse_bool(value);
                continue;
            }

            if (key == "left_handed_mode") {
                next.left_handed_mode = parse_bool(value);
                continue;
            }

            constexpr std::string_view button_prefix = "button.";
            if (key.rfind(button_prefix.data(), 0) == 0) {
                const std::string button_name = key.substr(button_prefix.size());
                const size_t idx = button_index_from_name(button_name);
                if (idx < BUTTON_COUNT) {
                    next.button_bindings[idx] = action_from_label(value);
                }
                continue;
            }

            constexpr std::string_view axis_prefix = "axis.";
            if (key.rfind(axis_prefix.data(), 0) == 0) {
                const std::string axis_name = key.substr(axis_prefix.size());
                const size_t idx = axis_index_from_name(axis_name);
                if (idx < AXIS_COUNT) {
                    next.axis_bindings[idx] = action_from_label(value);
                }
                continue;
            }

            constexpr std::string_view legacy_prefix = "binding.";
            if (key.rfind(legacy_prefix.data(), 0) == 0) {
                const std::string legacy_name = key.substr(legacy_prefix.size());
                const size_t button_idx = button_index_from_name(legacy_name);
                if (button_idx < BUTTON_COUNT) {
                    next.button_bindings[button_idx] = action_from_label(value);
                    continue;
                }

                const size_t axis_idx = axis_index_from_name(legacy_name);
                if (axis_idx < AXIS_COUNT) {
                    next.axis_bindings[axis_idx] = action_from_label(value);
                }
            }
        }

        clamp_movement_tuning(next);

        std::scoped_lock lock{m_state_mutex};
        release_all_locked();
        m_config = next;
        save_config_to_disk_locked();
        m_pending_lua_sync = true;
    }

    void on_xinput_get_state(uint32_t* retval, uint32_t user_index, XINPUT_STATE* state) override {
        (void)retval;
        (void)user_index;

        if (state == nullptr) {
            std::scoped_lock lock{m_state_mutex};
            release_all_locked();
            return;
        }

        std::scoped_lock lock{m_state_mutex};

        if (!m_config.enabled) {
            release_all_locked();
            return;
        }

        auto& gamepad = state->Gamepad;
        float left_x = apply_deadzone(normalize_axis(gamepad.sThumbLX), m_config.left_deadzone);
        float left_y = apply_deadzone(normalize_axis(gamepad.sThumbLY), m_config.left_deadzone);
        float right_x = apply_deadzone(normalize_axis(gamepad.sThumbRX), m_config.right_deadzone);
        float right_y = apply_deadzone(normalize_axis(gamepad.sThumbRY), m_config.right_deadzone);
        stabilize_movement_axes(left_x, left_y, m_config.movement_straight_assist);

        const float movement_x = m_config.left_handed_mode ? right_x : left_x;
        const float movement_y = m_config.left_handed_mode ? right_y : left_y;
        const float mouse_x = m_config.left_handed_mode ? left_x : right_x;
        const float mouse_y = m_config.left_handed_mode ? left_y : right_y;
        m_runtime.mouse_stick_x = mouse_x;
        m_runtime.mouse_stick_y = mouse_y;
        m_runtime.mouse_direction_enabled = is_mouse_direction_enabled_locked();

        process_buttons_locked(gamepad);
        process_axes_locked(movement_x, movement_y, m_config.left_handed_mode ? left_x : right_x, m_config.left_handed_mode ? left_y : right_y);

        if (m_config.block_gamepad) {
            gamepad.wButtons = 0;
            gamepad.bLeftTrigger = 0;
            gamepad.bRightTrigger = 0;
            gamepad.sThumbLX = 0;
            gamepad.sThumbLY = 0;
            gamepad.sThumbRX = 0;
            gamepad.sThumbRY = 0;
        }
    }

    void on_pre_engine_tick(uevr::API::UGameEngine* engine, float delta) override {
        (void)engine;

        std::optional<std::string> pending_payload{};
        std::optional<std::string> pending_ruyn_payload{};
        {
            std::scoped_lock lock{m_state_mutex};
            if (m_pending_lua_sync) {
                pending_payload = build_config_payload_locked();
                m_pending_lua_sync = false;
            }
            if (m_pending_ruyn_lua_sync) {
                pending_ruyn_payload = build_ruyn_config_payload_locked();
                m_pending_ruyn_lua_sync = false;
            }
        }

        if (pending_payload.has_value()) {
            uevr::API::get()->dispatch_lua_event(LUA_CONFIG_EVENT, pending_payload->c_str());
        }
        if (pending_ruyn_payload.has_value()) {
            uevr::API::get()->dispatch_lua_event(RUYN_LUA_CONFIG_EVENT, pending_ruyn_payload->c_str());
        }

        if (delta <= 0.0f) {
            return;
        }

        std::scoped_lock lock{m_state_mutex};

        update_axis_repeats_locked(delta);

        const float rx = m_runtime.mouse_stick_x;
        const float ry = m_runtime.mouse_stick_y;

        if (!m_config.enabled || !m_runtime.mouse_direction_enabled || (rx == 0.0f && ry == 0.0f)) {
            return;
        }

        const LONG dx = static_cast<LONG>(std::lround(rx * m_config.mouse_sensitivity_x * 120.0f * delta));
        const LONG dy = static_cast<LONG>(std::lround(-ry * m_config.mouse_sensitivity_y * 120.0f * delta));
        send_mouse_move(dx, dy);
    }

private:
    std::filesystem::path get_profile_config_path(std::wstring_view relative_path) const {
        const auto persistent_dir = uevr::API::get()->get_persistent_dir();
        if (persistent_dir.empty()) {
            return {};
        }

        auto profile_dir = persistent_dir;
        if (persistent_dir.filename() == L"data") {
            profile_dir = persistent_dir.parent_path();
        }

        if (profile_dir.empty()) {
            return {};
        }

        return profile_dir / std::filesystem::path{relative_path};
    }

    std::filesystem::path get_config_path() const {
        return get_profile_config_path(CONFIG_RELATIVE_PATH);
    }

    std::filesystem::path get_ruyn_config_path() const {
        return get_profile_config_path(RUYN_CONFIG_RELATIVE_PATH);
    }

    std::string action_to_label(const Action& action) const {
        switch (action.type) {
        case ActionType::None:
            return "None";
        case ActionType::MouseDirection:
            return "Mouse Direction";
        case ActionType::MouseLeft:
            return "Left Mouse";
        case ActionType::MouseRight:
            return "Right Mouse";
        case ActionType::MouseMiddle:
            return "Middle Mouse";
        case ActionType::MouseBack:
            return "Mouse Back";
        case ActionType::MouseForward:
            return "Mouse Forward";
        case ActionType::MouseWheelUp:
            return "Mouse Wheel Up";
        case ActionType::MouseWheelDown:
            return "Mouse Wheel Down";
        case ActionType::Key:
            break;
        }

        static const std::unordered_map<uint16_t, std::string> key_map{
            {VK_SPACE, "Space"},
            {VK_RETURN, "Enter"},
            {VK_ESCAPE, "Escape"},
            {VK_TAB, "Tab"},
            {VK_BACK, "Backspace"},
            {VK_LSHIFT, "Left Shift"},
            {VK_RSHIFT, "Right Shift"},
            {VK_LCONTROL, "Left Ctrl"},
            {VK_RCONTROL, "Right Ctrl"},
            {VK_LMENU, "Left Alt"},
            {VK_RMENU, "Right Alt"},
            {VK_CAPITAL, "Caps Lock"},
            {'A', "A"}, {'B', "B"}, {'C', "C"}, {'D', "D"}, {'E', "E"}, {'F', "F"},
            {'G', "G"}, {'H', "H"}, {'I', "I"}, {'J', "J"}, {'K', "K"}, {'L', "L"},
            {'M', "M"}, {'N', "N"}, {'O', "O"}, {'P', "P"}, {'Q', "Q"}, {'R', "R"},
            {'S', "S"}, {'T', "T"}, {'U', "U"}, {'V', "V"}, {'W', "W"}, {'X', "X"},
            {'Y', "Y"}, {'Z', "Z"},
            {'0', "0"}, {'1', "1"}, {'2', "2"}, {'3', "3"}, {'4', "4"},
            {'5', "5"}, {'6', "6"}, {'7', "7"}, {'8', "8"}, {'9', "9"},
            {VK_OEM_MINUS, "- Minus"},
            {VK_OEM_PLUS, "= Equals"},
            {VK_OEM_3, "^ Caret"},
            {VK_OEM_1, "; Semicolon"},
            {VK_OEM_7, "' Apostrophe"},
            {VK_OEM_COMMA, ", Comma"},
            {VK_OEM_PERIOD, ". Period"},
            {VK_OEM_2, "/ Slash"},
            {VK_INSERT, "Insert"},
            {VK_DELETE, "Delete"},
            {VK_HOME, "Home"},
            {VK_END, "End"},
            {VK_PRIOR, "Page Up"},
            {VK_NEXT, "Page Down"},
            {VK_UP, "Up Arrow"},
            {VK_DOWN, "Down Arrow"},
            {VK_LEFT, "Left Arrow"},
            {VK_RIGHT, "Right Arrow"},
            {VK_F1, "F1"}, {VK_F2, "F2"}, {VK_F3, "F3"}, {VK_F4, "F4"},
            {VK_F5, "F5"}, {VK_F6, "F6"}, {VK_F7, "F7"}, {VK_F8, "F8"},
            {VK_F9, "F9"}, {VK_F10, "F10"}, {VK_F11, "F11"}, {VK_F12, "F12"},
            {VK_SNAPSHOT, "Print Screen"},
            {VK_SCROLL, "Scroll Lock"},
            {VK_PAUSE, "Pause"},
            {VK_NUMPAD0, "Numpad 0"}, {VK_NUMPAD1, "Numpad 1"}, {VK_NUMPAD2, "Numpad 2"},
            {VK_NUMPAD3, "Numpad 3"}, {VK_NUMPAD4, "Numpad 4"}, {VK_NUMPAD5, "Numpad 5"},
            {VK_NUMPAD6, "Numpad 6"}, {VK_NUMPAD7, "Numpad 7"}, {VK_NUMPAD8, "Numpad 8"},
            {VK_NUMPAD9, "Numpad 9"},
            {VK_DECIMAL, "Numpad . Decimal"},
            {VK_DIVIDE, "Numpad / Divide"},
            {VK_MULTIPLY, "Numpad * Multiply"},
            {VK_SUBTRACT, "Numpad - Subtract"},
            {VK_ADD, "Numpad + Add"},
        };

        const auto it = key_map.find(action.vk);
        if (it != key_map.end()) {
            return it->second;
        }

        return "None";
    }

    std::string build_config_payload_locked() const {
        std::ostringstream lines;
        lines << "mouse_sensitivity_x=" << m_config.mouse_sensitivity_x << "\n";
        lines << "mouse_sensitivity_y=" << m_config.mouse_sensitivity_y << "\n";
        lines << "left_deadzone=" << m_config.left_deadzone << "\n";
        lines << "right_deadzone=" << m_config.right_deadzone << "\n";
        lines << "movement_press_threshold=" << m_config.movement_press_threshold << "\n";
        lines << "movement_release_threshold=" << m_config.movement_release_threshold << "\n";
        lines << "movement_straight_assist=" << m_config.movement_straight_assist << "\n";
        lines << "enable_mapper=" << (m_config.enabled ? "1" : "0") << "\n";
        lines << "left_handed_mode=" << (m_config.left_handed_mode ? "1" : "0");

        for (size_t i = 0; i < BUTTON_COUNT; ++i) {
            lines << "\nbutton." << BUTTON_NAMES[i] << "=" << action_to_label(m_config.button_bindings[i]);
        }

        for (size_t i = 0; i < AXIS_COUNT; ++i) {
            lines << "\naxis." << AXIS_NAMES[i] << "=" << action_to_label(m_config.axis_bindings[i]);
        }

        return lines.str();
    }

    std::string build_ruyn_config_payload_locked() const {
        std::ostringstream lines;
        lines << "speed_scale=" << m_ruyn_config.speed_scale;
        return lines.str();
    }

    void save_config_to_disk_locked() {
        const auto config_path = get_config_path();
        if (config_path.empty()) {
            return;
        }

        std::error_code ec{};
        std::filesystem::create_directories(config_path.parent_path(), ec);

        std::ofstream file{config_path, std::ios::binary | std::ios::trunc};
        if (!file) {
            return;
        }

        file << build_config_payload_locked();
    }

    void load_config_from_disk() {
        const auto config_path = get_config_path();
        if (config_path.empty() || !std::filesystem::exists(config_path)) {
            return;
        }

        std::ifstream file{config_path, std::ios::binary};
        if (!file) {
            return;
        }

        std::ostringstream buffer;
        buffer << file.rdbuf();
        const auto payload = buffer.str();
        if (payload.empty()) {
            return;
        }

        on_custom_event("InputMapper.Sync", payload.c_str());
    }

    void save_ruyn_config_to_disk_locked() {
        const auto config_path = get_ruyn_config_path();
        if (config_path.empty()) {
            return;
        }

        std::error_code ec{};
        std::filesystem::create_directories(config_path.parent_path(), ec);

        std::ofstream file{config_path, std::ios::binary | std::ios::trunc};
        if (!file) {
            return;
        }

        file << build_ruyn_config_payload_locked();
    }

    void load_ruyn_config_from_disk() {
        const auto config_path = get_ruyn_config_path();
        if (config_path.empty() || !std::filesystem::exists(config_path)) {
            return;
        }

        std::ifstream file{config_path, std::ios::binary};
        if (!file) {
            return;
        }

        std::ostringstream buffer;
        buffer << file.rdbuf();
        const auto payload = buffer.str();
        if (payload.empty()) {
            return;
        }

        on_custom_event("RuynGameHelper.Sync", payload.c_str());
    }

    void apply_defaults() {
        std::scoped_lock lock{m_state_mutex};
        m_config = Config{};
        clamp_movement_tuning(m_config);
        release_all_locked();
    }

    bool is_button_down(const XINPUT_GAMEPAD& pad, size_t idx) const {
        if (idx == ButtonLT) {
            return pad.bLeftTrigger > TRIGGER_THRESHOLD;
        }

        if (idx == ButtonRT) {
            return pad.bRightTrigger > TRIGGER_THRESHOLD;
        }

        return (pad.wButtons & BUTTON_MASKS[idx]) != 0;
    }

    void apply_action(const Action& action, bool down) {
        switch (action.type) {
        case ActionType::None:
        case ActionType::MouseDirection:
            break;
        case ActionType::Key:
            send_keyboard(action.vk, down);
            break;
        case ActionType::MouseLeft:
        case ActionType::MouseRight:
        case ActionType::MouseMiddle:
        case ActionType::MouseBack:
        case ActionType::MouseForward:
            send_mouse_button(action.type, down);
            break;
        case ActionType::MouseWheelUp:
            if (down) {
                send_mouse_wheel(WHEEL_DELTA);
            }
            break;
        case ActionType::MouseWheelDown:
            if (down) {
                send_mouse_wheel(-WHEEL_DELTA);
            }
            break;
        }
    }

    void set_button_action_state_locked(size_t idx, bool down) {
        if (idx >= BUTTON_COUNT || m_runtime.button_action_down[idx] == down) {
            return;
        }

        m_runtime.button_action_down[idx] = down;
        apply_action(m_config.button_bindings[idx], down);
    }

    void set_axis_action_state_locked(size_t idx, bool down) {
        if (idx >= AXIS_COUNT || m_runtime.axis_action_down[idx] == down) {
            return;
        }

        m_runtime.axis_action_down[idx] = down;
        const Action& action = m_config.axis_bindings[idx];
        if (action_uses_axis_repeat(action)) {
            if (down) {
                apply_action(action, true);
                apply_action(action, false);
                m_runtime.axis_repeat_timers[idx] = AXIS_REPEAT_INITIAL_DELAY;
            } else {
                m_runtime.axis_repeat_timers[idx] = 0.0f;
            }
            return;
        }

        apply_action(action, down);
    }

    void process_buttons_locked(const XINPUT_GAMEPAD& gamepad) {
        for (size_t i = 0; i < BUTTON_COUNT; ++i) {
            const bool down = is_button_down(gamepad, i);
            if (m_runtime.buttons_down[i] != down) {
                m_runtime.buttons_down[i] = down;
                set_button_action_state_locked(i, down);
            }
        }
    }

    void process_axes_locked(float lx, float ly, float rx, float ry) {
        const float press_threshold = std::clamp(m_config.movement_press_threshold, 0.10f, 0.95f);
        const float release_threshold = std::clamp(
            std::min(m_config.movement_release_threshold, press_threshold - 0.01f),
            0.05f,
            0.90f
        );

        const std::array<bool, AXIS_COUNT> next_states{
            ly > 0.0f && axis_is_active(ly, m_runtime.axes_down[AxisLStickUp], press_threshold, release_threshold),
            ly < 0.0f && axis_is_active(ly, m_runtime.axes_down[AxisLStickDown], press_threshold, release_threshold),
            lx < 0.0f && axis_is_active(lx, m_runtime.axes_down[AxisLStickLeft], press_threshold, release_threshold),
            lx > 0.0f && axis_is_active(lx, m_runtime.axes_down[AxisLStickRight], press_threshold, release_threshold),
            ry > 0.0f && axis_is_active(ry, m_runtime.axes_down[AxisRStickUp], press_threshold, release_threshold),
            ry < 0.0f && axis_is_active(ry, m_runtime.axes_down[AxisRStickDown], press_threshold, release_threshold),
            rx < 0.0f && axis_is_active(rx, m_runtime.axes_down[AxisRStickLeft], press_threshold, release_threshold),
            rx > 0.0f && axis_is_active(rx, m_runtime.axes_down[AxisRStickRight], press_threshold, release_threshold),
        };

        for (size_t i = 0; i < AXIS_COUNT; ++i) {
            if (m_runtime.axes_down[i] != next_states[i]) {
                m_runtime.axes_down[i] = next_states[i];
                set_axis_action_state_locked(i, next_states[i]);
            }
        }
    }

    bool is_mouse_direction_enabled_locked() const {
        const size_t up = m_config.left_handed_mode ? AxisLStickUp : AxisRStickUp;
        const size_t down = m_config.left_handed_mode ? AxisLStickDown : AxisRStickDown;
        const size_t left = m_config.left_handed_mode ? AxisLStickLeft : AxisRStickLeft;
        const size_t right = m_config.left_handed_mode ? AxisLStickRight : AxisRStickRight;

        return
            m_config.axis_bindings[up].type == ActionType::MouseDirection &&
            m_config.axis_bindings[down].type == ActionType::MouseDirection &&
            m_config.axis_bindings[left].type == ActionType::MouseDirection &&
            m_config.axis_bindings[right].type == ActionType::MouseDirection;
    }

    void update_axis_repeats_locked(float delta) {
        for (size_t i = 0; i < AXIS_COUNT; ++i) {
            if (!m_runtime.axis_action_down[i] || !action_uses_axis_repeat(m_config.axis_bindings[i])) {
                m_runtime.axis_repeat_timers[i] = 0.0f;
                continue;
            }

            m_runtime.axis_repeat_timers[i] -= delta;
            if (m_runtime.axis_repeat_timers[i] > 0.0f) {
                continue;
            }

            const Action& action = m_config.axis_bindings[i];
            apply_action(action, true);
            apply_action(action, false);
            m_runtime.axis_repeat_timers[i] = AXIS_REPEAT_INTERVAL;
        }
    }

    void release_all_locked() {
        for (size_t i = 0; i < BUTTON_COUNT; ++i) {
            set_button_action_state_locked(i, false);
            m_runtime.buttons_down[i] = false;
        }

        for (size_t i = 0; i < AXIS_COUNT; ++i) {
            set_axis_action_state_locked(i, false);
            m_runtime.axes_down[i] = false;
            m_runtime.axis_repeat_timers[i] = 0.0f;
        }

        m_runtime.mouse_stick_x = 0.0f;
        m_runtime.mouse_stick_y = 0.0f;
        m_runtime.mouse_direction_enabled = false;
    }

    std::mutex m_state_mutex;
    Config m_config{};
    RuynHelperConfig m_ruyn_config{};
    RuntimeState m_runtime{};
    bool m_pending_lua_sync{false};
    bool m_pending_ruyn_lua_sync{false};
};
}

static InputMapperPlugin g_plugin{};
