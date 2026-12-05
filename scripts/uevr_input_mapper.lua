local CONFIG_PATH = "scripts\\mapper_config.cfg"
local EVENT_NAME = "InputMapper.Sync"
local MOUSE_DIRECTION_LABEL = "Mouse Direction"

local input_choices = {
    "None",
    "Left Mouse",
    "Right Mouse",
    "Middle Mouse",
    "Mouse Back",
    "Mouse Forward",
    "Mouse Wheel Up",
    "Mouse Wheel Down",
    "Space",
    "Enter",
    "Escape",
    "Tab",
    "Backspace",
    "Left Shift",
    "Right Shift",
    "Left Ctrl",
    "Right Ctrl",
    "Left Alt",
    "Right Alt",
    "Caps Lock",
    "A",
    "B",
    "C",
    "D",
    "E",
    "F",
    "G",
    "H",
    "I",
    "J",
    "K",
    "L",
    "M",
    "N",
    "O",
    "P",
    "Q",
    "R",
    "S",
    "T",
    "U",
    "V",
    "W",
    "X",
    "Y",
    "Z",
    "0",
    "1",
    "2",
    "3",
    "4",
    "5",
    "6",
    "7",
    "8",
    "9",
    "- Minus",
    "= Equals",
    "+ Plus",
    "^ Caret",
    "; Semicolon",
    "' Apostrophe",
    "` Grave",
    ", Comma",
    ". Period",
    "/ Slash",
    "Insert",
    "Delete",
    "Home",
    "End",
    "Page Up",
    "Page Down",
    "Up Arrow",
    "Down Arrow",
    "Left Arrow",
    "Right Arrow",
    "F1",
    "F2",
    "F3",
    "F4",
    "F5",
    "F6",
    "F7",
    "F8",
    "F9",
    "F10",
    "F11",
    "F12",
    "Print Screen",
    "Scroll Lock",
    "Pause",
    "Numpad 0",
    "Numpad 1",
    "Numpad 2",
    "Numpad 3",
    "Numpad 4",
    "Numpad 5",
    "Numpad 6",
    "Numpad 7",
    "Numpad 8",
    "Numpad 9",
    "Numpad . Decimal",
    "Numpad / Divide",
    "Numpad * Multiply",
    "Numpad - Subtract",
    "Numpad + Add",
    "Numpad Enter",
}

local axis_input_choices = { MOUSE_DIRECTION_LABEL }
for _, entry in ipairs(input_choices) do
    axis_input_choices[#axis_input_choices + 1] = entry
end

local button_order = {
    "LT", "RT", "LB", "RB",
    "A", "B", "X", "Y",
    "Back", "Start",
    "L3", "R3", "DPad Up", "DPad Down",
    "DPad Left", "DPad Right",
}

local axis_order = {
    "LStick Up", "LStick Down", "LStick Left", "LStick Right",
    "RStick Up", "RStick Down", "RStick Left", "RStick Right",
}

local left_stick_axis_order = {
    "LStick Up", "LStick Down", "LStick Left", "LStick Right",
}

local right_stick_axis_order = {
    "RStick Up", "RStick Down", "RStick Left", "RStick Right",
}

local button_display_names = {
    ["LT"] = "Left Trigger",
    ["RT"] = "Right Trigger",
    ["LB"] = "Left Shoulder Button / LGrip",
    ["RB"] = "Right Shoulder Button / RGrip",
    ["A"] = "A",
    ["B"] = "B / X",
    ["X"] = "X / B",
    ["Y"] = "Y",
    ["Back"] = "Back / 1 sec. Menu Button",
    ["Start"] = "Menu",
    ["L3"] = "Left Stick click",
    ["R3"] = "Right Stick click",
    ["DPad Up"] = "DPad Up",
    ["DPad Down"] = "DPad Down",
    ["DPad Left"] = "DPad Left",
    ["DPad Right"] = "DPad Right",
}

local axis_display_names = {
    ["LStick Up"] = "Left Stick Up",
    ["LStick Down"] = "Left Stick Down",
    ["LStick Left"] = "Left Stick Left",
    ["LStick Right"] = "Left Stick Right",
    ["RStick Up"] = "Right Stick Up",
    ["RStick Down"] = "Right Stick Down",
    ["RStick Left"] = "Right Stick Left",
    ["RStick Right"] = "Right Stick Right",
}

local default_button_bindings = {
    ["A"] = "Space",
    ["B"] = "Tab",
    ["X"] = "R",
    ["Y"] = "F",
    ["LB"] = "Left Shift",
    ["RB"] = "E",
    ["Back"] = "Tab",
    ["Start"] = "Escape",
    ["L3"] = "Left Ctrl",
    ["R3"] = "Q",
    ["DPad Up"] = "1",
    ["DPad Down"] = "2",
    ["DPad Left"] = "Mouse Wheel Up",
    ["DPad Right"] = "Mouse Wheel Down",
    ["LT"] = "Right Mouse",
    ["RT"] = "Left Mouse",
}

local default_axis_bindings = {
    ["LStick Up"] = "W",
    ["LStick Down"] = "S",
    ["LStick Left"] = "A",
    ["LStick Right"] = "D",
    ["RStick Up"] = MOUSE_DIRECTION_LABEL,
    ["RStick Down"] = MOUSE_DIRECTION_LABEL,
    ["RStick Left"] = MOUSE_DIRECTION_LABEL,
    ["RStick Right"] = MOUSE_DIRECTION_LABEL,
}

local function choice_index_from_label(label, choices)
    choices = choices or input_choices
    if label == "Mouse Left" then label = "Left Mouse" end
    if label == "Mouse Right" then label = "Right Mouse" end
    if label == "Mouse Middle" then label = "Middle Mouse" end
    for i, entry in ipairs(choices) do
        if entry == label then
            return i
        end
    end

    return 1
end

local function default_config()
    local button_bindings = {}
    local axis_bindings = {}

    for _, button_name in ipairs(button_order) do
        button_bindings[button_name] = choice_index_from_label(default_button_bindings[button_name] or "None")
    end

    for _, axis_name in ipairs(axis_order) do
        axis_bindings[axis_name] = choice_index_from_label(default_axis_bindings[axis_name] or "None", axis_input_choices)
    end

    return {
        mouse_sensitivity_x = 5.0,
        mouse_sensitivity_y = 5.0,
        left_deadzone = 0.24,
        right_deadzone = 0.12,
        movement_press_threshold = 0.38,
        movement_release_threshold = 0.24,
        movement_straight_assist = 0.0,
        enable_mapper = true,
        left_handed_mode = false,
        button_bindings = button_bindings,
        axis_bindings = axis_bindings,
    }
end

local config = default_config()
local MOVEMENT_PRESS_MIN = 0.10
local MOVEMENT_PRESS_MAX = 0.95
local MOVEMENT_RELEASE_MIN = 0.05
local MOVEMENT_RELEASE_MAX = 0.90
local MOVEMENT_STABILITY_GAP_MIN = 0.02
local MOVEMENT_STABILITY_GAP_MAX = 0.30
local DEFAULT_MOVEMENT_CENTER = (0.38 + 0.24) * 0.5

local function trim(value)
    if value == nil then
        return ""
    end

    return (value:gsub("^%s+", ""):gsub("%s+$", ""))
end

local function parse_bool(value)
    return value == "1" or value == "true" or value == "TRUE" or value == "True"
end

local function draw_help_marker(text)
    if imgui.same_line == nil or imgui.is_item_hovered == nil then
        return
    end

    imgui.same_line()
    if imgui.text_disabled ~= nil then
        imgui.text_disabled("(?)")
    else
        imgui.text("(?)")
    end

    if imgui.is_item_hovered() then
        if imgui.set_tooltip ~= nil then
            imgui.set_tooltip(text)
        elseif imgui.begin_tooltip ~= nil and imgui.end_tooltip ~= nil then
            imgui.begin_tooltip()
            if imgui.text_wrapped ~= nil then
                imgui.text_wrapped(text)
            else
                imgui.text(text)
            end
            imgui.end_tooltip()
        end
    end
end

local function clamp(value, min_value, max_value)
    if value < min_value then
        return min_value
    end

    if value > max_value then
        return max_value
    end

    return value
end

local function refresh_movement_center()
    local center = (config.movement_press_threshold + config.movement_release_threshold) * 0.5
    config.movement_threshold_center = clamp(center, MOVEMENT_RELEASE_MIN, MOVEMENT_PRESS_MAX)
end

local function get_movement_gap()
    return clamp(
        config.movement_press_threshold - config.movement_release_threshold,
        MOVEMENT_STABILITY_GAP_MIN,
        MOVEMENT_STABILITY_GAP_MAX
    )
end

local function get_movement_stability_value()
    local gap = get_movement_gap()
    return (gap - MOVEMENT_STABILITY_GAP_MIN) / (MOVEMENT_STABILITY_GAP_MAX - MOVEMENT_STABILITY_GAP_MIN)
end

local function apply_movement_stability_value(value)
    local center = config.movement_threshold_center or DEFAULT_MOVEMENT_CENTER
    local gap = MOVEMENT_STABILITY_GAP_MIN + (MOVEMENT_STABILITY_GAP_MAX - MOVEMENT_STABILITY_GAP_MIN) * value
    local half_gap = gap * 0.5

    local press = center + half_gap
    local release = center - half_gap

    if press > MOVEMENT_PRESS_MAX then
        local overflow = press - MOVEMENT_PRESS_MAX
        press = MOVEMENT_PRESS_MAX
        release = release - overflow
    end

    if release < MOVEMENT_RELEASE_MIN then
        local overflow = MOVEMENT_RELEASE_MIN - release
        release = MOVEMENT_RELEASE_MIN
        press = press + overflow
    end

    press = clamp(press, MOVEMENT_PRESS_MIN, MOVEMENT_PRESS_MAX)
    release = clamp(release, MOVEMENT_RELEASE_MIN, MOVEMENT_RELEASE_MAX)

    if release >= press then
        release = math.max(MOVEMENT_RELEASE_MIN, press - 0.01)
    end

    config.movement_press_threshold = press
    config.movement_release_threshold = release
    refresh_movement_center()
end

local function apply_default_mapper_config(preserve_enabled)
    local enabled = config.enable_mapper
    config = default_config()

    if preserve_enabled then
        config.enable_mapper = enabled
    end

    refresh_movement_center()
end

local function apply_config_payload(raw)
    if raw == nil or raw == "" then
        return
    end

    for line in raw:gmatch("[^\r\n]+") do
        local eq = line:find("=", 1, true)
        if eq ~= nil then
            local key = trim(line:sub(1, eq - 1))
            local value = trim(line:sub(eq + 1))

            if key == "mouse_sensitivity" then
                local parsed = tonumber(value)
                config.mouse_sensitivity_x = parsed or config.mouse_sensitivity_x
                config.mouse_sensitivity_y = parsed or config.mouse_sensitivity_y
            elseif key == "mouse_sensitivity_x" then
                config.mouse_sensitivity_x = tonumber(value) or config.mouse_sensitivity_x
            elseif key == "mouse_sensitivity_y" then
                config.mouse_sensitivity_y = tonumber(value) or config.mouse_sensitivity_y
            elseif key == "left_deadzone" then
                config.left_deadzone = tonumber(value) or config.left_deadzone
            elseif key == "right_deadzone" then
                config.right_deadzone = tonumber(value) or config.right_deadzone
            elseif key == "movement_press_threshold" then
                config.movement_press_threshold = tonumber(value) or config.movement_press_threshold
            elseif key == "movement_release_threshold" then
                config.movement_release_threshold = tonumber(value) or config.movement_release_threshold
            elseif key == "movement_straight_assist" then
                config.movement_straight_assist = tonumber(value) or config.movement_straight_assist
            elseif key == "enable_mapper" then
                config.enable_mapper = parse_bool(value)
            elseif key == "block_gamepad" then
                config.enable_mapper = parse_bool(value)
            elseif key == "left_handed_mode" then
                config.left_handed_mode = parse_bool(value)
            elseif key:sub(1, 7) == "button." then
                local button_name = key:sub(8)
                local idx = choice_index_from_label(value)
                if config.button_bindings[button_name] ~= nil and input_choices[idx] then
                    config.button_bindings[button_name] = idx
                end
            elseif key:sub(1, 5) == "axis." then
                local axis_name = key:sub(6)
                local idx = choice_index_from_label(value, axis_input_choices)
                if config.axis_bindings[axis_name] ~= nil and axis_input_choices[idx] then
                    config.axis_bindings[axis_name] = idx
                end
            elseif key:sub(1, 8) == "binding." then
                local legacy_name = key:sub(9)
                local idx = choice_index_from_label(value)
                local axis_idx = choice_index_from_label(value, axis_input_choices)
                if config.button_bindings[legacy_name] ~= nil and input_choices[idx] then
                    config.button_bindings[legacy_name] = idx
                elseif config.axis_bindings[legacy_name] ~= nil and axis_input_choices[axis_idx] then
                    config.axis_bindings[legacy_name] = axis_idx
                end
            end
        end
    end
end

local function load_config()
    -- Persistence is handled by the plugin so the correct profile path is used.
end

local function save_config()
    return true
end

local function dispatch_config()
    local lines = {
        "mouse_sensitivity_x=" .. tostring(config.mouse_sensitivity_x),
        "mouse_sensitivity_y=" .. tostring(config.mouse_sensitivity_y),
        "left_deadzone=" .. tostring(config.left_deadzone),
        "right_deadzone=" .. tostring(config.right_deadzone),
        "movement_press_threshold=" .. tostring(config.movement_press_threshold),
        "movement_release_threshold=" .. tostring(config.movement_release_threshold),
        "movement_straight_assist=" .. tostring(config.movement_straight_assist),
        "enable_mapper=" .. (config.enable_mapper and "1" or "0"),
        "left_handed_mode=" .. (config.left_handed_mode and "1" or "0"),
    }

    for _, button_name in ipairs(button_order) do
        local idx = config.button_bindings[button_name] or 1
        local label = input_choices[idx] or "None"
        lines[#lines + 1] = "button." .. button_name .. "=" .. label
    end

    for _, axis_name in ipairs(axis_order) do
        local idx = config.axis_bindings[axis_name] or 1
        local label = axis_input_choices[idx] or "None"
        lines[#lines + 1] = "axis." .. axis_name .. "=" .. label
    end

    local payload = table.concat(lines, "\n")
    uevr.api:dispatch_custom_event(EVENT_NAME, payload)
end

local function persist_and_dispatch()
    save_config()
    dispatch_config()
end

local function did_item_edit_commit(changed)
    if not changed then
        return false
    end

    if imgui.is_item_deactivated_after_edit ~= nil then
        return imgui.is_item_deactivated_after_edit()
    end

    return true
end

local function get_compact_combo_width()
    if imgui.get_content_region_avail ~= nil then
        local avail = imgui.get_content_region_avail()
        if avail ~= nil and avail.x ~= nil then
            return math.max(120.0, avail.x * 0.5)
        end
    end

    return 180.0
end

local function get_slider_width()
    return get_compact_combo_width() + 30.0
end

local function begin_compact_combo()
    if imgui.push_item_width ~= nil then
        imgui.push_item_width(get_compact_combo_width())
        return true
    end

    return false
end

local function end_compact_combo(pushed)
    if pushed and imgui.pop_item_width ~= nil then
        imgui.pop_item_width()
    end
end

local function begin_slider_width()
    if imgui.push_item_width ~= nil then
        imgui.push_item_width(get_slider_width())
        return true
    end

    return false
end

local function end_slider_width(pushed)
    if pushed and imgui.pop_item_width ~= nil then
        imgui.pop_item_width()
    end
end

local swapped_axis_name = {
    ["LStick Up"] = "RStick Up",
    ["LStick Down"] = "RStick Down",
    ["LStick Left"] = "RStick Left",
    ["LStick Right"] = "RStick Right",
    ["RStick Up"] = "LStick Up",
    ["RStick Down"] = "LStick Down",
    ["RStick Left"] = "LStick Left",
    ["RStick Right"] = "LStick Right",
}

local function get_ui_axis_binding_name(axis_name)
    if not config.left_handed_mode then
        return axis_name
    end

    return swapped_axis_name[axis_name] or axis_name
end

load_config()
config.movement_press_threshold = math.max(MOVEMENT_PRESS_MIN, math.min(MOVEMENT_PRESS_MAX, tonumber(config.movement_press_threshold) or 0.38))
config.movement_release_threshold = math.max(MOVEMENT_RELEASE_MIN, math.min(MOVEMENT_RELEASE_MAX, tonumber(config.movement_release_threshold) or 0.24))
if config.movement_release_threshold >= config.movement_press_threshold then
    config.movement_release_threshold = math.max(MOVEMENT_RELEASE_MIN, config.movement_press_threshold - 0.01)
end
config.movement_straight_assist = math.max(0.0, math.min(0.60, tonumber(config.movement_straight_assist) or 0.0))
refresh_movement_center()

uevr.sdk.callbacks.on_lua_event(function(event_name, event_data)
    if event_name ~= "InputMapper.Config" then
        return
    end

    apply_config_payload(event_data)
    config.movement_press_threshold = math.max(MOVEMENT_PRESS_MIN, math.min(MOVEMENT_PRESS_MAX, tonumber(config.movement_press_threshold) or 0.38))
    config.movement_release_threshold = math.max(MOVEMENT_RELEASE_MIN, math.min(MOVEMENT_RELEASE_MAX, tonumber(config.movement_release_threshold) or 0.24))
    if config.movement_release_threshold >= config.movement_press_threshold then
        config.movement_release_threshold = math.max(MOVEMENT_RELEASE_MIN, config.movement_press_threshold - 0.01)
    end
    config.movement_straight_assist = math.max(0.0, math.min(0.60, tonumber(config.movement_straight_assist) or 0.0))
    refresh_movement_center()
end)

uevr.sdk.callbacks.on_draw_ui(function()
    imgui.text("Input Mapper")
    imgui.text("Set Touch Controller buttons to control games without gamepad support.")

    local changed_enable, new_enable = imgui.checkbox("Enable##input_mapper", config.enable_mapper)
    if changed_enable then
        config.enable_mapper = new_enable
        persist_and_dispatch()
    end

    if imgui.button("Reset##input_mapper") then
        apply_default_mapper_config(true)
        persist_and_dispatch()
    end
    draw_help_marker("Reset all bindings, deadzones and sensitivity settings to default values")

    local pushed_slider = begin_slider_width()
    local changed_sensitivity_x, new_sensitivity_x = imgui.slider_float("Mouse Sensitivity X", config.mouse_sensitivity_x, 1.0, 20.0)
    end_slider_width(pushed_slider)
    if changed_sensitivity_x then
        config.mouse_sensitivity_x = new_sensitivity_x
    end
    if did_item_edit_commit(changed_sensitivity_x) then
        persist_and_dispatch()
    end

    pushed_slider = begin_slider_width()
    local changed_sensitivity_y, new_sensitivity_y = imgui.slider_float("Mouse Sensitivity Y", config.mouse_sensitivity_y, 1.0, 20.0)
    end_slider_width(pushed_slider)
    if changed_sensitivity_y then
        config.mouse_sensitivity_y = new_sensitivity_y
    end
    if did_item_edit_commit(changed_sensitivity_y) then
        persist_and_dispatch()
    end

    pushed_slider = begin_slider_width()
    local changed_left_dz, new_left_dz = imgui.slider_float("Left Stick Deadzone", config.left_deadzone, 0.0, 0.75)
    end_slider_width(pushed_slider)
    if changed_left_dz then
        config.left_deadzone = new_left_dz
    end
    if did_item_edit_commit(changed_left_dz) then
        persist_and_dispatch()
    end

    pushed_slider = begin_slider_width()
    local changed_right_dz, new_right_dz = imgui.slider_float("Right Stick Deadzone", config.right_deadzone, 0.0, 0.75)
    end_slider_width(pushed_slider)
    if changed_right_dz then
        config.right_deadzone = new_right_dz
    end
    if did_item_edit_commit(changed_right_dz) then
        persist_and_dispatch()
    end

    local changed_left_handed, new_left_handed = imgui.checkbox("Left-handed Mode", config.left_handed_mode)
    if changed_left_handed then
        config.left_handed_mode = new_left_handed
        persist_and_dispatch()
    end

    imgui.text("Mouse+Keyboard Buttons / Gamepad Buttons / Touchpad Buttons")

    for _, axis_name in ipairs(left_stick_axis_order) do
        local binding_name = get_ui_axis_binding_name(axis_name)
        local current_idx = config.axis_bindings[binding_name] or 1
        local pushed = begin_compact_combo()
        local changed, new_idx = imgui.combo("##axis_" .. axis_name, current_idx, axis_input_choices)
        end_compact_combo(pushed)
        imgui.same_line()
        imgui.text(axis_display_names[axis_name] or axis_name)
        if changed and axis_input_choices[new_idx] then
            config.axis_bindings[binding_name] = new_idx
            persist_and_dispatch()
        end
    end

    for _, button_name in ipairs(button_order) do
        local current_idx = config.button_bindings[button_name] or 1
        local pushed = begin_compact_combo()
        local changed, new_idx = imgui.combo("##button_" .. button_name, current_idx, input_choices)
        end_compact_combo(pushed)
        imgui.same_line()
        imgui.text(button_display_names[button_name] or button_name)
        if changed and input_choices[new_idx] then
            config.button_bindings[button_name] = new_idx
            persist_and_dispatch()
        end
    end

    for _, axis_name in ipairs(right_stick_axis_order) do
        local binding_name = get_ui_axis_binding_name(axis_name)
        local current_idx = config.axis_bindings[binding_name] or 1
        local pushed = begin_compact_combo()
        local changed, new_idx = imgui.combo("##axis_" .. axis_name, current_idx, axis_input_choices)
        end_compact_combo(pushed)
        imgui.same_line()
        imgui.text(axis_display_names[axis_name] or axis_name)
        if changed and axis_input_choices[new_idx] then
            config.axis_bindings[binding_name] = new_idx
            persist_and_dispatch()
        end
    end

    imgui.separator()
end)

uevr.api:dispatch_custom_event("InputMapper.RequestConfig", "")

uevr.sdk.callbacks.on_script_reset(function()
    uevr.api:dispatch_custom_event("InputMapper.RequestConfig", "")
end)
