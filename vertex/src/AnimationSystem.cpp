#include "vertex/AnimationSystem.h"

#include <algorithm>
#include <cmath>

#include "vertex/Components.h"
#include "vertex/Registry.h"
#include "vertex/Texture.h"

namespace vertex {

void updateAnimations(Registry& registry, float deltaTime) {
    registry.each<Animation, Sprite>([&](Entity, Animation& animation, Sprite& sprite) {
        if (sprite.texture == nullptr || animation.frameCount <= 0) {
            return;
        }

        if (animation.playing) {
            const float loopLength = animation.secondsPerFrame * animation.frameCount;
            animation.timer = std::fmod(animation.timer + deltaTime, loopLength);
        } else {
            animation.timer = 0.0f;
        }

        const int frame =
            std::min(static_cast<int>(animation.timer / animation.secondsPerFrame),
                     animation.frameCount - 1);
        sprite.uvRect = frameRect(*sprite.texture, animation.frameSize, animation.column,
                                  animation.firstRow + frame);
    });
}

}
