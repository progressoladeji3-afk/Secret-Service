#include "Audio.h"
#include "../Gestures.h"
#include "Config.h"
#include "Log.h"
#include "EmbeddedVoices.h"

#include <mod/amlmod.h>
#include "ibass.h"

#include <deque>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>

static IBASS* s_Bass = nullptr;
static uint32_t s_Stream = 0;
static bool s_Paused = false;
struct Line { std::string name; int speaker; };
static std::deque<Line> s_Queue;
static int s_Speaker = 0;
static const int CLICK = -2;            // the radio button itself
static const float RADIO_VOLUME = 0.55f; // dispatch in the earpiece

static std::string Folder() { return SSConfig::GetConfigFolder() + "/audios3/"; }

static bool Exists(const std::string& path)
{
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

void Audio::Init()
{
    mkdir(Folder().c_str(), 0777);
    // Only missing files are written, so your own recordings are never overwritten
    for (const EmbeddedVoice& v : SS_VOICES)
    {
        const std::string path = Folder() + v.name + ".ogg";
        if (Exists(path)) continue;
        if (FILE* f = fopen(path.c_str(), "wb"))
        {
            fwrite(v.data, 1, v.size, f);
            fclose(f);
        }
    }

    s_Bass = (IBASS*)GetInterface("BASS");
    if (s_Bass) Log::Info("Audio: BASS ready, voices in " + Folder());
    else Log::Error("Audio: BASS plugin not found - no voices");
}

bool Audio::Ready() { return s_Bass != nullptr; }
bool Audio::Busy() { return s_Stream != 0 || !s_Queue.empty(); }

// name_1.wav or name_1.ogg, name_2..., picking one at random
static std::string PickFile(const std::string& line)
{
    std::string found[8];
    int count = 0;
    for (int i = 1; i <= 8; ++i)
    {
        const std::string base = Folder() + line + "_" + std::to_string(i);
        if (Exists(base + ".wav")) found[count++] = base + ".wav";
        else if (Exists(base + ".ogg")) found[count++] = base + ".ogg";
        else break;
    }
    return count ? found[rand() % count] : std::string();
}

bool Audio::FaceToFace(const std::string& line)
{
    return line.compare(0, 5, "reply") == 0 || line.compare(0, 4, "cjhi") == 0 ||
           line.compare(0, 6, "cjmove") == 0 || line.compare(0, 4, "halt") == 0;
}

void Audio::Say(const std::string& line, int speaker)
{
    if (!s_Bass) return;
    // Dispatch, and CJ talking into the earpiece, get the radio click on both sides
    const bool radio = speaker == RADIO || (speaker == PLAYER && !FaceToFace(line));
    if (radio) s_Queue.push_back({ "clickon", CLICK });
    s_Queue.push_back({ line, speaker });
    if (radio) s_Queue.push_back({ "clickoff", CLICK });
}

void Audio::Stop()
{
    s_Queue.clear();
    if (s_Bass && s_Stream) s_Bass->StreamFree(s_Stream);
    s_Stream = 0;
    s_Paused = false;
}

void Audio::Update(bool gamePaused)
{
    if (!s_Bass) return;

    if (s_Stream && gamePaused != s_Paused)
    {
        if (gamePaused) s_Bass->ChannelPause(s_Stream);
        else s_Bass->ChannelPlay(s_Stream, false);
        s_Paused = gamePaused;
    }
    if (gamePaused) return;

    if (s_Stream)
    {
        if (s_Bass->ChannelIsActive(s_Stream) != 0)
        {
            if (s_Speaker > 0) // fades with CJ's distance from whoever is speaking
                s_Bass->ChannelSetAttribute(s_Stream, BASS_ATTRIB_VOL, Gestures::Loudness(s_Speaker));
            return;
        }
        s_Bass->StreamFree(s_Stream);
        s_Stream = 0;
    }
    if (s_Queue.empty()) return;

    const Line next = s_Queue.front();
    s_Queue.pop_front();
    const std::string path = PickFile(next.name);
    if (path.empty()) return;

    s_Stream = s_Bass->StreamCreateFile(false, path.c_str(), 0, 0, 0);
    if (!s_Stream)
    {
        Log::Error("Audio: could not open " + path);
        return;
    }
    s_Speaker = next.speaker;
    if (s_Speaker > 0)
        s_Bass->ChannelSetAttribute(s_Stream, BASS_ATTRIB_VOL, Gestures::Loudness(s_Speaker));
    else if (s_Speaker == RADIO)
        s_Bass->ChannelSetAttribute(s_Stream, BASS_ATTRIB_VOL, RADIO_VOLUME);
    s_Bass->ChannelPlay(s_Stream, true);
    if (s_Speaker == CLICK) return;

    const double seconds = s_Bass->ChannelBytes2Seconds(
        s_Stream, s_Bass->ChannelGetLength(s_Stream, BASS_POS_BYTE));
    Gestures::OnLine(next.name, next.speaker, (int)(seconds * 1000.0));
}
