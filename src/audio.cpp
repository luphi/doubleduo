/**
 * @file audio.cpp
 * @brief Implementation of audio-related utilities.
 */

#include "audio.hpp"

#include <string> /* std::string */

using std::string;

#include "raylib.h"

#include "common.hpp"
#include "config.hpp"
#include "constants.hpp"
#include "filesystem.hpp"
#include "globals.hpp"

/** `true` indicates the audio device has been initialized. `false` means audio is effectively disabled. */
static bool sIsLoaded = false;

/** Base file name of the music that is currently playing, or an empty string if nothing is playing. */
static string sMusicFileName = "";

/** The very short "something was selected" sound, cached as a raylib Sound object. */
static Sound sSelectSound = SOUND_INIT;

/** The very short "UI focus has changed to a new control" sound, cached as a raylib Sound object. */
static Sound sFocusSound = SOUND_INIT;

/** The music that is currently playing as a raylib Music object. */
static Music sMusic = MUSIC_INIT;

/** Volume to apply to music in the [0.0f, 1.0f] range acceptable to raylib. */
static float sMusicVolumeAsFloat = 0.0f;

void LoadAudio(void)
{
    if (!sIsLoaded)
    {
        InitAudioDevice();

        if (IsSoundValid(sSelectSound)) /* If the sound was previously loaded. */
        {
            TraceLog(LOG_WARNING, "DD: The select sound was already loaded when LoadAudio() was called");
            /* Unload it to avoid memory leaks. It will be loaded again to be sure it's the correct sound. */
            UnloadSound(sSelectSound);
        }
        sSelectSound = LoadSound(PathAppend(GetSoundsDirectory(), SOUND_SELECT_FILE_NAME).c_str());

        if (IsSoundValid(sFocusSound)) /* If the sound was previously loaded. */
        {
            TraceLog(LOG_WARNING, "DD: The focus sound was already loaded when LoadAudio() was called");
            UnloadSound(sFocusSound);
        }
        sFocusSound = LoadSound(PathAppend(GetSoundsDirectory(), SOUND_FOCUS_FILE_NAME).c_str());

        if (IsMusicValid(sMusic)) /* If the music was previously loaded. */
        {
            TraceLog(LOG_WARNING, "DD: Music (\"%s\") was already loaded when LoadAudio() was called",
                sMusicFileName.c_str());
            StopMusic(); /* Unload it and reinitialize relevant variables. */
        }

        sIsLoaded = true;
    }
}

void UnloadAudio(void)
{
    if (sIsLoaded)
    {
        sIsLoaded = false; /* Lower the flag. */

        StopMusic(); /* Stop whatever music may or may not be playing right now. */

        if (IsSoundPlaying(sSelectSound))
            StopSound(sSelectSound);
        if (IsSoundValid(sSelectSound))
        {
            UnloadSound(sSelectSound);
            sSelectSound = SOUND_INIT;
        }

        if (IsSoundPlaying(sFocusSound))
            StopSound(sFocusSound);
        if (IsSoundValid(sFocusSound))
        {
            UnloadSound(sFocusSound);
            sFocusSound = SOUND_INIT;
        }

        if (IsAudioDeviceReady()) /* If initialization succeeded when the program launched. */
            CloseAudioDevice(); /* Undo it. Unhook the system audio. */
    }
}

void SetSoundVolumePercent(int volumeAsPercent)
{
    if (!sIsLoaded)
    {
        TraceLog(LOG_WARNING, "DD: Attempted to set sound volume before loading audio");
        return;
    }

    /* raylib's volume range is [0.0f, 1.0f]. The parameter is a percentage, a [0.0f, 100.0f] range. */
    const float volumeAsFloat = (float)volumeAsPercent / 100.0f;
    if (volumeAsFloat >= 0.0f && volumeAsFloat <= 1.0f) /* If in the expected range (e.g. not infinite nor NaN). */
    {
        SetSoundVolume(sSelectSound, volumeAsFloat);
        SetSoundVolume(sFocusSound,  volumeAsFloat);
    }
    else
    {
        TraceLog(LOG_WARNING, "DD: Failed to set sound volume due to an out-of-range value (%f) calculated from "
            "percentage %f%", volumeAsFloat, volumeAsPercent);
    }
}

void SetMusicVolumePercent(int volumeAsPercent)
{
    if (!sIsLoaded)
    {
        TraceLog(LOG_WARNING, "DD: Attempted to set music volume before loading audio");
        return;
    }

    /* raylib's volume range is [0.0f, 1.0f]. The parameter is a percentage, a [0.0f, 100.0f] range. */
    const float volumeAsFloat = (float)volumeAsPercent / 100.0f;
    if (volumeAsFloat >= 0.0f && volumeAsFloat <= 1.0f) /* If in the expected range (e.g. not infinite nor NaN). */
    {
        sMusicVolumeAsFloat = volumeAsFloat; /* Remember this value for future music. */
        if (IsMusicStreamPlaying(sMusic)) /* If there is music currently playing. */
            SetMusicVolume(sMusic, sMusicVolumeAsFloat); /* Set its volume. */
    }
    else
    {
        TraceLog(LOG_WARNING, "DD: Failed to set music volume due to an out-of-range value (%f) calculated from "
            "percentage %f%", volumeAsFloat, volumeAsPercent);
    }
}

void PlayMusic(string fileName)
{
    /* If audio is working, if not configured to be silent, and if the music to play isn't already being played. */
    if (sIsLoaded && !gConfig.isMuted && fileName != sMusicFileName)
    {
        StopMusic(); /* Stop whatever music may or may not be playing right now. */

        sMusicFileName = fileName; /* Remember the new music being played. For comparison. */

        /* Any and all music files should be in the music directory. So, append the base file name to that path. */
        const string musicPath = PathAppend(GetMusicDirectory(), fileName);
        /* Attempt to read and decode the file, and buffer the initial PCM data. */
        sMusic = LoadMusicStream(musicPath.c_str());
        /* Set the volume for this newly-loaded Music object using the [0.0f, 1.0f] value acceptable to raylib. */
        SetMusicVolume(sMusic, sMusicVolumeAsFloat);
        /* Begin playing the song on loop. After this, buffers still need to be updated periodically. */
        PlayMusicStream(sMusic);
    }
}

void StopMusic(void)
{
    if (IsMusicStreamPlaying(sMusic))
        StopMusicStream(sMusic);

    if (IsMusicValid(sMusic))
        UnloadMusicStream(sMusic);

    sMusicFileName = "";
    sMusic = MUSIC_INIT;
}

void PlaySelectSound(void)
{
    if (sIsLoaded && !gConfig.isMuted && IsSoundValid(sSelectSound))
        PlaySound(sSelectSound);
}

void PlayFocusSound(void)
{
    if (sIsLoaded && !gConfig.isMuted && IsSoundValid(sFocusSound))
        PlaySound(sFocusSound);
}

void UpdateAudio(void)
{
    if (!sIsLoaded || gConfig.isMuted)
        return;

    if (IsMusicValid(sMusic))
        UpdateMusicStream(sMusic);
}
