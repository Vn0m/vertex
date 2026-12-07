#include <vertex/CombatSystem.h>
#include <vertex/Components.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/Registry.h>

#include "Check.h"
#include <cstdio>

namespace vertex {
namespace {

constexpr int kPlayers = 1;
constexpr int kEnemies = 2;

Entity makeHitbox(Registry& registry, const glm::vec2& position, int team, int damage) {
    const Entity entity = registry.create();
    registry.add(entity, Transform{position});
    registry.add(entity, Hitbox{{0.0f, 0.0f}, {10.0f, 10.0f}, damage, team});
    return entity;
}

Entity makeTarget(Registry& registry, const glm::vec2& position, int team, int health) {
    const Entity entity = registry.create();
    registry.add(entity, Transform{position});
    registry.add(entity, Hurtbox{{0.0f, 0.0f}, {10.0f, 10.0f}, team});
    registry.add(entity, Health{health, health});
    registry.add(entity, Velocity{});
    registry.add(entity, Knockback{});
    return entity;
}

void overlapDamagesAndKnocksBack() {
    Registry registry;
    makeHitbox(registry, {0.0f, 0.0f}, kPlayers, 2);
    const Entity target = makeTarget(registry, {5.0f, 0.0f}, kEnemies, 5);

    CHECK(resolveHits(registry) == 1);
    CHECK(registry.get<Health>(target)->current == 3);
    CHECK(isKnockedBack(registry, target));
    CHECK(registry.get<Velocity>(target)->value.x > 0.0f);
}

void sameTeamIsIgnored() {
    Registry registry;
    makeHitbox(registry, {0.0f, 0.0f}, kPlayers, 2);
    const Entity ally = makeTarget(registry, {5.0f, 0.0f}, kPlayers, 5);

    CHECK(resolveHits(registry) == 0);
    CHECK(registry.get<Health>(ally)->current == 5);
    CHECK(!isKnockedBack(registry, ally));
}

void missDoesNothing() {
    Registry registry;
    makeHitbox(registry, {0.0f, 0.0f}, kPlayers, 2);
    const Entity target = makeTarget(registry, {50.0f, 0.0f}, kEnemies, 5);

    CHECK(resolveHits(registry) == 0);
    CHECK(registry.get<Health>(target)->current == 5);
}

void knockedBackTargetIsHitOnce() {
    Registry registry;
    makeHitbox(registry, {0.0f, 0.0f}, kPlayers, 2);
    const Entity target = makeTarget(registry, {5.0f, 0.0f}, kEnemies, 5);

    CHECK(resolveHits(registry) == 1);
    CHECK(resolveHits(registry) == 0);
    CHECK(registry.get<Health>(target)->current == 3);
}

void zeroHealthDestroysTarget() {
    Registry registry;
    makeHitbox(registry, {0.0f, 0.0f}, kPlayers, 5);
    const Entity target = makeTarget(registry, {5.0f, 0.0f}, kEnemies, 5);

    CHECK(resolveHits(registry) == 1);
    CHECK(!registry.valid(target));
}

void targetWithoutHealthOrKnockbackIsStillHit() {
    Registry registry;
    makeHitbox(registry, {0.0f, 0.0f}, kPlayers, 1);
    const Entity target = registry.create();
    registry.add(target, Transform{{5.0f, 0.0f}});
    registry.add(target, Hurtbox{{0.0f, 0.0f}, {10.0f, 10.0f}, kEnemies});

    CHECK(resolveHits(registry) == 1);
    CHECK(registry.valid(target));
}

void hitboxOffsetIsRespected() {
    Registry registry;
    const Entity hitbox = registry.create();
    registry.add(hitbox, Transform{{0.0f, 0.0f}});
    registry.add(hitbox, Hitbox{{40.0f, 0.0f}, {10.0f, 10.0f}, 1, kPlayers});
    const Entity target = makeTarget(registry, {45.0f, 0.0f}, kEnemies, 5);

    CHECK(resolveHits(registry) == 1);
    CHECK(registry.get<Health>(target)->current == 4);
}

void hitEventsReportTargetAndPosition() {
    Registry registry;
    makeHitbox(registry, {0.0f, 0.0f}, kPlayers, 5);
    const Entity target = makeTarget(registry, {5.0f, 0.0f}, kEnemies, 5);

    std::vector<HitEvent> hits;
    CHECK(resolveHits(registry, &hits) == 1);
    CHECK(hits.size() == 1);
    CHECK(hits[0].target == target);
    CHECK(hits[0].position == glm::vec2(10.0f, 5.0f));
    CHECK(!registry.valid(target));
}

void lifetimeExpires() {
    Registry registry;
    const Entity shortLived = registry.create();
    const Entity longLived = registry.create();
    registry.add(shortLived, Lifetime{0.1f});
    registry.add(longLived, Lifetime{1.0f});

    updateLifetimes(registry, 0.05f);
    CHECK(registry.valid(shortLived));

    updateLifetimes(registry, 0.06f);
    CHECK(!registry.valid(shortLived));
    CHECK(registry.valid(longLived));
}

}
}

int main() {
    vertex::overlapDamagesAndKnocksBack();
    vertex::sameTeamIsIgnored();
    vertex::missDoesNothing();
    vertex::knockedBackTargetIsHitOnce();
    vertex::zeroHealthDestroysTarget();
    vertex::targetWithoutHealthOrKnockbackIsStillHit();
    vertex::hitboxOffsetIsRespected();
    vertex::hitEventsReportTargetAndPosition();
    vertex::lifetimeExpires();

    std::printf("CombatSystem: all tests passed\n");
    return 0;
}
