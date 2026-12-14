#include <vertex/BruteForceCollision.h>
#include <vertex/Components.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/Registry.h>

#include "Check.h"
#include <cstdio>
#include <random>
#include <vector>

namespace vertex {
namespace {

Entity makeBody(Registry& registry, const glm::vec2& position,
                const glm::vec2& size = {10.0f, 10.0f}) {
    const Entity entity = registry.create();
    registry.add(entity, Transform{position});
    registry.add(entity, Collider{{0.0f, 0.0f}, size});
    registry.add(entity, Velocity{});
    registry.add(entity, Knockback{});
    return entity;
}

struct World {
    Registry registry;
    std::vector<Entity> bodies;
};

void createBodies(World& world, const Dimensions& bounds) {
    const glm::vec2 size{20.0f, 20.0f};
    std::mt19937 rng{1};
    std::uniform_real_distribution<float> random{0.0f, 1.0f};
    for (int i = 0; i < 100; ++i) {
        const glm::vec2 position{random(rng) * (bounds.width - size.x),
                                 random(rng) * (bounds.height - size.y)};
        world.bodies.push_back(makeBody(world.registry, position, size));
        setVelocity(world.registry, world.bodies.back(),
                    {random(rng) * 320.0f - 160.0f, random(rng) * 320.0f - 160.0f});
    }
}

void bruteForceMatchesEveryPair() {
    const Dimensions bounds{200, 150};
    World expected;
    World actual;
    createBodies(expected, bounds);
    createBodies(actual, bounds);

    BruteForceCollision brute;
    std::vector<Contact> contacts;
    int knockbacks = 0;
    for (int step = 0; step < 200; ++step) {
        for (std::size_t i = 0; i < expected.bodies.size(); ++i) {
            for (std::size_t j = i + 1; j < expected.bodies.size(); ++j) {
                resolveCollision(expected.registry, expected.bodies[i],
                                 expected.bodies[j]);
            }
        }
        brute.findContacts(actual.registry, actual.bodies, contacts);
        for (const Contact& contact : contacts) {
            resolveCollision(actual.registry, contact.a, contact.b);
        }
        updatePhysics(expected.registry, 0.016f, bounds);
        updatePhysics(actual.registry, 0.016f, bounds);

        for (std::size_t i = 0; i < expected.bodies.size(); ++i) {
            const bool knocked = isKnockedBack(expected.registry, expected.bodies[i]);
            CHECK(colliderBox(expected.registry, expected.bodies[i])->position ==
                  colliderBox(actual.registry, actual.bodies[i])->position);
            CHECK(knocked == isKnockedBack(actual.registry, actual.bodies[i]));
            knockbacks += knocked ? 1 : 0;
        }
    }
    CHECK(knockbacks > 0);
}

void knockbackIsOptional() {
    Registry registry;
    const Entity pushed = makeBody(registry, {0.0f, 0.0f});
    const Entity solid = makeBody(registry, {5.0f, 0.0f});
    registry.remove<Knockback>(solid);

    CHECK(resolveCollision(registry, pushed, solid));
    CHECK(isKnockedBack(registry, pushed));
    CHECK(registry.get<Velocity>(solid)->value == glm::vec2(0.0f));
}

void colliderOffsetIsRespected() {
    Registry registry;
    const Entity entity = makeBody(registry, {0.0f, 0.0f});
    registry.get<Collider>(entity)->offset = {5.0f, 0.0f};
    setVelocity(registry, entity, {-100.0f, 0.0f});

    updatePhysics(registry, 0.1f, Dimensions{100, 100});

    CHECK(registry.get<Transform>(entity)->position.x == -5.0f);
    CHECK(registry.get<Velocity>(entity)->value.x == 100.0f);
}

void identicalCentersPushApart() {
    Registry registry;
    const Entity a = makeBody(registry, {10.0f, 10.0f});
    const Entity b = makeBody(registry, {10.0f, 10.0f});

    CHECK(resolveCollision(registry, a, b));
    CHECK(registry.get<Velocity>(a)->value == -registry.get<Velocity>(b)->value);
}

void knockbackLocksAndRestoresVelocity() {
    Registry registry;
    const Entity a = makeBody(registry, {100.0f, 100.0f});
    const Entity b = makeBody(registry, {105.0f, 100.0f});
    setVelocity(registry, a, {10.0f, 0.0f});

    CHECK(resolveCollision(registry, a, b));
    setVelocity(registry, a, {0.0f, 50.0f});
    CHECK(registry.get<Velocity>(a)->value == glm::vec2(-150.0f, 0.0f));

    updatePhysics(registry, 0.3f, Dimensions{1000, 1000});
    CHECK(!isKnockedBack(registry, a));
    CHECK(registry.get<Velocity>(a)->value == glm::vec2(10.0f, 0.0f));
}

void missingComponentsAreIgnored() {
    Registry registry;
    const Entity body = makeBody(registry, {0.0f, 0.0f});
    const Entity bare = registry.create();
    registry.add(bare, Transform{{0.0f, 0.0f}});

    CHECK(!colliderBox(registry, bare));
    CHECK(!resolveCollision(registry, body, bare));
    setVelocity(registry, bare, {1.0f, 1.0f});
    CHECK(!registry.has<Velocity>(bare));
}

}
}

int main() {
    vertex::bruteForceMatchesEveryPair();
    vertex::knockbackIsOptional();
    vertex::colliderOffsetIsRespected();
    vertex::identicalCentersPushApart();
    vertex::knockbackLocksAndRestoresVelocity();
    vertex::missingComponentsAreIgnored();

    std::printf("PhysicsSystem: all tests passed\n");
    return 0;
}
