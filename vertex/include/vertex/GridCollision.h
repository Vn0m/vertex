#pragma once

#include <cstdint>
#include <vector>

#include "CollisionMethod.h"
#include "SpatialGrid.h"

namespace vertex {

class GridCollision : public CollisionMethod {
public:
    const char* name() const override {
        return "grid";
    }

    void resolve(Registry& registry, const std::vector<Entity>& entities) override;

private:
    static constexpr float kCellSizeFactor = 2.0f;

    SpatialGrid mGrid;
    std::vector<std::uint32_t> mNeighbors;
};

}
