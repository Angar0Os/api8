#include <window.h>

#include <stdexcept>

using namespace core;

Window::Window(const WindowDescriptor& descriptor)
    : m_windowSize({descriptor.size.width, descriptor.size.height})
{
    if (!glfwInit())
    {
        throw std::runtime_error("Failed to init GLFW");
    }

    GLFWmonitor* monitor = nullptr;
    int width  = descriptor.size.width;
    int height = descriptor.size.height;

    if (descriptor.fullscreen)
    {
        monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        width  = mode->width;
        height = mode->height;

        glfwWindowHint(GLFW_RED_BITS,     mode->redBits);
        glfwWindowHint(GLFW_GREEN_BITS,   mode->greenBits);
        glfwWindowHint(GLFW_BLUE_BITS,    mode->blueBits);
        glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);

    m_window = glfwCreateWindow(width, height, descriptor.title.c_str(), monitor, nullptr);
    glfwSetWindowUserPointer(m_window, this);

    if (!m_window)
    {
        glfwTerminate();
        throw std::runtime_error("Failed to create window");
    }

    glfwMakeContextCurrent(m_window);

    glewExperimental = true;
    if (glewInit() != GLEW_OK)
    {
        glfwDestroyWindow(m_window);
        glfwTerminate();
    }

    glfwSetWindowSizeCallback(m_window, [](GLFWwindow* window, int w, int h) {
        glViewport(0, 0, w, h);
        auto* self = reinterpret_cast<Window*>(glfwGetWindowUserPointer(window));
        self->m_windowSize = { w, h };
    });

    glfwSetKeyCallback(m_window, s_KeyCallback);
}

Window::~Window()
{
    glfwDestroyWindow(m_window);
}

bool Window::SwapBuffers() const
{
    glfwSwapBuffers(m_window);
    glfwPollEvents();

    return !glfwWindowShouldClose(m_window);
}

void Window::s_KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);

    if (key == GLFW_KEY_F11 && action == GLFW_PRESS)
        reinterpret_cast<Window*>(glfwGetWindowUserPointer(window))->FullScreenMode(window);
};

void Window::FullScreenMode(GLFWwindow* window)
{
    GLFWmonitor* temp_monitor;

    temp_monitor = glfwGetPrimaryMonitor();

    if (temp_monitor != NULL)
    {
        const GLFWvidmode* mode = glfwGetVideoMode(temp_monitor);

        glfwSetWindowMonitor(window, temp_monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
        glViewport(0, 0, mode->width, mode->height);
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);

        int w, h;
        glfwGetWindowSize(window, &w, &h);

        m_windowSize.height = h;
        m_windowSize.width  = w;
    }
}