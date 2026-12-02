#include "core/runtime/runtime_geometry.h"

#include <cmath>
#include <iostream>
#include <string>

namespace {

bool expectClose(const std::string& label, float actual, float expected) {
    if (std::fabs(actual - expected) <= 0.01f) {
        return true;
    }
    std::cerr << label << ": expected " << expected << ", got " << actual << "\n";
    return false;
}

bool imeRectFollowsScrollTransform() {
    core::dsl::Element element;
    element.frame = {100.0f, 240.0f, 320.0f, 44.0f};
    element.imeRect = {72.0f, 12.0f, 1.5f, 20.0f};

    core::Transform scrollTransform;
    scrollTransform.translate.y = -80.0f;
    const core::TransformMatrix transform = core::dsl::matrixForTransform(
        core::dsl::toPixelRect(element.frame, 2.0f),
        core::dsl::scaleTransform(scrollTransform, 2.0f));
    const core::Rect rect = core::dsl::imeCursorPixelRect(element, 2.0f, transform);

    return expectClose("IME x", rect.x, 344.0f) &&
           expectClose("IME y", rect.y, 344.0f) &&
           expectClose("IME width", rect.width, 3.0f) &&
           expectClose("IME height", rect.height, 40.0f);
}

// bug570（DevDesk）：光标滚出视口时 frame+imeRect 的原始值可为负/越界，
// OS IME 照单全收后把候选窗画到应用窗体外。钳制后锚点必须始终落在
// [0, viewport] 内——这是「候选窗永不画出应用窗体」的唯一守卫，
// 删掉它 = 窗外候选窗回归（用户日志实测 y=-1170 被原样应用）。
bool imeRectClampedToViewport() {
    // 视口 2166×1354 物理（≈用户实况：1600×1000 逻辑 × dpi 1.354）
    const float vw = 2166.0f;
    const float vh = 1354.0f;
    bool ok = true;

    // 光标在视口内 → 原样保留（不引入回归位移）
    {
        const core::dsl::Rect r = core::dsl::clampImeRectToViewport({490.2f, 239.4f, 2.0f, 26.0f}, vw, vh);
        ok &= expectClose("inside x", r.x, 490.2f) && expectClose("inside y", r.y, 239.4f);
    }
    // 光标滚到视口上方（实况取自 ime-trace.log session 207：y=-1170.9）→ 钳到顶边
    {
        const core::dsl::Rect r = core::dsl::clampImeRectToViewport({490.2f, -1170.9f, 2.0f, 26.0f}, vw, vh);
        ok &= expectClose("above x", r.x, 490.2f) && expectClose("above y", r.y, 0.0f);
    }
    // 光标越过视口底边 → 钳到 y = vh - h（锚线 y+height 不超底边）
    {
        const core::dsl::Rect r = core::dsl::clampImeRectToViewport({100.0f, 2000.0f, 10.0f, 23.0f}, vw, vh);
        ok &= expectClose("below x", r.x, 100.0f) && expectClose("below y", r.y, 1331.0f);
    }
    // 光标越过视口右缘 → 钳到 x = vw - w
    {
        const core::dsl::Rect r = core::dsl::clampImeRectToViewport({2500.0f, 100.0f, 10.6f, 23.0f}, vw, vh);
        ok &= expectClose("right x", r.x, 2155.4f) && expectClose("right y", r.y, 100.0f);
    }
    // 负 x（子窗弹层贴左缘）→ 钳到左边缘 0
    {
        const core::dsl::Rect r = core::dsl::clampImeRectToViewport({-30.0f, 50.0f, 2.0f, 22.8f}, vw, vh);
        ok &= expectClose("left x", r.x, 0.0f) && expectClose("left y", r.y, 50.0f);
    }
    // 视口比锚点还小（极小窗）→ 落 0，不出 NaN/不为负
    {
        const core::dsl::Rect r = core::dsl::clampImeRectToViewport({-5.0f, -5.0f, 30.0f, 40.0f}, 10.0f, 10.0f);
        ok &= expectClose("tiny x", r.x, 0.0f) && expectClose("tiny y", r.y, 0.0f);
    }
    return ok;
}

} // namespace

int main() {
    return imeRectFollowsScrollTransform() && imeRectClampedToViewport() ? 0 : 1;
}
