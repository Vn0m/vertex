#include "vertex/BruteForceCollision.h"

namespace vertex {

void BruteForceCollision::findContacts(const Registry& registry,
                                       const std::vector<Entity>& entities,
                                       std::vector<Contact>& contacts) {
    contacts.clear();
    gatherBodies(registry, entities);
    for (std::size_t i = 0; i < mBoxes.size(); ++i) {
        for (std::size_t j = i + 1; j < mBoxes.size(); ++j) {
            testPair(i, j, contacts);
        }
    }
}

}
