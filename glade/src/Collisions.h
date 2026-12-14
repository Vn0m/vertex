#pragma once

#include <cstddef>
#include <vector>

#include <vertex/CollisionMethod.h>
#include <vertex/Entity.h>
#include <vertex/GridCollision.h>

namespace vertex {
class Registry;
class Tilemap;
}

class Collisions {
public:
    bool update(vertex::Registry& registry, const vertex::Tilemap& map);

    std::size_t checks() const {
        return mBroadPhase.checks();
    }

private:
    vertex::GridCollision mBroadPhase;
    std::vector<vertex::Entity> mBodies;
    std::vector<vertex::Contact> mContacts;
};
