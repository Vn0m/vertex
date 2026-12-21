#pragma once

#include <vertex/Entity.h>

namespace vertex {
class Registry;
}

void startAttackPose(vertex::Registry& registry, vertex::Entity entity);
void updateAttackPoses(vertex::Registry& registry, float deltaTime);
