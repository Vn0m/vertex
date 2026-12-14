#pragma once

#include <string_view>

#include <glm/glm.hpp>

namespace vertex {

class Renderer;
class Texture;

struct BitmapFont {
    Texture* texture{nullptr};
    glm::ivec2 glyphSize{8};
    int columns{1};
    char firstChar{' '};
    int lineGap{0};
};

glm::vec2 measureText(const BitmapFont& font, std::string_view text, float scale = 1.0f);

void drawText(Renderer& renderer, const BitmapFont& font, std::string_view text,
              glm::vec2 position, float scale = 1.0f, glm::vec4 color = glm::vec4{1.0f});

}
