#include "FaceMovement.h"

#include <vertex/Components.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/Registry.h>

#include <glm/geometric.hpp>

#include <cmath>

namespace {

constexpr int kFaceDown = 0;
constexpr int kFaceUp = 1;
constexpr int kFaceLeft = 2;
constexpr int kFaceRight = 3;

int facingColumn(glm::vec2 dir) {
    if (std::abs(dir.x) >= std::abs(dir.y)) {
        return dir.x < 0.0f ? kFaceLeft : kFaceRight;
    }
    return dir.y < 0.0f ? kFaceUp : kFaceDown;
}

}

void faceMovement(vertex::Registry& registry) {
    registry.each<vertex::Velocity, vertex::Animation>([&](vertex::Entity entity,
                                                           vertex::Velocity& velocity,
                                                           vertex::Animation& animation) {
        if (vertex::isKnockedBack(registry, entity)) {
            return;
        }
        const bool moving = glm::length(velocity.value) > 0.0f;
        animation.playing = moving;
        if (moving) {
            animation.column = facingColumn(velocity.value);
        }
    });
}
