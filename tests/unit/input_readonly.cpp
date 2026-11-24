#include "components/input.h"
#include <iostream>
#include <string>

// bug478：InputBuilder::readOnly —— 开启后一切文本变更通道被拦（字符输入 /
// IME 合成与提交 / 粘贴 / 删除与退格 / 剪切 / 撤销与重做 / 多行回车换行），
// 非变更交互（光标移动、全选）保留；未开启时既有编辑行为不变（回归对照）。
int main() {
    using Model = components::input_detail::InputModel;

    auto press = [](core::InputKey key, bool shortcut = false) {
        core::KeyEvent event;
        event.key = key;
        event.action = core::KeyAction::Press;
        if (shortcut) {
            event.modifiers.control = true;
            event.modifiers.super = true;  // shortcut() 在 macOS 读 super、其余平台读 control
        }
        return event;
    };
    auto typed = [](const std::string& text, const std::string& paste = {}, const std::string& composition = {}) {
        core::TextInputEvent event;
        event.text = text;
        event.pasteText = paste;
        event.compositionText = composition;
        event.composing = !composition.empty();
        event.compositionChanged = !composition.empty();
        return event;
    };

    // ---- 1. readOnly：字符输入 / 粘贴 / IME 合成不落文本、不触发 onChange ----
    {
        core::dsl::Ui ui;
        int changeCalls = 0;
        ui.begin("root");
        components::input(ui, "ro.field")
            .size(200.0f, 44.0f)
            .value("seed")
            .readOnly(true)
            .onChange([&changeCalls](const std::string&) { ++changeCalls; })
            .build();
        ui.end();
        ui.layout(400.0f, 300.0f);
        auto& state = ui.state<Model::InputState>("ro.field");
        auto* hit = ui.find("ro.field.hit");
        state.cursor = static_cast<int>(state.text.size());
        hit->onTextInput(typed("abc"));
        hit->onTextInput(typed("", "pasted"));
        hit->onTextInput(typed("", "", "中文"));
        if (state.text != "seed" || !state.compositionText.empty() || changeCalls != 0) {
            std::cerr << "readOnly must reject char input / paste / IME composition\n";
            return 1;
        }
    }

    // ---- 2. readOnly：删除 / 退格 / 剪切 / 撤销不落文本，光标移动与全选保留 ----
    {
        core::dsl::Ui ui;
        ui.begin("root");
        components::input(ui, "ro.keys")
            .size(200.0f, 44.0f)
            .value("seed")
            .readOnly()
            .build();
        ui.end();
        ui.layout(400.0f, 300.0f);
        auto& state = ui.state<Model::InputState>("ro.keys");
        auto* hit = ui.find("ro.keys.hit");
        state.cursor = 0;
        hit->onKeyEvent(press(core::InputKey::Delete));
        state.cursor = static_cast<int>(state.text.size());
        hit->onKeyEvent(press(core::InputKey::Backspace));
        state.selectionStart = 0;
        state.selectionEnd = static_cast<int>(state.text.size());
        state.cursor = state.selectionEnd;
        hit->onKeyEvent(press(core::InputKey::X, true));
        hit->onKeyEvent(press(core::InputKey::Z, true));
        hit->onKeyEvent(press(core::InputKey::Y, true));
        if (state.text != "seed") {
            std::cerr << "readOnly must reject Delete / Backspace / Cut / Undo / Redo\n";
            return 2;
        }
        state.selectionStart = state.cursor;
        state.selectionEnd = state.cursor;
        hit->onKeyEvent(press(core::InputKey::Left));
        if (state.cursor != static_cast<int>(state.text.size()) - 1) {
            std::cerr << "readOnly must keep cursor movement\n";
            return 3;
        }
        hit->onKeyEvent(press(core::InputKey::A, true));
        if (state.selectionStart != 0 || state.selectionEnd != static_cast<int>(state.text.size())) {
            std::cerr << "readOnly must keep select-all\n";
            return 4;
        }
    }

    // ---- 3. readOnly 多行：回车不插入换行 ----
    {
        core::dsl::Ui ui;
        ui.begin("root");
        components::input(ui, "ro.multi")
            .size(200.0f, 120.0f)
            .value("line1")
            .multiline(true)
            .readOnly(true)
            .build();
        ui.end();
        ui.layout(400.0f, 300.0f);
        auto& state = ui.state<Model::InputState>("ro.multi");
        state.cursor = static_cast<int>(state.text.size());
        ui.find("ro.multi.hit")->onKeyEvent(press(core::InputKey::Enter));
        if (state.text != "line1") {
            std::cerr << "readOnly multiline must not insert newline on Enter\n";
            return 5;
        }
    }

    // ---- 4. 回归对照：未开启 readOnly 时文本输入与退格仍生效 ----
    {
        core::dsl::Ui ui;
        std::string changed;
        ui.begin("root");
        components::input(ui, "rw.field")
            .size(200.0f, 44.0f)
            .value("seed")
            .onChange([&changed](const std::string& value) { changed = value; })
            .build();
        ui.end();
        ui.layout(400.0f, 300.0f);
        auto& state = ui.state<Model::InputState>("rw.field");
        auto* hit = ui.find("rw.field.hit");
        state.cursor = static_cast<int>(state.text.size());
        hit->onTextInput(typed("!"));
        if (state.text != "seed!" || changed != "seed!") {
            std::cerr << "default (readOnly off) must still accept text input\n";
            return 6;
        }
        hit->onKeyEvent(press(core::InputKey::Backspace));
        if (state.text != "seed") {
            std::cerr << "default (readOnly off) Backspace must still delete\n";
            return 7;
        }
    }

    std::cout << "Input readOnly semantics passed\n";
    return 0;
}