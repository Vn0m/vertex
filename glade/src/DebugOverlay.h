#pragma once

#include <cstddef>

#include <glm/vec2.hpp>

namespace vertex {
class Renderer;
class Texture;
class Window;
struct BitmapFont;
}

struct DebugStats {
    int drawCalls{0};
    std::size_t entities{0};
    std::size_t collisionChecks{0};
    const char* broadPhase{""};
    glm::ivec2 playerTile{0};
};

class DebugOverlay {
public:
    void update(vertex::Window& window, float frameSeconds);
    void draw(vertex::Renderer& renderer, const vertex::BitmapFont& font,
              vertex::Texture& panel, const DebugStats& stats) const;

private:
    bool mVisible{true};
    bool mToggleWasDown{false};
    float mElapsed{0.0f};
    int mFrames{0};
    float mFps{0.0f};
    float mFrameMs{0.0f};
};
