#pragma once

#include <cstddef>
#include <vector>

#include "vertex/Entity.h"
#include "vertex/types.h"

namespace vertex {

class Registry;

class CollisionMethod {
public:
    virtual ~CollisionMethod() = default;

    virtual const char* name() const = 0;

    virtual void resolve(Registry& registry, const std::vector<Entity>& entities) = 0;

protected:
    void gatherBodies(const Registry& registry, const std::vector<Entity>& entities);
    void resolvePair(Registry& registry, std::size_t i, std::size_t j);

    std::vector<Entity> mBodies;
    std::vector<Aabb> mBoxes;
};

}
