#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/scene/core/EntityHandle.hpp"
#include "afire/scene/core/EntityId.hpp"
#include "afire/scene/core/LayerMask.hpp"
#include "afire/scene/core/load/SceneInstanceId.hpp"
#include "afire/core/Utility.hpp"
#include "afire/ecs/GameComponent.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/core/UniquePtr.hpp"

#include <type_traits>

namespace Afire {

class GameWorld;
class IEngineContext;

/**
 * Entity with optional parent/child hierarchy and attached GameComponents.
 * Components on the same object exchange SignalId messages via EmitSignal / OnSignal (sender excluded).
 *
 * Ownership: lifetime is owned by <c>GameWorld</c>. Do not store raw <c>GameObject*</c> across
 * frames when deferred destroy or scene unload may run — use <c>GetHandle()</c> /
 * <c>EntityHandle</c> and resolve each use.
 */
class GameObject {
public:
    GameObject(const GameObject&) = delete;
    GameObject& operator=(const GameObject&) = delete;
    GameObject(GameObject&&) = delete;
    GameObject& operator=(GameObject&&) = delete;

    ~GameObject();

    [[nodiscard]] GameWorld& GetWorld() const noexcept { return *world; }
    [[nodiscard]] EntityId GetId() const noexcept { return id; }
    [[nodiscard]] EntityId GetEntityId() const noexcept { return id; }
    [[nodiscard]] EntityGeneration GetGeneration() const noexcept { return generation; }

    /**
     * Weak handle for this object. Prefer storing <c>EntityHandle</c> over raw <c>GameObject*</c>
     * across frames; resolve with <c>GetWorld().TryResolve(handle)</c>.
     */
    [[nodiscard]] EntityHandle GetHandle() const noexcept { return EntityHandle{id, generation}; }

    /** True after <c>DestroyGameObjectAtEndOfFrame</c> until the object is removed (still safe to use until flush). */
    [[nodiscard]] bool IsPendingDestroy() const noexcept { return pendingDestroy; }

    [[nodiscard]] Utf8String& GetName() noexcept { return name; }
    [[nodiscard]] const Utf8String& GetName() const noexcept { return name; }

    /** User tag for queries (see <c>GameWorld::FindGameObjectWithTag</c>). */
    [[nodiscard]] const Utf8String& GetTag() const noexcept { return tag; }
    void SetTag(const Utf8String& value) { tag = value; }
    void SetTag(const char* utf8) { tag = Utf8String(utf8 != nullptr ? utf8 : ""); }

    /**
     * Local enable flag. When false, <c>IsEnabledInHierarchy</c> is false: <c>UpdateComponents</c>
     * no-ops, and active iterators / lit submit skip this subtree unless
     * <c>GameObjectQueryFilter::includeInactive</c> is set.
     */
    void SetEnabled(const bool value) noexcept { activeSelf = value; }
    [[nodiscard]] bool IsEnabled() const noexcept { return activeSelf; }

    /** False when this object or any ancestor has <c>IsEnabled() == false</c>. */
    [[nodiscard]] bool IsEnabledInHierarchy() const noexcept;

    /**
     * Alias of <c>SetEnabled</c> / <c>IsEnabled</c> (Unity-style naming). Prefer <c>SetEnabled</c>
     * in new code for a uniform enable API across the engine.
     */
    void SetActive(const bool value) noexcept { SetEnabled(value); }
    [[nodiscard]] bool IsActiveSelf() const noexcept { return IsEnabled(); }

    /** Alias of <c>IsEnabledInHierarchy</c>. */
    [[nodiscard]] bool IsActiveInHierarchy() const noexcept { return IsEnabledInHierarchy(); }

    /**
     * Gameplay layer (0–31). Used with <c>LayerMask</c> filters on queries / scene helpers.
     * Default is <c>kDefaultLayerId</c> (0).
     */
    void SetLayer(const LayerId value) noexcept {
        layer = value <= kMaxLayerId ? value : kDefaultLayerId;
    }
    [[nodiscard]] LayerId GetLayer() const noexcept { return layer; }
    [[nodiscard]] bool IsOnLayerMask(const LayerMask mask) const noexcept { return mask.Contains(layer); }

    [[nodiscard]] GameObject* GetParent() const noexcept { return parent; }
    [[nodiscard]] const Array<GameObject*>& GetChildren() const noexcept { return children; }

    /**
     * Loaded-scene tag for additive multi-scene (see SceneManager).
     * <c>kInvalidSceneInstanceId</c> marks a persistent “manager” object that survives level unload filters.
     */
    [[nodiscard]] SceneInstanceId GetSceneInstanceId() const noexcept { return sceneInstanceId; }
    void SetSceneInstanceId(const SceneInstanceId id) noexcept { sceneInstanceId = id; }

    /** Clears scene instance so this object is treated as persistent across level loads. */
    void MarkPersistent() noexcept { sceneInstanceId = kInvalidSceneInstanceId; }
    [[nodiscard]] bool IsPersistent() const noexcept { return sceneInstanceId == kInvalidSceneInstanceId; }

    bool SetParent(GameObject* newParent);

    /** World matrix from parent chain × TransformComponent local (Identity if no transform). */
    [[nodiscard]] Matrix4 GetWorldMatrix() const;

    void EmitSignal(SignalId id, const SignalPayload& payload, GameComponent* sender = nullptr);

    template<typename T, typename... Args>
    T* AddComponent(Args&&... args) {
        static_assert(std::is_base_of_v<GameComponent, T>);
        auto ptr = MakeUnique<T>(Forward<Args>(args)...);
        T* raw = ptr.Get();
        raw->InternalSetOwner(this);
        // Array stores UniquePtr<GameComponent>; UniquePtr<Derived> is not convertible — release + wrap.
        components.PushBack(UniquePtr<GameComponent>(static_cast<GameComponent*>(ptr.Release())));
        raw->OnAttach(*this);
        return raw;
    }

    template<typename T>
    [[nodiscard]] T* GetComponent() {
        for (std::size_t i = 0; i < components.GetSize(); ++i) {
            GameComponent* c = components[i].Get();
            if (c != nullptr && c->Kind() == T::TypeKind) {
                return static_cast<T*>(c);
            }
        }
        return nullptr;
    }

    template<typename T>
    [[nodiscard]] const T* GetComponent() const {
        for (std::size_t i = 0; i < components.GetSize(); ++i) {
            const GameComponent* c = components[i].Get();
            if (c != nullptr && c->Kind() == T::TypeKind) {
                return static_cast<const T*>(c);
            }
        }
        return nullptr;
    }

    template<typename T>
    [[nodiscard]] bool HasComponent() const noexcept {
        return GetComponent<T>() != nullptr;
    }

    /** First component matching kind, or nullptr (used by language bindings). */
    [[nodiscard]] GameComponent* TryGetComponentByKind(ComponentKind kind) noexcept;
    [[nodiscard]] const GameComponent* TryGetComponentByKind(ComponentKind kind) const noexcept;

    [[nodiscard]] std::size_t GetComponentCount() const noexcept { return components.GetSize(); }

    void UpdateComponents(const FrameTiming& timing, IEngineContext& context);

private:
    friend class GameWorld;
    friend class GameWorldEntityGraph;

    explicit GameObject(GameWorld& w, EntityId objectId, EntityGeneration objectGeneration);

    void InternalRemoveChild(GameObject* child);
    void InternalAddChild(GameObject* child);

    GameWorld* world = nullptr;
    EntityId id = kInvalidEntityId;
    EntityGeneration generation = kInvalidEntityGeneration;
    SceneInstanceId sceneInstanceId = kInvalidSceneInstanceId;
    LayerId layer = kDefaultLayerId;
    Utf8String name;
    Utf8String tag;
    bool activeSelf = true;
    bool pendingDestroy = false;
    GameObject* parent = nullptr;
    Array<GameObject*> children;
    Array<UniquePtr<GameComponent>> components;
};

}  // namespace Afire
