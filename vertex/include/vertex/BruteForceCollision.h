#pragma once

#include "CollisionMethod.h"

namespace vertex {

class BruteForceCollision : public CollisionMethod {
public:
    const char* name() const override {
        return "brute";
    }

    void findContacts(const Registry& registry, const std::vector<Entity>& entities,
                      std::vector<Contact>& contacts) override;
};

}
