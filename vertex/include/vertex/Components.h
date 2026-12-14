#pragma once

#include <cstdint>

#include <glm/glm.hpp>

namespace vertex {

class Texture;

struct Transform {
    glm::vec2 position{0.0f};
};

struct Velocity {
    glm::vec2 value{0.0f};
};

struct Sprite {
    Texture* texture{nullptr};
    glm::vec4 uvRect{0.0f, 0.0f, 1.0f, 1.0f};
    glm::vec2 size{0.0f};
    glm::vec4 tint{1.0f};
};

struct Animation {
    glm::ivec2 frameSize{16};
    int column{0};
    int firstRow{0};
    int frameCount{1};
    float secondsPerFrame{0.15f};
    float timer{0.0f};
    bool playing{true};
};

struct Collider {
    glm::vec2 offset{0.0f};
    glm::vec2 size{0.0f};
    std::uint32_t layer{1};
    std::uint32_t mask{0xFFFFFFFFu};
    bool trigger{false};
};

struct Knockback {
    glm::vec2 originalVelocity{0.0f};
    float timer{0.0f};
    bool active{false};
};

}
