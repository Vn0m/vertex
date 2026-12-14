#include "EnemyAI.h"

#include <vertex/Components.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/Registry.h>
#include <vertex/Tilemap.h>

#include <glm/geometric.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

#include "GameComponents.h"

namespace {

// how far an enemy may drift from its patrol line (by being pushed or knocked
// back) before it walks back. Larger than kArriveDistance so an enemy that has
// just arrived is never immediately sent home again.
constexpr float kLeaveAreaTolerance = 4.0f;
// how close to home counts as being home; closer than one step also counts
constexpr float kArriveDistance = 1.0f;
// a Return that gets no closer to home for this long is blocked by a wall
constexpr float kStuckTime = 1.5f;

void changeState(EnemyAI& ai, AIState next) {
    ai.state = next;
    ai.currentStateTimer = 0.0f;
}

void startReturn(EnemyAI& ai, float distanceHome) {
    changeState(ai, AIState::Return);
    ai.closestToHome = distanceHome;
    ai.stuckTimer = 0.0f;
}

// checks if wall is ahread of the direction
// the ai is moving
bool wallAhead(const vertex::Tilemap& map, const vertex::Aabb& box, float direction) {
    const glm::vec2 nudged = box.position + glm::vec2{direction, 0.0f};
    return map.overlapsSolid(nudged, box.size);
}

// true once the enemy has drifted off its patrol line or past either end of it.
// A patrol step can carry it a little past an end before it turns, so the
// allowance grows with how far it moves in one frame.
bool outsideArea(const EnemyAI& ai, const glm::vec2& center, float deltaTime) {
    const float allowance = kLeaveAreaTolerance + ai.patrolSpeed * deltaTime;
    const float dx = std::abs(center.x - ai.home.x);
    const float dy = std::abs(center.y - ai.home.y);
    return dy > kLeaveAreaTolerance || dx > ai.patrolRadius + allowance;
}

// true when the next patrol step would go past the end of the area it faces
bool atPatrolEnd(const EnemyAI& ai, const glm::vec2& center) {
    if (ai.patrolDir > 0.0f) {
        return center.x >= ai.home.x + ai.patrolRadius;
    }
    return center.x <= ai.home.x - ai.patrolRadius;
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
            if (!ai.homeSet) {
                ai.home = center;
                ai.homeSet = true;
            }

            glm::vec2 toTarget{0.0f};
            float distance = 0.0f;
            bool hasTarget = false;
            if (targetBox) {
                toTarget = targetBox->position + targetBox->size * 0.5f - center;
                distance = glm::length(toTarget);
                hasTarget = true;
            }

            const glm::vec2 toHome = ai.home - center;
            const float distanceHome = glm::length(toHome);

            // decide whether to change state
            switch (ai.state) {
                case AIState::Patrol:
                    if (hasTarget && distance < ai.chaseStartDist) {
                        changeState(ai, AIState::Chase);
                    } else if (outsideArea(ai, center, deltaTime)) {
                        startReturn(ai, distanceHome);
                    }
                    break;
                case AIState::Chase:
                    if (!hasTarget || distance > ai.chaseStopDist) {
                        startReturn(ai, distanceHome);
                    }
                    break;
                case AIState::Return:
                    // the target coming back into range interrupts the walk home
                    if (hasTarget && distance < ai.chaseStartDist) {
                        changeState(ai, AIState::Chase);
                    } else if (distanceHome < ai.closestToHome - 0.5f) {
                        ai.closestToHome = distanceHome;
                        ai.stuckTimer = 0.0f;
                    } else {
                        ai.stuckTimer += deltaTime;
                        if (ai.stuckTimer >= kStuckTime) {
                            // a wall is between the enemy and home, and walking
                            // straight can't get around it; patrol from here
                            // instead of pressing into the wall forever
                            ai.home = center;
                            changeState(ai, AIState::Patrol);
                        }
                    }
                    break;
            }

            // act on the current state
            switch (ai.state) {
                case AIState::Patrol:
                    if (atPatrolEnd(ai, center) || wallAhead(map, *box, ai.patrolDir)) {
                        ai.patrolDir = -ai.patrolDir;
                    }
                    velocity.value = {ai.patrolDir * ai.patrolSpeed, 0.0f};
                    break;
                case AIState::Chase:
                    velocity.value = distance > 0.0f ? toTarget / distance * ai.chaseSpeed
                                                     : glm::vec2{0.0f};
                    break;
                case AIState::Return: {
                    const float step = ai.returnSpeed * deltaTime;
                    if (distanceHome <= std::max(kArriveDistance, step)) {
                        // close enough to land exactly on home this frame rather
                        // than overshooting, then carry on patrolling from there
                        velocity.value =
                            deltaTime > 0.0f ? toHome / deltaTime : glm::vec2{0.0f};
                        changeState(ai, AIState::Patrol);
                    } else {
                        velocity.value = toHome / distanceHome * ai.returnSpeed;
                    }
                    break;
                }
            }
        });
}
