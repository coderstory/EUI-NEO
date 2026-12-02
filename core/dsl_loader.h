#pragma once

// Loader 家族头：LoaderBuilder + Ui::loader 工厂定义。
// LoaderBuilder 不继承 BuilderBase（scope 包装器，非元素 builder）。
// 家族头之间禁止互相 include（隔离前提）。

#include "core/dsl_core.h"
#include "core/dsl_ui.h"

#include <string>
#include <utility>

namespace core::dsl {

class LoaderBuilder {
public:
    LoaderBuilder(Ui& ui, std::string id);

    LoaderBuilder& active(bool value = true) {
        active_ = value;
        return *this;
    }

    LoaderBuilder& mode(LoaderMode value) {
        mode_ = value;
        return *this;
    }

    LoaderBuilder& destroyOnHide() {
        mode_ = LoaderMode::DestroyOnHide;
        return *this;
    }

    LoaderBuilder& keepAlive() {
        mode_ = LoaderMode::KeepAlive;
        return *this;
    }

    template <typename Fn>
    LoaderBuilder& content(Fn&& compose);

    void build() {}

private:
    Ui* ui_ = nullptr;
    std::string id_;
    bool active_ = true;
    LoaderMode mode_ = LoaderMode::DestroyOnHide;
};

inline LoaderBuilder Ui::loader(const std::string& id) {
    return LoaderBuilder(*this, id);
}

inline LoaderBuilder::LoaderBuilder(Ui& ui, std::string id)
    : ui_(&ui), id_(std::move(id)) {}

template <typename Fn>
LoaderBuilder& LoaderBuilder::content(Fn&& compose) {
    if (ui_ == nullptr) {
        return *this;
    }
    if (!active_) {
        if (mode_ == LoaderMode::DestroyOnHide) {
            ui_->releaseStateScope(id_);
        }
        return *this;
    }

    ui_->pushScope(id_);
    std::forward<Fn>(compose)();
    ui_->popScope();
    return *this;
}

} // namespace core::dsl
