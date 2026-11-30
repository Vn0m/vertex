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
#include <iostream>
#include <string>
#include <algorithm>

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
    camera.zoom = 2.0f;

    vertex::Texture* whiteSquare =
        assets.loadTexture("white", gameAsset("textures/white.png"));
    vertex::Texture* petalTexture =
        assets.loadTexture("petal", gameAsset("textures/petal.png"));
    vertex::Texture* tileset =
        assets.loadTexture("dungeon", gameAsset("tileset/Dungeon_Tileset.png"));

    if (!whiteSquare || !petalTexture || !tileset) {
        return 1;
    }
    vertex::Tilemap* level =
        assets.loadTilemap("demo", {16,
                                    "dungeon",
                                    {gameAsset("maps/demo_base_layer.csv"),
                                     gameAsset("maps/demo_decoration_layer.csv")},
                                    gameAsset("maps/demo_collision_layer.csv")});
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

    const vertex::Entity rectA = makeBody({3 * tileSize, 9 * tileSize}, {80.0f, 0.0f});
    const vertex::Entity rectB = makeBody({14 * tileSize, 9 * tileSize}, {-30.0f, 0.0f});
    const vertex::Entity player = makeBody({2 * tileSize, 2 * tileSize}, {0.0f, 0.0f});

    double lastTime = window.time();

    vertex::Audio audio;
    if (audio.init()) {
        audio.loadSound("hit", std::string(GLADE_ASSET_DIR) + "/audio/small_hit.wav");
    }

    const float soundDelay = 0.15f;  // 150 ms

    while (!window.shouldClose()) {
        window.pollEvents();

        // user input block

        const double now = window.time();
        const float moveSpeed = 200.0f;
        const float dt = std::min(static_cast<float>(now - lastTime), 0.05f);
        lastTime = now;

        // movement vector allows for diagonal movement
        glm::vec2 dir{0.0f, 0.0f};
        if (window.isKeyDown(vertex::Key::A)) dir.x -= 1.0f;
        if (window.isKeyDown(vertex::Key::D)) dir.x += 1.0f;
        if (window.isKeyDown(vertex::Key::W)) dir.y -= 1.0f;
        if (window.isKeyDown(vertex::Key::S)) dir.y += 1.0f;

        // normalizing direction makes it so that diagonal movement doesn't move faster
        if (glm::length(dir) > 0.0f) {
            dir = glm::normalize(dir);
        }
        vertex::setVelocity(registry, player, dir * moveSpeed);

        // check for collision
        if (vertex::resolveCollision(registry, rectA, rectB))
            std::cout << "Basic Collision detected" << std::endl;

        bool hitA = vertex::resolveCollision(registry, player, rectA);
        bool hitB = vertex::resolveCollision(registry, player, rectB);

        if (hitA || hitB) {
            std::cout << "Player Collision detected" << std::endl;
            audio.playDelay("hit", soundDelay);
        }

        vertex::updatePhysics(registry, dt, *level);

        registry.each<vertex::Sprite, vertex::Knockback>(
            [](vertex::Entity, vertex::Sprite& sprite, vertex::Knockback& knockback) {
                sprite.tint = knockback.active ? glm::vec4(1.0f, 0.0f, 0.0f, 1.0f)
                                               : glm::vec4(1.0f);
            });

        const vertex::Aabb playerBox = *vertex::colliderBox(registry, player);
        const glm::vec2 playerCenter = playerBox.position + playerBox.size / 2.0f;

        const bool moving = glm::length(dir) > 0.0f;
        petalTrail.update(dt, playerCenter, dir * moveSpeed, moving);

        const vertex::Dimensions framebuffer = window.framebufferSize();
        renderer.setViewport(framebuffer.width, framebuffer.height);
        camera.viewportSize = {framebuffer.width, framebuffer.height};
        camera.position = playerCenter;
        camera.clampTo(worldSize);

        const vertex::Rect view{camera.position - camera.halfExtent(),
                                camera.halfExtent() * 2.0f};

        renderer.clear({0.10f, 0.11f, 0.15f, 1.0f});
        renderer.begin(camera);
        level->draw(renderer, view);
        petalTrail.draw(renderer, *petalTexture);
        vertex::drawSprites(registry, renderer);
        renderer.end();

        window.swapBuffers();
    }

    return 0;
}