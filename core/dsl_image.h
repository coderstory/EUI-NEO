#pragma once

// 图片家族头：ImageBuilder / SvgBuilder + Ui::image/svg 工厂定义。
// 家族头之间禁止互相 include（隔离前提）。

#include "core/dsl_builder_base.h"
#include "core/dsl_core.h"
#include "core/dsl_ui.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>

namespace core::dsl {

class ImageBuilder : public BuilderBase<ImageBuilder> {
public:
    ImageBuilder(Ui& ui, Element* element) : BuilderBase<ImageBuilder>(ui, element) {}

    ImageBuilder& source(const std::string& value) {
        // 继承的链式 setter 返回 ImageBuilder&，源语义必须由元素类型决定。
        if (element_->kind == ElementKind::Svg) {
            element_->svgSource = value;
            element_->imageSource.clear();
        } else {
            element_->imageSource = value;
            element_->svgSource.clear();
        }
        element_->imageStream.reset();
        element_->gpuImage.reset();
        return *this;
    }

    ImageBuilder& stream(const std::shared_ptr<core::render::ImageStream>& value) {
        element_->gpuImage.reset();
        element_->imageStream = value;
        element_->imageSource.clear();
        element_->svgSource.clear();
        return *this;
    }

    /** @brief 绑定外部 GPU 图像；原纹理内容变化后递增 revision 并请求 UI 更新。 */
    ImageBuilder& texture(const std::shared_ptr<const core::render::GpuImage>& value,
                          std::uint64_t revision = 0) {
        element_->gpuImage = value;
        element_->gpuImageRevision = revision;
        element_->imageStream.reset();
        element_->imageSource.clear();
        element_->svgSource.clear();
        return *this;
    }

    ImageBuilder& bingDaily(int idx = 0, const std::string& mkt = "zh-CN") {
        return source("bing://daily?idx=" + std::to_string(std::max(0, idx)) + "&mkt=" + mkt);
    }

    ImageBuilder& tint(const Color& value) {
        element_->color = value;
        return *this;
    }

    ImageBuilder& radius(float value) {
        element_->radius = std::max(0.0f, value);
        return *this;
    }

    ImageBuilder& opacity(float value) {
        element_->opacity = std::clamp(value, 0.0f, 1.0f);
        return *this;
    }

    ImageBuilder& blur(float value) {
        element_->blur = std::max(0.0f, value);
        return *this;
    }

    ImageBuilder& flipVertically(bool value = true) {
        element_->imageFlipVertically = value;
        return *this;
    }

    ImageBuilder& fit(ImageFit value) {
        element_->imageFit = value;
        return *this;
    }

    ImageBuilder& cover() {
        return fit(ImageFit::Cover);
    }

    ImageBuilder& contain() {
        return fit(ImageFit::Contain);
    }

    ImageBuilder& stretch() {
        return fit(ImageFit::Stretch);
    }

    ImageBuilder& coverViewport(float canvasWidth, float canvasHeight, float offsetX = 0.0f, float offsetY = 0.0f) {
        element_->imageHasCoverViewport = true;
        element_->imageCoverViewportSize = {std::max(0.0f, canvasWidth), std::max(0.0f, canvasHeight)};
        element_->imageCoverViewportOffset = {std::max(0.0f, offsetX), std::max(0.0f, offsetY)};
        return *this;
    }

    ImageBuilder& translate(float xValue, float yValue) {
        element_->transform.translate = {xValue, yValue};
        return *this;
    }

    ImageBuilder& translate3d(float xValue, float yValue, float zValue) {
        element_->transform.translate = {xValue, yValue};
        element_->transform.translateZ = zValue;
        return *this;
    }

    ImageBuilder& translateX(float value) {
        element_->transform.translate.x = value;
        return *this;
    }

    ImageBuilder& translateY(float value) {
        element_->transform.translate.y = value;
        return *this;
    }

    ImageBuilder& translateZ(float value) {
        element_->transform.translateZ = value;
        return *this;
    }

    ImageBuilder& scale(float value) {
        element_->transform.scale = {value, value};
        return *this;
    }

    ImageBuilder& scale(float xValue, float yValue) {
        element_->transform.scale = {xValue, yValue};
        return *this;
    }

    ImageBuilder& rotate(float radians) {
        element_->transform.rotate = radians;
        return *this;
    }

    ImageBuilder& rotateX(float radians) {
        element_->transform.rotateX = radians;
        return *this;
    }

    ImageBuilder& rotateY(float radians) {
        element_->transform.rotateY = radians;
        return *this;
    }

    ImageBuilder& rotateZ(float radians) {
        element_->transform.rotate = radians;
        return *this;
    }

    ImageBuilder& perspective(float value) {
        element_->transform.perspective = std::max(0.0f, value);
        return *this;
    }

    ImageBuilder& transformOrigin(float xValue, float yValue) {
        element_->transform.origin = {xValue, yValue};
        return *this;
    }
};

class SvgBuilder : public ImageBuilder {
public:
    SvgBuilder(Ui& ui, Element* element) : ImageBuilder(ui, element) {}

    SvgBuilder& source(std::string value) {
        ImageBuilder::source(value);
        return *this;
    }

};

inline ImageBuilder Ui::image(const std::string& id) {
    return ImageBuilder(*this, addElement(ElementKind::Image, id));
}

inline SvgBuilder Ui::svg(const std::string& id) {
    return SvgBuilder(*this, addElement(ElementKind::Svg, id));
}

} // namespace core::dsl
