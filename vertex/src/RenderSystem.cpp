#include "vertex/RenderSystem.h"

#include "vertex/Components.h"
#include "vertex/Registry.h"
#include "vertex/Renderer.h"

namespace vertex {

namespace {

constexpr float kSpriteDepthBase = 0.1f;
constexpr float kSpriteDepthPerPixel = 0.00001f;

}

void drawSprites(Registry& registry, Renderer& renderer) {
    registry.each<Transform, Sprite>([&](Entity, Transform& transform, Sprite& sprite) {
        if (sprite.texture == nullptr) {
            return;
        }
        const float bottom = transform.position.y + sprite.size.y;
        renderer.setDepth(kSpriteDepthBase + bottom * kSpriteDepthPerPixel);
        renderer.drawSprite(*sprite.texture, transform.position, sprite.size,
                            sprite.uvRect, sprite.tint);
    });
    renderer.setDepth(0.0f);
}

}
