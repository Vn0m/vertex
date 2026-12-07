#pragma once

#include <vector>

#include <glm/vec2.hpp>

#include "vertex/Entity.h"

namespace vertex {

class Registry;

struct HitEvent {
    Entity target;
    glm::vec2 position;
};

// If hits is given, each hit is appended with the target and the center of its hurtbox
// (the target may already be destroyed by then).
int resolveHits(Registry& registry, std::vector<HitEvent>* hits = nullptr);

void updateLifetimes(Registry& registry, float deltaTime);

}
