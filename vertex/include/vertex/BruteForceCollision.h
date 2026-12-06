#pragma once

#include "CollisionMethod.h"

namespace vertex {

class BruteForceCollision : public CollisionMethod {
public:
    const char* name() const override {
        return "brute";
    }

    void resolve(Registry& registry, const std::vector<Entity>& entities) override;
};

}
