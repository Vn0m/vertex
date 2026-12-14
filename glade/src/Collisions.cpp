#include "Collisions.h"

#include <vertex/Components.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/Registry.h>

#include "Layers.h"

namespace {

bool isOn(const vertex::Registry& registry, vertex::Entity entity, std::uint32_t bits) {
    const vertex::Collider* collider = registry.get<vertex::Collider>(entity);
    return collider != nullptr && (collider->layer & bits) != 0;
}

bool isPair(const vertex::Registry& registry, const vertex::Contact& contact,
            std::uint32_t first, std::uint32_t second) {
    return (isOn(registry, contact.a, first) && isOn(registry, contact.b, second)) ||
           (isOn(registry, contact.a, second) && isOn(registry, contact.b, first));
}

}

void Collisions::toggleBroadPhase() {
    if (usingGrid()) {
        mBroadPhase = &mBruteForce;
    } else {
        mBroadPhase = &mGrid;
    }
}

bool Collisions::update(vertex::Registry& registry, const vertex::Tilemap& map) {
    mBodies.clear();
    registry.each<vertex::Collider>(
        [&](vertex::Entity entity, vertex::Collider&) { mBodies.push_back(entity); });

    mBroadPhase->findContacts(registry, mBodies, mContacts);

    bool playerHit = false;
    for (const vertex::Contact& contact : mContacts) {
        if (isPair(registry, contact, layer::Player, layer::Enemy) &&
            vertex::resolveCollision(registry, contact.a, contact.b)) {
            playerHit = true;
        }
    }

    vertex::separateSolids(registry, mContacts, map);
    return playerHit;
}
