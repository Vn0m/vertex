#pragma once

#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace vertex {

struct Camera {
    glm::vec2 position{0.0f};
    glm::vec2 viewportSize{1280.0f, 720.0f};
    float zoom{1.0f};

    glm::vec2 halfExtent() const {
        return viewportSize / zoom * 0.5f;
    }

    glm::mat4 viewProjection() const {
        const glm::vec2 half = halfExtent();
        return glm::ortho(position.x - half.x, position.x + half.x, position.y + half.y,
                          position.y - half.y, -1.0f, 1.0f);
    }

    void follow(glm::vec2 target, float sharpness, float deltaTime) {
        const float t = 1.0f - std::exp(-sharpness * deltaTime);
        position += (target - position) * t;
    }

    void clampTo(glm::vec2 worldSize) {
        const glm::vec2 half = halfExtent();
        for (int axis = 0; axis < 2; ++axis) {
            if (worldSize[axis] <= half[axis] * 2.0f) {
                position[axis] = worldSize[axis] / 2.0f;
            } else {
                position[axis] =
                    glm::clamp(position[axis], half[axis], worldSize[axis] - half[axis]);
            }
        }
    }
};

}
