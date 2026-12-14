#pragma once

#include <string>

#include "vertex/types.h"
#include "vertex/KeyCodes.h"
struct GLFWwindow;

namespace vertex {

class Window {
public:
    Window() = default;
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool create(const Dimensions& dimensions, const std::string& title);

    Dimensions framebufferSize() const;
    Dimensions size() const;
    void setVsync(bool enabled);

    void pollEvents();
    void swapBuffers();

    bool isKeyDown(Key key);
    bool isMouseDown(MouseButton button);
    glm::vec2 cursorPosition() const;
    bool shouldClose() const;

    double time() const;

private:
    bool tryCreate(const Dimensions& dimensions, const std::string& title);
    void destroy();

    GLFWwindow* mWindowPtr{nullptr};
};

}
