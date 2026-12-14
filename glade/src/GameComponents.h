#pragma once

#include <glm/vec2.hpp>

struct Player {
    glm::vec2 previousInput{0.0f};
    bool preferHorizontal{true};
};

enum class AIState { Patrol, Chase };

struct EnemyAI {
    AIState state{AIState::Patrol};

    float currentStateTimer{0.0f};
    float patrolDir{1.0f};  // +1 right, -1 left

    float patrolSpeed{20.0f};
    float chaseSpeed{45.0f};
    float chaseStartDist{80.0f};  // start chasing inside this distance
    float chaseStopDist{120.0f};  // give up beyond this distance
};
