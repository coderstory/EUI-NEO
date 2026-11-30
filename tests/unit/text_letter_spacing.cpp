// text_letter_spacing: TextStyle::letterSpacing 契约（终端网格对齐，bug516 ②）。
//
// 设计约束：
//   - 语义 = 每个字形 advance 之后都加、含末字形 ⇒ 测宽 = 原宽 + 字形数 × spacing。
//   - 默认 0 与引入前逐字节一致；负值合法（字形偏宽时压回网格）。
//   - measureTextMetrics(…, letterSpacing) 与 TextPrimitive 布局同口径。
//   - DSL `.letterSpacing(x)` 必须真正写进 Element，并经 setLetterSpacing 到达 shaping。

#include "components/text.h"
#include "core/dsl.h"
#include "core/render/text.h"

#include <cstddef>
#include <iostream>
#include <string>

namespace {

int failures = 0;

void check(bool condition, const char* what) {
    if (!condition) {
        std::cerr << "text_letter_spacing: FAILED - " << what << "\n";
        ++failures;
    }
}

bool close(float left, float right) {
    const float diff = left - right;
    return diff <= 0.01f && diff >= -0.01f;
}

/// 杭州 / ░▒▓ 写成转义：Windows MSVC 无 /utf-8 时源码字面量不稳定。
const char* kHangzhou = "Hangzhou \xE6\x9D\xAD\xE5\xB7\x9E";
const char* kShades = "\xE2\x96\x91\xE2\x96\x92\xE2\x96\x93";

float widthOf(const char* text, float letterSpacing) {
    return core::TextPrimitive::measureTextWidth(text, "", 16.0f, 400, letterSpacing);
}

/// 与 runtime prepareText 同一条路：setter 改 style_.letterSpacing，布局时并入 advance。
float layoutWidth(const char* text, float letterSpacing) {
    core::TextPrimitive primitive;
    primitive.initialize();
    primitive.setText(text);
    primitive.setLetterSpacing(letterSpacing);
    primitive.prepare();
    return primitive.measuredSize().x;
}

void testDefaultIsZero() {
    check(core::TextStyle{}.letterSpacing == 0.0f, "default: TextStyle.letterSpacing == 0");
    core::TextPrimitive primitive;
    check(primitive.style().letterSpacing == 0.0f, "default: primitive style letterSpacing == 0");
    core::dsl::Ui ui;
    ui.text("plain").text("Hello").build();
    const core::dsl::Element* plain = ui.find("plain");
    check(plain != nullptr && plain->letterSpacing == 0.0f, "default: Element.letterSpacing == 0");
}

/// 测宽 = 原宽 + 字形数 × spacing（ASCII / 中英混排 / 块字符；正值与负值）。
void testMeasureWidthScalesPerGlyph() {
    check(widthOf("Hello", 0.0f) > 0.0f, "measure: font loaded, base width > 0");
    struct Case {
        const char* text;
        std::size_t glyphs;
    };
    const Case cases[] = {{kHangzhou, 11u}, {kShades, 3u}};
    for (const Case& item : cases) {
        const float base = widthOf(item.text, 0.0f);
        check(close(widthOf(item.text, 1.5f), base + static_cast<float>(item.glyphs) * 1.5f),
              "measure: width == base + glyphs * spacing");
        check(close(widthOf(item.text, -0.25f), base - static_cast<float>(item.glyphs) * 0.25f),
              "measure: negative spacing compresses per glyph");
    }
    const float hello = widthOf("Hello", 0.0f);
    check(close(widthOf("Hello", 1.5f), hello + 5.0f * 1.5f), "measure: Hello == base + 5 * spacing");
    // 4 参老入口 = spacing 0：既有调用点零行为变化。
    check(core::TextPrimitive::measureTextWidth("Hello", "", 16.0f, 400) == hello,
          "measure: legacy 4-arg overload == spacing 0");
}

/// caretX 站数 = 字形数 + 1，第 j 站 = 原值 + j × spacing（measureTextSize 换行判定吃它）。
void testMetricsCarets() {
    const core::TextPrimitive::TextMetrics base =
        core::TextPrimitive::measureTextMetrics("Hello", "", 16.0f, 400);
    const core::TextPrimitive::TextMetrics spaced =
        core::TextPrimitive::measureTextMetrics("Hello", "", 16.0f, 400, 1.5f);
    check(base.caretX.size() == 6u && spaced.caretX.size() == 6u, "metrics: caretX stops == glyphs + 1");
    for (std::size_t stop = 0; stop < spaced.caretX.size(); ++stop) {
        check(close(spaced.caretX[stop], base.caretX[stop] + static_cast<float>(stop) * 1.5f),
              "metrics: caretX[j] == base + j * spacing");
    }
    check(close(spaced.width, base.width + 5.0f * 1.5f), "metrics: width == base + glyphs * spacing");
}

/// 布局宽度与测量宽度同口径；measureTextSize 的缓存 key 含 letterSpacing。
void testLayoutMatchesMeasure() {
    check(close(layoutWidth("Hello", 1.5f), widthOf("Hello", 1.5f)), "layout: width == measureTextWidth");
    check(close(layoutWidth(kHangzhou, -0.25f), widthOf(kHangzhou, -0.25f)),
          "layout: negative spacing == measureTextWidth");

    core::TextStyle style;
    style.text = "Hello";
    style.letterSpacing = 1.5f;
    check(close(core::TextPrimitive::measureTextSize(style).x, widthOf("Hello", 1.5f)),
          "measureTextSize: includes spacing");
    style.letterSpacing = 3.0f;
    check(close(core::TextPrimitive::measureTextSize(style).x, widthOf("Hello", 3.0f)),
          "measureTextSize: cache keyed by letterSpacing");
}

/// DSL 路径：`.letterSpacing(x)` 写进 Element；components::text(ui, id, style) 逐字段带上。
void testDslLetterSpacingReachesLayout() {
    core::dsl::Ui ui;
    ui.text("spaced").text("Hello").letterSpacing(1.5f).build();
    const core::dsl::Element* element = ui.find("spaced");
    check(element != nullptr, "dsl: ui.find(spaced)");
    if (element == nullptr) {
        return;
    }
    check(element->letterSpacing == 1.5f, "dsl: TextBuilder.letterSpacing writes Element.letterSpacing");
    check(close(layoutWidth(element->text.c_str(), element->letterSpacing), widthOf("Hello", 1.5f)),
          "dsl: Element.letterSpacing -> setLetterSpacing -> layout width");

    core::TextStyle style;
    style.text = "Hello";
    style.letterSpacing = -0.25f;
    components::text(ui, "styled", style).build();
    const core::dsl::Element* styled = ui.find("styled");
    check(styled != nullptr && styled->letterSpacing == -0.25f,
          "dsl: components::text(ui, id, style) carries letterSpacing");
}

} // namespace

int main() {
    testDefaultIsZero();
    testMeasureWidthScalesPerGlyph();
    testMetricsCarets();
    testLayoutMatchesMeasure();
    testDslLetterSpacingReachesLayout();
    if (failures == 0) {
        std::cout << "text_letter_spacing: OK\n";
    }
    return failures == 0 ? 0 : 1;
}
