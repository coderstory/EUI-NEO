#include "components/button.h"
#include <cmath>
#include <iostream>

// 文案节点 id 契约（2026-11-30 bug#515）：build() 的文案走「逐态双文本」——
// 常态节点恒为 `<id>.text.normal`（hover 时渐隐），hover 节点 `<id>.text.hover`
// 渐显（components/button.h:269-297）。单 `.text` 节点分支只在 textHover/
// textPressed 双向透明时可达，而 core::Color 默认 alpha=1 使判定恒真，因此
// 单 `.text` 节点实际不存在；同批 button_icon_only_text.cpp 已按 `.text.normal`
// 实证锁定该契约（并在 DevDesk agent_module.cpp 侧对齐同名 id）。本用例只读颜色，
// 断言面随之落到 `.text.normal`，不改产品的逐态拆层。
int main() {
    core::dsl::Ui ui;

    auto compose = [&](bool disabled, bool hasOverride = false,
                       core::Color overrideColor = {1.0f, 1.0f, 1.0f, 1.0f},
                       const std::string& id = "btn") {
        ui.begin("root");
        auto builder = components::button(ui, id)
            .size(160.0f, 44.0f)
            .text("Apply")
            .textColor(core::Color{0.10f, 0.12f, 0.16f, 1.0f})
            .iconColor(core::Color{0.10f, 0.12f, 0.16f, 1.0f})
            .disabled(disabled);
        if (hasOverride) {
            builder.disabledTextColor(overrideColor);
        }
        builder.build();
        ui.end();
        ui.layout(400.0f, 300.0f);
    };

    auto nearly = [](float a, float b) { return std::fabs(a - b) < 1e-4f; };
    auto sameColor = [&](const core::Color& c, float r, float g, float b, float a) {
        return nearly(c.r, r) && nearly(c.g, g) && nearly(c.b, b) && nearly(c.a, a);
    };

    // 正常态：文字颜色原样。
    compose(false);
    auto* normal = ui.find("btn.text.normal");
    auto* normalIcon = ui.find("btn.icon");
    if (!normal || !sameColor(normal->textColor, 0.10f, 0.12f, 0.16f, 1.0f)) {
        std::cerr << "Enabled button text color changed unexpectedly\n";
        return 1;
    }
    if (normalIcon && !sameColor(normalIcon->textColor, 0.10f, 0.12f, 0.16f, 1.0f)) {
        std::cerr << "Enabled button icon color changed unexpectedly\n";
        return 2;
    }

    // disabled 默认置灰：现有 text 色 40% 透明度（alpha 同比缩放）。
    compose(true);
    auto* gray = ui.find("btn.text.normal");
    if (!gray || !sameColor(gray->textColor, 0.10f, 0.12f, 0.16f, 0.40f)) {
        std::cerr << "Disabled button must gray text to 40% opacity\n";
        return 3;
    }
    if (!ui.find("btn.bg")->disabled) {
        std::cerr << "Disabled button background must stay non-interactive\n";
        return 4;
    }

    // disabledTextColor 覆盖：完全使用传入色。
    compose(true, true, core::Color{0.5f, 0.5f, 0.55f, 0.8f}, "btn2");
    auto* overridden = ui.find("btn2.text.normal");
    if (!overridden || !sameColor(overridden->textColor, 0.5f, 0.5f, 0.55f, 0.8f)) {
        std::cerr << "disabledTextColor override was not applied\n";
        return 5;
    }

    std::cout << "Button disabled auto-gray, override and enabled regression passed\n";
    return 0;
}
