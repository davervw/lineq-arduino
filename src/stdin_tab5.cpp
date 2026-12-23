// stdin_tab5.cpp
//
// lineq-arduino
// Copyright (c) 2026 by David R. Van Wagner
// MIT License

#include "config.h"

#include "stdin_tab5.h"

#include <M5UnitUnified.h>
#include <M5UnitUnifiedKEYBOARD.h>

namespace {

m5::unit::UnitUnified units;
m5::unit::UnitTab5Keyboard keyboard;
bool keyboard_initialized = false;

bool event_is_word(const m5::unit::tab5_keyboard::Event& event, const char* word)
{
    size_t index = 0;
    for (; word[index] != '\0'; ++index) {
        if (index >= event.chr.length) {
            return false;
        }

        char ch = event.chr.chars[index];
        if (ch >= 'A' && ch <= 'Z') {
            ch = static_cast<char>(ch - 'A' + 'a');
        }
        if (ch != word[index]) {
            return false;
        }
    }
    return index == event.chr.length;
}

bool initialize_keyboard()
{
    auto config = keyboard.config();
    config.mode = m5::unit::tab5_keyboard::Mode::Character;
    keyboard.config(config);

    Wire.end();
    Wire.begin(0, 1, keyboard.component_config().clock);
    if (!units.add(keyboard, Wire) || !units.begin()) {
        return false;
    }

    keyboard_initialized = true;
    return true;
}

void remove_last_character(std::string& text)
{
    if (text.empty()) {
        return;
    }

    size_t first_byte = text.size() - 1;
    while (first_byte > 0 &&
           (static_cast<unsigned char>(text[first_byte]) & 0xC0U) == 0x80U) {
        --first_byte;
    }
    text.erase(first_byte);
}

std::string visible_input(const std::string& input, const int32_t available_width)
{
    std::string visible = input;
    while (!visible.empty() && M5.Display.textWidth(visible.c_str()) > available_width) {
        size_t next_character = 1;
        while (next_character < visible.size() &&
               (static_cast<unsigned char>(visible[next_character]) & 0xC0U) == 0x80U) {
            ++next_character;
        }
        visible.erase(0, next_character);
    }
    return visible;
}

int32_t draw_input(const std::string& input, const int32_t y)
{
    constexpr char prompt[] = "> ";
    const int32_t prompt_width = M5.Display.textWidth(prompt);
    const int32_t cursor_width = M5.Display.textWidth("_");
    const std::string visible = visible_input(
        input, M5.Display.width() - prompt_width - cursor_width);

    M5.Display.fillRect(0, y, M5.Display.width(), M5.Display.fontHeight(), TFT_BLACK);
    M5.Display.drawString(prompt, 0, y);
    M5.Display.drawString(visible.c_str(), prompt_width, y);
    return prompt_width + M5.Display.textWidth(visible.c_str());
}

void draw_cursor(const int32_t x, const int32_t y, const bool visible)
{
    if (visible) {
        M5.Display.drawString("_", x, y);
    } else {
        M5.Display.fillRect(x, y, M5.Display.textWidth("_"), M5.Display.fontHeight(), TFT_BLACK);
    }
}

}  // namespace

std::string read_tab5_stdin()
{
    if (!keyboard_initialized && !initialize_keyboard()) {
        M5_LOGE("Failed to initialize the Tab5 keyboard");
        M5.Display.println("Failed to initialize the Tab5 keyboard.");
        return {};
    }

    M5.Display.setTextSize(3);
    M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);

    const int32_t y = M5.Display.height() - M5.Display.fontHeight();
    std::string input;
    int32_t cursor_x = 0;
    bool cursor_visible = true;
    bool redraw = true;
    uint32_t last_cursor_toggle = millis();

    for (;;) {
        M5.update();
        units.update();

        while (!keyboard.empty()) {
            const auto event = keyboard.oldest();
            if (event.type == m5::unit::tab5_keyboard::EventType::Character) {
                if (event_is_word(event, "enter")) {
                    keyboard.discard();
                    draw_input(input, y);
                    return input;
                }
                if (event_is_word(event, "backspace") || event_is_word(event, "del")) {
                    const size_t old_size = input.size();
                    remove_last_character(input);
                    redraw = redraw || input.size() != old_size;
                    keyboard.discard();
                    continue;
                }
                if (event_is_word(event, "esc") || event_is_word(event, "tab")) {
                    keyboard.discard();
                    continue;
                }
                for (uint8_t i = 0; i < event.chr.length; ++i) {
                    const unsigned char ch = static_cast<unsigned char>(event.chr.chars[i]);
                    if (ch == '\r' || ch == '\n') {
                        keyboard.discard();
                        draw_input(input, y);
                        return input;
                    }
                    if (ch == '\b' || ch == 0x7F) {
                        const size_t old_size = input.size();
                        remove_last_character(input);
                        redraw = redraw || input.size() != old_size;
                    } else if (ch >= 0x20) {
                        input.push_back(static_cast<char>(ch));
                        redraw = true;
                    }
                }
            }
            keyboard.discard();
        }

        if (redraw) {
            cursor_x = draw_input(input, y);
            cursor_visible = true;
            draw_cursor(cursor_x, y, cursor_visible);
            last_cursor_toggle = millis();
            redraw = false;
        }

        const uint32_t now = millis();
        if (now - last_cursor_toggle >= 333) {
            cursor_visible = !cursor_visible;
            last_cursor_toggle = now;
            draw_cursor(cursor_x, y, cursor_visible);
        }
        delay(1);
    }
}
