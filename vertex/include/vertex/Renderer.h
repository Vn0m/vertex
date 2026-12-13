#pragma once

#include <glm/glm.hpp>
#include "Camera.h"
#include "Texture.h"
#include <array>
#include <cstddef>
#include <memory>
#include <vector>

namespace vertex {

class Shader;

class Renderer {
public:
    Renderer();
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool init();

    void clear(const glm::vec4& color);

    void begin(const Camera& camera);
    // do not const tex because bind for texture is not const
    void drawSprite(Texture& tex, glm::vec2 pos, glm::vec2 size, glm::vec4 uvRect,
                    glm::vec4 tint = glm::vec4(1.0f));
    // rotation is in radians, around the sprite's centre
    void drawSprite(Texture& tex, glm::vec2 pos, glm::vec2 size, glm::vec4 uvRect,
                    glm::vec4 tint, float rotation);
    void end();

    int drawCalls() const {
        return mDrawCalls;
    }

    int spritesDrawn() const {
        return mSpritesDrawn;
    }

    void setViewport(int width, int height);

    void setDepth(float depth) {
        mDepth = depth;
    }

    void setDepthWrite(bool enabled);

    enum class BlendMode { Alpha, Additive };
    void setBlendMode(BlendMode mode);

private:
    struct RenderVertex {
        glm::vec3 position;
        glm::vec2 uv;
        glm::vec4 color;
    };

    // sprites per batch
    static constexpr std::size_t kMaxSprites = 10000;

    bool visible(glm::vec2 min, glm::vec2 max) const;
    void pushQuad(Texture& tex, const std::array<glm::vec2, 4>& corners, glm::vec4 uvRect,
                  glm::vec4 tint);
    void flush();

    std::unique_ptr<Shader> mShader;
    // orthographic projection matrix mapping coordinates to normalized device coordinates
    glm::mat4 mProjection{1.0f};
    unsigned int mVao{0};
    unsigned int mVbo{0};
    unsigned int mEbo{0};

    std::vector<RenderVertex> mVertices;
    Texture* mTexture{nullptr};
    int mDrawCalls{0};
    int mSpritesDrawn{0};
    float mDepth{0.0f};
    glm::vec2 mViewMin{0.0f};
    glm::vec2 mViewMax{0.0f};
};

}
