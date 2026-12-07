#include "vertex/CombatSystem.h"

#include <vector>

#include "vertex/Components.h"
#include "vertex/Physics.h"
#include "vertex/PhysicsSystem.h"
#include "vertex/Registry.h"

namespace vertex {

int resolveHits(Registry& registry, std::vector<HitEvent>* events) {
    int hits = 0;
    std::vector<Entity> defeated;

    registry.each<Hitbox, Transform>([&](Entity, Hitbox& hitbox,
                                         Transform& hitTransform) {
        const Aabb hitArea{hitTransform.position + hitbox.offset, hitbox.size};

        registry.each<Hurtbox, Transform>([&](Entity target, Hurtbox& hurtbox,
                                              Transform& hurtTransform) {
            if (hurtbox.team == hitbox.team || isKnockedBack(registry, target)) {
                return;
            }
            const Aabb hurtArea{hurtTransform.position + hurtbox.offset, hurtbox.size};
            if (!intersects(hitArea, hurtArea)) {
                return;
            }

            ++hits;
            if (events != nullptr) {
                events->push_back({target, hurtArea.position + hurtArea.size * 0.5f});
            }
            if (Health* health = registry.get<Health>(target)) {
                health->current -= hitbox.damage;
                if (health->current <= 0) {
                    defeated.push_back(target);
                }
            }
            Velocity* velocity = registry.get<Velocity>(target);
            Knockback* knockback = registry.get<Knockback>(target);
            if (velocity != nullptr && knockback != nullptr) {
                startKnockback(*knockback, velocity->value,
                               pushDirection(hurtArea, hitArea));
            }
        });
    });

    for (const Entity entity : defeated) {
        registry.destroy(entity);
    }
    return hits;
}

void updateLifetimes(Registry& registry, float deltaTime) {
    std::vector<Entity> expired;

    registry.each<Lifetime>([&](Entity entity, Lifetime& lifetime) {
        lifetime.remaining -= deltaTime;
        if (lifetime.remaining <= 0.0f) {
            expired.push_back(entity);
        }
    });

    for (const Entity entity : expired) {
        registry.destroy(entity);
    }
}

}
