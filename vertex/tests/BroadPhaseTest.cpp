#include <vertex/BruteForceCollision.h>
#include <vertex/CollisionMethod.h>
#include <vertex/GridCollision.h>
#include <vertex/QuadTreeCollision.h>
#include <vertex/Components.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/Registry.h>

#include "Check.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <random>
#include <vector>

namespace {

struct World {
    vertex::Registry registry;
    std::vector<vertex::Entity> bodies;
};

constexpr float kStepDelta = 0.016f;
constexpr int kSteps = 200;
constexpr float kTwoPi = 6.28318530717958647692f;
constexpr glm::vec2 kBodySize{20.0f, 20.0f};

struct Scenario {
    int bodyCount;
    vertex::Dimensions world;
};

void createBodies(World& world, const Scenario& scenario) {
    std::mt19937 rng{1};
    std::uniform_real_distribution<float> randomX{0.0f,
                                                  scenario.world.width - kBodySize.x};
    std::uniform_real_distribution<float> randomY{0.0f,
                                                  scenario.world.height - kBodySize.y};
    std::uniform_real_distribution<float> randomSpeed{40.0f, 160.0f};
    std::uniform_real_distribution<float> randomAngle{0.0f, kTwoPi};

    for (int i = 0; i < scenario.bodyCount; ++i) {
        const vertex::Entity entity = world.registry.create();
        world.registry.add(entity, vertex::Transform{{randomX(rng), randomY(rng)}});
        world.registry.add(entity, vertex::Collider{{0.0f, 0.0f}, kBodySize});
        const float angle = randomAngle(rng);
        const float speed = randomSpeed(rng);
        world.registry.add(
            entity, vertex::Velocity{{speed * std::cos(angle), speed * std::sin(angle)}});
        world.registry.add(entity, vertex::Knockback{});
        world.bodies.push_back(entity);
    }
}

std::vector<std::unique_ptr<vertex::CollisionMethod>> methodsUnderTest() {
    std::vector<std::unique_ptr<vertex::CollisionMethod>> methods;
    methods.push_back(std::make_unique<vertex::BruteForceCollision>());
    methods.push_back(std::make_unique<vertex::GridCollision>());
    methods.push_back(std::make_unique<vertex::QuadTreeCollision>());
    return methods;
}

void knockBackContacts(vertex::CollisionMethod& method, World& world,
                       std::vector<vertex::Contact>& contacts) {
    method.findContacts(world.registry, world.bodies, contacts);
    for (const vertex::Contact& contact : contacts) {
        vertex::resolveCollision(world.registry, contact.a, contact.b);
    }
}

void checkMatchesBruteForce(vertex::CollisionMethod& method, const Scenario& scenario) {
    World expected;
    World actual;
    createBodies(expected, scenario);
    createBodies(actual, scenario);
    vertex::BruteForceCollision brute;
    std::vector<vertex::Contact> contacts;
    int knockbacks = 0;

    for (int step = 0; step < kSteps; ++step) {
        knockBackContacts(brute, expected, contacts);
        knockBackContacts(method, actual, contacts);
        vertex::updatePhysics(expected.registry, kStepDelta, scenario.world);
        vertex::updatePhysics(actual.registry, kStepDelta, scenario.world);

        for (std::size_t i = 0; i < expected.bodies.size(); ++i) {
            const vertex::Entity wantBody = expected.bodies[i];
            const vertex::Entity gotBody = actual.bodies[i];
            const glm::vec2 want =
                vertex::colliderBox(expected.registry, wantBody)->position;
            const glm::vec2 got = vertex::colliderBox(actual.registry, gotBody)->position;
            const bool wantKnocked = vertex::isKnockedBack(expected.registry, wantBody);
            const bool matches =
                want == got &&
                wantKnocked == vertex::isKnockedBack(actual.registry, gotBody);
            if (!matches) {
                std::fprintf(stderr,
                             "%s, %d bodies: body %zu differs at step %d "
                             "(expected %.4f,%.4f got %.4f,%.4f)\n",
                             method.name(), scenario.bodyCount, i, step, want.x, want.y,
                             got.x, got.y);
            }
            CHECK(matches);
            if (wantKnocked) {
                ++knockbacks;
            }
        }
    }

    // Without this a scenario too sparse to collide would pass trivially.
    CHECK(knockbacks > 0);
}

void allMethodsMatchBruteForce() {
    const std::vector<Scenario> scenarios = {
        {10, {200, 200}},
        {200, {800, 600}},
        {300, {400, 300}},
        {1000, {2000, 1080}},
    };

    for (const Scenario& scenario : scenarios) {
        for (auto& method : methodsUnderTest()) {
            checkMatchesBruteForce(*method, scenario);
        }
    }
}

}

int main() {
    allMethodsMatchBruteForce();

    std::printf("BroadPhase: all tests passed\n");
    return 0;
}
