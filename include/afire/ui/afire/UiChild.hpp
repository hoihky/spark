#pragma once

#include "afire/core/TypeTraits.hpp"
#include "afire/ui/core/IUiElement.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/ui/controls/IUiControls.hpp"

namespace Afire::Ui {

/** Adopt a factory-created control into a parent's child list. */
template<typename T>
    requires DerivedFrom<T, IUiElement>
inline void AdoptUiChild(IUiElement& parent, UniquePtr<T> child) {
    if (child) {
        parent.AddChild(UniquePtr<IUiElement>(static_cast<IUiElement*>(child.Release())));
    }
}

}  // namespace Afire::Ui
