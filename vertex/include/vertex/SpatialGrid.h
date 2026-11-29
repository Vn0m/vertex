#pragma once

#include <cstdint>
#include <vector>

#include <glm/vec2.hpp>

#include "vertex/types.h"

namespace vertex {

class SpatialGrid {
public:
    void reset(const glm::vec2& origin, const glm::vec2& extent, float cellSize);

    void insert(std::uint32_t id, const Aabb& box);

    void query(const Aabb& box, std::vector<std::uint32_t>& out) const;

    int columns() const {
        return mColumns;
    }
    int rows() const {
        return mRows;
    }

private:
    struct CellRange {
        int minColumn;
        int minRow;
        int maxColumn;
        int maxRow;
    };

    CellRange cellRange(const Aabb& box) const;

    glm::vec2 mOrigin{0.0f, 0.0f};
    float mCellSize{1.0f};
    int mColumns{0};
    int mRows{0};

    // Indexed by row * mColumns + column.
    std::vector<std::vector<std::uint32_t>> mCells;
};

}
