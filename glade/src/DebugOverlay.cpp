#include "DebugOverlay.h"

#include <cstdio>

#include <vertex/Renderer.h>
#include <vertex/Text.h>
#include <vertex/Window.h>

namespace {

constexpr float kRefreshSeconds = 0.5f;
constexpr glm::vec2 kPosition{6.0f, 6.0f};
constexpr glm::vec2 kPadding{3.0f, 3.0f};

}

void DebugOverlay::update(vertex::Window& window, float frameSeconds) {
    const bool toggleDown = window.isKeyDown(vertex::Key::F3);
    if (toggleDown && !mToggleWasDown) {
        mVisible = !mVisible;
    }
    mToggleWasDown = toggleDown;

    mElapsed += frameSeconds;
    ++mFrames;
    if (mElapsed >= kRefreshSeconds) {
        mFps = mFrames / mElapsed;
        mFrameMs = mElapsed * 1000.0f / mFrames;
        mElapsed = 0.0f;
        mFrames = 0;
    }
}

void DebugOverlay::draw(vertex::Renderer& renderer, const vertex::BitmapFont& font,
                        vertex::Texture& panel, const DebugStats& stats) const {
    if (!mVisible) {
        return;
    }
    char text[192];
    std::snprintf(text, sizeof(text),
                  "FPS %.0f (%.2f ms)\nDraw calls %d\nEntities %zu\n"
                  "Checks %zu (%s)\nTile %d, %d",
                  mFps, mFrameMs, stats.drawCalls, stats.entities, stats.collisionChecks,
                  stats.broadPhase, stats.playerTile.x, stats.playerTile.y);

    const glm::vec2 textSize = vertex::measureText(font, text);
    renderer.drawSprite(panel, kPosition - kPadding, textSize + kPadding * 2.0f,
                        {0.0f, 0.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 0.6f});
    vertex::drawText(renderer, font, text, kPosition);
}
