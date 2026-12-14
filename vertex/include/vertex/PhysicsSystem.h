#pragma once

#include <optional>
#include <vector>

#include <glm/vec2.hpp>

#include "vertex/CollisionMethod.h"
#include "vertex/Entity.h"
#include "vertex/types.h"

namespace vertex {

class Registry;
class Tilemap;

void updatePhysics(Registry& registry, float deltaTime, const Dimensions& bounds);
void updatePhysics(Registry& registry, float deltaTime, const Tilemap& map);

void setVelocity(Registry& registry, Entity entity, const glm::vec2& velocity);

std::optional<Aabb> colliderBox(const Registry& registry, Entity entity);
bool resolveCollision(Registry& registry, Entity a, Entity b);
void separate(Registry& registry, Entity a, Entity b, const Tilemap& map);
void separateSolids(Registry& registry, const std::vector<Contact>& contacts,
                    const Tilemap& map);
bool isKnockedBack(const Registry& registry, Entity entity);

}
