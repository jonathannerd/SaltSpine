#pragma once
#include "raylib.h"
#ifdef SALT_GLFW_INPUT
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif
namespace salt {
// Forward GLFW events to raylib unchanged. Latch very short clicks that start
// and end inside a single event poll, before raylib compares its snapshots.
struct Buttons {
    bool down = false, up = false, guard = false;
    static inline bool pressed = false, released = false, right = false;
#ifdef SALT_GLFW_INPUT
    static inline GLFWmousebuttonfun previous = nullptr;
    static void callback(GLFWwindow *w, int button, int action, int mods) {
        if (previous)
            previous(w, button, action, mods);
        pressed |= button == 0 && action == GLFW_PRESS;
        released |= button == 0 && action == GLFW_RELEASE;
        right |= button == 1 && action == GLFW_PRESS;
    }
#endif
    static void listen() {
#ifdef SALT_GLFW_INPUT
        if (auto window = glfwGetCurrentContext())
            previous = glfwSetMouseButtonCallback(window, callback);
#endif
    }
    static Buttons poll() {
        Buttons events{pressed || IsMouseButtonPressed(0), released || IsMouseButtonReleased(0),
                       right || IsMouseButtonPressed(1)};
        pressed = released = right = false;
        return events;
    }
};
} // namespace salt
