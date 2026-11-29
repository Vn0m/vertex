#pragma once

#include <glm/vec2.hpp>

#include "vertex/Components.h"
#include "vertex/types.h"

namespace vertex {

class Tilemap;

bool intersects(const Aabb& a, const Aabb& b);
glm::vec2 pushDirection(const Aabb& from, const Aabb& other);
void startKnockback(Knockback& knockback, glm::vec2& velocity,
                    const glm::vec2& direction);
void tickKnockback(Knockback& knockback, glm::vec2& velocity, float deltaTime);
void moveAndBounce(Aabb& box, glm::vec2& velocity, float deltaTime,
                   const Dimensions& bounds);
void moveAndSlide(Aabb& box, glm::vec2& velocity, float deltaTime, const Tilemap& map);

class BodyPhysics {
public:
    BodyPhysics(const glm::vec2& position, const glm::vec2& size);
    ~BodyPhysics() = default;

    BodyPhysics(const BodyPhysics&) = delete;
    BodyPhysics& operator=(const BodyPhysics&) = delete;

    void update(float deltaTime, const Tilemap& map);
    void update(float deltaTime, const Dimensions& windowSize);
    void setVelocity(const glm::vec2& velocity);

    bool checkCollision(const BodyPhysics& other) const;
    bool resolveCollision(BodyPhysics& other);

    glm::vec2 getPosition() const;
    glm::vec2 getSize() const;

    bool isKnockedBack() const {
        return mKnockback.active;
    }

private:
    Aabb mBox;
    glm::vec2 mVelocity{0.0f, 0.0f};
    Knockback mKnockback;
};

}
