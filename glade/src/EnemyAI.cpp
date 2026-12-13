#include "EnemyAI.h"

#include <vertex/Components.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/Registry.h>
#include <vertex/Tilemap.h>

#include <glm/geometric.hpp>

#include <optional>

#include "GameComponents.h"

namespace {

void changeState(EnemyAI& ai, AIState next) {
    ai.state = next;
    ai.currentStateTimer = 0.0f;
}

// checks if wall is ahread of the direction
// the ai is moving
bool wallAhead(const vertex::Tilemap& map, const vertex::Aabb& box, float direction) {
    const glm::vec2 nudged = box.position + glm::vec2{direction, 0.0f};
    return map.overlapsSolid(nudged, box.size);
}

}

void updateEnemies(vertex::Registry& registry, const vertex::Tilemap& map,
                   vertex::Entity target, float deltaTime) {
    const std::optional<vertex::Aabb> targetBox = vertex::colliderBox(registry, target);

    registry.each<EnemyAI, vertex::Velocity>(
        [&](vertex::Entity entity, EnemyAI& ai, vertex::Velocity& velocity) {
            ai.currentStateTimer += deltaTime;

            if (vertex::isKnockedBack(registry, entity)) {
                return;
            }

            const std::optional<vertex::Aabb> box = vertex::colliderBox(registry, entity);
            if (!box) {
                return;
            }

            const glm::vec2 center = box->position + box->size * 0.5f;
            glm::vec2 toTarget{0.0f};
            float distance = 0.0f;
            bool hasTarget = false;
            if (targetBox) {
                toTarget = targetBox->position + targetBox->size * 0.5f - center;
                distance = glm::length(toTarget);
                hasTarget = true;
            }

            switch (ai.state) {
                case AIState::Patrol:
                    if (hasTarget && distance < ai.chaseStartDist) {
                        changeState(ai, AIState::Chase);
                    }
                    break;
                case AIState::Chase:
                    if (!hasTarget || distance > ai.chaseStopDist) {
                        changeState(ai, AIState::Patrol);
                    }
                    break;
            }

            switch (ai.state) {
                case AIState::Patrol:
                    if (wallAhead(map, *box, ai.patrolDir)) {
                        ai.patrolDir = -ai.patrolDir;
                    }
                    velocity.value = {ai.patrolDir * ai.patrolSpeed, 0.0f};
                    break;
                case AIState::Chase:
                    velocity.value = distance > 0.0f ? toTarget / distance * ai.chaseSpeed
                                                     : glm::vec2{0.0f};
                    break;
            }
        });
}
