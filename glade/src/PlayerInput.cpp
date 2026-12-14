#include "PlayerInput.h"

#include <vertex/Components.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/Registry.h>
#include <vertex/Window.h>

#include "GameComponents.h"

namespace {

constexpr float kWalkFrameTime = 0.15f;
constexpr float kRunFrameTime = 0.1f;

glm::vec2 fourWayDirection(glm::vec2 input, Player& player) {
    if (input.x != 0.0f && player.previousInput.x == 0.0f) {
        player.preferHorizontal = true;
    }
    if (input.y != 0.0f && player.previousInput.y == 0.0f) {
        player.preferHorizontal = false;
    }
    player.previousInput = input;

    if (input.x != 0.0f && input.y != 0.0f) {
        return player.preferHorizontal ? glm::vec2{input.x, 0.0f}
                                       : glm::vec2{0.0f, input.y};
    }
    return input;
}

}

PlayerActions playerInput(vertex::Registry& registry, vertex::Window& window,
                          float walkSpeed, float runSpeed) {
    glm::vec2 input{0.0f};
    if (window.isKeyDown(vertex::Key::A)) input.x -= 1.0f;
    if (window.isKeyDown(vertex::Key::D)) input.x += 1.0f;
    if (window.isKeyDown(vertex::Key::W)) input.y -= 1.0f;
    if (window.isKeyDown(vertex::Key::S)) input.y += 1.0f;

    const bool running = window.isKeyDown(vertex::Key::LeftShift);

    registry.each<Player, vertex::Velocity, vertex::Animation>(
        [&](vertex::Entity entity, Player& player, vertex::Velocity& velocity,
            vertex::Animation& animation) {
            const glm::vec2 dir = fourWayDirection(input, player);
            Facing* facing = registry.get<Facing>(entity);
            if (facing != nullptr && dir != glm::vec2{0.0f}) {
                facing->direction = dir;
            }
            if (vertex::isKnockedBack(registry, entity)) {
                return;
            }
            velocity.value = dir * (running ? runSpeed : walkSpeed);
            animation.secondsPerFrame = running ? kRunFrameTime : kWalkFrameTime;
        });

    return {window.isKeyDown(vertex::Key::Space), window.isKeyDown(vertex::Key::F),
            running};
}
