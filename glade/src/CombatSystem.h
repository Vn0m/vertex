#pragma once

#include <optional>
#include <vector>

#include <glm/vec2.hpp>
#include <vertex/Entity.h>
#include <vertex/types.h>

namespace vertex {
class Registry;
class Tilemap;
}

struct HitEvent {
    vertex::Entity target;
    glm::vec2 position;
};

struct CombatEvents {
    std::vector<HitEvent> entityHits;
    std::vector<vertex::Aabb> wallHits;
};

std::optional<vertex::Aabb> meleeAttack(vertex::Registry& registry, vertex::Entity owner);
bool projectileAttack(vertex::Registry& registry, vertex::Entity owner);
bool radialProjectileAttack(vertex::Registry& registry, vertex::Entity owner);
CombatEvents updateCombat(vertex::Registry& registry, const vertex::Tilemap& map,
                          float deltaTime);
