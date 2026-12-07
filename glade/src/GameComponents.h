#pragma once

#include <glm/vec2.hpp>

struct Player {};

enum class AIState { Patrol, Chase };

struct EnemyAI {
    AIState state{AIState::Patrol};

    float currentStateTimer{0.0f};
    float patrolDir{1.0f};  // +1 right, -1 left

    float patrolSpeed{40.0f};
    float chaseSpeed{70.0f};
    float chaseStartDist{80.0f};  // start chasing inside this distance
    float chaseStopDist{120.0f};  // give up beyond this distance
};

struct Facing {
    glm::vec2 direction{0.0f, 1.0f};
};

constexpr int kTeamPlayer = 1;
constexpr int kTeamEnemy = 2;
