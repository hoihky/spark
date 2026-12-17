#include "spark/scene/prefab/PrefabOverrideMap.hpp"

#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/math/Transform.hpp"
#include "spark/scene/core/GameWorld.hpp"

namespace Spark {

PrefabOverrideMap& PrefabOverrideMap::Object(const char* objectName) {
    const Utf8String name{objectName != nullptr ? objectName : ""};
    for (std::size_t i = 0; i < entries.GetSize(); ++i) {
        if (entries[i].objectName == name) {
            current = &entries[i];
            return *this;
        }
    }
    Entry entry{};
    entry.objectName = name;
    entries.PushBack(MoveTemp(entry));
    current = &entries.GetLast();
    return *this;
}

PrefabOverrideMap& PrefabOverrideMap::SetTag(const char* tag) {
    if (current == nullptr) {
        Object("");
    }
    current->tag = Utf8String(tag != nullptr ? tag : "");
    return *this;
}

PrefabOverrideMap& PrefabOverrideMap::SetLayer(const LayerId layer) {
    if (current == nullptr) {
        Object("");
    }
    current->layer = layer;
    return *this;
}

PrefabOverrideMap& PrefabOverrideMap::SetEnabled(const bool enabled) {
    if (current == nullptr) {
        Object("");
    }
    current->enabled = enabled;
    return *this;
}

PrefabOverrideMap& PrefabOverrideMap::SetLocalPosition(const Vector3& position) {
    if (current == nullptr) {
        Object("");
    }
    current->localPosition = position;
    return *this;
}

PrefabOverrideMap& PrefabOverrideMap::SetLocalRotation(const Quaternion& rotation) {
    if (current == nullptr) {
        Object("");
    }
    current->localRotation = rotation;
    return *this;
}

void PrefabOverrideMap::ApplyEntry(GameObject& object, const Entry& entry) const {
    if (entry.tag.HasValue()) {
        object.SetTag(*entry.tag);
    }
    if (entry.layer.HasValue()) {
        object.SetLayer(*entry.layer);
    }
    if (entry.enabled.HasValue()) {
        object.SetEnabled(*entry.enabled);
    }
    if (entry.localPosition.HasValue() || entry.localRotation.HasValue()) {
        TransformComponent* transform = object.GetComponent<TransformComponent>();
        if (transform == nullptr) {
            transform = object.AddComponent<TransformComponent>();
        }
        Transform local = transform->GetLocalTransform();
        if (entry.localPosition.HasValue()) {
            local.translation = *entry.localPosition;
        }
        if (entry.localRotation.HasValue()) {
            local.rotation = *entry.localRotation;
        }
        transform->SetLocalTransform(local);
    }
}

void PrefabOverrideMap::Apply(GameWorld& world, const SceneInstanceId instanceId) const {
    if (instanceId == kInvalidSceneInstanceId || entries.IsEmpty()) {
        return;
    }

    for (std::size_t ei = 0; ei < entries.GetSize(); ++ei) {
        const Entry& entry = entries[ei];
        const bool matchRootsOnly = entry.objectName.IsEmpty();

        world.Entities().ForEach(
                [&](GameObject* object) {
                    if (object == nullptr || object->GetSceneInstanceId() != instanceId) {
                        return;
                    }
                    if (matchRootsOnly) {
                        if (object->GetParent() == nullptr) {
                            ApplyEntry(*object, entry);
                        }
                        return;
                    }
                    if (object->GetName() == entry.objectName) {
                        ApplyEntry(*object, entry);
                    }
                },
                QueryFilter::IncludeInactive());
    }
}

}  // namespace Spark
