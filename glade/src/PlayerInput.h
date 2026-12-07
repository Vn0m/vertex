#pragma once

namespace vertex {
class Registry;
class Window;
}

void playerInput(vertex::Registry& registry, vertex::Window& window, float speed);
void playerAttack(vertex::Registry& registry, vertex::Window& window);
