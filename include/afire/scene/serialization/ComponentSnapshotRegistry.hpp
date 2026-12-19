#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/scene/serialization/IComponentSnapshotHandler.hpp"

namespace Afire {

/**
 * Owns component snapshot handlers keyed by ComponentKind (registry pattern).
 * Games extend capture/restore by implementing <c>IComponentSnapshotHandler</c> and calling
 * <c>RegisterHandler&lt;T&gt;()</c> (or <c>Register</c>) on a custom registry / <c>Default()</c>.
 */
class ComponentSnapshotRegistry {
public:
    ComponentSnapshotRegistry();
    ~ComponentSnapshotRegistry();

    ComponentSnapshotRegistry(const ComponentSnapshotRegistry&) = delete;
    ComponentSnapshotRegistry& operator=(const ComponentSnapshotRegistry&) = delete;

    void Register(UniquePtr<IComponentSnapshotHandler> handler);

    /**
     * Constructs <c>HandlerT</c> and registers it. <c>HandlerT</c> must derive from
     * <c>IComponentSnapshotHandler</c> and be default-constructible.
     */
    template<typename HandlerT>
    void RegisterHandler() {
        UniquePtr<HandlerT> concrete = MakeUnique<HandlerT>();
        Register(UniquePtr<IComponentSnapshotHandler>(
                static_cast<IComponentSnapshotHandler*>(concrete.Release())));
    }

    [[nodiscard]] const IComponentSnapshotHandler* Find(ComponentKind kind) const noexcept;
    [[nodiscard]] const IComponentSnapshotHandler* FindByTag(const char* tag) const noexcept;
    [[nodiscard]] std::size_t GetHandlerCount() const noexcept { return handlers.GetSize(); }
    [[nodiscard]] const IComponentSnapshotHandler* GetHandlerAt(const std::size_t index) const noexcept;

    /** Process-wide default registry with built-in ECS handlers. */
    [[nodiscard]] static ComponentSnapshotRegistry& Default();

private:
    Array<UniquePtr<IComponentSnapshotHandler>> handlers;
};

}  // namespace Afire
