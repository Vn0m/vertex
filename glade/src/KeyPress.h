#pragma once

#include <vertex/KeyCodes.h>
#include <vertex/Window.h>

class KeyPress {
public:
    explicit KeyPress(vertex::Key key) : mKey(key) {}

    bool pressed(vertex::Window& window) {
        const bool down = window.isKeyDown(mKey);
        const bool justPressed = down && !mWasDown;
        mWasDown = down;
        return justPressed;
    }

private:
    vertex::Key mKey;
    bool mWasDown{false};
};
