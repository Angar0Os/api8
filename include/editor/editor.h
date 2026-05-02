#ifndef API8_DEMO_EDITOR_H
#define API8_DEMO_EDITOR_H
#pragma once

#include <string>
#include <demo/uniformRegistry.h>
#include <editor/transport.h>

struct GLFWwindow;

namespace editor
{
    class Editor
    {
    public:
        explicit Editor(GLFWwindow* window);
        ~Editor() noexcept;

        void Begin();
        void End();
        void Draw(demo::UniformRegistry& registry, Transport& transport, demo::SoundTrack& audio);

    private:
        void DrawTransport(Transport& transport, demo::SoundTrack& audio);
        void DrawTimeline(demo::UniformRegistry& registry, Transport& transport, demo::SoundTrack& audio);
        void DrawInspector(demo::UniformRegistry& registry);

        std::string m_selectedUniform;
        double      m_selectedRow = -1.0;
    };
}

#endif //API8_DEMO_EDITOR_H
