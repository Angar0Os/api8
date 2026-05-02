#ifndef API8_DEMO_UNIFORMSERIALIZER_H
#define API8_DEMO_UNIFORMSERIALIZER_H
#pragma once

#include <filesystem>
#include <demo/uniformRegistry.h>
#include <demo/soundTrack.h>

namespace demo
{
    class UniformSerializer
    {
    public:
        static void Save(const UniformRegistry& registry,
                         const std::filesystem::path& path,
                         const demo::TrackConfig& config);

        static void Load(UniformRegistry& registry,
                         const std::filesystem::path& path,
                         demo::TrackConfig* config = nullptr);
    };
}

#endif //API8_DEMO_UNIFORMSERIALIZER_H