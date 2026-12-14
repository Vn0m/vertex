#pragma once

namespace vertex {
class Registry;
class Window;
}

void playerInput(vertex::Registry& registry, vertex::Window& window, float walkSpeed,
                 float runSpeed);
