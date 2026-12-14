#pragma once

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace vertex {
class Texture;
}

struct Player {
    glm::vec2 previousInput{0.0f};
    bool preferHorizontal{true};
};

struct Projectile {};

enum class AIState { Patrol, Chase, Return };

struct EnemyAI {
    AIState state{AIState::Patrol};

    float currentStateTimer{0.0f};
    float patrolDir{1.0f};  // +1 right, -1 left

    float patrolSpeed{20.0f};
    float chaseSpeed{45.0f};
    float returnSpeed{35.0f};
    float chaseStartDist{80.0f};  // start chasing inside this distance
    float chaseStopDist{120.0f};  // give up beyond this distance

    glm::vec2 home{0.0f};
    bool homeSet{false};
    // the enemy patrols from home.x - patrolRadius to home.x + patrolRadius
    float patrolRadius{48.0f};

    // used by Return to notice when a wall keeps it from getting home
    float closestToHome{0.0f};
    float stuckTimer{0.0f};
};

struct AttackPose {
    int row{4};
    float duration{0.25f};
    float timer{0.0f};
};

struct TurretAI {
    glm::vec2 anchor{0.0f};
    bool anchorSet{false};
    float attackRange{220.0f};
    float burstChance{0.20f};
};

struct Facing {
    glm::vec2 direction{0.0f, 1.0f};
};

struct MeleeAttack {
    glm::vec2 size{14.0f, 14.0f};
    float reach{12.0f};
    float duration{0.15f};
    float cooldown{1.0f};
    float cooldownTimer{0.0f};
    int damage{1};
    int team{0};
};

struct ProjectileAttack {
    vertex::Texture* texture{nullptr};
    glm::vec4 uvRect{0.0f, 0.0f, 1.0f, 1.0f};
    glm::vec2 spriteSize{8.0f, 8.0f};
    glm::vec2 hitboxOffset{0.0f};
    glm::vec2 hitboxSize{8.0f, 8.0f};
    float speed{200.0f};
    float spawnOffset{8.0f};
    float duration{1.0f};
    float cooldown{2.0f};
    float cooldownTimer{0.0f};
    int damage{1};
    int team{0};
    bool destroyOnHit{true};
    glm::vec4 tint{1.0f};
};

struct Hitbox {
    glm::vec2 offset{0.0f};
    glm::vec2 size{0.0f};
    int damage{1};
    int team{0};
    float remaining{0.0f};
    bool destroyOnHit{false};
};

struct Hurtbox {
    glm::vec2 offset{0.0f};
    glm::vec2 size{0.0f};
    int team{0};
    float invulnerableTimer{0.0f};
};

struct Health {
    int current{1};
    int max{1};
};

struct ContactDamage {
    int amount{10};
};

constexpr int kTeamPlayer = 1;
constexpr int kTeamEnemy = 2;
