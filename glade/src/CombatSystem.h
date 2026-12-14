#pragma once

#include <optional>
#include <vector>

#include <glm/vec2.hpp>
#include <vertex/Entity.h>

namespace vertex {
class Registry;
class Tilemap;
}

struct HitEvent {
    vertex::Entity target;
    glm::vec2 position;
};

std::optional<glm::vec2> meleeAttack(vertex::Registry& registry, vertex::Entity owner);
bool projectileAttack(vertex::Registry& registry, vertex::Entity owner);
std::vector<HitEvent> updateCombat(vertex::Registry& registry, const vertex::Tilemap& map,
                                   float deltaTime);
