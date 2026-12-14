#include "EnemySpawner.h"

#include <vertex/PhysicsSystem.h>
#include <vertex/Registry.h>
#include <vertex/Tilemap.h>

#include <glm/geometric.hpp>

#include <cstddef>
#include <queue>

namespace {

constexpr int kAttemptsPerFrame = 64;

template <typename T>
std::optional<T> copyOf(const vertex::Registry& registry, vertex::Entity entity) {
    if (const T* component = registry.get<T>(entity)) {
        return *component;
    }
    return std::nullopt;
}

bool overlaps(const vertex::Rect& a, const vertex::Rect& b) {
    return a.position.x < b.position.x + b.size.x &&
           b.position.x < a.position.x + a.size.x &&
           a.position.y < b.position.y + b.size.y &&
           b.position.y < a.position.y + a.size.y;
}

}

EnemySpawner::EnemySpawner(const vertex::Tilemap& map, glm::vec2 origin)
    : mMap(map), mRandom(std::random_device{}()) {
    const int width = map.getWidth();
    const int height = map.getHeight();
    const glm::ivec2 start = map.worldToCell(origin);
    if (map.isSolid(start.x, start.y)) {
        return;
    }

    std::vector<bool> visited(static_cast<std::size_t>(width) * height, false);
    std::queue<glm::ivec2> frontier;
    frontier.push(start);
    visited[static_cast<std::size_t>(start.y) * width + start.x] = true;

    const glm::ivec2 neighbours[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    while (!frontier.empty()) {
        const glm::ivec2 cell = frontier.front();
        frontier.pop();
        mReachableCells.push_back(cell);

        for (const glm::ivec2& offset : neighbours) {
            const glm::ivec2 next = cell + offset;
            if (map.isSolid(next.x, next.y)) {
                continue;
            }
            const std::size_t index = static_cast<std::size_t>(next.y) * width + next.x;
            if (!visited[index]) {
                visited[index] = true;
                frontier.push(next);
            }
        }
    }
}

void EnemySpawner::track(const vertex::Registry& registry, vertex::Entity enemy,
                         int count) {
    const vertex::Collider* collider = registry.get<vertex::Collider>(enemy);
    const vertex::Sprite* sprite = registry.get<vertex::Sprite>(enemy);
    if (collider == nullptr || sprite == nullptr) {
        return;
    }

    Blueprint blueprint;
    blueprint.collider = *collider;
    blueprint.sprite = *sprite;
    blueprint.animation = copyOf<vertex::Animation>(registry, enemy);
    blueprint.knockback = copyOf<vertex::Knockback>(registry, enemy);
    blueprint.hurtbox = copyOf<Hurtbox>(registry, enemy);
    blueprint.health = copyOf<Health>(registry, enemy);
    blueprint.contactDamage = copyOf<ContactDamage>(registry, enemy);
    blueprint.ai = copyOf<EnemyAI>(registry, enemy);
    blueprint.melee = copyOf<MeleeAttack>(registry, enemy);
    blueprint.projectile = copyOf<ProjectileAttack>(registry, enemy);

    mBlueprints.push_back(blueprint);
    mAlive.push_back({mBlueprints.size() - 1, enemy});
    for (int i = 1; i < count; ++i) {
        mPending.push_back({mBlueprints.size() - 1, 0.0f});
    }
}

void EnemySpawner::spawnMore(int count) {
    if (mBlueprints.empty()) {
        return;
    }
    for (int i = 0; i < count; ++i) {
        mPending.push_back({i % mBlueprints.size(), 0.0f});
    }
}

void EnemySpawner::update(vertex::Registry& registry, float deltaTime,
                          const vertex::Rect& view) {
    for (std::size_t i = 0; i < mAlive.size();) {
        if (registry.valid(mAlive[i].entity)) {
            ++i;
            continue;
        }
        mPending.push_back({mAlive[i].blueprint, respawnDelay});
        mAlive[i] = mAlive.back();
        mAlive.pop_back();
    }

    for (std::size_t i = 0; i < mPending.size();) {
        Pending& pending = mPending[i];
        pending.timer -= deltaTime;
        if (pending.timer > 0.0f) {
            ++i;
            continue;
        }

        const Blueprint& blueprint = mBlueprints[pending.blueprint];
        const std::optional<glm::vec2> position =
            findSpawnPoint(registry, blueprint, view);
        if (!position) {
            ++i;
            continue;
        }

        mAlive.push_back({pending.blueprint, spawn(registry, blueprint, *position)});
        mPending[i] = mPending.back();
        mPending.pop_back();
    }
}

std::optional<glm::vec2> EnemySpawner::findSpawnPoint(vertex::Registry& registry,
                                                      const Blueprint& blueprint,
                                                      const vertex::Rect& view) {
    const float tileSize = static_cast<float>(mMap.getTileSize());
    const vertex::Rect hidden{view.position - glm::vec2{viewMargin},
                              view.size + glm::vec2{viewMargin * 2.0f}};

    const std::vector<glm::ivec2>* cells = &mReachableCells;
    if (spawnRadius > 0.0f) {
        const glm::vec2 viewCenter = view.position + view.size * 0.5f;
        const glm::vec2 halfTile{tileSize * 0.5f};
        mCandidates.clear();
        for (const glm::ivec2& cell : mReachableCells) {
            const glm::vec2 cellCenter = glm::vec2(cell) * tileSize + halfTile;
            if (glm::length(cellCenter - viewCenter) <= spawnRadius) {
                mCandidates.push_back(cell);
            }
        }
        cells = &mCandidates;
    }
    if (cells->empty()) {
        return std::nullopt;
    }

    std::uniform_int_distribution<std::size_t> pick(0, cells->size() - 1);

    for (int attempt = 0; attempt < kAttemptsPerFrame; ++attempt) {
        const glm::vec2 position = glm::vec2((*cells)[pick(mRandom)]) * tileSize;

        const vertex::Rect drawn{position, blueprint.sprite.size};
        if (overlaps(drawn, hidden)) {
            continue;
        }

        const vertex::Rect body{position + blueprint.collider.offset,
                                blueprint.collider.size};
        if (mMap.overlapsSolid(body.position, body.size)) {
            continue;
        }

        bool blocked = false;
        registry.each<vertex::Transform, vertex::Collider>(
            [&](vertex::Entity, const vertex::Transform& transform,
                const vertex::Collider& other) {
                const vertex::Rect otherBody{transform.position + other.offset,
                                             other.size};
                blocked = blocked || overlaps(body, otherBody);
            });
        if (!blocked) {
            return position;
        }
    }
    return std::nullopt;
}

vertex::Entity EnemySpawner::spawn(vertex::Registry& registry, const Blueprint& blueprint,
                                   glm::vec2 position) const {
    const vertex::Entity entity = registry.create();
    registry.add(entity, vertex::Transform{position});
    registry.add(entity, vertex::Velocity{});
    registry.add(entity, blueprint.collider);

    vertex::Sprite sprite = blueprint.sprite;
    sprite.tint = glm::vec4(1.0f);
    registry.add(entity, sprite);

    if (blueprint.animation) {
        vertex::Animation animation = *blueprint.animation;
        animation.timer = 0.0f;
        registry.add(entity, animation);
    }
    if (blueprint.knockback) {
        registry.add(entity, vertex::Knockback{});
    }
    if (blueprint.hurtbox) {
        Hurtbox hurtbox = *blueprint.hurtbox;
        hurtbox.invulnerableTimer = 0.0f;
        registry.add(entity, hurtbox);
    }
    if (blueprint.health) {
        Health health = *blueprint.health;
        health.current = health.max;
        registry.add(entity, health);
    }
    if (blueprint.contactDamage) {
        registry.add(entity, *blueprint.contactDamage);
    }
    if (blueprint.ai) {
        EnemyAI ai = *blueprint.ai;
        ai.state = AIState::Patrol;
        ai.currentStateTimer = 0.0f;
        ai.homeSet = false;
        ai.stuckTimer = 0.0f;
        registry.add(entity, ai);
    }
    if (blueprint.melee) {
        MeleeAttack melee = *blueprint.melee;
        melee.cooldownTimer = 0.0f;
        registry.add(entity, melee);
    }
    if (blueprint.projectile) {
        ProjectileAttack projectile = *blueprint.projectile;
        projectile.cooldownTimer = 0.0f;
        registry.add(entity, projectile);
    }
    return entity;
}
