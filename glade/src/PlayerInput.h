#pragma once

namespace vertex {
class Registry;
class Window;
}

struct PlayerActions {
    bool melee{false};
    bool ranged{false};
    bool running{false};
};

PlayerActions playerInput(vertex::Registry& registry, vertex::Window& window,
                          float walkSpeed, float runSpeed);
