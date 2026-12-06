#include "vertex/CollisionMethod.h"

#include <optional>

#include "vertex/Physics.h"
#include "vertex/PhysicsSystem.h"

namespace vertex {

void CollisionMethod::gatherBodies(const Registry& registry,
                                   const std::vector<Entity>& entities) {
    mBodies.clear();
    mBoxes.clear();
    for (const Entity entity : entities) {
        if (const std::optional<Aabb> box = colliderBox(registry, entity)) {
            mBodies.push_back(entity);
            mBoxes.push_back(*box);
        }
    }
}

void CollisionMethod::resolvePair(Registry& registry, std::size_t i, std::size_t j) {
    if (intersects(mBoxes[i], mBoxes[j])) {
        resolveCollision(registry, mBodies[i], mBodies[j]);
    }
}

}
