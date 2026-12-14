#include "vertex/PhysicsSystem.h"

#include "vertex/Components.h"
#include "vertex/Physics.h"
#include "vertex/Registry.h"
#include "vertex/Tilemap.h"

#include <glm/common.hpp>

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

void separate(Registry& registry, Entity a, Entity b, const Tilemap& map) {
    Transform* transformA = registry.get<Transform>(a);
    Transform* transformB = registry.get<Transform>(b);
    const std::optional<Aabb> boxA = colliderBox(registry, a);
    const std::optional<Aabb> boxB = colliderBox(registry, b);
    if (transformA == nullptr || transformB == nullptr || !boxA || !boxB) {
        return;
    }

    const glm::vec2 centerDelta =
        (boxB->position + boxB->size * 0.5f) - (boxA->position + boxA->size * 0.5f);
    const glm::vec2 overlap = (boxA->size + boxB->size) * 0.5f - glm::abs(centerDelta);
    if (overlap.x <= 0.0f || overlap.y <= 0.0f) {
        return;
    }

    glm::vec2 push{0.0f};
    if (overlap.x < overlap.y) {
        push.x = centerDelta.x < 0.0f ? -overlap.x : overlap.x;
    } else {
        push.y = centerDelta.y < 0.0f ? -overlap.y : overlap.y;
    }

    const bool aBlocked = map.overlapsSolid(boxA->position - push * 0.5f, boxA->size);
    const bool bBlocked = map.overlapsSolid(boxB->position + push * 0.5f, boxB->size);
    if (aBlocked && bBlocked) {
        return;
    }
    if (aBlocked) {
        transformB->position += push;
    } else if (bBlocked) {
        transformA->position -= push;
    } else {
        transformA->position -= push * 0.5f;
        transformB->position += push * 0.5f;
    }
}

void separateSolids(Registry& registry, const std::vector<Contact>& contacts,
                    const Tilemap& map) {
    for (const Contact& contact : contacts) {
        const Collider* a = registry.get<Collider>(contact.a);
        const Collider* b = registry.get<Collider>(contact.b);
        if (a != nullptr && b != nullptr && !a->trigger && !b->trigger) {
            separate(registry, contact.a, contact.b, map);
        }
    }
}

bool isKnockedBack(const Registry& registry, Entity entity) {
    const Knockback* knockback = registry.get<Knockback>(entity);
    return knockback != nullptr && knockback->active;
}

}
