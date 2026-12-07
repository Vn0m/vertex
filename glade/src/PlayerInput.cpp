#include "PlayerInput.h"

#include <vertex/Components.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/Registry.h>
#include <vertex/Window.h>

#include <glm/geometric.hpp>
#include <optional>

#include "GameComponents.h"

namespace {

constexpr glm::vec2 kAttackSize{14.0f, 14.0f};
constexpr float kAttackReach = 12.0f;
constexpr float kAttackDuration = 0.15f;
constexpr int kAttackDamage = 1;

struct Swing {
    glm::vec2 origin;
    glm::vec2 direction;
};

bool swingInProgress(vertex::Registry& registry) {
    bool swinging = false;
    registry.each<vertex::Hitbox>([&](vertex::Entity, vertex::Hitbox& hitbox) {
        swinging = swinging || hitbox.team == kTeamPlayer;
    });
    return swinging;
}

}

void playerInput(vertex::Registry& registry, vertex::Window& window, float speed) {
    glm::vec2 dir{0.0f};
    if (window.isKeyDown(vertex::Key::A)) dir.x -= 1.0f;
    if (window.isKeyDown(vertex::Key::D)) dir.x += 1.0f;
    if (window.isKeyDown(vertex::Key::W)) dir.y -= 1.0f;
    if (window.isKeyDown(vertex::Key::S)) dir.y += 1.0f;

    if (glm::length(dir) > 0.0f) {
        dir = glm::normalize(dir);
    }

    registry.each<Player, vertex::Velocity>(
        [&](vertex::Entity entity, Player&, vertex::Velocity& velocity) {
            Facing* facing = registry.get<Facing>(entity);
            if (facing != nullptr && glm::length(dir) > 0.0f) {
                facing->direction = dir;
            }
            if (vertex::isKnockedBack(registry, entity)) {
                return;
            }
            velocity.value = dir * speed;
        });
}

void playerAttack(vertex::Registry& registry, vertex::Window& window) {
    if (!window.isKeyDown(vertex::Key::Space) || swingInProgress(registry)) {
        return;
    }

    std::optional<Swing> swing;
    registry.each<Player, Facing>([&](vertex::Entity entity, Player&, Facing& facing) {
        const vertex::Transform* transform = registry.get<vertex::Transform>(entity);
        const vertex::Sprite* sprite = registry.get<vertex::Sprite>(entity);
        if (transform == nullptr || sprite == nullptr) {
            return;
        }
        swing = Swing{transform->position + sprite->size * 0.5f, facing.direction};
    });
    if (!swing) {
        return;
    }

    const vertex::Entity hitbox = registry.create();
    registry.add(hitbox, vertex::Transform{swing->origin});
    registry.add(hitbox,
                 vertex::Hitbox{swing->direction * kAttackReach - kAttackSize * 0.5f,
                                kAttackSize, kAttackDamage, kTeamPlayer});
    registry.add(hitbox, vertex::Lifetime{kAttackDuration});
}
