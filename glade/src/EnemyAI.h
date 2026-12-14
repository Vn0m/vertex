#pragma once
#include <vertex/Entity.h>
namespace vertex {
class Registry;
class Tilemap;
}

// updates statemachine for each entity with an enemyAI component
// sets vloecity for frame
// call before update physics
// target is the player for now but could be set to any entity
void updateEnemies(vertex::Registry& registry, const vertex::Tilemap& map,
                   vertex::Entity target, float deltaTime);

// updates stationary ranged enemies; returns true if any fired this frame
bool updateTurrets(vertex::Registry& registry, vertex::Entity target);
