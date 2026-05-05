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

    Texture tex(ASSETS_PATH "frenchBloodIntro.png");

    SoundTrack audio({ .tempo = 150.0f, .rowsPerBeat = 8.0 });
    audio.Load(ASSETS_PATH "api8raw.wav");

    demo::TrackConfig config{ .tempo = 150.0f, .rowsPerBeat = 8.0 };
    UniformSerializer::Load(registry, ASSETS_PATH "shader.uniforms", &config);
    audio.SetTempo(config.tempo);
    audio.SetRowsPerBeat(config.rowsPerBeat);

    fileWatcher.OnReload([&](uint32_t newShader)
    {
        registry.Introspect(newShader);
        UniformSerializer::Load(registry, ASSETS_PATH "shader.uniforms");
    });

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

        const auto winSize = window.GetWindowSize();

        glUseProgram(renderer.m_shader);
        tex.Bind(0);
        glUniform1i(glGetUniformLocation(renderer.m_shader, "tex0"),    0);
        glUniform1i(glGetUniformLocation(renderer.m_shader, "useTex0"), 1);
        glUniform2f(glGetUniformLocation(renderer.m_shader, "resolution"),
                    static_cast<float>(winSize.width),
                    static_cast<float>(winSize.height));
        glUniform2f(glGetUniformLocation(renderer.m_shader, "texSize"),
                    static_cast<float>(tex.GetWidth()),
                    static_cast<float>(tex.GetHeight()));
        glUniform1f(glGetUniformLocation(renderer.m_shader, "iTime"),
                    static_cast<float>(audio.GetTime()));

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