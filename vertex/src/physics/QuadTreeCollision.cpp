#include "vertex/QuadTreeCollision.h"

#include <algorithm>

#include <glm/common.hpp>

namespace vertex {

void QuadTreeCollision::findContacts(const Registry& registry,
                                     const std::vector<Entity>& entities,
                                     std::vector<Contact>& contacts) {
    contacts.clear();
    gatherBodies(registry, entities);
    if (mBoxes.size() < 2) {
        return;
    }

    glm::vec2 minCorner = mBoxes[0].position;
    glm::vec2 maxCorner = minCorner;
    float largestSide = 0.0f;
    for (const Aabb& box : mBoxes) {
        minCorner = glm::min(minCorner, box.position);
        maxCorner = glm::max(maxCorner, box.position + box.size);
        largestSide = std::max({largestSide, box.size.x, box.size.y});
    }

    mTree.reset(minCorner, maxCorner - minCorner,
                std::max(largestSide * kMinNodeSizeFactor, 1.0f));

    for (std::size_t i = 0; i < mBoxes.size(); ++i) {
        mTree.insert(static_cast<std::uint32_t>(i), mBoxes[i]);
    }

    for (std::size_t i = 0; i < mBoxes.size(); ++i) {
        mTree.query(mBoxes[i], mNeighbors);
        for (const std::uint32_t j : mNeighbors) {
            if (j > i) {
                testPair(i, j, contacts);
            }
        }
    }
}

}
