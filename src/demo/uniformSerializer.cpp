#include <demo/uniformSerializer.h>

#include <fstream>
#include <sstream>
#include <iostream>

using namespace demo;

static std::string InterpToString(Interp interp)
{
    switch (interp)
    {
        case Interp::Step:        return "step";
        case Interp::Linear:      return "linear";
        case Interp::Smoothstep:  return "smoothstep";
    }
    return "linear";
}

static Interp StringToInterp(const std::string& str)
{
    if (str == "step")        return Interp::Step;
    if (str == "smoothstep")  return Interp::Smoothstep;
    return Interp::Linear;
}

static std::string TypeToString(UniformType type)
{
    switch (type)
    {
        case UniformType::Float: return "float";
        case UniformType::Vec2:  return "vec2";
        case UniformType::Vec3:  return "vec3";
        case UniformType::Vec4:  return "vec4";
        case UniformType::Int:   return "int";
        case UniformType::Bool:  return "bool";
    }
    return "float";
}

static std::string ValueToString(const UniformValue& value)
{
    return std::visit([](auto&& v) -> std::string
    {
        using T = std::decay_t<decltype(v)>;

        if constexpr (std::is_same_v<T, float>)
            return std::to_string(v);

        else if constexpr (std::is_same_v<T, int>)
            return std::to_string(v);

        else if constexpr (std::is_same_v<T, bool>)
            return v ? "1" : "0";

        else if constexpr (std::is_same_v<T, std::array<float, 2>>)
            return std::to_string(v[0]) + " " + std::to_string(v[1]);

        else if constexpr (std::is_same_v<T, std::array<float, 3>>)
            return std::to_string(v[0]) + " " + std::to_string(v[1]) + " " + std::to_string(v[2]);

        else if constexpr (std::is_same_v<T, std::array<float, 4>>)
            return std::to_string(v[0]) + " " + std::to_string(v[1]) + " " +
                   std::to_string(v[2]) + " " + std::to_string(v[3]);

        return "0";
    }, value);
}

static UniformValue ParseValue(UniformType type, std::istringstream& stream)
{
    switch (type)
    {
        case UniformType::Float:
        {
            float v; stream >> v;
            return v;
        }
        case UniformType::Vec2:
        {
            std::array<float, 2> v;
            stream >> v[0] >> v[1];
            return v;
        }
        case UniformType::Vec3:
        {
            std::array<float, 3> v;
            stream >> v[0] >> v[1] >> v[2];
            return v;
        }
        case UniformType::Vec4:
        {
            std::array<float, 4> v;
            stream >> v[0] >> v[1] >> v[2] >> v[3];
            return v;
        }
        case UniformType::Int:
        {
            int v; stream >> v;
            return v;
        }
        case UniformType::Bool:
        {
            int v; stream >> v;
            return static_cast<bool>(v);
        }
    }
    return 0.0f;
}

static UniformType StringToType(const std::string& str)
{
    if (str == "vec2")  return UniformType::Vec2;
    if (str == "vec3")  return UniformType::Vec3;
    if (str == "vec4")  return UniformType::Vec4;
    if (str == "int")   return UniformType::Int;
    if (str == "bool")  return UniformType::Bool;
    return UniformType::Float;
}

void UniformSerializer::Save(const UniformRegistry& registry,
                              const std::filesystem::path& path,
                              const demo::TrackConfig& config)
{
    std::ofstream file(path);
    if (!file)
    {
        std::cerr << "Cannot open file for writing: " << path << '\n';
        return;
    }

    // Section config
    file << "# config\n";
    file << "tempo:" << config.tempo << "\n";
    file << "rpb:"   << config.rowsPerBeat << "\n";
    file << "\n";

    file << "# uniforms\n\n";

    for (const auto& [name, entry] : registry.Entries())
    {
        if (entry.keyframes.empty()) continue;

        file << name
             << " type:" << TypeToString(entry.type)
             << " interp:" << InterpToString(
                    entry.keyframes.empty() ? Interp::Linear : entry.keyframes[0].interp)
             << '\n';

        for (const auto& kf : entry.keyframes)
        {
            file << "  row:" << kf.row
                 << " value:" << ValueToString(kf.value)
                 << " interp:" << InterpToString(kf.interp)
                 << '\n';
        }

        file << '\n';
    }

    std::cout << "Uniforms saved to: " << path << '\n';
}

void UniformSerializer::Load(UniformRegistry& registry,
                              const std::filesystem::path& path,
                              demo::TrackConfig* config)
{
    std::ifstream file(path);
    if (!file)
    {
        std::cerr << "Cannot open uniforms file: " << path << '\n';
        return;
    }

    std::string line;
    std::string currentName;
    UniformType currentType = UniformType::Float;

    while (std::getline(file, line))
    {
        if (line.empty() || line[0] == '#') continue;

        if (line[0] == ' ')
        {
            if (currentName.empty()) continue;

            std::istringstream ss(line);
            std::string token;
            double row    = 0.0;
            Interp interp = Interp::Linear;

            while (ss >> token)
            {
                if (token.starts_with("row:"))
                    row = std::stod(token.substr(4));
                else if (token.starts_with("interp:"))
                    interp = StringToInterp(token.substr(7));
                else if (token.starts_with("value:"))
                {
                    std::string rest = token.substr(6);
                    std::string remaining;
                    std::getline(ss, remaining);
                    std::istringstream valueSS(rest + remaining);
                    registry.AddKeyframe(currentName, row, ParseValue(currentType, valueSS), interp);
                }
            }
        }
        else
        {
            std::istringstream ss(line);
            std::string token;
            ss >> token;

            if (config && token.starts_with("tempo:"))
            {
                config->tempo = std::stof(token.substr(6));
                continue;
            }
            if (config && token.starts_with("rpb:"))
            {
                config->rowsPerBeat = std::stod(token.substr(4));
                continue;
            }

            currentName = token;
            currentType = UniformType::Float;

            while (ss >> token)
            {
                if (token.starts_with("type:"))
                    currentType = StringToType(token.substr(5));
            }
        }
    }

    std::cout << "Uniforms loaded from: " << path << '\n';
}