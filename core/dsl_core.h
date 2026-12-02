#pragma once

// dsl 拆分层最底层：元素数据模型与公共类型。所有 dsl_* 子头都依赖本头；
// 本头不得依赖（include）任何 dsl_* 子头，依赖方向单向。

#include <core/render/shadertoy.h>

#include "core/layout.h"
#include "core/animation.h"
#include "core/accessibility.h"
#include "core/input/input_types.h"
#include "core/render/render_types.h"
#include "core/render/image_stream.h"
#include "core/render/gpu_image.h"
#include "core/render/text.h"
#include "core/render/text_types.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace core::dsl {

/** @copydoc core::AnimProperty */
using AnimProperty = core::AnimProperty;
/** @copydoc core::Ease */
using Ease = core::Ease;
/** @copydoc core::Transition */
using Transition = core::Transition;

/** @brief 把 Unicode codepoint 编码为 UTF-8 字符串。 */
inline std::string utf8(unsigned int codepoint) {
    std::string result;
    if (codepoint <= 0x7F) {
        result.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7FF) {
        result.push_back(static_cast<char>(0xC0 | ((codepoint >> 6) & 0x1F)));
        result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0xFFFF) {
        result.push_back(static_cast<char>(0xE0 | ((codepoint >> 12) & 0x0F)));
        result.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        result.push_back(static_cast<char>(0xF0 | ((codepoint >> 18) & 0x07)));
        result.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
    return result;
}

enum class ElementKind {
    Row,
    Column,
    Stack,
    Flow,
    Rect,
    Polygon,
    Text,
    Image,
    Svg,
    Shadertoy
};

enum class HitTestMode {
    Layout,
    Transformed,
    None
};

enum class LoaderMode {
    DestroyOnHide,
    KeepAlive
};

struct Screen {
    float width = 0.0f;
    float height = 0.0f;
    // U1 尺度契约第一版（纯增量）：内容缩放系数，物理像素 = 逻辑像素 * scale。
    // width/height 是逻辑像素，scale 是当帧生效值（app::update 的
    // dpiScale * app::uiScale()），与 app::contentScale()、PointerEvent::scale
    // 同源同值。不填（手工构造 Screen，如测试）时退化为 1.0 = 100% 无缩放。
    // 注意 scale 方向：**物理 = 逻辑 * scale**（scale 恒 > 0）。
    float scale = 1.0f;
};

struct DragEvent {
    double x = 0.0;
    double y = 0.0;
    double deltaX = 0.0;
    double deltaY = 0.0;
    double totalX = 0.0;
    double totalY = 0.0;
    PointerButton button = PointerButton::None;
    PointerButtons buttons;
    KeyModifiers modifiers;
    // ---- U1 尺度契约第一版（纯增量；上面既有字段语义不变）----
    // scale 同 Screen::scale（物理 = 逻辑 * scale）；space 为本事件
    // x/y/deltaX/deltaY/totalX/totalY 所处的空间——框架派发固定为 Physical
    // （与 DragEvent 既有语义一致，delta 是帧缓冲像素）。第二版统一语义时
    // 才可能改派 Logical，届时只换本说明。
    float scale = 1.0f;
    core::PointerSpace space = core::PointerSpace::Physical;
};

struct Element {
    ElementKind kind = ElementKind::Stack;
    std::string id;

    bool hasX = false;
    bool hasY = false;
    float x = 0.0f;
    float y = 0.0f;
    SizeValue width = SizeValue::wrapContent();
    SizeValue height = SizeValue::wrapContent();
    EdgeInsets margin;
    EdgeInsets padding;
    float spacing = 0.0f;
    float lineSpacing = 0.0f;
    Align mainAlign = Align::START;
    Align crossAlign = Align::START;
    LayoutRect frame;
    int zIndex = 0;
    bool clip = false;
    float minLayoutWidth = 0.0f;
    float minLayoutHeight = 0.0f;
    float maxLayoutWidth = 0.0f;
    float maxLayoutHeight = 0.0f;
    float flexGrow = 0.0f;
    float flexShrink = 0.0f;
    bool ignoreLayout = false;

    Color color = {1.0f, 1.0f, 1.0f, 1.0f};
    Gradient gradient;
    Border border;
    Shadow shadow;
    Transform transform;
    float radius = 0.0f;
    float blur = 0.0f;
    float opacity = 1.0f;
    /// retained 层离屏纹理目标缩放（need217）。1.0（缺省）=全分辨率，渲染行为与
    /// 旧版逐值一致；(0,1) 开区间 = 纹理按 scale 建小、层内按逻辑尺寸投影、合成时
    /// 双线性放大（朦胧观感）；<=0 或 >=1 一律按 1.0 处理。子树 blur/border 的表观
    /// 厚度会随放大变厚 1/scale，含重 blur/描边的内容 opt-in 前需自评。
    float retainedLayerScale = 1.0f;
    /// retained 层签名降频（need217）：签名/几何失配后仍沿用旧纹理的帧数窗口。
    /// 0（缺省）=失配即走既有 pending 稳帧重建路径；>0 =窗口内陈旧复用（计入
    /// retainedLayerHits），到期按 stableFrameThreshold 档重建并跳过 16 帧几何
    /// 稳定等待——连续漂移内容无稳态可等，只适合容忍陈旧帧的装饰性背景。
    int retainedLayerReuseFrames = 0;
    std::vector<Vec2> polygonPoints;

    std::string text;
    std::string fontFamily;
    float fontSize = 16.0f;
    int fontWeight = 400;
    Color textColor = {1.0f, 1.0f, 1.0f, 1.0f};
    float maxWidth = 0.0f;
    bool wrap = false;
    /// 单行溢出行为。默认 Clip（不截断）；Ellipsis 只在 wrap == false 且
    /// maxWidth > 0 时把行尾换成 U+2026。
    TextOverflow overflow = TextOverflow::Clip;
    HorizontalAlign horizontalAlign = HorizontalAlign::Left;
    VerticalAlign verticalAlign = VerticalAlign::Top;
    float lineHeight = 0.0f;
    float letterSpacing = 0.0f;  // px：每字形 advance 后加（含末字形），终端网格对齐（bug516）
    /// 行内颜色 runs（styled text）。空 = 旧单色路径。乱序/重叠/越界允许，
    /// runtime 消费前会 normalizeTextRuns 归一化；keyed（dirtyKey）调用方需
    /// 自行把 runs 变化编进 dirtyKey。
    std::vector<core::TextRun> textRuns;

    std::string imageSource;
    std::shared_ptr<core::render::ImageStream> imageStream;
    std::shared_ptr<const core::render::GpuImage> gpuImage;
    std::uint64_t gpuImageRevision = 0;
    std::string svgSource;
    bool imageFlipVertically = false;
    ImageFit imageFit = ImageFit::Cover;
    bool imageHasCoverViewport = false;
    Vec2 imageCoverViewportSize;
    Vec2 imageCoverViewportOffset;

    core::render::ShaderToyGraph shaderToyGraph;
    float shaderToyResolutionScale = 1.0f;
    float shaderToyTimeScale = 1.0f;
    bool shaderToyPaused = false;
    std::uint64_t shaderToyResetKey = 0;
    std::function<void(const core::render::ShaderToyError&)> onShaderToyError;

    bool interactive = false;
    bool focusable = false;
    bool preserveFocusOnPress = false;
    bool disabled = false;
    PointerButtons acceptedButtons = PointerButton::Left;
    float dragThreshold = 2.0f;
    HitTestMode hitTestMode = HitTestMode::Layout;
    bool hasImeRect = false;
    Rect imeRect;
    CursorShape cursor = CursorShape::Arrow;
    Color hoverColor = {1.0f, 1.0f, 1.0f, 1.0f};
    Color pressedColor = {1.0f, 1.0f, 1.0f, 1.0f};
    bool hasStateColors = false;
    bool smoothStateColors = true;
    std::function<void()> onClick;
    std::function<void(const PointerEvent&, const Rect&)> onPress;
    std::function<void(const PointerEvent&, const Rect&)> onRelease;
    std::function<bool(const PointerEvent&, const Rect&)> onMove;
    std::function<void(const PointerEvent&, const Rect&)> onContextMenu;
    std::function<void(bool)> onHoverChanged;
    std::function<void(bool)> onFocusChanged;
    std::function<bool(const KeyEvent&)> onKeyEvent;
    std::function<void(const TextInputEvent&)> onTextInput;
    std::function<void(const ScrollEvent&)> onScroll;
    std::function<void(float)> onScrollOffsetChanged;
    std::function<void(const DragEvent&)> onDrag;
    std::function<void()> onTimer;
    std::function<void(float)> onFrame;
    float timerSeconds = 0.0f;
    std::string visualStateSourceId;
    std::string hoverOpacitySourceId;
    std::string pointerRuntimeSourceId;
    std::string scrollStateId;
    std::string scrollContentSourceId;
    std::string scrollDragSourceId;
    std::string scrollThumbSourceId;
    bool composeOnScrollOffsetChange = false;
    std::string sliderStateId;
    std::string sliderInputSourceId;
    std::string sliderFillSourceId;
    std::string sliderKnobSourceId;
    float pressedScale = 1.0f;
    float hoverHiddenOpacity = 0.0f;
    float hoverVisibleOpacity = 1.0f;
    float pointerRuntimeAmount = 0.0f;
    float pointerRuntimeMaxRotateX = 0.0f;
    float pointerRuntimeMaxRotateY = 0.0f;
    float pointerRuntimeHoverScale = 1.0f;
    Vec2 pointerRuntimeTranslate = {0.0f, 0.0f};
    float scrollOffset = 0.0f;
    float scrollMaxOffset = 0.0f;
    float scrollStep = 48.0f;
    float scrollDragTravel = 0.0f;
    float scrollThumbTravel = 0.0f;
    // 横向滚动轴（DevDesk git 管理器 F-07⑥ 真横滚，2026-11-13）：默认 false=纵向
    //（既有语义不变）。true 时该元素的 scrollState 偏移沿 X 轴生效——内容平移
    // translate.x、thumb 位移沿宽度、thumb 拖拽映射 dragDeltaX（见
    // scrollTransformForElement / updateRuntimeScrollDrag）。滚轮仍只作用纵向
    //（ScrollEvent.y）；横向靠拖拽 thumb / 悬停横向条上滚轮。
    bool scrollHorizontal = false;
    float sliderValue = 0.0f;
    float sliderWidth = 0.0f;
    float sliderKnobSize = 0.0f;
    std::function<void(float)> onSliderValueChanged;
    Transition transition;
    bool explicitFrameAnimation = false;
    std::string dirtyKey;

    std::vector<std::unique_ptr<Element>> children;
    std::vector<const Element*> orderedChildren;
    bool subtreeNeedsUpdate = true;
    bool subtreeHasDependentVisuals = false;
    bool subtreeHasBackdropBlur = false;
    bool subtreeBlocksRetainedLayer = true;
    // 子树 zIndex 上界（含自身）：兄弟排序键。让嵌套弹层（dropdown/contextmenu
    // 等设了高 zIndex 的组件）能把整个所在子树抬到后续兄弟之上——弹层不必
    // 强制渲染在 UI 根层也能盖住后面绘制的兄弟内容（CSS 非 stacking context
    // 的 z-index 逃逸同款语义）。非重叠布局下排序结果与旧行为一致
    int subtreeMaxZIndex = 0;

    LayoutType layoutType() const {
        if (kind == ElementKind::Row) {
            return LayoutType::Row;
        }
        if (kind == ElementKind::Column) {
            return LayoutType::Column;
        }
        if (kind == ElementKind::Flow) {
            return LayoutType::Flow;
        }
        return LayoutType::Stack;
    }
};

/** @brief 按稳定作用域键和类型保存组件实例状态；释放作用域会销毁对应对象。 */
class StateStore {
public:
    /** @brief 按作用域键与 T 类型取得状态；首次访问默认构造并由 StateStore 拥有。 */
    template <typename T>
    T& get(const std::string& key) {
        const std::string typedKey = key + "#" + stateTypeKey<T>();
        auto it = entries_.find(typedKey);
        if (it == entries_.end()) {
            auto entry = std::make_unique<StateEntry<T>>();
            T* value = &entry->value;
            entries_.emplace(typedKey, std::move(entry));
            return *value;
        }
        return static_cast<StateEntry<T>*>(it->second.get())->value;
    }

    /** @brief 销毁给定作用域前缀下保存的状态与子作用域。 */
    void releasePrefix(const std::string& prefix) {
        if (prefix.empty()) {
            return;
        }
        const std::string childPrefix = prefix + ".";
        const std::string statePrefix = prefix + "#";
        for (auto it = entries_.begin(); it != entries_.end(); ) {
            const std::string& key = it->first;
            if (key == prefix ||
                key.rfind(childPrefix, 0) == 0 ||
                key.rfind(statePrefix, 0) == 0) {
                it = entries_.erase(it);
            } else {
                ++it;
            }
        }
    }

    /** @brief 移除当前容器或状态存储的全部内容。 */
    void clear() {
        entries_.clear();
    }

private:
    struct StateEntryBase {
        virtual ~StateEntryBase() = default;
    };

    template <typename T>
    struct StateEntry : StateEntryBase {
        T value;
    };

    template <typename T>
    static std::string stateTypeKey() {
        static int token = 0;
        return std::to_string(reinterpret_cast<std::uintptr_t>(&token));
    }

    std::unordered_map<std::string, std::unique_ptr<StateEntryBase>> entries_;
};

} // namespace core::dsl
