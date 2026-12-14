#include "Hud.h"

#include <vertex/Renderer.h>
#include <vertex/Text.h>
#include <vertex/Texture.h>
#include <vertex/Window.h>

#include <algorithm>
#include <cmath>

#include "GameComponents.h"

namespace {

constexpr int kHeartCount = 5;
constexpr int kQuartersPerHeart = 4;
constexpr glm::ivec2 kHeartSize{16, 16};
constexpr float kMargin = 6.0f;

constexpr glm::vec2 kButtonSize{80.0f, 20.0f};
constexpr float kTitleScale = 3.0f;

vertex::Rect buttonRect(glm::vec2 uiSize) {
    const glm::vec2 center = uiSize * 0.5f + glm::vec2{0.0f, 20.0f};
    return {center - kButtonSize * 0.5f, kButtonSize};
}

bool contains(const vertex::Rect& rect, glm::vec2 point) {
    return point.x >= rect.position.x && point.x < rect.position.x + rect.size.x &&
           point.y >= rect.position.y && point.y < rect.position.y + rect.size.y;
}

}

void drawHearts(vertex::Renderer& renderer, vertex::Texture& hearts, const Health& health,
                glm::vec2 uiSize) {
    const float healthPerHeart = static_cast<float>(health.max) / kHeartCount;
    const glm::vec2 heartSize{kHeartSize};
    const glm::vec2 start{uiSize.x - kMargin - heartSize.x * kHeartCount, kMargin};

    for (int i = 0; i < kHeartCount; ++i) {
        const float inThisHeart =
            std::clamp(health.current - i * healthPerHeart, 0.0f, healthPerHeart);
        const int quarters =
            static_cast<int>(std::ceil(inThisHeart / healthPerHeart * kQuartersPerHeart));
        renderer.drawSprite(hearts, start + glm::vec2{heartSize.x * i, 0.0f}, heartSize,
                            vertex::frameRect(hearts, kHeartSize, quarters, 0));
    }
}

bool GameOverScreen::respawnRequested(vertex::Window& window, glm::vec2 uiSize) {
    const vertex::Dimensions windowSize = window.size();
    const glm::vec2 cursor =
        window.cursorPosition() / glm::vec2{windowSize.width, windowSize.height} * uiSize;
    mHovered = contains(buttonRect(uiSize), cursor);

    const bool mouseDown = window.isMouseDown(vertex::MouseButton::Left);
    const bool clicked = mouseDown && !mMouseWasDown && mHovered;
    mMouseWasDown = mouseDown;

    const bool enterPressed = mEnter.pressed(window);
    return clicked || enterPressed;
}

void GameOverScreen::draw(vertex::Renderer& renderer, const vertex::BitmapFont& font,
                          vertex::Texture& panel, glm::vec2 uiSize) const {
    const glm::vec4 fullUv{0.0f, 0.0f, 1.0f, 1.0f};
    renderer.drawSprite(panel, {0.0f, 0.0f}, uiSize, fullUv, {0.0f, 0.0f, 0.0f, 0.6f});

    const char* title = "GAME OVER";
    const glm::vec2 titleSize = vertex::measureText(font, title, kTitleScale);
    const glm::vec2 titlePosition =
        uiSize * 0.5f - titleSize * 0.5f - glm::vec2{0.0f, 20.0f};
    vertex::drawText(renderer, font, title, titlePosition, kTitleScale,
                     {0.9f, 0.2f, 0.2f, 1.0f});

    const vertex::Rect button = buttonRect(uiSize);
    const glm::vec4 buttonColor =
        mHovered ? glm::vec4{0.35f, 0.6f, 0.3f, 1.0f} : glm::vec4{0.2f, 0.4f, 0.2f, 1.0f};
    renderer.drawSprite(panel, button.position, button.size, fullUv, buttonColor);

    const char* label = "Respawn";
    const glm::vec2 labelSize = vertex::measureText(font, label);
    vertex::drawText(renderer, font, label,
                     button.position + (button.size - labelSize) * 0.5f);
}
