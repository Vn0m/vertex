#pragma once

#include <cstddef>
#include <vector>

#include "vertex/Components.h"
#include "vertex/Entity.h"
#include "vertex/types.h"

namespace vertex {

class Registry;

struct Contact {
    Entity a;
    Entity b;
};

class CollisionMethod {
public:
    virtual ~CollisionMethod() = default;

    virtual const char* name() const = 0;

    virtual void findContacts(const Registry& registry,
                              const std::vector<Entity>& entities,
                              std::vector<Contact>& contacts) = 0;

    std::size_t checks() const {
        return mChecks;
    }

protected:
    void gatherBodies(const Registry& registry, const std::vector<Entity>& entities);
    void testPair(std::size_t i, std::size_t j, std::vector<Contact>& contacts);

    std::vector<Entity> mBodies;
    std::vector<Aabb> mBoxes;
    std::vector<Collider> mColliders;
    std::size_t mChecks{0};
};

}
