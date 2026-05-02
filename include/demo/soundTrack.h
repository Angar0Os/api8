#ifndef API8_DEMO_SOUNDTRACK_H
#define API8_DEMO_SOUNDTRACK_H

#pragma once

#include <string>
#include <filesystem>
#include <bass.h>

namespace demo
{
    struct SyncCallbacks
    {
        void (*pause)    (void* data, int flag);
        void (*setRow)   (void* data, int row);
        int  (*isPlaying)(void* data);
    };

    struct TrackConfig
    {
        float  tempo       = 120.0f;
        double rowsPerBeat = 8.0;
        int    sampleRate  = 44100;
    };

    class SoundTrack
    {
    public:
        explicit SoundTrack(const TrackConfig& config = {});
        ~SoundTrack() noexcept;

        SoundTrack(const SoundTrack&)            = delete;
        SoundTrack& operator=(const SoundTrack&) = delete;

        bool Load(const std::filesystem::path& path);
        void Play();
        void Pause();
        void Stop();

        [[nodiscard]] bool   IsPlaying() const;
        [[nodiscard]] double GetTime()   const;
        [[nodiscard]] double GetRow()    const;
        [[nodiscard]] double GetRowRate() const { return m_rowRate; }

        void  SetTempo(float tempo);
        void  SetRowsPerBeat(double rpb);
        [[nodiscard]] float  GetTempo()       const { return m_config.tempo; }
        [[nodiscard]] double GetRowsPerBeat() const { return m_config.rowsPerBeat; }

        [[nodiscard]] SyncCallbacks* GetSyncCallbacks() { return &s_syncCallbacks; }
        HSTREAM m_stream = 0;

    private:
        TrackConfig m_config;
        double      m_rowRate = 0.0;

        void UpdateRowRate();

        static SyncCallbacks s_syncCallbacks;

        static void OnPause    (void* data, int flag);
        static void OnSetRow   (void* data, int row);
        static int  OnIsPlaying(void* data);
    };
}

#endif //API8_DEMO_SOUNDTRACK_H
