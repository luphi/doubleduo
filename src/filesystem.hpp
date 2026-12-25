/**
 * @file filesystem.hpp
 * @brief Declarations of platform-dependent, filesystem-related functions.
 */

#ifndef _FILESYSTEM_HPP_
#define _FILESYSTEM_HPP_

#include <string> /* std::string */

using std::string;

/*
  The directories used by this game vary, depending on the operating system and type of file(s).
  Windows:
    (refer to https://learn.microsoft.com/en-us/windows/win32/shell/knownfolderid)
    save files: %USERPROFILE%\Saved Games\doubleduo
    configuration files: %APPDATA%\doubleduo
    log files: %APPDATA%\doubleduo\logs
  macOS:
    (refer to https://developer.apple.com/library/archive/documentation/FileManagement/Conceptual/FileSystemProgrammingGuide/MacOSXDirectories/MacOSXDirectories.html)
    save files: ~/Library/Application Support/doubleduo
    configuration files: ~/Library/Preferences/doubleduo
    log files: ~/Library/Application Support/doubleduo/Logs
  *nix:
    save files: ~/.local/share/doubleduo
    configuration files: ~/.config/doubleduo
    log files: ~/.local/share/doubleduo/logs
*/

/**
 * @brief Join paths by appending one path to another.
 *
 * @details Combine the two given paths into a path with system-specific separators. The second path is appended to the
 * first path.
 *
 * @param prefix Former part of the combined path.
 * @param suffix Latter part of the combined path.
 * @return Combined path.
 */
extern string PathAppend(const string& prefix, const string& suffix);

/**
 * @brief Gets the absolute path to the configuration directory.
 *
 * @details Get the user, not system, application configuration directory. When DEBUG is defined, this will be the root
 * project directory.
 *
 * @return Absolute path to the configuration directory.
 */
extern string GetConfigDirectory(void);

/**
 * @brief Gets the absolute path to the directory for save files.
 *
 * @details Get the user, not system, application saved games directory. When DEBUG is defined, this will be the root
 * project directory.
 *
 * @return Absolute path to the saved games directory.
 */
extern string GetSavesDirectory(void);

/**
 * @brief Gets the absolute path to the logs directory.
 *
 * @details Get the user, not system, application logs directory. In contrast to most other directory getters, defining
 * DEBUG will not affect the location of this directory.
 *
 * @return Absolute path to the logs directory.
 */
extern string GetLogsDirectory(void);

/**
 * @brief Gets the absolute path to the directory with card and related images.
 * @return Absolute path to the card assets directory.
 */
extern string GetCardsDirectory(void);

/**
 * @brief Gets the absolute path to the directory with character the sprite sheet image.
 * @return Absolute path to the character assets directory.
 */
extern string GetCharactersDirectory(void);

/**
 * @brief Gets the absolute path to the directory with fonts and language-to-find dictionary.
 * @return Absolute path to the font assets directory.
 */
extern string GetFontsDirectory(void);

/**
 * @brief Gets the absolute path to the directory with localization documents.
 * @return Absolute path to the locale directory.
 */
extern string GetLocaleDirectory(void);

/**
 * @brief Gets the absolute path to the directory with TMX maps and child directories with templates and tilesets.
 * @return Absolute path to the maps asset directory.
 */
extern string GetMapsDirectory(void);

/**
 * @brief Gets the absolute path to the directory with images used by some UI components.
 * @return Absolute path to the UI assets directory.
 */
extern string GetUiDirectory(void);

/**
 * @brief Gets the absolute path to the directory with audio files.
 * @return Absolute path to the audio assets directory.
 */
extern string GetAudioDirectory(void);

/**
 * @brief Gets the absolute path to the directory with music files.
 * @return Absolute path to the music assets directory.
 */
extern string GetMusicDirectory(void);

/**
 * @brief Gets the absolute path to the directory with (UI) sound files.
 * @return Absolute path to the sounds asset directory.
 */
extern string GetSoundsDirectory(void);

#endif /* _FILESYSTEM_HPP_ */
