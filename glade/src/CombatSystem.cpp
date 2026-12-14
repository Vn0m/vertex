#include "CombatSystem.h"

#include <algorithm>
#include <array>
#include <vector>

#include <vertex/Components.h>
#include <vertex/Physics.h>
#include <vertex/Registry.h>
#include <vertex/Tilemap.h>

#include "GameComponents.h"

namespace {

constexpr float kInvulnerableDuration = 0.25f;

struct OwnerAim {
    glm::vec2 center;
    glm::vec2 direction;
};

std::optional<OwnerAim> ownerAim(const vertex::Registry& registry, vertex::Entity owner) {
    const vertex::Transform* transform = registry.get<vertex::Transform>(owner);
    const vertex::Sprite* sprite = registry.get<vertex::Sprite>(owner);
    const Facing* facing = registry.get<Facing>(owner);
    if (transform == nullptr || sprite == nullptr || facing == nullptr) {
        return std::nullopt;
    }
    return OwnerAim{transform->position + sprite->size * 0.5f, facing->direction};
}

void tickTimer(float& timer, float deltaTime) {
    if (timer > 0.0f) {
        timer = std::max(0.0f, timer - deltaTime);
    }
}

void tickTimers(vertex::Registry& registry, float deltaTime) {
    registry.each<MeleeAttack>([&](vertex::Entity, MeleeAttack& attack) {
        tickTimer(attack.cooldownTimer, deltaTime);
    });
    registry.each<ProjectileAttack>([&](vertex::Entity, ProjectileAttack& attack) {
        tickTimer(attack.cooldownTimer, deltaTime);
    });
    registry.each<Hurtbox>([&](vertex::Entity, Hurtbox& hurtbox) {
        tickTimer(hurtbox.invulnerableTimer, deltaTime);
    });
}

void moveProjectiles(vertex::Registry& registry, const vertex::Tilemap& map,
                     float deltaTime, std::vector<vertex::Aabb>& wallHits) {
    std::vector<vertex::Entity> hitWall;
    registry.each<Projectile, vertex::Transform, vertex::Velocity>(
        [&](vertex::Entity entity, Projectile&, vertex::Transform& transform,
            vertex::Velocity& velocity) {
            transform.position += velocity.value * deltaTime;
            if (const Hitbox* hitbox = registry.get<Hitbox>(entity)) {
                const vertex::Aabb box{transform.position + hitbox->offset, hitbox->size};
                if (map.overlapsSolid(box.position, box.size)) {
                    wallHits.push_back(box);
                    hitWall.push_back(entity);
                }
            }
        });
    for (const vertex::Entity entity : hitWall) {
        registry.destroy(entity);
    }
}

std::vector<HitEvent> resolveHits(vertex::Registry& registry,
                                  std::vector<vertex::Entity>& toDestroy) {
    std::vector<HitEvent> events;

    registry.each<Hitbox, vertex::Transform>([&](vertex::Entity hitEntity, Hitbox& hitbox,
                                                 vertex::Transform& hitTransform) {
        const vertex::Aabb hitArea{hitTransform.position + hitbox.offset, hitbox.size};
        bool consumed = false;

        registry.each<Hurtbox, vertex::Transform>([&](vertex::Entity target,
                                                      Hurtbox& hurtbox,
                                                      vertex::Transform& hurtTransform) {
            if (consumed || hurtbox.team == hitbox.team ||
                hurtbox.invulnerableTimer > 0.0f) {
                return;
            }
            const vertex::Aabb hurtArea{hurtTransform.position + hurtbox.offset,
                                        hurtbox.size};
            if (!vertex::intersects(hitArea, hurtArea)) {
                return;
            }

            hurtbox.invulnerableTimer = kInvulnerableDuration;
            events.push_back({target, hurtArea.position + hurtArea.size * 0.5f});

            if (Health* health = registry.get<Health>(target)) {
                health->current = std::max(0, health->current - hitbox.damage);
                if (health->current == 0 && registry.get<Player>(target) == nullptr) {
                    toDestroy.push_back(target);
                }
            }
            vertex::Velocity* velocity = registry.get<vertex::Velocity>(target);
            vertex::Knockback* knockback = registry.get<vertex::Knockback>(target);
            if (velocity != nullptr && knockback != nullptr) {
                vertex::startKnockback(*knockback, velocity->value,
                                       vertex::pushDirection(hurtArea, hitArea));
            }
            if (hitbox.destroyOnHit) {
                toDestroy.push_back(hitEntity);
                consumed = true;
            }
        });
    });

    return events;
}

void expireHitboxes(vertex::Registry& registry, float deltaTime,
                    std::vector<vertex::Entity>& toDestroy) {
    registry.each<Hitbox>([&](vertex::Entity entity, Hitbox& hitbox) {
        hitbox.remaining -= deltaTime;
        if (hitbox.remaining <= 0.0f) {
            toDestroy.push_back(entity);
        }
    });
}

void spawnProjectile(vertex::Registry& registry, const ProjectileAttack& attack,
                     glm::vec2 center, glm::vec2 direction) {
    const glm::vec2 origin =
        center + direction * attack.spawnOffset - attack.spriteSize * 0.5f;
    const vertex::Entity entity = registry.create();
    registry.add(entity, vertex::Transform{origin});
    registry.add(entity, vertex::Velocity{direction * attack.speed});
    registry.add(entity, vertex::Sprite{attack.texture, attack.uvRect, attack.spriteSize,
                                        attack.tint});
    registry.add(entity, Hitbox{attack.hitboxOffset, attack.hitboxSize, attack.damage,
                                attack.team, attack.duration, attack.destroyOnHit});
    registry.add(entity, Projectile{});
}

}

std::optional<vertex::Aabb> meleeAttack(vertex::Registry& registry,
                                        vertex::Entity owner) {
    MeleeAttack* attack = registry.get<MeleeAttack>(owner);
    if (attack == nullptr || attack->cooldownTimer > 0.0f) {
        return std::nullopt;
    }
    const std::optional<OwnerAim> aim = ownerAim(registry, owner);
    if (!aim) {
        return std::nullopt;
    }

    const glm::vec2 offset = aim->direction * attack->reach - attack->size * 0.5f;
    const vertex::Entity hitbox = registry.create();
    registry.add(hitbox, vertex::Transform{aim->center});
    registry.add(hitbox, Hitbox{offset, attack->size, attack->damage, attack->team,
                                attack->duration});
    attack->cooldownTimer = attack->cooldown;
    return vertex::Aabb{aim->center + offset, attack->size};
}

bool projectileAttack(vertex::Registry& registry, vertex::Entity owner) {
    ProjectileAttack* attack = registry.get<ProjectileAttack>(owner);
    if (attack == nullptr || attack->cooldownTimer > 0.0f) {
        return false;
    }
    const std::optional<OwnerAim> aim = ownerAim(registry, owner);
    if (!aim) {
        return false;
    }

    spawnProjectile(registry, *attack, aim->center, aim->direction);
    attack->cooldownTimer = attack->cooldown;
    return true;
}

bool radialProjectileAttack(vertex::Registry& registry, vertex::Entity owner) {
    ProjectileAttack* attack = registry.get<ProjectileAttack>(owner);
    if (attack == nullptr || attack->cooldownTimer > 0.0f) {
        return false;
    }
    const std::optional<OwnerAim> aim = ownerAim(registry, owner);
    if (!aim) {
        return false;
    }

    constexpr float kDiag = 0.70710678f;
    constexpr std::array<glm::vec2, 8> kDirections = {{{1.0f, 0.0f},
                                                       {-1.0f, 0.0f},
                                                       {0.0f, 1.0f},
                                                       {0.0f, -1.0f},
                                                       {kDiag, kDiag},
                                                       {kDiag, -kDiag},
                                                       {-kDiag, kDiag},
                                                       {-kDiag, -kDiag}}};

    for (const glm::vec2& direction : kDirections) {
        spawnProjectile(registry, *attack, aim->center, direction);
    }
    attack->cooldownTimer = attack->cooldown;
    return true;
}

CombatEvents updateCombat(vertex::Registry& registry, const vertex::Tilemap& map,
                          float deltaTime) {
    CombatEvents events;
    tickTimers(registry, deltaTime);
    moveProjectiles(registry, map, deltaTime, events.wallHits);

    std::vector<vertex::Entity> toDestroy;
    events.entityHits = resolveHits(registry, toDestroy);
    expireHitboxes(registry, deltaTime, toDestroy);

    for (const vertex::Entity entity : toDestroy) {
        registry.destroy(entity);
    }
    return events;
}
