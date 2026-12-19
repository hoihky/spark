#pragma once

#include "afire/ecs/GameObjectQuery.hpp"
#include "afire/core/Utility.hpp"

namespace Afire {

class GameObject;
class GameWorld;

/**
 * Archetype-style view over objects that have all listed component types.
 * Created via <c>world.Entities().View&lt;MeshComponent, MaterialComponent&gt;()</c>.
 */
template<typename... ComponentTypes>
class EntityComponentView {
public:
    EntityComponentView(GameWorld& worldIn, const GameObjectQueryFilter& filterIn) noexcept
        : world(&worldIn), filter(filterIn) {}

    template<typename Fn>
    void Each(Fn&& fn) const;

    template<typename Fn>
    void EachObject(Fn&& fn) const;

private:
    GameWorld* world = nullptr;
    GameObjectQueryFilter filter{};
};

}  // namespace Afire

#include "afire/scene/core/GameWorld.hpp"

namespace Afire {

template<typename... ComponentTypes>
template<typename Fn>
void EntityComponentView<ComponentTypes...>::Each(Fn&& fn) const {
    if (world == nullptr) {
        return;
    }
    world->GetEntityGraph().ForEachWithComponents<ComponentTypes...>(
            [&](GameObject* object) {
                if constexpr (sizeof...(ComponentTypes) == 0) {
                    fn(object);
                } else {
                    fn(object, *object->GetComponent<ComponentTypes>()...);
                }
            },
            filter);
}

template<typename... ComponentTypes>
template<typename Fn>
void EntityComponentView<ComponentTypes...>::EachObject(Fn&& fn) const {
    if (world == nullptr) {
        return;
    }
    world->GetEntityGraph().ForEachWithComponents<ComponentTypes...>(
            [&](GameObject* object) { fn(object); }, filter);
}

}  // namespace Afire
