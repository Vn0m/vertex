#pragma once

#include <string>

#include <vertex/Entity.h>
#include <vertex/types.h>

namespace vertex {
class Audio;
class Registry;
class Tilemap;
}

class WorldAudio {
public:
    void init(vertex::Audio& audio, const std::string& assetDir);
    void update(vertex::Audio& audio, vertex::Registry& registry,
                const vertex::Tilemap& map, vertex::Entity player, bool running,
                float dt);

    void onEnemyHit(vertex::Audio& audio);
    void onPlayerHit(vertex::Audio& audio);
    void onFireballCast(vertex::Audio& audio);
    void onWorldHit(vertex::Audio& audio, const vertex::Tilemap& map,
                    const vertex::Aabb& hitArea);

private:
    void updateFootsteps(vertex::Audio& audio, vertex::Registry& registry,
                         const vertex::Tilemap& map, vertex::Entity player, bool running,
                         float dt);
    void updateFireballTravel(vertex::Audio& audio, vertex::Registry& registry,
                              vertex::Entity player);
    void updateWaterAmbient(vertex::Audio& audio, const vertex::Registry& registry,
                            const vertex::Tilemap& map, vertex::Entity player);

    float mStepTimer{0.0f};
};
