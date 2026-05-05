#include <demo/uniformRegistry.h>

#include <algorithm>
#include <cmath>
#include <iostream>

using namespace demo;

static float Smoothstep(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static float BlendFactor(double row, double r0, double r1, Interp interp)
{
    if (r1 <= r0) return 0.0f;
    const float t = static_cast<float>((row - r0) / (r1 - r0));
    switch (interp)
    {
        case Interp::Step:       return 0.0f;
        case Interp::Linear:     return std::clamp(t, 0.0f, 1.0f);
        case Interp::Smoothstep: return Smoothstep(t);
    }
    return 0.0f;
}

UniformValue UniformEntry::Evaluate(double row) const
{
    if (keyframes.empty())
        return DefaultValue(type);

    const Keyframe* prev = nullptr;
    const Keyframe* next = nullptr;

    for (const auto& kf : keyframes)
    {
        if (kf.row <= row) prev = &kf;
        else if (!next)    next = &kf;
    }

    if (!prev) return keyframes.front().value;
    if (!next) return prev->value;

    const float t = BlendFactor(row, prev->row, next->row, prev->interp);

    return std::visit([t](const auto& a, const auto& b) -> UniformValue
    {
        using A = std::decay_t<decltype(a)>;
        using B = std::decay_t<decltype(b)>;

        if constexpr (std::is_same_v<A, B>)
        {
            if constexpr (std::is_same_v<A, float>)
                return a + t * (b - a);

            else if constexpr (std::is_same_v<A, std::array<float,2>> ||
                               std::is_same_v<A, std::array<float,3>> ||
                               std::is_same_v<A, std::array<float,4>>)
            {
                A out{};
                for (std::size_t i = 0; i < out.size(); ++i)
                    out[i] = a[i] + t * (b[i] - a[i]);
                return out;
            }
            else
                return a;
        }
        return a;
    }, prev->value, next->value);
}

UniformType UniformRegistry::DeduceType(GLenum glType)
{
    switch (glType)
    {
        case GL_FLOAT:      return UniformType::Float;
        case GL_FLOAT_VEC2: return UniformType::Vec2;
        case GL_FLOAT_VEC3: return UniformType::Vec3;
        case GL_FLOAT_VEC4: return UniformType::Vec4;
        case GL_INT:
        case GL_SAMPLER_2D: return UniformType::Int;
        case GL_BOOL:       return UniformType::Bool;
        default:            return UniformType::Float;
    }
}

void UniformRegistry::Introspect(uint32_t program)
{
    GLint count = 0;
    glGetProgramiv(program, GL_ACTIVE_UNIFORMS, &count);

    std::unordered_map<std::string, UniformEntry> next;

    for (GLint i = 0; i < count; ++i)
    {
        char    name[128] = {};
        GLsizei length    = 0;
        GLint   size      = 0;
        GLenum  glType    = GL_FLOAT;

        glGetActiveUniform(program, i, sizeof(name), &length, &size, &glType, name);

        if (length == 0) continue;

        const std::string uname(name, length);
        const UniformType type     = DeduceType(glType);
        const GLint       location = glGetUniformLocation(program, name);

        if (location < 0) continue; // built-in ou optimisé par le driver

        auto it = m_entries.find(uname);

        if (it != m_entries.end() && it->second.type == type)
        {
            it->second.location = location;
            next.emplace(uname, std::move(it->second));
        }
        else
        {
            if (it != m_entries.end())
                std::cout << "[Registry] Type changé pour : " << uname
                          << " – keyframes réinitialisées\n";
            else
                std::cout << "[Registry] Nouveau uniform : " << uname << '\n';

            UniformEntry entry;
            entry.name     = uname;
            entry.type     = type;
            entry.location = location;
            entry.keyframes.push_back({ 0.0, DefaultValue(type) });

            next.emplace(uname, std::move(entry));
        }
    }

    m_entries = std::move(next);
}

void UniformRegistry::BindEntry(const UniformEntry& entry, const UniformValue& value)
{
    std::visit([&](auto&& v)
    {
        using T = std::decay_t<decltype(v)>;

        if constexpr (std::is_same_v<T, float>)
            glUniform1f(entry.location, v);

        else if constexpr (std::is_same_v<T, std::array<float,2>>)
            glUniform2fv(entry.location, 1, v.data());

        else if constexpr (std::is_same_v<T, std::array<float,3>>)
            glUniform3fv(entry.location, 1, v.data());

        else if constexpr (std::is_same_v<T, std::array<float,4>>)
            glUniform4fv(entry.location, 1, v.data());

        else if constexpr (std::is_same_v<T, int>)
            glUniform1i(entry.location, v);

        else if constexpr (std::is_same_v<T, bool>)
            glUniform1i(entry.location, v ? 1 : 0);

    }, value);
}

void UniformRegistry::Bind(uint32_t program, double row) const
{
    glUseProgram(program);
    for (const auto& [name, entry] : m_entries)
    {
        if (entry.location < 0) continue;
        if (name == "iTime" || name == "resolution" || name == "texSize" ||
            name == "tex0") continue;
        BindEntry(entry, entry.Evaluate(row));
    }
}

void UniformRegistry::AddKeyframe(const std::string& name, double row,
                                  UniformValue value, Interp interp)
{
    auto* entry = Get(name);
    if (!entry) return;

    for (auto& kf : entry->keyframes)
    {
        if (kf.row == row) { kf.value = value; kf.interp = interp; return; }
    }

    entry->keyframes.push_back({ row, std::move(value), interp });
    SortKeyframes(name);
}

void UniformRegistry::RemoveKeyframe(const std::string& name, double row)
{
    auto* entry = Get(name);
    if (!entry) return;

    std::erase_if(entry->keyframes, [row](const Keyframe& kf){ return kf.row == row; });
}

void UniformRegistry::SortKeyframes(const std::string& name)
{
    auto* entry = Get(name);
    if (!entry) return;

    std::sort(entry->keyframes.begin(), entry->keyframes.end(),
              [](const Keyframe& a, const Keyframe& b){ return a.row < b.row; });
}

UniformEntry* UniformRegistry::Get(const std::string& name)
{
    auto it = m_entries.find(name);
    return it != m_entries.end() ? &it->second : nullptr;
}

const UniformEntry* UniformRegistry::Get(const std::string& name) const
{
    auto it = m_entries.find(name);
    return it != m_entries.end() ? &it->second : nullptr;
}