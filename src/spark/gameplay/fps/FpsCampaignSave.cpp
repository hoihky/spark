#include "spark/gameplay/fps/FpsCampaignSave.hpp"

#include "spark/config.hpp"

#include <cstdio>
#include <cstring>

namespace Spark {

namespace {

constexpr const char* kMagic = "spark_fps_save_v1";

void TrimAsciiInPlace(char* text) noexcept {
    if (text == nullptr || text[0] == '\0') {
        return;
    }
    std::size_t len = std::strlen(text);
    while (len > 0 && (text[len - 1] == '\n' || text[len - 1] == '\r' || text[len - 1] == ' ')) {
        text[--len] = '\0';
    }
    std::size_t start = 0;
    while (text[start] == ' ' || text[start] == '\t') {
        ++start;
    }
    if (start > 0) {
        std::memmove(text, text + start, std::strlen(text + start) + 1);
    }
}

}  // namespace

Utf8String FpsCampaignSave::DefaultPath() noexcept {
    Utf8String path(SPARK_BUILD_ASSETS_DIR);
    path.AppendUtf8("/save/fps_campaign.savespark");
    return path;
}

bool FpsCampaignSave::TryLoadFromDisk() noexcept {
    const Utf8String path = DefaultPath();
    std::FILE* file = std::fopen(path.CStr(), "r");
    if (file == nullptr) {
        return false;
    }
    char line[512]{};
    if (std::fgets(line, sizeof(line), file) == nullptr || std::strncmp(line, kMagic, std::strlen(kMagic)) != 0) {
        std::fclose(file);
        return false;
    }
    char mapBuf[256]{};
    char spawnBuf[64]{};
    while (std::fgets(line, sizeof(line), file) != nullptr) {
        if (std::strncmp(line, "map ", 4) == 0) {
            std::snprintf(mapBuf, sizeof(mapBuf), "%s", line + 4);
            TrimAsciiInPlace(mapBuf);
            continue;
        }
        if (std::strncmp(line, "spawn ", 6) == 0) {
            std::snprintf(spawnBuf, sizeof(spawnBuf), "%s", line + 6);
            TrimAsciiInPlace(spawnBuf);
            continue;
        }
        std::sscanf(
                line,
                "pos %f %f %f rot %f %f %f %f ammo %d %d",
                &feetPosition.x,
                &feetPosition.y,
                &feetPosition.z,
                &feetRotation.x,
                &feetRotation.y,
                &feetRotation.z,
                &feetRotation.w,
                &ammoInMag,
                &ammoReserve);
    }
    std::fclose(file);
    if (mapBuf[0] != '\0') {
        mapPath = Utf8String(mapBuf);
    }
    if (spawnBuf[0] != '\0') {
        spawnName = Utf8String(spawnBuf);
    }
    return true;
}

bool FpsCampaignSave::TrySaveToDisk() const noexcept {
    const Utf8String path = DefaultPath();
    std::FILE* file = std::fopen(path.CStr(), "w");
    if (file == nullptr) {
        return false;
    }
    std::fprintf(file, "%s\n", kMagic);
    std::fprintf(file, "map %s\n", mapPath.CStr());
    std::fprintf(file, "spawn %s\n", spawnName.CStr());
    std::fprintf(
            file,
            "pos %f %f %f rot %f %f %f %f ammo %d %d\n",
            feetPosition.x,
            feetPosition.y,
            feetPosition.z,
            feetRotation.x,
            feetRotation.y,
            feetRotation.z,
            feetRotation.w,
            ammoInMag,
            ammoReserve);
    std::fclose(file);
    return true;
}

}  // namespace Spark