#include "vertex/CollisionMethod.h"

#include <optional>

#include "vertex/Physics.h"
#include "vertex/PhysicsSystem.h"
#include "vertex/Registry.h"

namespace vertex {

void CollisionMethod::gatherBodies(const Registry& registry,
                                   const std::vector<Entity>& entities) {
    mBodies.clear();
    mBoxes.clear();
    mColliders.clear();
    mChecks = 0;
    for (const Entity entity : entities) {
        if (const std::optional<Aabb> box = colliderBox(registry, entity)) {
            mBodies.push_back(entity);
            mBoxes.push_back(*box);
            mColliders.push_back(*registry.get<Collider>(entity));
        }
    }
}

void CollisionMethod::testPair(std::size_t i, std::size_t j,
                               std::vector<Contact>& contacts) {
    ++mChecks;
    if (canCollide(mColliders[i], mColliders[j]) && intersects(mBoxes[i], mBoxes[j])) {
        contacts.push_back({mBodies[i], mBodies[j]});
    }
}

}
