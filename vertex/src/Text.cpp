#include "vertex/Text.h"

#include <algorithm>

#include "vertex/Renderer.h"
#include "vertex/Texture.h"

namespace vertex {

glm::vec2 measureText(const BitmapFont& font, std::string_view text, float scale) {
    int longestLine = 0;
    int currentLine = 0;
    int lines = text.empty() ? 0 : 1;
    for (const char c : text) {
        if (c == '\n') {
            ++lines;
            currentLine = 0;
        } else {
            ++currentLine;
            longestLine = std::max(longestLine, currentLine);
        }
    }
    const float lineHeight = static_cast<float>(font.glyphSize.y + font.lineGap);
    return glm::vec2{longestLine * font.glyphSize.x,
                     lines * lineHeight - (lines > 0 ? font.lineGap : 0)} *
           scale;
}

void drawText(Renderer& renderer, const BitmapFont& font, std::string_view text,
              glm::vec2 position, float scale, glm::vec4 color) {
    if (font.texture == nullptr || font.columns <= 0) {
        return;
    }
    const int rows = font.texture->getDimensions().height / font.glyphSize.y;
    const int glyphCount = font.columns * rows;
    const glm::vec2 glyphSize = glm::vec2{font.glyphSize} * scale;

    glm::vec2 pen = position;
    for (const char c : text) {
        if (c == '\n') {
            pen.x = position.x;
            pen.y += glyphSize.y + font.lineGap * scale;
            continue;
        }
        const int index = static_cast<unsigned char>(c) - font.firstChar;
        if (c != ' ' && index >= 0 && index < glyphCount) {
            const glm::vec4 uv = frameRect(*font.texture, font.glyphSize,
                                           index % font.columns, index / font.columns);
            renderer.drawSprite(*font.texture, pen, glyphSize, uv, color);
        }
        pen.x += glyphSize.x;
    }
}

}
