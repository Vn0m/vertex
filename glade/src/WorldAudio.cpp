#include "WorldAudio.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

#include <glm/geometric.hpp>
#include <vertex/Audio.h>
#include <vertex/Components.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/Registry.h>
#include <vertex/Tilemap.h>

#include "GameComponents.h"

namespace {

constexpr std::size_t kGroundLayer = 0;
constexpr std::size_t kObjectLayer = 2;

constexpr float kMusicStartDelay = 3.0f;
constexpr float kMusicVolume = 0.30f;

constexpr float kWalkStepInterval = 0.36f;
constexpr float kRunStepInterval = 0.24f;
constexpr float kStepLeadIn = 0.08f;
constexpr float kFootstepVolume = 0.65f;

constexpr float kHitDelay = 0.15f;
constexpr float kPlayerHitDuration = 0.35f;
constexpr float kMetalHitDuration = 0.30f;
constexpr float kWoodHitDuration = 0.45f;
constexpr float kRockHitDuration = 0.50f;

constexpr float kFireballTravelDuration = 1.0f;
constexpr float kFireballMaxDist = 260.0f;
constexpr float kFireballTravelVolume = 0.80f;

constexpr float kWaterFullDist = 24.0f;
constexpr float kWaterMaxDist = 160.0f;
constexpr float kWaterMaxVolume = 0.45f;

enum class Surface { Grass, Dirt, Snow };

bool isDirtTile(int tile) {
    return tile >= 561 && tile <= 694;
}

bool isSnowTile(int tile) {
    return tile >= 957 && tile <= 961;
}

bool isWaterTile(int tile) {
    return tile >= 2475 && tile <= 2547;
}

bool isMetalTile(int /*tile*/) {
    return false;
}

bool isRockTile(int tile) {
    return (tile >= 1766 && tile <= 1767) || (tile >= 1798 && tile <= 1801) ||
           (tile >= 1831 && tile <= 1834) || (tile >= 1861 && tile <= 1865) ||
           (tile >= 1894 && tile <= 1899) || (tile >= 1980 && tile <= 2052);
}

bool isWoodTile(int tile) {
    return (tile >= 1617 && tile <= 1739) || (tile >= 1782 && tile <= 1793) ||
           (tile >= 1815 && tile <= 1826) || (tile >= 1848 && tile <= 1852) ||
           (tile >= 1881 && tile <= 1888) || (tile >= 2245 && tile <= 2254) ||
           (tile >= 4818 && tile <= 4866);
}

Surface surfaceForTile(int tile) {
    if (isDirtTile(tile)) {
        return Surface::Dirt;
    }
    if (isSnowTile(tile)) {
        return Surface::Snow;
    }
    return Surface::Grass;
}

void loadStep(vertex::Audio& audio, const char* name, const std::string& path) {
    if (audio.loadSound(name, path)) {
        audio.setVolume(name, kFootstepVolume);
    }
}

void loadTrimmed(vertex::Audio& audio, const char* name, const std::string& path,
                 float maxDuration) {
    if (audio.loadSound(name, path)) {
        audio.setMaxDuration(name, maxDuration);
    }
}

}

void WorldAudio::init(vertex::Audio& audio, const std::string& assetDir) {
    if (!audio.available()) {
        return;
    }
    const auto path = [&](const char* relative) {
        return assetDir + "/audio/" + relative;
    };

    if (audio.loadSound("exploration", path("Exploration.mp3"), true)) {
        audio.setLooping("exploration", true);
        audio.setVolume("exploration", kMusicVolume);
        audio.playAfter("exploration", kMusicStartDelay);
    }

    if (audio.loadSound("water_stream", path("Ambiance_Stream_Calm_Loop_Stereo.wav"),
                        true)) {
        audio.setLooping("water_stream", true);
        audio.setVolume("water_stream", 0.0f);
    }

    audio.loadSound("hit_enemy", path("small_hit.wav"));
    loadTrimmed(audio, "hit_player", path("WHSH_MOVEMENT-Simple Whoosh_HY_PC-003.wav"),
                kPlayerHitDuration);
    loadTrimmed(audio, "hit_metal",
                path("UIClick_INTERFACE-Metallic Click_HY_PC-003.wav"),
                kMetalHitDuration);
    loadTrimmed(audio, "hit_wood", path("Footsteps_Wood_Jump_Land_01.wav"),
                kWoodHitDuration);
    loadTrimmed(audio, "hit_rock", path("Footsteps_Rock_Jump_Land_01.wav"),
                kRockHitDuration);

    audio.loadSound("fireball_cast", path("floraphonic-fireball-whoosh-1-179125.mp3"));
    loadTrimmed(audio, "fireball_travel",
                path("floraphonic-fireball-whoosh-6-179130.mp3"),
                kFireballTravelDuration);

    loadStep(audio, "step_dirt_0", path("Footsteps_DirtyGround_Walk_01.wav"));

    loadStep(audio, "step_grass_walk_0", path("Footsteps_Walk_Grass_Mono_19.wav"));
    loadStep(audio, "step_grass_walk_1", path("Footsteps_Walk_Grass_Mono_36.wav"));
    loadStep(audio, "step_grass_walk_2", path("Footsteps_Walk_Grass_Mono_39.wav"));
    audio.defineGroup("step_grass_walk",
                      {"step_grass_walk_0", "step_grass_walk_1", "step_grass_walk_2"});

    loadStep(audio, "step_grass_run_0", path("Footsteps_Grass_Run_04.wav"));
    loadStep(audio, "step_grass_run_1", path("Footsteps_Grass_Run_08.wav"));
    audio.defineGroup("step_grass_run", {"step_grass_run_0", "step_grass_run_1"});

    loadStep(audio, "step_snow_walk_0", path("Footsteps_Snow_Hard_Walk_01.wav"));
    loadStep(audio, "step_snow_run_0", path("Footsteps_Snow_Hard_Run_01.wav"));
    loadStep(audio, "step_snow_run_1", path("Footsteps_Snow_Run_01.wav"));
    audio.defineGroup("step_snow_run", {"step_snow_run_0", "step_snow_run_1"});
}

void WorldAudio::update(vertex::Audio& audio, vertex::Registry& registry,
                        const vertex::Tilemap& map, vertex::Entity player, bool running,
                        float dt) {
    if (!audio.available()) {
        return;
    }
    updateFootsteps(audio, registry, map, player, running, dt);
    updateFireballTravel(audio, registry, player);
    updateWaterAmbient(audio, registry, map, player);
}

void WorldAudio::onEnemyHit(vertex::Audio& audio) {
    audio.playDelay("hit_enemy", kHitDelay);
}

void WorldAudio::onPlayerHit(vertex::Audio& audio) {
    audio.playDelay("hit_player", kHitDelay);
}

void WorldAudio::onFireballCast(vertex::Audio& audio) {
    audio.play("fireball_cast");
    audio.setVolume("fireball_travel", kFireballTravelVolume);
    audio.play("fireball_travel");
}

void WorldAudio::onWorldHit(vertex::Audio& audio, const vertex::Tilemap& map,
                            const vertex::Aabb& hitArea) {
    if (!audio.available() || map.getTileSize() <= 0) {
        return;
    }
    const float ts = static_cast<float>(map.getTileSize());
    const glm::ivec2 first = map.worldToCell(hitArea.position);
    const int lastX =
        static_cast<int>(std::ceil((hitArea.position.x + hitArea.size.x) / ts)) - 1;
    const int lastY =
        static_cast<int>(std::ceil((hitArea.position.y + hitArea.size.y) / ts)) - 1;

    bool hitMetal = false;
    bool hitRock = false;
    bool hitWood = false;

    for (int y = first.y; y <= lastY; ++y) {
        for (int x = first.x; x <= lastX; ++x) {
            if (!map.isSolid(x, y)) {
                continue;
            }
            const int tile = map.tileAt(kObjectLayer, x, y);
            if (isMetalTile(tile)) {
                hitMetal = true;
            } else if (isRockTile(tile)) {
                hitRock = true;
            } else if (isWoodTile(tile)) {
                hitWood = true;
            }
        }
    }

    if (hitMetal) {
        audio.playDelay("hit_metal", kHitDelay);
    } else if (hitRock) {
        audio.playDelay("hit_rock", kHitDelay);
        audio.playDelay("hit_metal", kHitDelay);
    } else if (hitWood) {
        audio.playDelay("hit_wood", kHitDelay);
    }
}

void WorldAudio::updateFootsteps(vertex::Audio& audio, vertex::Registry& registry,
                                 const vertex::Tilemap& map, vertex::Entity player,
                                 bool running, float dt) {
    const vertex::Velocity* velocity = registry.get<vertex::Velocity>(player);
    const std::optional<vertex::Aabb> box = vertex::colliderBox(registry, player);
    const bool moving = velocity != nullptr && box.has_value() &&
                        !vertex::isKnockedBack(registry, player) &&
                        glm::length(velocity->value) > 1.0f;
    if (!moving) {
        mStepTimer = std::min(mStepTimer, kStepLeadIn);
        return;
    }

    mStepTimer -= dt;
    if (mStepTimer > 0.0f) {
        return;
    }

    const glm::vec2 feet = box->position + box->size * 0.5f;
    const glm::ivec2 cell = map.worldToCell(feet);
    const Surface surface = surfaceForTile(map.tileAt(kGroundLayer, cell.x, cell.y));

    switch (surface) {
        case Surface::Dirt:
            audio.play("step_dirt_0");
            break;
        case Surface::Snow:
            if (running) {
                audio.playNext("step_snow_run");
            } else {
                audio.play("step_snow_walk_0");
            }
            break;
        case Surface::Grass:
            audio.playNext(running ? "step_grass_run" : "step_grass_walk");
            break;
    }
    mStepTimer = running ? kRunStepInterval : kWalkStepInterval;
}

void WorldAudio::updateFireballTravel(vertex::Audio& audio, vertex::Registry& registry,
                                      vertex::Entity player) {
    if (!audio.isPlaying("fireball_travel")) {
        return;
    }

    const std::optional<vertex::Aabb> playerBox = vertex::colliderBox(registry, player);
    if (!playerBox) {
        audio.stop("fireball_travel");
        return;
    }
    const glm::vec2 playerCenter = playerBox->position + playerBox->size * 0.5f;

    float minDist = std::numeric_limits<float>::infinity();
    bool hasProjectile = false;
    registry.each<Projectile, vertex::Transform>(
        [&](vertex::Entity entity, Projectile&, vertex::Transform& transform) {
            glm::vec2 center = transform.position;
            if (const vertex::Sprite* sprite = registry.get<vertex::Sprite>(entity)) {
                center += sprite->size * 0.5f;
            }
            minDist = std::min(minDist, glm::length(center - playerCenter));
            hasProjectile = true;
        });

    if (!hasProjectile) {
        audio.stop("fireball_travel");
        return;
    }

    const float gain = vertex::distanceAttenuation(minDist, 0.0f, kFireballMaxDist);
    audio.setVolume("fireball_travel", gain * kFireballTravelVolume);
}

void WorldAudio::updateWaterAmbient(vertex::Audio& audio,
                                    const vertex::Registry& registry,
                                    const vertex::Tilemap& map, vertex::Entity player) {
    const std::optional<vertex::Aabb> playerBox = vertex::colliderBox(registry, player);
    if (!playerBox || map.getTileSize() <= 0) {
        return;
    }

    const float tileSize = static_cast<float>(map.getTileSize());
    const glm::vec2 playerCenter = playerBox->position + playerBox->size * 0.5f;
    const glm::ivec2 centerCell = map.worldToCell(playerCenter);
    const int radiusCells = static_cast<int>(std::ceil(kWaterMaxDist / tileSize));

    float minDistSq = kWaterMaxDist * kWaterMaxDist;
    for (int y = centerCell.y - radiusCells; y <= centerCell.y + radiusCells; ++y) {
        for (int x = centerCell.x - radiusCells; x <= centerCell.x + radiusCells; ++x) {
            if (!isWaterTile(map.tileAt(kGroundLayer, x, y))) {
                continue;
            }
            const glm::vec2 cellCenter{(static_cast<float>(x) + 0.5f) * tileSize,
                                       (static_cast<float>(y) + 0.5f) * tileSize};
            const glm::vec2 diff = cellCenter - playerCenter;
            const float distSq = diff.x * diff.x + diff.y * diff.y;
            if (distSq < minDistSq) {
                minDistSq = distSq;
            }
        }
    }

    audio.updateSpatialLoop("water_stream", std::sqrt(minDistSq), kWaterFullDist,
                            kWaterMaxDist, kWaterMaxVolume);
}
