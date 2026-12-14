#pragma once

#include <glm/vec2.hpp>

#include "vertex/Components.h"
#include "vertex/types.h"

namespace vertex {

class Tilemap;

bool intersects(const Aabb& a, const Aabb& b);
bool canCollide(const Collider& a, const Collider& b);
glm::vec2 pushDirection(const Aabb& from, const Aabb& other);
void startKnockback(Knockback& knockback, glm::vec2& velocity,
                    const glm::vec2& direction);
void tickKnockback(Knockback& knockback, glm::vec2& velocity, float deltaTime);
void moveAndBounce(Aabb& box, glm::vec2& velocity, float deltaTime,
                   const Dimensions& bounds);
void moveAndSlide(Aabb& box, glm::vec2& velocity, float deltaTime, const Tilemap& map);

}
