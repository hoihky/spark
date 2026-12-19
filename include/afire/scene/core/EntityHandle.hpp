#pragma once

#include "afire/scene/core/EntityId.hpp"

#include <cstdint>

namespace Afire {

/** Generation stamp paired with an <c>EntityId</c> inside <c>EntityHandle</c>. */
using EntityGeneration = std::uint32_t;

/** Zero is reserved for null / invalid handles. */
inline constexpr EntityGeneration kInvalidEntityGeneration = 0;

/**
 * Weak reference to a <c>GameObject</c>. Copy freely; never dereference without resolving.
 *
 * Resolve through <c>GameWorld::TryResolve</c> / <c>WorldEntities::TryResolve</c>. After destroy,
 * resolution returns nullptr. The generation stamp rejects a stale handle if the same
 * <c>EntityId</c> is ever reused for a new object.
 *
 * Ownership: do not resolve handles after the owning <c>GameWorld</c> is destroyed. Prefer
 * storing <c>EntityHandle</c> across frames instead of raw <c>GameObject*</c> when deferred
 * destroy or level unload may invalidate the pointer.
 */
class EntityHandle {
public:
    EntityHandle() noexcept = default;

    EntityHandle(const EntityId id, const EntityGeneration generation) noexcept
        : id(id), generation(generation) {}

    [[nodiscard]] static EntityHandle Null() noexcept { return {}; }

    [[nodiscard]] EntityId GetId() const noexcept { return id; }
    [[nodiscard]] EntityGeneration GetGeneration() const noexcept { return generation; }

    [[nodiscard]] bool IsNull() const noexcept {
        return id == kInvalidEntityId || generation == kInvalidEntityGeneration;
    }

    [[nodiscard]] explicit operator bool() const noexcept { return !IsNull(); }

    friend bool operator==(const EntityHandle& a, const EntityHandle& b) noexcept {
        return a.id == b.id && a.generation == b.generation;
    }

    friend bool operator!=(const EntityHandle& a, const EntityHandle& b) noexcept { return !(a == b); }

private:
    EntityId id = kInvalidEntityId;
    EntityGeneration generation = kInvalidEntityGeneration;
};

}  // namespace Afire
