#include "vertex/PhysicsSystem.h"

#include "vertex/Components.h"
#include "vertex/Physics.h"
#include "vertex/Registry.h"

namespace vertex {

namespace {

template <typename Move>
void moveBodies(Registry& registry, float deltaTime, Move move) {
    registry.each<Transform, Velocity, Collider>(
        [&](Entity entity, Transform& transform, Velocity& velocity, Collider& collider) {
            if (Knockback* knockback = registry.get<Knockback>(entity)) {
                tickKnockback(*knockback, velocity.value, deltaTime);
            }
            Aabb box{transform.position + collider.offset, collider.size};
            move(box, velocity.value);
            transform.position = box.position - collider.offset;
        });
}

void knockBack(Registry& registry, Entity entity, const glm::vec2& direction) {
    Velocity* velocity = registry.get<Velocity>(entity);
    Knockback* knockback = registry.get<Knockback>(entity);
    if (velocity != nullptr && knockback != nullptr) {
        startKnockback(*knockback, velocity->value, direction);
    }
}

}

void updatePhysics(Registry& registry, float deltaTime, const Dimensions& bounds) {
    moveBodies(registry, deltaTime, [&](Aabb& box, glm::vec2& velocity) {
        moveAndBounce(box, velocity, deltaTime, bounds);
    });
}

void updatePhysics(Registry& registry, float deltaTime, const Tilemap& map) {
    moveBodies(registry, deltaTime, [&](Aabb& box, glm::vec2& velocity) {
        moveAndSlide(box, velocity, deltaTime, map);
    });
}

void setVelocity(Registry& registry, Entity entity, const glm::vec2& velocity) {
    if (isKnockedBack(registry, entity)) {
        return;
    }
    if (Velocity* component = registry.get<Velocity>(entity)) {
        component->value = velocity;
    }
}

std::optional<Aabb> colliderBox(const Registry& registry, Entity entity) {
    const Transform* transform = registry.get<Transform>(entity);
    const Collider* collider = registry.get<Collider>(entity);
    if (transform == nullptr || collider == nullptr) {
        return std::nullopt;
    }
    return Aabb{transform->position + collider->offset, collider->size};
}

bool checkCollision(const Registry& registry, Entity a, Entity b) {
    const std::optional<Aabb> boxA = colliderBox(registry, a);
    const std::optional<Aabb> boxB = colliderBox(registry, b);
    return boxA && boxB && intersects(*boxA, *boxB);
}

bool resolveCollision(Registry& registry, Entity a, Entity b) {
    const std::optional<Aabb> boxA = colliderBox(registry, a);
    const std::optional<Aabb> boxB = colliderBox(registry, b);
    if (!boxA || !boxB || !intersects(*boxA, *boxB)) {
        return false;
    }
    const glm::vec2 direction = pushDirection(*boxA, *boxB);
    knockBack(registry, a, direction);
    knockBack(registry, b, -direction);
    return true;
}

bool isKnockedBack(const Registry& registry, Entity entity) {
    const Knockback* knockback = registry.get<Knockback>(entity);
    return knockback != nullptr && knockback->active;
}

}
