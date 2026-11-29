#include "vertex/Physics.h"

#include <cmath>

#include <glm/glm.hpp>

#include "vertex/Tilemap.h"

namespace vertex {

namespace {

constexpr float kKnockbackSpeed = 150.0f;
constexpr float kKnockbackDuration = 0.25f;

}

bool intersects(const Aabb& a, const Aabb& b) {
    const bool collisionX =
        a.position.x + a.size.x > b.position.x && b.position.x + b.size.x > a.position.x;
    const bool collisionY =
        a.position.y + a.size.y > b.position.y && b.position.y + b.size.y > a.position.y;
    return collisionX && collisionY;
}

glm::vec2 pushDirection(const Aabb& from, const Aabb& other) {
    const glm::vec2 centerFrom = from.position + (from.size * 0.5f);
    const glm::vec2 centerOther = other.position + (other.size * 0.5f);
    const glm::vec2 delta = centerFrom - centerOther;
    if (delta == glm::vec2{0.0f, 0.0f}) {
        return {1.0f, 0.0f};
    }
    return glm::normalize(delta);
}

void startKnockback(Knockback& knockback, glm::vec2& velocity,
                    const glm::vec2& direction) {
    if (knockback.active) {
        return;
    }
    knockback.originalVelocity = velocity;
    velocity = direction * kKnockbackSpeed;
    knockback.timer = kKnockbackDuration;
    knockback.active = true;
}

void tickKnockback(Knockback& knockback, glm::vec2& velocity, float deltaTime) {
    if (!knockback.active) {
        return;
    }
    knockback.timer -= deltaTime;
    if (knockback.timer <= 0.0f) {
        knockback.active = false;
        velocity = knockback.originalVelocity;
    }
}

void moveAndBounce(Aabb& box, glm::vec2& velocity, float deltaTime,
                   const Dimensions& bounds) {
    box.position += velocity * deltaTime;

    const float width = static_cast<float>(bounds.width);
    const float height = static_cast<float>(bounds.height);

    if (box.position.x <= 0.0f) {
        box.position.x = 0.0f;
        velocity.x *= -1.0f;
    } else if (box.position.x + box.size.x >= width) {
        box.position.x = width - box.size.x;
        velocity.x *= -1.0f;
    }

    if (box.position.y <= 0.0f) {
        box.position.y = 0.0f;
        velocity.y *= -1.0f;
    } else if (box.position.y + box.size.y >= height) {
        box.position.y = height - box.size.y;
        velocity.y *= -1.0f;
    }
}

void moveAndSlide(Aabb& box, glm::vec2& velocity, float deltaTime, const Tilemap& map) {
    const float tileSize = static_cast<float>(map.getTileSize());

    for (int axis = 0; axis < 2; ++axis) {
        box.position[axis] += velocity[axis] * deltaTime;
        if (!map.overlapsSolid(box.position, box.size)) {
            continue;
        }

        if (velocity[axis] > 0.0f) {
            const float wall =
                std::floor((box.position[axis] + box.size[axis]) / tileSize);
            box.position[axis] = wall * tileSize - box.size[axis];
        } else if (velocity[axis] < 0.0f) {
            const float wall = std::floor(box.position[axis] / tileSize);
            box.position[axis] = (wall + 1.0f) * tileSize;
        }

        velocity[axis] = 0.0f;
    }
}

BodyPhysics::BodyPhysics(const glm::vec2& position, const glm::vec2& size)
    : mBox{position, size} {}

void BodyPhysics::update(float deltaTime, const Tilemap& map) {
    tickKnockback(mKnockback, mVelocity, deltaTime);
    moveAndSlide(mBox, mVelocity, deltaTime, map);
}

void BodyPhysics::update(float deltaTime, const Dimensions& windowSize) {
    tickKnockback(mKnockback, mVelocity, deltaTime);
    moveAndBounce(mBox, mVelocity, deltaTime, windowSize);
}

void BodyPhysics::setVelocity(const glm::vec2& velocity) {
    if (!mKnockback.active) {
        mVelocity = velocity;
    }
}

bool BodyPhysics::checkCollision(const BodyPhysics& other) const {
    return intersects(mBox, other.mBox);
}

bool BodyPhysics::resolveCollision(BodyPhysics& other) {
    if (!checkCollision(other)) {
        return false;
    }
    const glm::vec2 direction = pushDirection(mBox, other.mBox);
    startKnockback(mKnockback, mVelocity, direction);
    startKnockback(other.mKnockback, other.mVelocity, -direction);
    return true;
}

glm::vec2 BodyPhysics::getPosition() const {
    return mBox.position;
}

glm::vec2 BodyPhysics::getSize() const {
    return mBox.size;
}

}
