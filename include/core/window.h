#ifndef API8_DEMO_WINDOW_H
#define API8_DEMO_WINDOW_H
#pragma once

#include <string>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

namespace core
{
    struct WindowSize
    {
        int width;
        int height;
    };

    struct WindowDescriptor
    {
        WindowSize size;
        bool fullscreen;
        std::string title;
    };

    class Window
    {
    public:
        explicit Window(const WindowDescriptor& descriptor);
        ~Window() noexcept;

        [[nodiscard]] WindowSize GetWindowSize() const { return m_windowSize; };
        [[nodiscard]] GLFWwindow* GetHandle() const { return m_window; };
        [[nodiscard]] bool SwapBuffers() const;
    private:
        GLFWwindow* m_window;
        static void s_KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
        void FullScreenMode(GLFWwindow* window);

        WindowSize m_windowSize;
    };
}

#endif //API8_DEMO_WINDOW_H
