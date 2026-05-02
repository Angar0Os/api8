#ifndef API8_DEMO_UNIFORMREGISTRY_H
#define API8_DEMO_UNIFORMREGISTRY_H
#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <variant>
#include <array>

#include <GL/glew.h>

namespace demo
{
    enum class UniformType { Float, Vec2, Vec3, Vec4, Int, Bool };
    enum class Interp      { Step, Linear, Smoothstep };

    using UniformValue = std::variant<float,
                                      std::array<float, 2>,
                                      std::array<float, 3>,
                                      std::array<float, 4>,
                                      int,
                                      bool>;

    [[nodiscard]] inline UniformValue DefaultValue(UniformType type)
    {
        switch (type)
        {
            case UniformType::Float: return 0.0f;
            case UniformType::Vec2:  return std::array<float, 2>{0.0f, 0.0f};
            case UniformType::Vec3:  return std::array<float, 3>{0.0f, 0.0f, 0.0f};
            case UniformType::Vec4:  return std::array<float, 4>{0.0f, 0.0f, 0.0f, 1.0f};
            case UniformType::Int:   return 0;
            case UniformType::Bool:  return false;
        }
        return 0.0f;
    }

    struct Keyframe
    {
        double       row;
        UniformValue value;
        Interp       interp = Interp::Linear;
    };

    struct UniformEntry
    {
        std::string           name;
        UniformType           type;
        int                   location = -1;
        std::vector<Keyframe> keyframes;

        [[nodiscard]] UniformValue Evaluate(double row) const;
    };

    class UniformRegistry
    {
    public:
        void Introspect(uint32_t program);
        void Bind(uint32_t program, double row) const;

        void AddKeyframe(const std::string& name, double row, UniformValue value, Interp interp = Interp::Linear);
        void RemoveKeyframe(const std::string& name, double row);
        void SortKeyframes(const std::string& name);

        [[nodiscard]] UniformEntry*       Get(const std::string& name);
        [[nodiscard]] const UniformEntry* Get(const std::string& name) const;
        [[nodiscard]] auto& Entries() { return m_entries; }
        [[nodiscard]] const auto& Entries() const { return m_entries; }

    private:
        std::unordered_map<std::string, UniformEntry> m_entries;

        static UniformType DeduceType(GLenum glType);
        static void        BindEntry(const UniformEntry& entry, const UniformValue& value);
    };
}

#endif //API8_DEMO_UNIFORMREGISTRY_H
