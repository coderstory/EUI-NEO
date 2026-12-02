#pragma once

// 文本家族头：TextBuilder + Ui::text 工厂定义。
// 家族头之间禁止互相 include（隔离前提）。

#include "core/dsl_builder_base.h"
#include "core/dsl_core.h"
#include "core/dsl_ui.h"

#include <algorithm>
#include <string>
#include <vector>

namespace core::dsl {

class TextBuilder : public BuilderBase<TextBuilder> {
public:
    TextBuilder(Ui& ui, Element* element) : BuilderBase<TextBuilder>(ui, element) {}

    TextBuilder& text(const std::string& value) {
        element_->text = value;
        return *this;
    }

    TextBuilder& fontFamily(const std::string& value) {
        element_->fontFamily = value;
        return *this;
    }

    TextBuilder& fontSize(float value) {
        element_->fontSize = std::max(1.0f, value);
        return *this;
    }

    TextBuilder& fontWeight(int value) {
        element_->fontWeight = value;
        return *this;
    }

    TextBuilder& color(const Color& value) {
        element_->textColor = value;
        return *this;
    }

    TextBuilder& opacity(float value) {
        element_->opacity = std::clamp(value, 0.0f, 1.0f);
        return *this;
    }

    TextBuilder& maxWidth(float value) {
        element_->maxWidth = std::max(0.0f, value);
        return *this;
    }

    TextBuilder& wrap(bool value = true) {
        element_->wrap = value;
        return *this;
    }

    /// 单行溢出行为。默认 Clip；Ellipsis 需要 wrap(false) + maxWidth > 0。
    TextBuilder& overflow(TextOverflow value) {
        element_->overflow = value;
        return *this;
    }

    TextBuilder& horizontalAlign(HorizontalAlign value) {
        element_->horizontalAlign = value;
        return *this;
    }

    TextBuilder& verticalAlign(VerticalAlign value) {
        element_->verticalAlign = value;
        return *this;
    }

    TextBuilder& lineHeight(float value) {
        element_->lineHeight = std::max(0.0f, value);
        return *this;
    }

    /// 字距（px，可负）：每个字形 advance 之后都加、含末字形；终端网格对齐专用（bug516）。
    TextBuilder& letterSpacing(float value) {
        element_->letterSpacing = value;
        return *this;
    }

    /// 追加一个颜色 run（可多次调用，后写覆盖前写；渲染前统一归一化）。
    /// 字节偏移是 .text() 全文的 UTF-8 偏移，未命中 run 的部分用 .color()。
    TextBuilder& run(int byteStart, int byteEnd, const Color& color) {
        element_->textRuns.push_back(core::TextRun{byteStart, byteEnd, color});
        return *this;
    }

    /// 整批设置 runs（语法高亮器产出的标准形态）。
    TextBuilder& runs(std::vector<core::TextRun> value) {
        element_->textRuns = std::move(value);
        return *this;
    }

    /// 清空 runs，回到单色。
    TextBuilder& clearRuns() {
        element_->textRuns.clear();
        return *this;
    }

    TextBuilder& icon(unsigned int codepoint) {
        element_->text = utf8(codepoint);
        element_->fontFamily = "Icon";
        return *this;
    }

    TextBuilder& icon(const std::string& value) {
        element_->text = value;
        element_->fontFamily = "Icon";
        return *this;
    }

};

inline TextBuilder Ui::text(const std::string& id) {
    return TextBuilder(*this, addElement(ElementKind::Text, id));
}

} // namespace core::dsl
