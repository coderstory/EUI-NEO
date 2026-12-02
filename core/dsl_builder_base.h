#pragma once

// Builder 模板基类（BuilderBase/ShapeBuilderBase）。只依赖 dsl_core.h；
// Ui 在此仅前向声明——依赖 Ui 完整型的离线成员定义（content/scrollState/
// sliderState 等）在 dsl_ui.h 末尾，勿移回本头（会造环）。

#include "core/dsl_core.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>

namespace core::dsl {

class Ui;
class LoaderBuilder;
class LayoutBuilder;
class RectBuilder;
class ShadertoyBuilder;
class PolygonBuilder;
class TextBuilder;
class ImageBuilder;
class SvgBuilder;

template <typename Derived>
class BuilderBase {
public:
    Derived& x(float value) {
        element_->hasX = true;
        element_->x = value;
        return self();
    }

    Derived& y(float value) {
        element_->hasY = true;
        element_->y = value;
        return self();
    }

    Derived& position(float xValue, float yValue) {
        element_->hasX = true;
        element_->hasY = true;
        element_->x = xValue;
        element_->y = yValue;
        return self();
    }

    Derived& width(float value) {
        element_->width = SizeValue::fixed(value);
        return self();
    }

    Derived& width(SizeValue value) {
        element_->width = value;
        return self();
    }

    Derived& height(float value) {
        element_->height = SizeValue::fixed(value);
        return self();
    }

    Derived& height(SizeValue value) {
        element_->height = value;
        return self();
    }

    Derived& size(float widthValue, float heightValue) {
        element_->width = SizeValue::fixed(widthValue);
        element_->height = SizeValue::fixed(heightValue);
        return self();
    }

    Derived& size(SizeValue widthValue, SizeValue heightValue) {
        element_->width = widthValue;
        element_->height = heightValue;
        return self();
    }

    Derived& retainedLayerScale(float value) {
        element_->retainedLayerScale = value;
        return self();
    }

    Derived& retainedLayerReuseFrames(int value) {
        element_->retainedLayerReuseFrames = std::max(0, value);
        return self();
    }

    Derived& fill() {
        element_->width = SizeValue::fill();
        element_->height = SizeValue::fill();
        return self();
    }

    Derived& wrapContent() {
        element_->width = SizeValue::wrapContent();
        element_->height = SizeValue::wrapContent();
        return self();
    }

    Derived& margin(float value) {
        element_->margin = EdgeInsets::all(std::max(0.0f, value));
        return self();
    }

    Derived& margin(float horizontal, float vertical) {
        element_->margin = {
            std::max(0.0f, horizontal),
            std::max(0.0f, vertical),
            std::max(0.0f, horizontal),
            std::max(0.0f, vertical)
        };
        return self();
    }

    Derived& margin(float left, float top, float right, float bottom) {
        element_->margin = {
            std::max(0.0f, left),
            std::max(0.0f, top),
            std::max(0.0f, right),
            std::max(0.0f, bottom)
        };
        return self();
    }

    Derived& gap(float value) {
        element_->spacing = std::max(0.0f, value);
        return self();
    }

    Derived& lineGap(float value) {
        element_->lineSpacing = std::max(0.0f, value);
        return self();
    }

    Derived& padding(float value) {
        element_->padding = EdgeInsets::all(std::max(0.0f, value));
        return self();
    }

    Derived& padding(float horizontal, float vertical) {
        element_->padding = {
            std::max(0.0f, horizontal),
            std::max(0.0f, vertical),
            std::max(0.0f, horizontal),
            std::max(0.0f, vertical)
        };
        return self();
    }

    Derived& padding(float left, float top, float right, float bottom) {
        element_->padding = {
            std::max(0.0f, left),
            std::max(0.0f, top),
            std::max(0.0f, right),
            std::max(0.0f, bottom)
        };
        return self();
    }

    Derived& justifyContent(Align value) {
        element_->mainAlign = value;
        return self();
    }

    Derived& alignItems(Align value) {
        element_->crossAlign = value;
        return self();
    }

    Derived& align(Align main, Align cross) {
        element_->mainAlign = main;
        element_->crossAlign = cross;
        return self();
    }

    Derived& minWidth(float value) {
        element_->minLayoutWidth = std::max(0.0f, value);
        return self();
    }

    Derived& minHeight(float value) {
        element_->minLayoutHeight = std::max(0.0f, value);
        return self();
    }

    Derived& minSize(float widthValue, float heightValue) {
        element_->minLayoutWidth = std::max(0.0f, widthValue);
        element_->minLayoutHeight = std::max(0.0f, heightValue);
        return self();
    }

    Derived& maxWidth(float value) {
        element_->maxLayoutWidth = std::max(0.0f, value);
        return self();
    }

    Derived& maxHeight(float value) {
        element_->maxLayoutHeight = std::max(0.0f, value);
        return self();
    }

    Derived& maxSize(float widthValue, float heightValue) {
        element_->maxLayoutWidth = std::max(0.0f, widthValue);
        element_->maxLayoutHeight = std::max(0.0f, heightValue);
        return self();
    }

    Derived& flexGrow(float value = 1.0f) {
        element_->flexGrow = std::max(0.0f, value);
        return self();
    }

    Derived& flexShrink(float value = 1.0f) {
        element_->flexShrink = std::max(0.0f, value);
        return self();
    }

    Derived& flex(float grow, float shrink = 1.0f) {
        element_->flexGrow = std::max(0.0f, grow);
        element_->flexShrink = std::max(0.0f, shrink);
        return self();
    }

    Derived& ignoreLayout(bool value = true) {
        element_->ignoreLayout = value;
        return self();
    }

    Derived& zIndex(int value) {
        element_->zIndex = value;
        return self();
    }

    Derived& clip(bool value = true) {
        element_->clip = value;
        return self();
    }

    Derived& pressedScale(float value) {
        element_->pressedScale = std::clamp(value, 0.80f, 1.0f);
        return self();
    }

    Derived& interactive(bool value = true) {
        element_->interactive = value;
        if (value) {
            element_->cursor = CursorShape::Hand;
        }
        return self();
    }

    // Participate in hit testing without implying an action or hand cursor.
    // Use for transparent modal/popup surfaces that intentionally block input
    // from reaching the content behind them.
    Derived& blockPointer(bool value = true) {
        element_->interactive = value;
        if (value) {
            element_->cursor = CursorShape::Arrow;
        }
        return self();
    }

    Derived& focusable(bool value = true) {
        element_->focusable = value;
        element_->interactive = value || element_->interactive;
        return self();
    }

    Derived& preserveFocusOnPress(bool value = true) {
        element_->preserveFocusOnPress = value;
        return self();
    }

    Derived& imeRect(float xValue, float yValue, float widthValue, float heightValue) {
        element_->hasImeRect = true;
        element_->imeRect = {
            xValue,
            yValue,
            std::max(0.0f, widthValue),
            std::max(0.0f, heightValue)
        };
        return self();
    }

    Derived& disabled(bool value = true) {
        element_->disabled = value;
        return self();
    }

    Derived& cursor(CursorShape value) {
        element_->cursor = value;
        return self();
    }

    Derived& hitTestMode(HitTestMode value) {
        element_->hitTestMode = value;
        return self();
    }

    Derived& transformedHitTest(bool value = true) {
        element_->hitTestMode = value ? HitTestMode::Transformed : HitTestMode::Layout;
        return self();
    }

    Derived& opacity(float value) {
        element_->opacity = std::clamp(value, 0.0f, 1.0f);
        return self();
    }

    Derived& translate(float xValue, float yValue) {
        element_->transform.translate = {xValue, yValue};
        return self();
    }

    Derived& translate3d(float xValue, float yValue, float zValue) {
        element_->transform.translate = {xValue, yValue};
        element_->transform.translateZ = zValue;
        return self();
    }

    Derived& translateX(float value) {
        element_->transform.translate.x = value;
        return self();
    }

    Derived& translateY(float value) {
        element_->transform.translate.y = value;
        return self();
    }

    Derived& translateZ(float value) {
        element_->transform.translateZ = value;
        return self();
    }

    Derived& scale(float value) {
        element_->transform.scale = {value, value};
        return self();
    }

    Derived& scale(float xValue, float yValue) {
        element_->transform.scale = {xValue, yValue};
        return self();
    }

    Derived& rotate(float radians) {
        element_->transform.rotate = radians;
        return self();
    }

    Derived& rotateX(float radians) {
        element_->transform.rotateX = radians;
        return self();
    }

    Derived& rotateY(float radians) {
        element_->transform.rotateY = radians;
        return self();
    }

    Derived& rotateZ(float radians) {
        element_->transform.rotate = radians;
        return self();
    }

    Derived& perspective(float value) {
        element_->transform.perspective = std::max(0.0f, value);
        return self();
    }

    Derived& transformOrigin(float xValue, float yValue) {
        element_->transform.origin = {xValue, yValue};
        return self();
    }

    Derived& smoothStates(bool value = true) {
        element_->smoothStateColors = value;
        return self();
    }

    Derived& instantStates() {
        element_->smoothStateColors = false;
        return self();
    }

    Derived& onClick(std::function<void()> callback) {
        element_->interactive = true;
        element_->cursor = CursorShape::Hand;
        element_->onClick = std::move(callback);
        return self();
    }

    Derived& onPress(std::function<void(const PointerEvent&, const Rect&)> callback) {
        element_->interactive = true;
        element_->cursor = CursorShape::Hand;
        element_->onPress = std::move(callback);
        return self();
    }

    Derived& onRelease(std::function<void(const PointerEvent&, const Rect&)> callback) {
        element_->interactive = true;
        element_->cursor = CursorShape::Hand;
        element_->onRelease = std::move(callback);
        return self();
    }

    Derived& onMove(std::function<bool(const PointerEvent&, const Rect&)> callback) {
        element_->interactive = true;
        element_->cursor = CursorShape::Hand;
        element_->onMove = std::move(callback);
        return self();
    }

    template <typename Callback,
              typename = std::enable_if_t<!std::is_convertible_v<Callback, std::function<bool(const PointerEvent&, const Rect&)>>>>
    Derived& onMove(Callback callback) {
        element_->interactive = true;
        element_->cursor = CursorShape::Hand;
        element_->onMove = [callback = std::move(callback)](const PointerEvent& event, const Rect& bounds) mutable {
            callback(event, bounds);
            return true;
        };
        return self();
    }

    Derived& onContextMenu(std::function<void(const PointerEvent&, const Rect&)> callback) {
        element_->interactive = true;
        element_->cursor = CursorShape::Hand;
        element_->onContextMenu = std::move(callback);
        return self();
    }

    Derived& onHover(std::function<void(bool)> callback) {
        element_->interactive = true;
        element_->onHoverChanged = std::move(callback);
        return self();
    }

    Derived& onFocusChanged(std::function<void(bool)> callback) {
        element_->focusable = true;
        element_->interactive = true;
        element_->onFocusChanged = std::move(callback);
        return self();
    }

    Derived& acceptedButtons(PointerButtons buttons) {
        element_->interactive = true;
        element_->acceptedButtons = buttons;
        return self();
    }

    Derived& dragThreshold(float value) {
        element_->dragThreshold = std::max(0.0f, value);
        return self();
    }

    Derived& onKeyEvent(std::function<bool(const KeyEvent&)> callback) {
        element_->focusable = true;
        element_->interactive = true;
        element_->onKeyEvent = std::move(callback);
        return self();
    }

    Derived& onTextInput(std::function<void(const TextInputEvent&)> callback) {
        element_->focusable = true;
        element_->interactive = true;
        element_->onTextInput = std::move(callback);
        return self();
    }

    Derived& onScroll(std::function<void(const ScrollEvent&)> callback) {
        element_->interactive = true;
        element_->onScroll = std::move(callback);
        return self();
    }

    Derived& onScrollOffsetChanged(std::function<void(float)> callback) {
        element_->interactive = true;
        element_->onScrollOffsetChanged = std::move(callback);
        return self();
    }

    Derived& composeOnScrollOffsetChange(bool value = true) {
        element_->composeOnScrollOffsetChange = value;
        return self();
    }

    Derived& onDrag(std::function<void(const DragEvent&)> callback) {
        element_->interactive = true;
        element_->onDrag = std::move(callback);
        return self();
    }

    Derived& onTimer(float seconds, std::function<void()> callback) {
        element_->timerSeconds = std::max(0.0f, seconds);
        element_->onTimer = std::move(callback);
        return self();
    }

    Derived& onFrame(std::function<void(float)> callback) {
        element_->onFrame = std::move(callback);
        return self();
    }

    Derived& visualStateFrom(const std::string& id, float pressedScaleValue = 0.965f);
    Derived& hoverOpacityFrom(const std::string& id, float hiddenOpacity = 0.0f, float visibleOpacity = 1.0f);
    Derived& runtimePointerTransformFrom(const std::string& id,
                                         float maxRotateXRadians = 0.0f,
                                         float maxRotateYRadians = 0.0f,
                                         float hoverScale = 1.0f,
                                         float maxTranslateX = 0.0f,
                                         float maxTranslateY = 0.0f);
    Derived& runtimePointerTiltFrom(const std::string& id, float maxTiltRadians, float hoverScale = 1.0f);
    Derived& scrollState(const std::string& id, float offset, float maxOffset, float step = 48.0f);
    Derived& scrollContentFrom(const std::string& id);
    Derived& scrollDragFrom(const std::string& id, float travel);
    Derived& scrollThumbFrom(const std::string& id, float travel);
    Derived& scrollHorizontal(bool value = true);
    Derived& sliderState(const std::string& id,
                         float value,
                         float width,
                         float knobSize,
                         std::function<void(float)> callback = {});
    Derived& sliderInputFrom(const std::string& id);
    Derived& sliderFillFrom(const std::string& id);
    Derived& sliderKnobFrom(const std::string& id);

    Derived& transition(const Transition& value) {
        element_->transition = value;
        return self();
    }

    Derived& transition(float durationSeconds, Ease ease = Ease::OutCubic) {
        element_->transition = Transition::make(durationSeconds, ease);
        return self();
    }

    Derived& dirtyKey(std::string value) {
        element_->dirtyKey = std::move(value);
        return self();
    }

    Derived& animate(AnimProperty property) {
        element_->transition.enabled = true;
        element_->transition.properties = property;
        if (hasAnimProperty(property, AnimProperty::Frame)) {
            element_->explicitFrameAnimation = true;
        }
        return self();
    }

    template <typename Fn>
    Derived& content(Fn&& compose);

    void build() {}

protected:
    BuilderBase(Ui& ui, Element* element) : ui_(&ui), element_(element) {}

    Derived& self() {
        return static_cast<Derived&>(*this);
    }

    Ui* ui_ = nullptr;
    Element* element_ = nullptr;
};

template <typename Derived>
class ShapeBuilderBase : public BuilderBase<Derived> {
public:
    using BuilderBase<Derived>::BuilderBase;

    Derived& color(const Color& value) {
        this->element_->color = value;
        return this->self();
    }

    Derived& gradient(const Gradient& value) {
        this->element_->gradient = value;
        return this->self();
    }

    Derived& gradient(const Color& start, const Color& end, GradientDirection direction = GradientDirection::Vertical) {
        this->element_->gradient = {true, start, end, direction};
        return this->self();
    }

    Derived& radius(float value) {
        this->element_->radius = std::max(0.0f, value);
        return this->self();
    }

    Derived& border(float widthValue, const Color& colorValue) {
        this->element_->border = {std::max(0.0f, widthValue), colorValue};
        return this->self();
    }

    Derived& border(const Border& value) {
        this->element_->border = value;
        return this->self();
    }

    Derived& shadow(float blur, float offsetY, const Color& colorValue) {
        this->element_->shadow = {true, {0.0f, offsetY}, std::max(0.0f, blur), 0.0f, colorValue, false};
        return this->self();
    }

    Derived& shadow(float blur, float offsetX, float offsetY, const Color& colorValue) {
        this->element_->shadow = {true, {offsetX, offsetY}, std::max(0.0f, blur), 0.0f, colorValue, false};
        return this->self();
    }

    Derived& insetShadow(float blur, float offsetY, const Color& colorValue) {
        this->element_->shadow = {true, {0.0f, offsetY}, std::max(0.0f, blur), 0.0f, colorValue, true};
        return this->self();
    }

    Derived& insetShadow(float blur, float offsetX, float offsetY, const Color& colorValue) {
        this->element_->shadow = {true, {offsetX, offsetY}, std::max(0.0f, blur), 0.0f, colorValue, true};
        return this->self();
    }

    Derived& shadow(const Shadow& value) {
        this->element_->shadow = value;
        return this->self();
    }

    Derived& blur(float value) {
        this->element_->blur = std::max(0.0f, value);
        return this->self();
    }

    Derived& opacity(float value) {
        this->element_->opacity = std::clamp(value, 0.0f, 1.0f);
        return this->self();
    }

    Derived& translate(float xValue, float yValue) {
        this->element_->transform.translate = {xValue, yValue};
        return this->self();
    }

    Derived& translate3d(float xValue, float yValue, float zValue) {
        this->element_->transform.translate = {xValue, yValue};
        this->element_->transform.translateZ = zValue;
        return this->self();
    }

    Derived& translateX(float value) {
        this->element_->transform.translate.x = value;
        return this->self();
    }

    Derived& translateY(float value) {
        this->element_->transform.translate.y = value;
        return this->self();
    }

    Derived& translateZ(float value) {
        this->element_->transform.translateZ = value;
        return this->self();
    }

    Derived& scale(float value) {
        this->element_->transform.scale = {value, value};
        return this->self();
    }

    Derived& scale(float xValue, float yValue) {
        this->element_->transform.scale = {xValue, yValue};
        return this->self();
    }

    Derived& rotate(float radians) {
        this->element_->transform.rotate = radians;
        return this->self();
    }

    Derived& rotateX(float radians) {
        this->element_->transform.rotateX = radians;
        return this->self();
    }

    Derived& rotateY(float radians) {
        this->element_->transform.rotateY = radians;
        return this->self();
    }

    Derived& rotateZ(float radians) {
        this->element_->transform.rotate = radians;
        return this->self();
    }

    Derived& perspective(float value) {
        this->element_->transform.perspective = std::max(0.0f, value);
        return this->self();
    }

    Derived& transformOrigin(float xValue, float yValue) {
        this->element_->transform.origin = {xValue, yValue};
        return this->self();
    }

    Derived& interactive(bool value = true) {
        this->element_->interactive = value;
        if (value) {
            this->element_->cursor = CursorShape::Hand;
        }
        return this->self();
    }

    Derived& hoverColor(const Color& value) {
        this->element_->hoverColor = value;
        this->element_->hasStateColors = true;
        return this->self();
    }

    Derived& pressedColor(const Color& value) {
        this->element_->pressedColor = value;
        this->element_->hasStateColors = true;
        return this->self();
    }

    Derived& states(const Color& normal, const Color& hover, const Color& pressed) {
        this->element_->color = normal;
        this->element_->hoverColor = hover;
        this->element_->pressedColor = pressed;
        this->element_->hasStateColors = true;
        this->element_->interactive = true;
        this->element_->cursor = CursorShape::Hand;
        return this->self();
    }

    Derived& onClick(std::function<void()> callback) {
        this->element_->interactive = true;
        this->element_->cursor = CursorShape::Hand;
        this->element_->onClick = std::move(callback);
        return this->self();
    }

    Derived& onMove(std::function<bool(const PointerEvent&, const Rect&)> callback) {
        this->element_->interactive = true;
        this->element_->cursor = CursorShape::Hand;
        this->element_->onMove = std::move(callback);
        return this->self();
    }

    template <typename Callback,
              typename = std::enable_if_t<!std::is_convertible_v<Callback, std::function<bool(const PointerEvent&, const Rect&)>>>>
    Derived& onMove(Callback callback) {
        this->element_->interactive = true;
        this->element_->cursor = CursorShape::Hand;
        this->element_->onMove = [callback = std::move(callback)](const PointerEvent& event, const Rect& bounds) mutable {
            callback(event, bounds);
            return true;
        };
        return this->self();
    }

    Derived& onContextMenu(std::function<void(const PointerEvent&, const Rect&)> callback) {
        this->element_->interactive = true;
        this->element_->cursor = CursorShape::Hand;
        this->element_->onContextMenu = std::move(callback);
        return this->self();
    }

};

} // namespace core::dsl
