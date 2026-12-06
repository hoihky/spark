#pragma once

#include "spark/core/Utf8String.hpp"
#include "spark/ecs/GameComponent.hpp"

namespace Spark {

/** Mission / objective anchor for HUD and progression systems. */
class ObjectiveMarkerComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::ObjectiveMarker;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void SetObjectiveId(const char* id) noexcept { objectiveId = Utf8String(id != nullptr ? id : ""); }
    [[nodiscard]] const Utf8String& GetObjectiveId() const noexcept { return objectiveId; }

    void SetDisplayName(const char* name) noexcept { displayName = Utf8String(name != nullptr ? name : ""); }
    [[nodiscard]] const Utf8String& GetDisplayName() const noexcept { return displayName; }

    void SetRequiredCount(int count) noexcept { requiredCount = count > 0 ? count : 1; }
    [[nodiscard]] int GetRequiredCount() const noexcept { return requiredCount; }

    void SetCompletedCount(int count) noexcept { completedCount = count >= 0 ? count : 0; }
    [[nodiscard]] int GetCompletedCount() const noexcept { return completedCount; }

    void SetCompleted(bool value) noexcept { completed = value; }
    [[nodiscard]] bool IsCompleted() const noexcept { return completed; }

    bool TryIncrementProgress() noexcept;

private:
    Utf8String objectiveId{"objective"};
    Utf8String displayName{};
    int requiredCount = 1;
    int completedCount = 0;
    bool completed = false;
};

}  // namespace Spark