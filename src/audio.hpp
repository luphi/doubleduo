/**
 * @file audio.hpp
 * @brief Declaration of audio-related utilities.
 */

#ifndef _AUDIO_HPP_
#define _AUDIO_HPP_

#include <string> /* std::string */

using std::string;

/** @brief Initializes the audio device and loads sounds into memory. To be called when the program is starting up. */
extern void LoadAudio(void);

/** @brief Closes the audio device and unloads sounds from memory. To be called when the program is shutting down. */
extern void UnloadAudio(void);

/**
 * @brief Sets the volume, as a percentage, for sounds played as part of the UI.
 * @param volumeAsPecent The desired volume as a [0, 100] percentage.
 */
extern void SetSoundVolumePercent(int volumeAsPercent);

/**
 * @brief Sets the volume, as a percentage, for music that plays continuously.
 * @param volumeAsPecent The desired volume as a [0, 100] percentage.
 */
extern void SetMusicVolumePercent(int volumeAsPercent);

/**
 * @brief Begins playing and looping the given music file.
 *
 * @details Begins playing and looping the music file with the given base name. The file is assumed to be in the music
 * directory. If this file is currently playing, calling this function will have no effect.
 *
 * @param fileName Base, extensionless file name of the music file to play.
 */
extern void PlayMusic(string fileName);

/** @brief Stops any music that is playing. */
extern void StopMusic(void);

/** @brief Plays the short "something was selected" sound. */
extern void PlaySelectSound(void);

/** @brief Plays the short "UI focus has changed to a new control" sound. */
extern void PlayFocusSound(void);

/** @brief Updates audio buffers in order to continue playing music. Must be called repeatedly in the main loop. */
extern void UpdateAudio(void);

#endif /* _AUDIO_HPP_ */
