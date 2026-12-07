#include <vertex/Components.h>
#include <vertex/Particle.h>
#include <vertex/Registry.h>
#include <vertex/RenderSystem.h>
#include <vertex/Renderer.h>
#include <vertex/Window.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/CombatSystem.h>
#include <vertex/Tilemap.h>
#include <vertex/AssetStore.h>
#include <vertex/Audio.h>
#include <vertex/Texture.h>
#include <iostream>
#include <string>
#include <algorithm>
#include <cmath>

#include "EnemyAI.h"
#include "GameComponents.h"
#include "PlayerInput.h"

namespace {
std::string gameAsset(const std::string& relativePath) {
    return std::string(GLADE_ASSET_DIR) + "/" + relativePath;
}
}
int main() {
    vertex::Window window;
    if (!window.create({800, 600}, "Glade")) {
        return 1;
    }
    window.setVsync(true);

    vertex::Renderer renderer;

    if (!renderer.init()) {
        return 1;
    }
    vertex::AssetStore assets;

    vertex::Camera camera;

    vertex::Texture* whiteSquare =
        assets.loadTexture("white", gameAsset("textures/white.png"));
    vertex::Texture* petalTexture =
        assets.loadTexture("petal", gameAsset("textures/petal.png"));
    vertex::Texture* tileset =
        assets.loadTexture("glade", gameAsset("tileset/glade_tileset.png"));
    vertex::Texture* playerSheet =
        assets.loadTexture("player", gameAsset("sprites/characters/ninja_green.png"));

    if (!whiteSquare || !petalTexture || !tileset || !playerSheet) {
        return 1;
    }
    const float canopyDepth = 0.5f;
    vertex::Tilemap* level =
        assets.loadTilemap("glade", {16,
                                     "glade",
                                     {{gameAsset("maps/glade_ground.csv")},
                                      {gameAsset("maps/glade_detail.csv")},
                                      {gameAsset("maps/glade_objects.csv")},
                                      {gameAsset("maps/glade_above.csv"), canopyDepth}},
                                     gameAsset("maps/glade_collision.csv")});
    if (!level) {
        return 1;
    }
    const float tileSize = static_cast<float>(level->getTileSize());
    const glm::vec2 worldSize{level->getWidth() * tileSize,
                              level->getHeight() * tileSize};
    vertex::EmitterSettings petals;
    petals.maxParticles = 300;
    petals.size = 14.0f;
    petals.jitter = 8.0f;
    petals.inheritVelocity = -0.1f;
    petals.spread = 20.0f;
    petals.spin = 3.0f;
    petals.minBrightness = 0.7f;
    vertex::ParticleEmitter petalTrail{petals};

    vertex::Registry registry;
    auto makeBody = [&](const glm::vec2& position, const glm::vec2& velocity) {
        const glm::vec2 size{14.0f, 14.0f};
        const vertex::Entity entity = registry.create();
        registry.add(entity, vertex::Transform{position});
        registry.add(entity, vertex::Collider{{0.0f, 0.0f}, size});
        registry.add(entity, vertex::Velocity{velocity});
        registry.add(entity, vertex::Knockback{});
        registry.add(entity, vertex::Sprite{whiteSquare, {0, 0, 1, 1}, size});
        return entity;
    };

    const vertex::Entity rectA = makeBody({76 * tileSize, 60 * tileSize}, {80.0f, 0.0f});
    const vertex::Entity rectB = makeBody({88 * tileSize, 60 * tileSize}, {-30.0f, 0.0f});
    for (const vertex::Entity rect : {rectA, rectB}) {
        registry.add(rect, vertex::Hurtbox{{0.0f, 0.0f}, {14.0f, 14.0f}, kTeamEnemy});
        registry.add(rect, vertex::Health{3, 3});
    }
    const vertex::Entity player = makeBody({80 * tileSize, 64 * tileSize}, {0.0f, 0.0f});

    registry.add(player, Player{});
    registry.add(player, Facing{});
    registry.add(player, vertex::Hurtbox{{0.0f, 0.0f}, {16.0f, 16.0f}, kTeamPlayer});
    registry.add(player, vertex::Health{5, 5});
    registry.add(rectA, EnemyAI{});

    EnemyAI leftWalker;

    leftWalker.patrolDir = -1.0f;
    registry.add(rectB, leftWalker);
    *registry.get<vertex::Sprite>(player) = vertex::Sprite{
        playerSheet, {0.0f, 0.0f, 16.0f / 64.0f, 16.0f / 112.0f}, {16.0f, 16.0f}};
    *registry.get<vertex::Collider>(player) =
        vertex::Collider{{3.0f, 10.0f}, {10.0f, 6.0f}};

    double lastTime = window.time();

    vertex::Audio audio;
    if (audio.init()) {
        audio.loadSound("hit", std::string(GLADE_ASSET_DIR) + "/audio/small_hit.wav");
    }

    const float soundDelay = 0.15f;  // 150 ms

    while (!window.shouldClose()) {
        window.pollEvents();

        const double now = window.time();
        const float moveSpeed = 200.0f;
        const float dt = std::min(static_cast<float>(now - lastTime), 0.05f);
        lastTime = now;

        playerInput(registry, window, moveSpeed);
        playerAttack(registry, window);
        updateEnemies(registry, *level, player, dt);
        // check for collision
        if (vertex::resolveCollision(registry, rectA, rectB))
            std::cout << "Basic Collision detected" << std::endl;

        bool hitA = vertex::resolveCollision(registry, player, rectA);
        bool hitB = vertex::resolveCollision(registry, player, rectB);

        if (hitA || hitB) {
            std::cout << "Player Collision detected" << std::endl;
            audio.playDelay("hit", soundDelay);
        }

        if (vertex::resolveHits(registry) > 0) {
            audio.playDelay("hit", soundDelay);
        }
        vertex::updateLifetimes(registry, dt);

        vertex::updatePhysics(registry, dt, *level);

        registry.each<vertex::Sprite, vertex::Knockback>(
            [&](vertex::Entity entity, vertex::Sprite& sprite,
                vertex::Knockback& knockback) {
                const EnemyAI* ai = registry.get<EnemyAI>(entity);
                if (knockback.active) {
                    sprite.tint = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
                } else if (ai != nullptr && ai->state == AIState::Chase) {
                    sprite.tint = glm::vec4(1.0f, 0.6f, 0.2f, 1.0f);
                } else {
                    sprite.tint = glm::vec4(1.0f);
                }
            });

        const vertex::Aabb playerBox = *vertex::colliderBox(registry, player);
        const glm::vec2 playerCenter = playerBox.position + playerBox.size / 2.0f;

        const glm::vec2 playerVelocity = registry.get<vertex::Velocity>(player)->value;
        const bool moving = glm::length(playerVelocity) > 0.0f;
        petalTrail.update(dt, playerCenter, playerVelocity, moving);

        const vertex::Dimensions framebuffer = window.framebufferSize();
        renderer.setViewport(framebuffer.width, framebuffer.height);
        camera.viewportSize = {framebuffer.width, framebuffer.height};
        camera.zoom = std::max(1.0f, std::round(framebuffer.height / 250.0f));
        camera.position = playerCenter;
        camera.clampTo(worldSize);

        const vertex::Rect view{camera.position - camera.halfExtent(),
                                camera.halfExtent() * 2.0f};

        renderer.clear({0.10f, 0.11f, 0.15f, 1.0f});
        renderer.begin(camera);
        level->draw(renderer, view);
        vertex::drawSprites(registry, renderer);

        renderer.setDepthWrite(false);
        petalTrail.draw(renderer, *petalTexture);
        renderer.setDepthWrite(true);
        renderer.end();

        window.swapBuffers();
    }

    return 0;
}
