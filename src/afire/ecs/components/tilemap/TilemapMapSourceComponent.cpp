#include "afire/ecs/components/tilemap/TilemapMapSourceComponent.hpp"

#include "afire/ecs/components/tilemap/TilemapGameplayGridComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapObjectSpawnComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/tilemap/TilemapDocumentSerializer.hpp"
#include "afire/scene/tilemap/TilemapFileResolve.hpp"
#include "afire/scene/tilemap/TilemapEditValidator.hpp"
#include "afire/scene/tilemap/TmxImporter.hpp"

#include <chrono>
#include <cstdio>
#include <filesystem>

namespace Afire {

namespace {

std::int64_t FileTimestampNs(const char* path) {
    if (path == nullptr || path[0] == '\0') {
        return -1;
    }
    std::error_code ec{};
    const auto time = std::filesystem::last_write_time(std::filesystem::path(path), ec);
    if (ec) {
        return -1;
    }
    return std::chrono::duration_cast<std::chrono::nanoseconds>(time.time_since_epoch()).count();
}

}  // namespace

void TilemapMapSourceComponent::SetTmxPath(const char* path) noexcept {
    tmxPath = Utf8String(path != nullptr ? path : "");
    lastSourceTimestampNs = -1;
}

void TilemapMapSourceComponent::SetAfireMapPath(const char* path) noexcept {
    afireMapPath = Utf8String(path != nullptr ? path : "");
    lastSourceTimestampNs = -1;
}

bool TilemapMapSourceComponent::ImportFromSources(GameObject& owner, GameWorld& world, Utf8String& outError) {
    TilemapDocument document{};
    if (!afireMapPath.IsEmpty()) {
        TilemapDocumentSerializer serializer{};
        const Utf8String afirePath = ResolveTilemapAssetPath(afireMapPath.CStr());
        if (afirePath.IsEmpty() || !serializer.ReadFromFile(afirePath.CStr(), document)) {
            outError = Utf8String("Failed to read afiremap");
            outError.AppendUtf8(afireMapPath.CStr());
            return false;
        }
    } else if (!tmxPath.IsEmpty()) {
        TmxImporter importer{};
        const TmxImporter::Result imported = importer.ImportFromFile(tmxPath.CStr(), document);
        if (!imported.IsSuccess()) {
            outError = imported.GetErrorMessage();
            return false;
        }
    } else {
        outError = Utf8String("No TMX or afiremap path set");
        return false;
    }

    const TilemapDocumentApplier applier{};
    const TilemapDocumentApplier::Result applied = applier.Apply(document, owner, world, applyOptions);
    if (!applied.IsSuccess()) {
        outError = applied.GetErrorMessage();
        return false;
    }

    if (TilemapGameplayGridComponent* grid = owner.GetComponent<TilemapGameplayGridComponent>()) {
        grid->RequestRebake();
        grid->RebakeIfNeeded(owner);
    }
    if (TilemapObjectSpawnComponent* spawn = owner.GetComponent<TilemapObjectSpawnComponent>()) {
        spawn->RespawnAll(owner, world);
    }

    const TilemapEditValidator validator{};
    const TilemapEditValidationReport validation = validator.Validate(document);
    lastValidationSummary = validation.FormatSummary();

    TouchSourceTimestamp();
    return true;
}

void TilemapMapSourceComponent::TouchSourceTimestamp() {
  const char* path = !afireMapPath.IsEmpty() ? afireMapPath.CStr() : tmxPath.CStr();
    lastSourceTimestampNs = FileTimestampNs(path);
}

bool TilemapMapSourceComponent::ImportNow(GameObject& owner, GameWorld& world) {
    lastValidationSummary.Clear();
    Utf8String error{};
    const bool ok = ImportFromSources(owner, world, error);
    lastError = ok ? Utf8String{} : error;
    return ok;
}

void TilemapMapSourceComponent::OnAttach(GameObject& owner) {
    if (!importOnAttach) {
        return;
    }
    GameWorld& world = owner.GetWorld();
    static_cast<void>(ImportNow(owner, world));
}

void TilemapMapSourceComponent::OnUpdate(
        const FrameTiming& /*timing*/,
        GameObject& owner,
        IEngineContext& /*context*/) {
    if (!hotReload) {
        return;
    }
    const char* path = !afireMapPath.IsEmpty() ? afireMapPath.CStr() : tmxPath.CStr();
    const std::int64_t stamp = FileTimestampNs(path);
    if (stamp < 0 || stamp == lastSourceTimestampNs) {
        return;
    }
    GameWorld& world = owner.GetWorld();
    static_cast<void>(ImportNow(owner, world));
}

}  // namespace Afire
