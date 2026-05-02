#include <demo/uniformRegistry.h>

#include <iostream>
#include <algorithm>

using namespace demo;

static float Lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

static float Smooth(float a, float b, float t)
{
    t = t * t * (3.0f - 2.0f * t);
    return Lerp(a, b, t);
}

static float ApplyInterp(float a, float b, float t, Interp interp)
{
    switch (interp)
    {
        case Interp::Step:       return t >= 1.0f ? b : a;
        case Interp::Linear:     return Lerp(a, b, t);
        case Interp::Smoothstep: return Smooth(a, b, t);
    }
    return a;
}

UniformValue UniformEntry::Evaluate(double row) const
{
    if (keyframes.empty())
        return DefaultValue(type);

    if (row <= keyframes.front().row)
        return keyframes.front().value;

    if (row >= keyframes.back().row)
        return keyframes.back().value;

    for (size_t i = 0; i + 1 < keyframes.size(); ++i)
    {
        const auto& k0 = keyframes[i];
        const auto& k1 = keyframes[i + 1];

        if (row >= k0.row && row < k1.row)
        {
            const float t = static_cast<float>(
                (row - k0.row) / (k1.row - k0.row)
            );

            return std::visit([&](auto&& v0) -> UniformValue
            {
                using T = std::decay_t<decltype(v0)>;
                const auto& v1 = std::get<T>(k1.value);

                if constexpr (std::is_same_v<T, float>)
                    return ApplyInterp(v0, v1, t, k0.interp);

                else if constexpr (std::is_same_v<T, std::array<float, 2>>)
                    return std::array<float, 2>{
                        ApplyInterp(v0[0], v1[0], t, k0.interp),
                        ApplyInterp(v0[1], v1[1], t, k0.interp)
                    };

                else if constexpr (std::is_same_v<T, std::array<float, 3>>)
                    return std::array<float, 3>{
                        ApplyInterp(v0[0], v1[0], t, k0.interp),
                        ApplyInterp(v0[1], v1[1], t, k0.interp),
                        ApplyInterp(v0[2], v1[2], t, k0.interp)
                    };

                else if constexpr (std::is_same_v<T, std::array<float, 4>>)
                    return std::array<float, 4>{
                        ApplyInterp(v0[0], v1[0], t, k0.interp),
                        ApplyInterp(v0[1], v1[1], t, k0.interp),
                        ApplyInterp(v0[2], v1[2], t, k0.interp),
                        ApplyInterp(v0[3], v1[3], t, k0.interp)
                    };

                else if constexpr (std::is_same_v<T, int>)
                    return t >= 0.5f ? v1 : v0;

                else if constexpr (std::is_same_v<T, bool>)
                    return t >= 0.5f ? v1 : v0;

                return v0;
            }, k0.value);
        }
    }

    return keyframes.back().value;
}

void UniformRegistry::Introspect(uint32_t program)
{
    int count = 0;
    glGetProgramiv(program, GL_ACTIVE_UNIFORMS, &count);

    std::unordered_map<std::string, std::vector<Keyframe>> saved;
    for (auto& [name, entry] : m_entries)
        saved[name] = std::move(entry.keyframes);

    m_entries.clear();

    for (int i = 0; i < count; ++i)
    {
        char   nameBuf[256];
        int    length = 0;
        int    size   = 0;
        GLenum glType = 0;

        glGetActiveUniform(program, i, sizeof(nameBuf), &length, &size, &glType, nameBuf);

        const std::string name(nameBuf, length);

        if (name.starts_with("gl_")) continue;

        UniformEntry entry;
        entry.name     = name;
        entry.type     = DeduceType(glType);
        entry.location = glGetUniformLocation(program, nameBuf);

        if (auto it = saved.find(name); it != saved.end())
            entry.keyframes = std::move(it->second);

        std::cout << "Uniform found: " << name << " (location=" << entry.location << ")\n";
        m_entries[name] = std::move(entry);
    }
}

void UniformRegistry::Bind(uint32_t program, double row) const
{
    for (const auto& [name, entry] : m_entries)
    {
        if (entry.location == -1) continue;
        BindEntry(entry, entry.Evaluate(row));
    }
}

void UniformRegistry::BindEntry(const UniformEntry& entry, const UniformValue& value)
{
    std::visit([&](auto&& v)
    {
        using T = std::decay_t<decltype(v)>;

        if constexpr (std::is_same_v<T, float>)
            glUniform1f(entry.location, v);

        else if constexpr (std::is_same_v<T, std::array<float, 2>>)
            glUniform2f(entry.location, v[0], v[1]);

        else if constexpr (std::is_same_v<T, std::array<float, 3>>)
            glUniform3f(entry.location, v[0], v[1], v[2]);

        else if constexpr (std::is_same_v<T, std::array<float, 4>>)
            glUniform4f(entry.location, v[0], v[1], v[2], v[3]);

        else if constexpr (std::is_same_v<T, int>)
            glUniform1i(entry.location, v);

        else if constexpr (std::is_same_v<T, bool>)
            glUniform1i(entry.location, v ? 1 : 0);

    }, value);
}

void UniformRegistry::AddKeyframe(const std::string& name, double row, UniformValue value, Interp interp)
{
    auto* entry = Get(name);
    if (!entry)
    {
        std::cerr << "Uniform not found: " << name << '\n';
        return;
    }

    for (auto& kf : entry->keyframes)
    {
        if (kf.row == row)
        {
            kf.value  = std::move(value);
            kf.interp = interp;
            return;
        }
    }

    entry->keyframes.push_back({ row, std::move(value), interp });
    SortKeyframes(name);
}

void UniformRegistry::RemoveKeyframe(const std::string& name, double row)
{
    auto* entry = Get(name);
    if (!entry) return;

    std::erase_if(entry->keyframes, [row](const Keyframe& kf)
    {
        return kf.row == row;
    });
}

void UniformRegistry::SortKeyframes(const std::string& name)
{
    auto* entry = Get(name);
    if (!entry) return;

    std::sort(entry->keyframes.begin(), entry->keyframes.end(),
        [](const Keyframe& a, const Keyframe& b)
        {
            return a.row < b.row;
        });
}

UniformType UniformRegistry::DeduceType(GLenum glType)
{
    switch (glType)
    {
        case GL_FLOAT:      return UniformType::Float;
        case GL_FLOAT_VEC2: return UniformType::Vec2;
        case GL_FLOAT_VEC3: return UniformType::Vec3;
        case GL_FLOAT_VEC4: return UniformType::Vec4;
        case GL_INT:        return UniformType::Int;
        case GL_BOOL:       return UniformType::Bool;
        default:
            std::cerr << "Unsupported uniform type: 0x" << std::hex << glType << std::dec << '\n';
            return UniformType::Float;
    }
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