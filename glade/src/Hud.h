#pragma once

#include <vertex/types.h>

#include <glm/vec2.hpp>

#include "KeyPress.h"

namespace vertex {
class Renderer;
class Texture;
class Window;
struct BitmapFont;
}

struct Health;

void drawHearts(vertex::Renderer& renderer, vertex::Texture& hearts, const Health& health,
                glm::vec2 uiSize);

class GameOverScreen {
public:
    bool respawnRequested(vertex::Window& window, glm::vec2 uiSize);
    void draw(vertex::Renderer& renderer, const vertex::BitmapFont& font,
              vertex::Texture& panel, glm::vec2 uiSize) const;

private:
    KeyPress mEnter{vertex::Key::Enter};
    bool mMouseWasDown{false};
    bool mHovered{false};
};
