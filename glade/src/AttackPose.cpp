#include "AttackPose.h"

#include <vertex/Components.h>
#include <vertex/Registry.h>
#include <vertex/Texture.h>

#include "GameComponents.h"

void startAttackPose(vertex::Registry& registry, vertex::Entity entity) {
    if (AttackPose* pose = registry.get<AttackPose>(entity)) {
        pose->timer = pose->duration;
    }
}

void updateAttackPoses(vertex::Registry& registry, float deltaTime) {
    registry.each<AttackPose, vertex::Animation, vertex::Sprite>(
        [&](vertex::Entity, AttackPose& pose, vertex::Animation& animation,
            vertex::Sprite& sprite) {
            if (pose.timer <= 0.0f || sprite.texture == nullptr) {
                return;
            }
            pose.timer -= deltaTime;
            sprite.uvRect = vertex::frameRect(*sprite.texture, animation.frameSize,
                                              animation.column, pose.row);
        });
}
