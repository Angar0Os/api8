#include <demo/soundTrack.h>
#include <iostream>


demo::SyncCallbacks demo::SoundTrack::s_syncCallbacks = {
    SoundTrack::OnPause,
    SoundTrack::OnSetRow,
    SoundTrack::OnIsPlaying
};

demo::SoundTrack::SoundTrack(const TrackConfig& config)
    : m_config(config)
{
    UpdateRowRate();

    if (!BASS_Init(-1, m_config.sampleRate, BASS_DEVICE_STEREO, nullptr, nullptr))
        std::cerr << "BASS_Init failed: " << BASS_ErrorGetCode() << '\n';

    if (HIWORD(BASS_GetVersion()) != BASSVERSION)
        std::cerr << "Wrong BASS version loaded\n";
}

demo::SoundTrack::~SoundTrack() noexcept
{
    BASS_StreamFree(m_stream);
    BASS_Free();
}

bool demo::SoundTrack::Load(const std::filesystem::path& path)
{
    m_stream = BASS_StreamCreateFile(FALSE, path.c_str(), 0, 0, 0);
    if (!m_stream)
    {
        std::cerr << "Failed to load audio: " << path << " (err " << BASS_ErrorGetCode() << ")\n";
        return false;
    }
    return true;
}

void demo::SoundTrack::Play()  { BASS_ChannelPlay(m_stream, FALSE); }
void demo::SoundTrack::Pause() { BASS_ChannelPause(m_stream); }
void demo::SoundTrack::Stop()  { BASS_ChannelStop(m_stream); BASS_ChannelSetPosition(m_stream, 0, BASS_POS_BYTE); }


bool demo::SoundTrack::IsPlaying() const
{
    return BASS_ChannelIsActive(m_stream) == BASS_ACTIVE_PLAYING;
}

double demo::SoundTrack::GetTime() const
{
    const QWORD pos = BASS_ChannelGetPosition(m_stream, BASS_POS_BYTE);
    return BASS_ChannelBytes2Seconds(m_stream, pos);
}

double demo::SoundTrack::GetRow() const
{
    return GetTime() * m_rowRate;
}

void demo::SoundTrack::SetTempo(float tempo)
{
    m_config.tempo = tempo;
    UpdateRowRate();
}

void demo::SoundTrack::SetRowsPerBeat(double rpb)
{
    m_config.rowsPerBeat = rpb;
    UpdateRowRate();
}

void demo::SoundTrack::UpdateRowRate()
{
    m_rowRate = (m_config.tempo / 60.0) * m_config.rowsPerBeat;
}

void demo::SoundTrack::OnPause(void* data, int flag)
{
    auto* self = static_cast<SoundTrack*>(data);
    if (flag) BASS_ChannelPause(self->m_stream);
    else      BASS_ChannelPlay(self->m_stream, FALSE);
}

void demo::SoundTrack::OnSetRow(void* data, int row)
{
    auto* self = static_cast<SoundTrack*>(data);
    const QWORD pos = BASS_ChannelSeconds2Bytes(self->m_stream, row / self->m_rowRate);
    BASS_ChannelSetPosition(self->m_stream, pos, BASS_POS_BYTE);
}

int demo::SoundTrack::OnIsPlaying(void* data)
{
    auto* self = static_cast<SoundTrack*>(data);
    return BASS_ChannelIsActive(self->m_stream) == BASS_ACTIVE_PLAYING;
}
