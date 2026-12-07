#pragma once

namespace vertex{
    enum class AIState {Patrol,Chase};

    struct EnemyAI {
    AIState state{AIState::Patrol};
    float timer{0.0f};          // seconds in the current state
    float patrolDir{1.0f};      // +1 right, -1 left

    // tuning, so different enemies can share the code
    float patrolSpeed{40.0f};
    float chaseSpeed{70.0f};
    float chaseStart{80.0f};    // start chasing inside this distance
    float chaseStop{120.0f};    // give up beyond this distance
    };
}
