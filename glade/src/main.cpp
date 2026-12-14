#include <vertex/AnimationSystem.h>
#include <vertex/Components.h>
#include <vertex/Particle.h>
#include <vertex/Registry.h>
#include <vertex/RenderSystem.h>
#include <vertex/Renderer.h>
#include <vertex/Window.h>
#include <vertex/PhysicsSystem.h>
#include <vertex/Tilemap.h>
#include <vertex/AssetStore.h>
#include <vertex/Audio.h>
#include <vertex/Text.h>
#include <vertex/Texture.h>
#include <optional>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

#include "Collisions.h"
#include "CombatSystem.h"
#include "DebugOverlay.h"
#include "EnemyAI.h"
#include "FaceMovement.h"
#include "Layers.h"
#include "GameComponents.h"
#include "PlayerInput.h"
#include "EnemySpawner.h"
#include "WorldAudio.h"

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
    vertex::Texture* tileset =
        assets.loadTexture("glade", gameAsset("tileset/glade_tileset.png"));
    vertex::Texture* playerSheet =
        assets.loadTexture("player", gameAsset("sprites/characters/ninja_green.png"));
    vertex::Texture* slimeSheet =
        assets.loadTexture("slime", gameAsset("sprites/monsters/slime.png"));
    vertex::Texture* spiderSheet =
        assets.loadTexture("spider", gameAsset("sprites/monsters/spider_red.png"));
    vertex::Texture* turretSheet =
        assets.loadTexture("turret", gameAsset("sprites/characters/demon_red.png"));
    vertex::Texture* fireSheet =
        assets.loadTexture("fire", gameAsset("sprites/particles/fire.png"));
    vertex::Texture* fontSheet =
        assets.loadTexture("font", gameAsset("fonts/font8x8.png"));

    if (!whiteSquare || !tileset || !playerSheet || !slimeSheet || !spiderSheet ||
        !turretSheet || !fireSheet || !fontSheet) {
        return 1;
    }
    const vertex::BitmapFont font{fontSheet, {8, 8}, 15, ' ', 2};
    const float uiDepth = 0.9f;
    const float canopyDepth = 0.5f;
    const float particleDepth = 0.4f;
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
    vertex::EmitterSettings swing;
    swing.maxParticles = 60;
    swing.size = 5.0f;
    swing.lifetime = 0.2f;
    swing.jitter = 5.0f;
    swing.spread = 10.0f;
    swing.spin = 6.0f;
    swing.minBrightness = 0.8f;
    vertex::ParticleEmitter swingTrail{swing};

    vertex::EmitterSettings sparks;
    sparks.maxParticles = 120;
    sparks.size = 4.0f;
    sparks.lifetime = 0.35f;
    sparks.jitter = 2.0f;
    sparks.spread = 80.0f;
    sparks.spin = 8.0f;
    sparks.minBrightness = 0.6f;
    vertex::ParticleEmitter hitSparks{sparks};

    vertex::Registry registry;
    auto makeBody = [&](const glm::vec2& position, vertex::Texture* sheet,
                        std::uint32_t layer, std::uint32_t mask) {
        const vertex::Entity entity = registry.create();
        registry.add(entity, vertex::Transform{position});
        registry.add(entity, vertex::Collider{{3.0f, 10.0f}, {10.0f, 6.0f}, layer, mask});
        registry.add(entity, vertex::Velocity{});
        registry.add(entity, vertex::Knockback{});
        registry.add(entity, vertex::Sprite{sheet, {}, {16.0f, 16.0f}});
        registry.add(entity, vertex::Animation{{16, 16}, 0, 0, 4});
        return entity;
    };

    const std::uint32_t enemyMask = layer::Player | layer::Enemy;
    const vertex::Entity slime =
        makeBody({76 * tileSize, 60 * tileSize}, slimeSheet, layer::Enemy, enemyMask);
    const vertex::Entity spider =
        makeBody({88 * tileSize, 60 * tileSize}, spiderSheet, layer::Enemy, enemyMask);
    for (const vertex::Entity enemy : {slime, spider}) {
        registry.add(enemy, Hurtbox{{0.0f, 0.0f}, {16.0f, 16.0f}, kTeamEnemy});
        registry.add(enemy, Health{3, 3});
    }
    MeleeAttack sword;
    sword.team = kTeamPlayer;

    ProjectileAttack fireball;
    fireball.texture = fireSheet;
    fireball.uvRect = {24.0f / 96.0f, 0.0f, 8.0f / 96.0f, 1.0f};
    fireball.spriteSize = {8.0f, 12.0f};
    fireball.hitboxOffset = {0.0f, 2.0f};
    fireball.hitboxSize = {8.0f, 8.0f};
    fireball.speed = 240.0f;
    fireball.duration = 1.2f;
    fireball.team = kTeamPlayer;

    const glm::vec2 playerSpawn{80 * tileSize, 64 * tileSize};
    auto spawnPlayer = [&]() {
        const vertex::Entity entity =
            makeBody(playerSpawn, playerSheet, layer::Player, layer::Enemy);
        registry.add(entity, Player{});
        registry.add(entity, Facing{});
        registry.add(entity, Hurtbox{{0.0f, 0.0f}, {16.0f, 16.0f}, kTeamPlayer, 1.0f});
        registry.add(entity, Health{5, 5});
        registry.add(entity, sword);
        registry.add(entity, fireball);
        return entity;
    };
    vertex::Entity player = spawnPlayer();
    constexpr float kPlayerRespawnDelay = 1.0f;
    float playerRespawnTimer = 0.0f;
    bool playerRespawning = false;

    registry.add(slime, EnemyAI{});

    EnemyAI leftWalker;
    leftWalker.patrolDir = -1.0f;
    registry.add(spider, leftWalker);

    ProjectileAttack enemyFireball = fireball;
    enemyFireball.speed = 140.0f;
    enemyFireball.duration = 1.8f;
    enemyFireball.cooldown = 1.5f;
    enemyFireball.team = kTeamEnemy;
    enemyFireball.tint = {1.0f, 0.45f, 0.35f, 1.0f};

    const vertex::Entity snowTurret = registry.create();
    registry.add(snowTurret, vertex::Transform{{117 * tileSize, 44 * tileSize}});
    registry.add(snowTurret,
                 vertex::Collider{{3.0f, 10.0f}, {10.0f, 6.0f}, layer::Enemy, enemyMask});
    registry.add(snowTurret, vertex::Sprite{turretSheet, {}, {16.0f, 16.0f}});
    registry.add(snowTurret, vertex::Animation{{16, 16}, 0, 0, 4});
    registry.add(snowTurret, Facing{});
    registry.add(snowTurret, Hurtbox{{0.0f, 0.0f}, {16.0f, 16.0f}, kTeamEnemy});
    registry.add(snowTurret, Health{5, 5});
    registry.add(snowTurret, TurretAI{});
    registry.add(snowTurret, enemyFireball);

    Collisions collisions;
    DebugOverlay overlay;
    double lastTime = window.time();

    vertex::Audio audio;
    WorldAudio worldAudio;
    if (audio.init()) {
        worldAudio.init(audio, GLADE_ASSET_DIR);
    }

    EnemySpawner spawner{*level, registry.get<vertex::Transform>(player)->position};
    spawner.track(registry, slime, 5);
    spawner.track(registry, spider, 3);
    spawner.respawnDelay = 2.0f;

    while (!window.shouldClose()) {
        window.pollEvents();

        const double now = window.time();
        const float walkSpeed = 75.0f;
        const float runSpeed = 120.0f;
        const float frameSeconds = static_cast<float>(now - lastTime);
        const float dt = std::min(frameSeconds, 0.05f);
        overlay.update(window, frameSeconds);
        lastTime = now;

        const PlayerActions actions = playerInput(registry, window, walkSpeed, runSpeed);
        if (actions.melee) {
            if (const std::optional<vertex::Aabb> swingBox =
                    meleeAttack(registry, player)) {
                swingTrail.burst(swingBox->position + swingBox->size * 0.5f,
                                 {0.0f, 0.0f}, 8);
                worldAudio.onWorldHit(audio, *level, *swingBox);
            }
        }
        if (actions.ranged && projectileAttack(registry, player)) {
            worldAudio.onFireballCast(audio);
        }
        updateEnemies(registry, *level, player, dt);
        if (updateTurrets(registry, player)) {
            worldAudio.onFireballCast(audio);
        }
        faceMovement(registry);

        if (collisions.update(registry, *level)) {
            worldAudio.onPlayerHit(audio);
        }

        const CombatEvents combat = updateCombat(registry, *level, dt);
        for (const HitEvent& hit : combat.entityHits) {
            if (hit.target == player) {
                worldAudio.onPlayerHit(audio);
            } else {
                worldAudio.onEnemyHit(audio);
            }
            hitSparks.burst(hit.position, {0.0f, 0.0f}, 12);
        }
        for (const vertex::Aabb& wallHit : combat.wallHits) {
            worldAudio.onWorldHit(audio, *level, wallHit);
        }

        if (!registry.valid(player)) {
            if (!playerRespawning) {
                playerRespawning = true;
                playerRespawnTimer = kPlayerRespawnDelay;
            } else {
                playerRespawnTimer -= dt;
                if (playerRespawnTimer <= 0.0f) {
                    player = spawnPlayer();
                    playerRespawning = false;
                }
            }
        }

        vertex::updatePhysics(registry, dt, *level);
        vertex::updateAnimations(registry, dt);
        worldAudio.update(audio, registry, *level, player, actions.running, dt);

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

        swingTrail.update(dt, {0.0f, 0.0f}, {0.0f, 0.0f}, false);
        hitSparks.update(dt, {0.0f, 0.0f}, {0.0f, 0.0f}, false);

        const vertex::Dimensions framebuffer = window.framebufferSize();
        renderer.setViewport(framebuffer.width, framebuffer.height);
        camera.viewportSize = {framebuffer.width, framebuffer.height};
        camera.zoom = std::max(1.0f, std::round(framebuffer.height / 250.0f));
        if (const std::optional<vertex::Aabb> playerBox =
                vertex::colliderBox(registry, player)) {
            camera.position = playerBox->position + playerBox->size * 0.5f;
        }
        camera.clampTo(worldSize);

        const vertex::Rect view{camera.position - camera.halfExtent(),
                                camera.halfExtent() * 2.0f};

        spawner.update(registry, dt, view);

        renderer.clear({0.10f, 0.11f, 0.15f, 1.0f});
        renderer.begin(camera);
        level->draw(renderer, view);
        vertex::drawSprites(registry, renderer);
        renderer.setDepth(particleDepth);
        renderer.setDepthWrite(false);
        swingTrail.draw(renderer, *whiteSquare);
        hitSparks.draw(renderer, *whiteSquare);
        renderer.setDepthWrite(true);
        renderer.setDepth(0.0f);
        renderer.end();
        const DebugStats stats{renderer.drawCalls(), registry.aliveCount(),
                               collisions.checks()};

        vertex::Camera uiCamera;
        uiCamera.viewportSize = camera.viewportSize;
        uiCamera.zoom = std::max(1.0f, std::round(framebuffer.height / 400.0f));
        uiCamera.position = uiCamera.halfExtent();

        renderer.begin(uiCamera);
        renderer.setDepth(uiDepth);
        overlay.draw(renderer, font, *whiteSquare, stats);
        renderer.end();

        window.swapBuffers();
    }

    return 0;
}
