#include <editor/editor.h>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <GLFW/glfw3.h>

using namespace editor;

Editor::Editor(GLFWwindow* window)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 450");
}

Editor::~Editor() noexcept
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void Editor::Begin()
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void Editor::End()
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void Editor::Draw(demo::UniformRegistry& registry, Transport& transport, demo::SoundTrack& audio)
{
    ImGui::SetNextWindowPos({ 0, 0 }, ImGuiCond_Once);
    ImGui::SetNextWindowSize({ 250, 200 }, ImGuiCond_Once);
    DrawTransport(transport, audio);

    ImGui::SetNextWindowPos({ 0, 210 }, ImGuiCond_Once);
    ImGui::SetNextWindowSize({ 250, 300 }, ImGuiCond_Once);
    DrawInspector(registry);

    ImGui::SetNextWindowPos({ 0, 520 }, ImGuiCond_Once);
    ImGui::SetNextWindowSize({ 960, 200 }, ImGuiCond_Once);
    DrawTimeline(registry, transport, audio);
}

void Editor::DrawTransport(Transport& transport, demo::SoundTrack& audio)
{
    ImGui::Begin("Transport");

    ImGui::Text("Row: %.2f", transport.row);
    ImGui::Text("Time: %.2f s", audio.GetTime());
    ImGui::Separator();

    if (ImGui::Button(transport.playing ? "Pause" : "Play"))
        transport.TogglePlay(audio);

    ImGui::SameLine();

    if (ImGui::Button("|<"))
        transport.Rewind(audio);

    ImGui::SameLine();

    QWORD  byteLen   = BASS_ChannelGetLength(audio.m_stream, BASS_POS_BYTE);
    double seconds   = BASS_ChannelBytes2Seconds(audio.m_stream, byteLen);
    float  totalRows = static_cast<float>(seconds * audio.GetRowRate());

    float row = static_cast<float>(transport.row);
    ImGui::SetNextItemWidth(200.0f);
    if (ImGui::SliderFloat("##seek", &row, 0.0f, totalRows))
        transport.Seek(audio, static_cast<double>(row));

    ImGui::Separator();

    float tempo = audio.GetTempo();
    ImGui::SetNextItemWidth(120.0f);
    if (ImGui::InputFloat("Tempo (BPM)", &tempo, 1.0f, 5.0f, "%.1f"))
        audio.SetTempo(std::max(1.0f, tempo));

    double rpb = audio.GetRowsPerBeat();
    ImGui::SetNextItemWidth(120.0f);
    if (ImGui::InputDouble("Rows/Beat", &rpb, 1.0, 2.0, "%.1f"))
        audio.SetRowsPerBeat(std::max(1.0, rpb));

    ImGui::Text("RowRate: %.2f rows/s", audio.GetRowRate());

    ImGui::End();
}

void Editor::DrawTimeline(demo::UniformRegistry& registry, Transport& transport, demo::SoundTrack& audio)
{
    static float s_zoom         = 1.0f;
    static float s_scroll       = 0.0f;
    static bool  s_draggingHead = false;

    QWORD  byteLen   = BASS_ChannelGetLength(audio.m_stream, BASS_POS_BYTE);
    double seconds   = BASS_ChannelBytes2Seconds(audio.m_stream, byteLen);
    float  totalRows = static_cast<float>(seconds * audio.GetRowRate());

    ImGui::Begin("Timeline");

    ImGui::Text("Zoom:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100.0f);
    ImGui::SliderFloat("##zoom", &s_zoom, 0.1f, 8.0f, "%.1fx");
    ImGui::SameLine();
    if (ImGui::Button("Reset")) { s_zoom = 1.0f; s_scroll = 0.0f; }

    const float rowWidth    = 8.0f * s_zoom;
    const float trackHeight = 24.0f;
    const float totalW      = totalRows * rowWidth;

    {
        const ImVec2 rulerPos = ImGui::GetCursorScreenPos();
        const float  rulerW   = ImGui::GetContentRegionAvail().x;
        ImDrawList*  draw     = ImGui::GetWindowDrawList();

        draw->AddRectFilled(rulerPos, { rulerPos.x + rulerW, rulerPos.y + 16.0f },
                            IM_COL32(30, 30, 30, 255));

        for (float r = 0.0f; r <= totalRows; r += 16.0f)
        {
            const float x = rulerPos.x + r * rowWidth - s_scroll;
            if (x < rulerPos.x || x > rulerPos.x + rulerW) continue;
            draw->AddLine({ x, rulerPos.y }, { x, rulerPos.y + 16.0f },
                          IM_COL32(100, 100, 100, 255));
            char label[16];
            snprintf(label, sizeof(label), "%.0f", r);
            draw->AddText({ x + 2.0f, rulerPos.y + 2.0f },
                          IM_COL32(180, 180, 180, 255), label);
        }

        ImGui::InvisibleButton("##ruler", { rulerW, 16.0f });
        if (ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            const float mouseX = std::clamp(
                ImGui::GetIO().MousePos.x - rulerPos.x + s_scroll,
                0.0f, totalW
            );
            transport.Seek(audio, static_cast<double>(mouseX / rowWidth));
        }
    }

    ImGui::Separator();

    ImGui::BeginChild("##tracks", { 0, 0 }, false,
                      ImGuiWindowFlags_HorizontalScrollbar |
                      ImGuiWindowFlags_NoScrollWithMouse);

    if (ImGui::IsWindowHovered())
    {
        const float wheel = ImGui::GetIO().MouseWheel;
        if (ImGui::GetIO().KeyCtrl && wheel != 0.0f)
        {
            const float mouseX     = ImGui::GetIO().MousePos.x - ImGui::GetWindowPos().x;
            const float rowAtMouse = (mouseX + s_scroll) / rowWidth;
            s_zoom   = std::clamp(s_zoom * (wheel > 0 ? 1.15f : 0.87f), 0.1f, 8.0f);
            s_scroll = std::max(0.0f, rowAtMouse * (8.0f * s_zoom) - mouseX);
        }
        else if (wheel != 0.0f)
            s_scroll = std::max(0.0f, s_scroll - wheel * 40.0f);
    }


    if (ImGui::GetScrollX() != s_scroll)
        s_scroll = ImGui::GetScrollX();

    ImGui::SetScrollX(s_scroll);

    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
        s_draggingHead = false;

    const ImVec2 mouse      = ImGui::GetIO().MousePos;
    const bool   leftClick  = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    const bool   rightClick = ImGui::IsMouseClicked(ImGuiMouseButton_Right);

    int trackIdx = 0;
    for (auto& [name, entry] : registry.Entries())
    {
        ImGui::PushID(trackIdx++);

        ImGui::Text("%-20s", name.c_str());
        ImGui::SameLine();

        const ImVec2 trackPos = ImGui::GetCursorScreenPos();
        const float  trackW   = std::max(totalW, ImGui::GetContentRegionAvail().x);
        ImDrawList*  draw     = ImGui::GetWindowDrawList();

        draw->AddRectFilled(trackPos,
                            { trackPos.x + trackW, trackPos.y + trackHeight },
                            IM_COL32(40, 40, 40, 255));

        bool hitKf = false;
        for (const auto& kf : entry.keyframes)
        {
            const float  x     = trackPos.x + static_cast<float>(kf.row) * rowWidth;
            const ImVec2 kfMin = { x - 4.0f, trackPos.y + 2.0f };
            const ImVec2 kfMax = { x + 4.0f, trackPos.y + trackHeight - 2.0f };

            const bool selected = (name == m_selectedUniform && kf.row == m_selectedRow);
            draw->AddRectFilled(kfMin, kfMax,
                selected ? IM_COL32(255, 200, 0, 255) : IM_COL32(100, 180, 255, 255));

            const bool over = mouse.x >= kfMin.x && mouse.x <= kfMax.x &&
                              mouse.y >= kfMin.y && mouse.y <= kfMax.y;
            if (over)
            {
                hitKf = true;
                draw->AddRect(kfMin, kfMax, IM_COL32(255, 255, 255, 180));
                if (leftClick)
                {
                    m_selectedUniform = name;
                    m_selectedRow     = kf.row;
                }
            }
        }

        const float  cursorX = trackPos.x + static_cast<float>(transport.row) * rowWidth;
        const ImVec2 headMin = { cursorX - 4.0f, trackPos.y };
        const ImVec2 headMax = { cursorX + 4.0f, trackPos.y + trackHeight };

        draw->AddLine({ cursorX, trackPos.y },
                      { cursorX, trackPos.y + trackHeight },
                      IM_COL32(255, 80, 80, 255), 2.0f);

        const bool overHead = mouse.x >= headMin.x && mouse.x <= headMax.x &&
                              mouse.y >= headMin.y && mouse.y <= headMax.y;

        if (!hitKf && overHead && leftClick)
            s_draggingHead = true;

        if (s_draggingHead)
        {
            const float dragX = std::clamp(mouse.x - trackPos.x + s_scroll, 0.0f, totalW);
            transport.Seek(audio, static_cast<double>(dragX / rowWidth));
        }

        ImGui::SetCursorScreenPos(trackPos);
        ImGui::InvisibleButton("##track", { trackW, trackHeight });

        if (!hitKf && !s_draggingHead && rightClick && ImGui::IsItemHovered())
        {
            const float  mouseX = mouse.x - trackPos.x + s_scroll;
            const double newRow = static_cast<double>(mouseX / rowWidth);
            registry.AddKeyframe(name, newRow, entry.Evaluate(transport.row));
            m_selectedUniform = name;
            m_selectedRow     = newRow;
        }

        ImGui::SetCursorScreenPos({ trackPos.x, trackPos.y + trackHeight + 2.0f });
        ImGui::Dummy({ trackW, 0.0f });

        ImGui::PopID();
    }

    ImGui::EndChild();
    ImGui::End();
}

void Editor::DrawInspector(demo::UniformRegistry& registry)
{
    ImGui::Begin("Inspector");

    if (m_selectedUniform.empty())
    {
        ImGui::Text("No keyframe selected.");
        ImGui::End();
        return;
    }

    auto* entry = registry.Get(m_selectedUniform);
    if (!entry) { ImGui::End(); return; }

    ImGui::Text("Uniform: %s", m_selectedUniform.c_str());

    double newRow = m_selectedRow;
    ImGui::SetNextItemWidth(120.0f);
    if (ImGui::InputDouble("Row", &newRow, 1.0, 8.0, "%.2f"))
    {
        if (newRow != m_selectedRow && newRow >= 0.0)
        {
            demo::Keyframe* kf = nullptr;
            for (auto& k : entry->keyframes)
                if (k.row == m_selectedRow) { kf = &k; break; }

            if (kf)
            {
                const auto value  = kf->value;
                const auto interp = kf->interp;
                registry.RemoveKeyframe(m_selectedUniform, m_selectedRow);
                registry.AddKeyframe(m_selectedUniform, newRow, value, interp);
                m_selectedRow = newRow;
            }
        }
    }
    ImGui::Separator();

    demo::Keyframe* kf = nullptr;
    for (auto& k : entry->keyframes)
        if (k.row == m_selectedRow) { kf = &k; break; }

    if (!kf) { ImGui::Text("Keyframe not found."); ImGui::End(); return; }

    const char* interpNames[] = { "Step", "Linear", "Smoothstep" };
    int interpIdx = static_cast<int>(kf->interp);
    if (ImGui::Combo("Interpolation", &interpIdx, interpNames, 3))
        kf->interp = static_cast<demo::Interp>(interpIdx);

    ImGui::Separator();

    std::visit([&](auto&& v)
    {
        using T = std::decay_t<decltype(v)>;

        if constexpr (std::is_same_v<T, float>)
            ImGui::DragFloat("Value", &std::get<float>(kf->value), 0.01f);

        else if constexpr (std::is_same_v<T, std::array<float, 2>>)
            ImGui::DragFloat2("Value", std::get<std::array<float,2>>(kf->value).data(), 0.01f);

        else if constexpr (std::is_same_v<T, std::array<float, 3>>)
            ImGui::ColorEdit3("Value", std::get<std::array<float,3>>(kf->value).data());

        else if constexpr (std::is_same_v<T, std::array<float, 4>>)
            ImGui::ColorEdit4("Value", std::get<std::array<float,4>>(kf->value).data());

        else if constexpr (std::is_same_v<T, int>)
            ImGui::DragInt("Value", &std::get<int>(kf->value));

        else if constexpr (std::is_same_v<T, bool>)
        {
            bool b = std::get<bool>(kf->value);
            if (ImGui::Checkbox("Value", &b))
                kf->value = b;
        }
    }, kf->value);

    ImGui::Separator();

    if (ImGui::Button("Add keyframe at current row"))
        registry.AddKeyframe(m_selectedUniform, m_selectedRow,
                             entry->Evaluate(m_selectedRow));

    ImGui::SameLine();

    if (ImGui::Button("Delete keyframe"))
    {
        registry.RemoveKeyframe(m_selectedUniform, m_selectedRow);
        m_selectedUniform.clear();
        m_selectedRow = -1.0;
    }

    ImGui::End();
}