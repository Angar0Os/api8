#include <window.h>
#include <graphics/renderer.h>
#include <graphics/texture.h>
#include <core/shader.h>
#include <core/file.h>
#include <demo/uniformRegistry.h>
#include <demo/uniformSerializer.h>
#include <demo/soundTrack.h>

#ifndef DEMO_RELEASE
#include <editor/editor.h>
#include <editor/transport.h>
#endif

#include <GL/glew.h>
#include <GLFW/glfw3.h>

using namespace core;
using namespace graphics;
using namespace demo;

int main()
{
    const WindowDescriptor desc {
        .size       = {960, 720},
        .fullscreen = false,
        .title      = "Api8-demo"
    };

    Window window(desc);

    const auto vs = CreateShader(ASSETS_PATH "shader.vs");
    const auto fs = CreateShader(ASSETS_PATH "shader.fs");
    if (!vs || !fs) return -1;

    Renderer        renderer(window, *vs, *fs);
    UniformRegistry registry;
    File            fileWatcher(vs->path, fs->path);

    registry.Introspect(renderer.m_shader);
    UniformSerializer::Load(registry, ASSETS_PATH "shader.uniforms");

    fileWatcher.OnReload([&](uint32_t newShader)
    {
        renderer.SetShader(newShader, window);
        registry.Introspect(newShader);
    });

    Texture tex(ASSETS_PATH "test.png");

    SoundTrack audio({ .tempo = 150.0f, .rowsPerBeat = 8.0 });
    audio.Load(ASSETS_PATH "test.wav");

#ifndef DEMO_RELEASE
    editor::Editor    editor(window.GetHandle());
    editor::Transport transport;
#endif

    bool ctrlSWasPressed = false;

    do
    {
#ifndef DEMO_RELEASE
        transport.Update(audio);
        const double row = transport.row;
#else
        const double row = audio.GetRow();
#endif

        tex.Bind(0);
        glUniform1i(glGetUniformLocation(renderer.m_shader, "tex0"),    0);
        glUniform1i(glGetUniformLocation(renderer.m_shader, "useTex0"), 1);

        registry.Bind(renderer.m_shader, row);
        renderer.Render();
        fileWatcher.Update(renderer, window, static_cast<float>(audio.GetTime()));

#ifndef DEMO_RELEASE
        editor.Begin();
        editor.Draw(registry, transport, audio);
        editor.End();

        const bool ctrlS = glfwGetKey(window.GetHandle(), GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS &&
                           glfwGetKey(window.GetHandle(), GLFW_KEY_S)            == GLFW_PRESS;

        if (ctrlS && !ctrlSWasPressed)
            UniformSerializer::Save(registry, ASSETS_PATH "shader.uniforms",
            { .tempo = audio.GetTempo(), .rowsPerBeat = audio.GetRowsPerBeat() });

        ctrlSWasPressed = ctrlS;
#endif

        glfwPollEvents();

    } while (window.SwapBuffers());

    return 0;
}