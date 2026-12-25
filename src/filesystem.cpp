/**
 * @file filesystem.cpp
 * @brief Implementations of platform-dependent, filesystem-related functions.
 */

#include "filesystem.hpp"

#include <cstdlib> /* std::getenv() */
#include <string> /* std::string */

using std::getenv;
using std::string;

#include "raylib.h"

string PathAppend(const string& prefix, const string& suffix)
{
    if (prefix.empty()) /* If the prefix, which should be some absolute path, is empty. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to append a relative path (\"%s\") to an empty root path", suffix.c_str());
        return suffix;
    }
    else if (suffix.empty()) /* If the suffix to append to the prefix, absolute path is empty. */
        return prefix; /* Just return the prefix. If trying to append "" onto "C:\" then you just get "C:\". */

    string path = prefix; /* Begin building the path. */
    /* Note: We know 'path' is not empty due to the first check above. It's safe to use std::string::back(). */

#ifdef _WIN32
    if (path.back() != '\\') /* If the path doesn't already end with a '\' (e.g. "C:" rather than "C:\"). */
        path += "\\"; /* Add a '\' to the end of the path string. */
#else
    if (path.back() != '/') /* If the path doesn't already end with a '/' (e.g. "/usr" rather than "/usr/"). */
        path += "/"; /* Add a '/' to the end of the path string. */
#endif

    return path + suffix; /* Append the suffix to the path and return the resulting string. */
}

string GetConfigDirectory(void)
{
#ifdef DEBUG
    return GetWorkingDirectory();
#elif _WIN32
    /* Per-user application configurations in Windows are supposed to be placed in the "application data" directory. */
    /* The "APPDATA" environment variable maps to the directory for the current user. */
    const char* appDataDirectory = getenv("APPDATA");
    if (appDataDirectory) /* If the "APPDATA" variable exists. */
        return PathAppend(appDataDirectory, "doubleduo");
    else
    {
        TraceLog(LOG_WARNING, "DD: The \"APPDATA\" environment variable is not set and the configuration directory "
            "cannot be determined");
        return "";
    }
#else
    /* Per-user application configurations in a *nix system is typically placed somewhere in the home directory */
    /* (usually shortened to "~") (e.g. "/home/<user>/"). The simplest way to get that directory is to read the */
    /* "HOME" environment variable. */
    const char* homeDirectory = getenv("HOME");
    if (!homeDirectory)
    {
        /* TODO (?): If "HOME" isn't defined, using getpwuid(getuid())->pw_dir should work but may be unnecessary. */
        TraceLog(LOG_WARNING, "DD: The \"HOME\" environment variable is not set and the user's home directory and "
            "configuration directory therein cannot be determined");
        return "";
    }

    #if __APPLE__
        /* Apple encourages the use of "~/Library/Preferences/" for per-user application configurations. For this */
        /* game, that means "~/Library/Preferences/doubleduo/". */
        return PathAppend(PathAppend(PathAppend(homeDirectory, "Library"), "Preferences"), "doubleduo");
    #else
        /* There are no hard rules for most open-source *nix systems but "~/.config/" is typical. For this game, that */
        /* means "~/.config/doubleduo/". */
        return PathAppend(PathAppend(homeDirectory, ".config"), "doubleduo");
    #endif
#endif
}

string GetSavesDirectory(void)
{
#ifdef DEBUG
    return GetWorkingDirectory();
#elif _WIN32
    /* Microsoft encourages the use of the "Saved Games" directory, "%USERPROFILE%\Saved Games\" as known to a */
    /* command prompt. So, grab the "USERPROFILE" environment variable and append the rest. */
    const char* userProfileDirectory = getenv("USERPROFILE");
    if (userProfileDirectory) /* If the "USERPROFILE" variable exists. */
        return PathAppend(PathAppend(userProfileDirectory, "Saved Games"), "doubleduo");
    else /* If the "USERPROFILE" environment variable doesn't exist. */
    {
        TraceLog(LOG_WARNING, "DD: The \"USERPROFILE\" environment variable is not set and the save directory cannot "
            "be determined");
        return "";
    }
#else
    /* Per-user saves in a *nix system is typically placed somewhere in the home directory (usually shortened to */
    /* "~") (e.g. "/home/<user>/"). The simplest way to get that directory is to read the "HOME" environment. */
    /* variable. */
    const char* homeDirectory = getenv("HOME");
    if (!homeDirectory) /* If the "HOME" variable doesn't exist */
    {
        /* TODO (?): If "HOME" isn't defined, using getpwuid(getuid())->pw_dir should work but may be unnecessary. */
        TraceLog(LOG_WARNING, "DD: The \"HOME\" environment variable is not set and the user's home directory and save "
            "directory therein cannot be determined");
        return "";
    }

    #if __APPLE__
        /* Apple encourages the use of "~/Library/Application Support/" for per-user application files that do not */
        /* fall under the other usual categories. */
        return PathAppend(PathAppend(PathAppend(homeDirectory, "Library"), "Application Support"), "doubleduo");
    #else
        /* There are no hard rules for most open-source *nix systems but "~/.local/share/" is typical. For this game, */
        /* that means "~/.local/share/doubleduo/". */
        return PathAppend(PathAppend(PathAppend(homeDirectory, ".local"), "share"), "doubleduo");
    #endif
#endif
}

string GetLogsDirectory(void)
{
#ifdef _WIN32
    /* For Windows, per-user application files in general are supposed to be placed in the "application data" */
    /* directory. The "APPDATA" environment variable maps to the directory for the current user. */
    const char* appDataDirectory = getenv("APPDATA");
    if (appDataDirectory) /* If the "APPDATA" variable exists. */
        return PathAppend(PathAppend(appDataDirectory, "doubleduo"), "logs");
    else /* If there is no "APPDATA" environment variable. */
    {
        /* How is this even possible? Is the player in safe mode? Did someone manually delete it? */
        TraceLog(LOG_WARNING, "DD: The \"APPDATA\" environment variable is not set and the logs directory cannot "
            "be determined");
        return "";
    }
#else
    /* For *nix systems, per-user files in general are typically placed somewhere in the home directory (usually */
    /* shortened to "~") (e.g. "/home/<user>/"). The simplest way to get that directory is to read the "HOME" */
    /* environment variable. */
    const char* homeDirectory = getenv("HOME");
    if (!homeDirectory) /* If the "HOME" variable doesn't exist. */
    {
        /* TODO (?): If "HOME" isn't defined, using getpwuid(getuid())->pw_dir should work but may be unnecessary */
        TraceLog(LOG_WARNING, "DD: The \"HOME\" environment variable is not set and the user's home directory and logs "
            "directory therein cannot be determined");
        return "";
    }

    #if __APPLE__
        /* Apple encourages the use of "~/Library/Application Support/" for per-user application files that do not */
        /* fall under the other usual categories. */
        return PathAppend(PathAppend(PathAppend(PathAppend(homeDirectory, "Library"), "Application Support"),
            "doubleduo"), "Logs"); /* Apple likes this directory to be capitalized. */
    #else
        /* There are no hard rules for most open-source *nix systems but "~/.local/share/" is typical. */
        return PathAppend(PathAppend(PathAppend(PathAppend(homeDirectory, ".local"), "share"), "doubleduo"),
            "logs"); /* "~/.local/share/doubleduo/logs/" */
    #endif
#endif
}

string GetCardsDirectory(void)
{
    return PathAppend(GetApplicationDirectory(), "cards");
}

string GetCharactersDirectory(void)
{
    return PathAppend(GetApplicationDirectory(), "characters");
}

string GetFontsDirectory(void)
{
    return PathAppend(GetApplicationDirectory(), "fonts");
}

string GetLocaleDirectory(void)
{
    return PathAppend(GetApplicationDirectory(), "locale");
}

string GetMapsDirectory(void)
{
    return PathAppend(GetApplicationDirectory(), "maps");
}

string GetUiDirectory(void)
{
    return PathAppend(GetApplicationDirectory(), "ui");
}

string GetAudioDirectory(void)
{
    return PathAppend(GetApplicationDirectory(), "audio");
}

string GetMusicDirectory(void)
{
    return PathAppend(GetAudioDirectory(), "music");
}

string GetSoundsDirectory(void)
{
    return PathAppend(GetAudioDirectory(), "sounds");
}
