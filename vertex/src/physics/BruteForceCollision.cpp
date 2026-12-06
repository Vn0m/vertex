#include "vertex/BruteForceCollision.h"

namespace vertex {

void BruteForceCollision::resolve(Registry& registry,
                                  const std::vector<Entity>& entities) {
    gatherBodies(registry, entities);
    for (std::size_t i = 0; i < mBoxes.size(); ++i) {
        for (std::size_t j = i + 1; j < mBoxes.size(); ++j) {
            resolvePair(registry, i, j);
        }
    }
}

}
