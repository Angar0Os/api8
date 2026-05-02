#ifndef API8_DEMO_TRANSPORT_H
#define API8_DEMO_TRANSPORT_H
#pragma once

#include <demo/soundTrack.h>

namespace editor
{
    struct Transport
    {
        double row     = 0.0;
        bool   playing = false;

        void Update(demo::SoundTrack& audio)
        {
            row     = audio.GetRow();
            playing = audio.IsPlaying();
        }

        void Play(demo::SoundTrack& audio)
        {
            audio.Play();
            playing = true;
        }

        void Pause(demo::SoundTrack& audio)
        {
            audio.Pause();
            playing = false;
        }

        void TogglePlay(demo::SoundTrack& audio)
        {
            if (playing) Pause(audio);
            else         Play(audio);
        }

        void Rewind(demo::SoundTrack& audio)
        {
            audio.Stop();
            row = 0.0;
        }

        void Seek(demo::SoundTrack& audio, double targetRow)
        {
            const double seconds = targetRow / audio.GetRowRate();
            BASS_ChannelSetPosition(
                audio.m_stream,
                BASS_ChannelSeconds2Bytes(audio.m_stream, seconds),
                BASS_POS_BYTE
            );
            row = targetRow;
        }
    };
}

#endif //API8_DEMO_TRANSPORT_H
