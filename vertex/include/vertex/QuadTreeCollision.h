#pragma once

#include <cstdint>
#include <vector>

#include "CollisionMethod.h"
#include "QuadTree.h"

namespace vertex {

class QuadTreeCollision : public CollisionMethod {
public:
    const char* name() const override {
        return "quadtree";
    }

    void findContacts(const Registry& registry, const std::vector<Entity>& entities,
                      std::vector<Contact>& contacts) override;

private:
    static constexpr float kMinNodeSizeFactor = 1.0f;

    QuadTree mTree;
    std::vector<std::uint32_t> mNeighbors;
};

}
