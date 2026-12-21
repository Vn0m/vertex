#pragma once

#include <cstddef>
#include <vector>

#include <vertex/BruteForceCollision.h>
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
        return mBroadPhase->checks();
    }

    void toggleBroadPhase();
    bool usingGrid() const {
        return mBroadPhase == &mGrid;
    }

private:
    vertex::GridCollision mGrid;
    vertex::BruteForceCollision mBruteForce;
    vertex::CollisionMethod* mBroadPhase{&mGrid};
    std::vector<vertex::Entity> mBodies;
    std::vector<vertex::Contact> mContacts;
};
