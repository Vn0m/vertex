#pragma once

#include <vertex/Components.h>
#include <vertex/Entity.h>
#include <vertex/types.h>

#include <glm/vec2.hpp>

#include <cstdint>
#include <optional>
#include <random>
#include <vector>

#include "GameComponents.h"

namespace vertex {
class Registry;
class Tilemap;
}

class EnemySpawner {
public:
    EnemySpawner(const vertex::Tilemap& map, glm::vec2 origin);

    void track(const vertex::Registry& registry, vertex::Entity enemy, int count = 1);

    void spawnMore(int count);

    void update(vertex::Registry& registry, float deltaTime, const vertex::Rect& view);

    float respawnDelay{5.0f};
    float viewMargin{16.0f};
    float spawnRadius{0.0f};

private:
    struct Blueprint {
        vertex::Collider collider;
        vertex::Sprite sprite;
        std::optional<vertex::Animation> animation;
        std::optional<vertex::Knockback> knockback;
        std::optional<Hurtbox> hurtbox;
        std::optional<Health> health;
        std::optional<ContactDamage> contactDamage;
        std::optional<EnemyAI> ai;
        std::optional<MeleeAttack> melee;
        std::optional<ProjectileAttack> projectile;
    };

    struct Tracked {
        std::size_t blueprint;
        vertex::Entity entity;
    };

    struct Pending {
        std::size_t blueprint;
        float timer;
    };

    std::optional<glm::vec2> findSpawnPoint(vertex::Registry& registry,
                                            const Blueprint& blueprint,
                                            const vertex::Rect& view);
    vertex::Entity spawn(vertex::Registry& registry, const Blueprint& blueprint,
                         glm::vec2 position) const;

    const vertex::Tilemap& mMap;
    std::vector<glm::ivec2> mReachableCells;
    std::vector<glm::ivec2> mCandidates;
    std::vector<Blueprint> mBlueprints;
    std::vector<Tracked> mAlive;
    std::vector<Pending> mPending;
    std::mt19937 mRandom;
};
