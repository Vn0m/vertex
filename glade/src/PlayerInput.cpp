#include "PlayerInput.h"

#include <vertex/Components.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/Registry.h>
#include <vertex/Window.h>

#include <glm/geometric.hpp>

#include "GameComponents.h"

namespace {

constexpr float kWalkFrameTime = 0.15f;
constexpr float kRunFrameTime = 0.1f;

}

void playerInput(vertex::Registry& registry, vertex::Window& window, float walkSpeed,
                 float runSpeed) {
    glm::vec2 dir{0.0f};
    if (window.isKeyDown(vertex::Key::A)) dir.x -= 1.0f;
    if (window.isKeyDown(vertex::Key::D)) dir.x += 1.0f;
    if (window.isKeyDown(vertex::Key::W)) dir.y -= 1.0f;
    if (window.isKeyDown(vertex::Key::S)) dir.y += 1.0f;

    if (glm::length(dir) > 0.0f) {
        dir = glm::normalize(dir);
    }
    const bool running = window.isKeyDown(vertex::Key::LeftShift);

    registry.each<Player, vertex::Velocity, vertex::Animation>(
        [&](vertex::Entity entity, Player&, vertex::Velocity& velocity,
            vertex::Animation& animation) {
            if (vertex::isKnockedBack(registry, entity)) {
                return;
            }
            velocity.value = dir * (running ? runSpeed : walkSpeed);
            animation.secondsPerFrame = running ? kRunFrameTime : kWalkFrameTime;
        });
}
