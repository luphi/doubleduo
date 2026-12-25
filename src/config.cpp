/**
 * @file config.cpp
 * @brief Implementation of a serializable configuration.
 */

#include "config.hpp"

#include <cstddef> /* size_t */
#include <cstring> /* strcmp(), strlen() */
#include <string> /* std::string, std::to_string() */

using std::string;
using std::to_string;

#include "hojson.h"
#include "raylib.h"

#include "card.hpp"
#include "constants.hpp"
#include "filesystem.hpp"
#include "globals.hpp"
#include "input.hpp"
#include "locale.hpp"

const int Config::sScreenWidths[] =
{
    640, /* VGA */
    800, /* SVGA, WXGA */
    1024, /* XGA */
    1280, /* 720(p) HD, WXGA, SXGA- */
    1600, /* WSXGA, UXGA */
    1920, /* 1080(i/p) HD, UWFHD, WUXGA */
    2560, /* WQHD, WQXGA */
    3440, /* UWQHD */
    3840, /* 4K UHD, WQUXGA */
    5120, /* 5K UHD */
    7680, /* 8K UHD */
    15360, /* 16K */
    0 /* Terminator. Not a width. */
};

const int Config::sScreenHeights[] =
{
    480, /* VGA */
    600, /* SVGA */
    720, /* 720(p) HD */
    768, /* XGA, WXGA */
    900, /* WSXGA */
    960, /* SXGA- */
    1024, /* SXGA */
    1080, /* 1080(i/p) HD, UWFHD */
    1200, /* UXGA, WUXGA */
    1440, /* WQHD, UWQHD */
    1600, /* WQXGA */
    2160, /* 4K UHD */
    2400, /* WQUXGA */
    2880, /* 5K UHD */
    4320, /* 8K UHD */
    8640, /* 16K */
    0 /* Terminator. Not a height. */
};

Config::Config(void)
{
    this->fileModificationTime = -1;

    this->isDev = false; /* The user is probably not a developer. */

    /* Default to a 1600x900, WSXGA, window on the first monitor and aim for 60 FPS. */
    this->screenWidth = SCREEN_WIDTH_DEFAULT;
    this->screenHeight = SCREEN_HEIGHT_DEFAULT;
    this->isFullscreen = false;
    this->isCursorHidden = false;
    this->isLightTheme = true;
    this->areAnimationsEnabled = true;
    this->areInputPromptsEnabled = true;
    this->targetFps = TARGET_FPS_DEFAULT;
    this->fontSize = FONT_SIZE_DEFAULT;
    this->fontGlyphSize = FONT_GLYPH_SIZE_DEFAULT;

    /* Default to audio on with 100% volume. */
    this->isMuted = false;
    this->soundVolumeAsPercent = VOLUME_PERCENTAGE_DEFAULT;
    this->musicVolumeAsPercent = VOLUME_PERCENTAGE_DEFAULT;

    /* Default to "en" for generic English. */
    this->language = "en";

    this->keyUp = KEY_UP; /* Up arrow. */
    this->keyRight = KEY_RIGHT; /* Right arrow. */
    this->keyDown = KEY_DOWN; /* Down arrow. */
    this->keyLeft = KEY_LEFT; /* Left arrow. */
    this->keyAction = KEY_F; /* 'F' key. */
    this->keyCancel = KEY_A; /* 'A' key. */
    this->keyMenu = KEY_S; /* 'S' key. */
    this->keyChallenge = KEY_D; /* 'D' key. */

    this->gamepadIndex = 0; /* Index of the gamepad to be used for all gamepad input. */
    this->joystick = JOYSTICK_LEFT; /* Left or right joystick to be used for walking. */
    this->buttonUp = GAMEPAD_BUTTON_LEFT_FACE_UP; /* Left side cluster (D-pad) up button. */
    this->buttonRight = GAMEPAD_BUTTON_LEFT_FACE_RIGHT; /* Left side cluster (D-pad) right button. */
    this->buttonDown = GAMEPAD_BUTTON_LEFT_FACE_DOWN; /* Left side cluster (D-pad) down button. */
    this->buttonLeft = GAMEPAD_BUTTON_LEFT_FACE_LEFT; /* Left side cluster (D-pad) left button. */
    this->buttonAction = GAMEPAD_BUTTON_RIGHT_FACE_DOWN; /* Right side cluster down button (PS cross). */
    this->buttonCancel = GAMEPAD_BUTTON_RIGHT_FACE_UP; /* Right side cluster up button (PS triangle). */
    this->buttonMenu = GAMEPAD_BUTTON_RIGHT_FACE_RIGHT; /* Right side cluster right button (PS circle). */
    this->buttonChallenge = GAMEPAD_BUTTON_RIGHT_FACE_LEFT; /* Right side cluster left button (PS square). */
    this->runOnCancel = true; /* Run when the cancel button is held, walk when not held. */

    this->ruleFlags = CARD_RULE_BIT_FLAG_OPEN | /* Enable the open rule. */
                      CARD_RULE_BIT_FLAG_SAME | /* Enable the same rule. */
                      CARD_RULE_BIT_FLAG_PLUS | /* Enable the plus rule. */
                      CARD_RULE_BIT_FLAG_COMBO; /* Enable the combo rule. */
}

/** @brief Codes for objects expected in the JSON of the configuration file. */
enum
{
    CONFIG_NONE = 0, /**< No JSON detected yet, not even a root object. */
    CONFIG_ROOT, /**< Root object. Expected to contain the "video", "audio", etc. objects. */
    CONFIG_VIDEO, /**< "video" object. Expected to contain "screeWidth", "targetFps", etc. name-value pairs. */
    CONFIG_AUDIO, /**< "audio" object. Expected to contain "isMuted" and "volumeAsPercent" name-value pairs. */
    CONFIG_LOCALE, /**< "locale" object. Expected to contain a "language" name-value pair. */
    CONFIG_CONTROLS, /**< "controls" object. Expected to contain "keyUp", "buttonUp", etc. name-value pairs. */
    CONFIG_RULES /**< "rules" object. Expected to contain "isOpenEnabled", "isSameEnabled", etc. name-value pairs. */
};

/* static */ Config Config::Read(void)
{
    Config config; /* Constructed with default values. */

    const string directory = GetConfigDirectory();
    if (directory.empty())
    {
        TraceLog(LOG_WARNING, "DD: Could not determine the configuration directory so the configuration cannot be read "
            "from disk and a default configuration will be used");
        return config; /* Return a default configuration. */
    }

    const string path = PathAppend(directory, CONFIG_FILE_NAME);
    char* content = LoadFileText(path.c_str());
    if (!content) /* If the configuration file could not be read (doesn't exist, no permission, whatever). */
    {
        TraceLog(LOG_WARNING, "DD: Could not read configuration file \"%s\" - a default configuration will be used",
            path.c_str());
        if (!FileExists(path.c_str())) /* If the configuration file does not exist */
        {
            TraceLog(LOG_INFO, "DD: Creating a default configuration file...");
            Config::Write(config); /* Try to write a default configuration file in a fire-and-forget style. */
        }
        return config; /* Return a default configuration. */
    }

    hojson_context_t json = {};
    bool isError = false; /* Flag indicating if parsing has run into an error. */
    int phase = CONFIG_NONE; /* Indicates which object in the file is currently being parsed. */
    size_t contentLength = strlen(content);
    size_t bufferLength = contentLength;
    char* buffer = new char[bufferLength];
    hojson_init(&json, buffer, bufferLength);

    hojson_code_t code = HOJSON_NO_OP;
    while ((code = hojson_parse(&json, content, contentLength)) != HOJSON_END_OF_DOCUMENT && !isError)
    {
        switch (code)
        {
        case HOJSON_ERROR_INVALID_INPUT:
        case HOJSON_ERROR_INTERNAL:
        case HOJSON_ERROR_UNEXPECTED_EOF:
        case HOJSON_ERROR_TOKEN_MISMATCH:
        case HOJSON_ERROR_SYNTAX:
        {
            /* Error case. Maybe someone edited the file manually, it was corrupted, etc. These can't be recovered. */
            TraceLog(LOG_ERROR, "DD: Ran into an error parsing config file \"%s\" at line %d, column %d", path.c_str(),
                json.line, json.column);
            config = Config(); /* Overwrite any values that were parsed with default ones. */
            isError = true;
        }
        break;

        case HOJSON_ERROR_INSUFFICIENT_MEMORY:
        {
            /* This error is recoverable. Just enlarge the buffer and continue. */
            bufferLength *= 2;
            char* newBuffer = new char[bufferLength];
            hojson_realloc(&json, newBuffer, bufferLength);
            delete[] buffer;
            buffer = newBuffer;
        }
        break;

        case HOJSON_OBJECT_BEGIN:
        case HOJSON_ARRAY_BEGIN:
            switch (phase)
            {
            case CONFIG_NONE:
                phase = CONFIG_ROOT;
            break;
            case CONFIG_ROOT:
                if (json.name) /* Null check. */
                {
                    if (strcmp(json.name, "video") == 0)
                        phase = CONFIG_VIDEO;
                    else if (strcmp(json.name, "audio") == 0)
                        phase = CONFIG_AUDIO;
                    else if (strcmp(json.name, "locale") == 0)
                        phase = CONFIG_LOCALE;
                    else if (strcmp(json.name, "controls") == 0)
                        phase = CONFIG_CONTROLS;
                    else if (strcmp(json.name, "rules") == 0)
                        phase = CONFIG_RULES;
                }
            break;
            default: break;
            }
        break;

        case HOJSON_OBJECT_END:
        case HOJSON_ARRAY_END:
            switch (phase)
            {
            case CONFIG_ROOT:
                phase = CONFIG_NONE;
            break;
            case CONFIG_VIDEO:
            case CONFIG_AUDIO:
            case CONFIG_LOCALE:
            case CONFIG_CONTROLS:
            case CONFIG_RULES:
            default:
                phase = CONFIG_ROOT;
            break;
            }
        break;

        case HOJSON_VALUE:
            if (!json.name) /* Quick error check. */
                continue;

            switch (phase)
            {
            case CONFIG_ROOT:
                if (strcmp(json.name, "isDev") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN)
                    config.isDev = json.bool_value;
            break;
            case CONFIG_VIDEO:
                if (strcmp(json.name, "screenWidth") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                {
                    if (json.integer_value < SCREEN_WIDTH_MINIMUM || json.integer_value > SCREEN_WIDTH_MAXIMUM)
                    {
                        TraceLog(LOG_WARNING, "DD: The screen width parsed from the configuration file (%d) was "
                            "outside the acceptable [%d, %d] range and will default to %d instead", json.integer_value,
                            SCREEN_WIDTH_MINIMUM, SCREEN_WIDTH_MAXIMUM, config.screenWidth);
                    }
                    else
                        config.screenWidth = json.integer_value;
                }
                else if (strcmp(json.name, "screenHeight") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                {
                    if (json.integer_value < SCREEN_HEIGHT_MINIMUM || json.integer_value > SCREEN_HEIGHT_MAXIMUM)
                    {
                        TraceLog(LOG_WARNING, "DD: The screen height parsed from the configuration file (%d) was "
                            "outside the acceptable [%d, %d] range and will default to %d instead", json.integer_value,
                            SCREEN_HEIGHT_MINIMUM, SCREEN_HEIGHT_MAXIMUM, config.screenHeight);
                    }
                    else
                        config.screenHeight = json.integer_value;
                }
                else if (strcmp(json.name, "isFullscreen") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN)
                    config.isFullscreen = json.bool_value;
                else if (strcmp(json.name, "isCursorHidden") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN)
                    config.isCursorHidden = json.bool_value;
                else if (strcmp(json.name, "isLightTheme") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN)
                    config.isLightTheme = json.bool_value;
                else if (strcmp(json.name, "areAnimationsEnabled") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN)
                    config.areAnimationsEnabled = json.bool_value;
                else if (strcmp(json.name, "areInputPromptsEnabled") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN)
                    config.areInputPromptsEnabled = json.bool_value;
                else if (strcmp(json.name, "targetFps") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                {
                    if (json.integer_value < TARGET_FPS_MINIMUM && json.integer_value > TARGET_FPS_MAXIMUM)
                    {
                        TraceLog(LOG_WARNING, "DD: The target FPS parsed from the configuration file (%d) was outside "
                            "the acceptable [%d, %d] range and will default to %d instead", json.integer_value,
                            TARGET_FPS_MINIMUM, TARGET_FPS_MAXIMUM, config.targetFps);
                    }
                    else
                        config.targetFps = json.integer_value;
                }
                else if (strcmp(json.name, "fontSize") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                {
                    if (json.integer_value < FONT_SIZE_MINIMUM && json.integer_value > FONT_SIZE_MAXIMUM)
                    {
                        TraceLog(LOG_WARNING, "DD: The font size parsed from the configuration file (%d) was outside "
                            "the acceptable [%d, %d] range and will default to %d instead", json.integer_value,
                            FONT_SIZE_MINIMUM, FONT_SIZE_MAXIMUM, config.fontSize);
                    }
                    else
                        config.fontSize = json.integer_value;
                }
                else if (strcmp(json.name, "fontGlyphSize") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                {
                    if (json.integer_value < FONT_GLYPH_SIZE_MINIMUM && json.integer_value > FONT_GLYPH_SIZE_MAXIMUM)
                    {
                        TraceLog(LOG_WARNING, "DD: The font glyph size parsed from the configuration file (%d) was "
                            "outside the acceptable [%d, %d] range and will default to %d instead", json.integer_value,
                            FONT_GLYPH_SIZE_MINIMUM, FONT_GLYPH_SIZE_MAXIMUM, config.fontGlyphSize);
                    }
                    else
                        config.fontGlyphSize = json.integer_value;
                }
            break;

            case CONFIG_AUDIO:
                if (strcmp(json.name, "isMuted") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN)
                    config.isMuted = json.bool_value;
                else if (strcmp(json.name, "soundVolumeAsPercent") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                {
                    if (json.integer_value < VOLUME_PERCENTAGE_MINIMUM ||
                        json.integer_value > VOLUME_PERCENTAGE_MAXIMUM)
                    {
                        TraceLog(LOG_WARNING, "DD: The sound volume percentage parsed from the configuration file (%d) "
                            "was outside the acceptable [%d, %d] range and will default to %d instead",
                            json.integer_value, VOLUME_PERCENTAGE_MINIMUM, VOLUME_PERCENTAGE_MAXIMUM,
                            config.soundVolumeAsPercent);
                    }
                    else
                        config.soundVolumeAsPercent = json.integer_value;
                }
                else if (strcmp(json.name, "musicVolumeAsPercent") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                {
                    if (json.integer_value < VOLUME_PERCENTAGE_MINIMUM ||
                        json.integer_value > VOLUME_PERCENTAGE_MAXIMUM)
                    {
                        TraceLog(LOG_WARNING, "DD: The music volume percentage parsed from the configuration file (%d) "
                            "was outside the acceptable [%d, %d] range and will default to %d instead",
                            json.integer_value, VOLUME_PERCENTAGE_MINIMUM, VOLUME_PERCENTAGE_MAXIMUM,
                            config.musicVolumeAsPercent);
                    }
                    else
                        config.musicVolumeAsPercent = json.integer_value;
                }
                break;

            case CONFIG_LOCALE:
                if (strcmp(json.name, "language") == 0 && json.value_type == HOJSON_TYPE_STRING && json.string_value)
                    config.language = json.string_value;
            break;

            case CONFIG_CONTROLS:
                if (strcmp(json.name, "keyUp") == 0 && json.value_type == HOJSON_TYPE_STRING && json.string_value)
                    config.keyUp = EnumStringToKeyboardKey(json.string_value);
                else if (strcmp(json.name, "keyRight") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.keyRight = EnumStringToKeyboardKey(json.string_value);
                }
                else if (strcmp(json.name, "keyDown") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.keyDown = EnumStringToKeyboardKey(json.string_value);
                }
                else if (strcmp(json.name, "keyLeft") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.keyLeft = EnumStringToKeyboardKey(json.string_value);
                }
                else if (strcmp(json.name, "keyAction") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.keyAction = EnumStringToKeyboardKey(json.string_value);
                }
                else if (strcmp(json.name, "keyCancel") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.keyCancel = EnumStringToKeyboardKey(json.string_value);
                }
                else if (strcmp(json.name, "keyMenu") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.keyMenu = EnumStringToKeyboardKey(json.string_value);
                }
                else if (strcmp(json.name, "keyChallenge") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.keyChallenge = EnumStringToKeyboardKey(json.string_value);
                }
                else if (strcmp(json.name, "gamepadIndex") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                {
                    if (!IsGamepadAvailable(json.integer_value))
                    {
                        TraceLog(LOG_WARNING, "DD: No gamepad is available at the gamepad index parsed from the "
                            "configuration file (%d) and the default gamepad index %d will be used instead",
                            json.integer_value, config.gamepadIndex);
                    }
                    else
                        config.gamepadIndex = json.integer_value;
                }
                else if (strcmp(json.name, "joystick") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    if (strcmp(json.string_value, "left") == 0)
                        config.joystick = JOYSTICK_LEFT;
                    else if (strcmp(json.string_value, "right") == 0)
                        config.joystick = JOYSTICK_RIGHT;
                    else
                    {
                        TraceLog(LOG_WARNING, "DD: The gamepad joystick named in the configuration file (\"%s\") was "
                            "neither acceptable option, \"left\" or \"right\"", json.string_value);
                        config.joystick = JOYSTICK_NONE;
                    }
                }
                else if (strcmp(json.name, "buttonUp") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.buttonUp = EnumStringToGamepadButton(json.string_value);
                }
                else if (strcmp(json.name, "buttonRight") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.buttonRight = EnumStringToGamepadButton(json.string_value);
                }
                else if (strcmp(json.name, "buttonDown") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.buttonDown = EnumStringToGamepadButton(json.string_value);
                }
                else if (strcmp(json.name, "buttonLeft") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.buttonLeft = EnumStringToGamepadButton(json.string_value);
                }
                else if (strcmp(json.name, "buttonAction") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.buttonAction = EnumStringToGamepadButton(json.string_value);
                }
                else if (strcmp(json.name, "buttonCancel") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.buttonCancel = EnumStringToGamepadButton(json.string_value);
                }
                else if (strcmp(json.name, "buttonMenu") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.buttonMenu = EnumStringToGamepadButton(json.string_value);
                }
                else if (strcmp(json.name, "buttonChallenge") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                    json.string_value)
                {
                    config.buttonChallenge = EnumStringToGamepadButton(json.string_value);
                }
                else if (strcmp(json.name, "runOnCancel") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN)
                    config.runOnCancel = json.bool_value;
            break;

            case CONFIG_RULES:
                if (json.name) /* Null check. */
                {
                    if (strcmp(json.name, "isOpenEnabled") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN &&
                        json.bool_value)
                    {
                        config.ruleFlags = config.ruleFlags | CARD_RULE_BIT_FLAG_OPEN;
                    }
                    else if (strcmp(json.name, "isSameEnabled") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN &&
                        json.bool_value)
                    {
                        config.ruleFlags = config.ruleFlags | CARD_RULE_BIT_FLAG_SAME;
                    }
                    else if (strcmp(json.name, "isSameWallEnabled") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN &&
                        json.bool_value)
                    {
                        config.ruleFlags = config.ruleFlags | CARD_RULE_BIT_FLAG_SAME_WALL;
                    }
                    else if (strcmp(json.name, "isSuddenDeathEnabled") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN &&
                        json.bool_value)
                    {
                        config.ruleFlags = config.ruleFlags | CARD_RULE_BIT_FLAG_SUDDEN_DEATH;
                    }
                    else if (strcmp(json.name, "isRandomEnabled") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN &&
                        json.bool_value)
                    {
                        config.ruleFlags = config.ruleFlags | CARD_RULE_BIT_FLAG_RANDOM;
                    }
                    else if (strcmp(json.name, "isPlusEnabled") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN &&
                        json.bool_value)
                    {
                        config.ruleFlags = config.ruleFlags | CARD_RULE_BIT_FLAG_PLUS;
                    }
                    else if (strcmp(json.name, "isComboEnabled") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN &&
                        json.bool_value)
                    {
                        config.ruleFlags = config.ruleFlags | CARD_RULE_BIT_FLAG_COMBO;
                    }
                    else if (strcmp(json.name, "isElementalEnabled") == 0 && json.value_type == HOJSON_TYPE_BOOLEAN &&
                        json.bool_value)
                    {
                        config.ruleFlags = config.ruleFlags | CARD_RULE_BIT_FLAG_ELEMENTAL;
                    }
                }
            break;

            default: break;
            }
        break;

        default: break;
        }
    }

    delete[] buffer;
    buffer = nullptr;
    UnloadFileText(content);
    content = nullptr;

    /* Get the configuration file's modification time. This is a Unix timestamp. */
    config.fileModificationTime = GetFileModTime(path.c_str());

    return config;
}

/* static */ void Config::Write(const Config& config, bool shouldAlert /* = false */)
{
    /* Use the background thread to write the configuration. */
    QueueForBackgroundThread([config, shouldAlert](void)
    {
        /* Try to write the configuration to disk. */
        if (!Config::TryWrite(config) && shouldAlert) /* If writing failed and an alert should be shown. */
        {
            /* Tell the user it failed and the effect. */
            Alert(GetString("FAILED TO WRITE CONFIGURATION TO DISK. CHANGES WILL BE LOST ON RESTART."));
        }
    });
}

/* static */ bool Config::TryWrite(const Config& config)
{
    /* Try to get the configuration directory as a string. This _may_ fail if the system environment is missing info. */
    const string directory = GetConfigDirectory();
    if (directory.empty())
    {
        TraceLog(LOG_WARNING, "DD: Could not determine the configuration directory so the configuration cannot be "
            "written to disk");
        return false;
    }

    /* If the directory to write the configuration file to does not exist. */
    if (!DirectoryExists(directory.c_str()))
    {
        TraceLog(LOG_INFO, "DD: Creating configuration directory \"%s\"...", directory.c_str());
        if (MakeDirectory(directory.c_str()) != 0) /* If making the directory failed. */
        {
            TraceLog(LOG_WARNING, "DD: Could not create configuration directory so the configuration cannot be written "
                "to disk");
            return false;
        }
    }

    /* Check the card rule bit flags to determine which rules are enabled. */
    const bool isOpenEnabled        = IsOpenEnabled(config.ruleFlags);
    const bool isSameEnabled        = IsSameEnabled(config.ruleFlags);
    const bool isSameWallEnabled    = IsSameWallEnabled(config.ruleFlags);
    const bool isSuddenDeathEnabled = IsSuddenDeathEnabled(config.ruleFlags);
    const bool isRandomEnabled      = IsRandomEnabled(config.ruleFlags);
    const bool isPlusEnabled        = IsPlusEnabled(config.ruleFlags);
    const bool isComboEnabled       = IsComboEnabled(config.ruleFlags);
    const bool isElementalEnabled   = IsElementalEnabled(config.ruleFlags);

    /* Create the content of the configuration file as one big string with values taken from the given configuration. */
    string content = "";
    content += "{\n";
    if (config.isDev) /* If the developer flag is set. */
        content += "  \"isDev\" : true,\n"; /* Include the "isDev" value. Others need not know it exists. */
    content += "  \"video\" :\n"; /* Begin "video". */
    content += "  {\n";
    content += "    \"screenWidth\" : " + to_string(config.screenWidth) + ",\n";
    content += "    \"screenHeight\" : " + to_string(config.screenHeight) + ",\n";
    content += "    \"isFullscreen\" : " + string(config.isFullscreen ? "true" : "false") + ",\n";
    content += "    \"isCursorHidden\" : " + string(config.isCursorHidden ? "true" : "false") + ",\n";
    content += "    \"isLightTheme\" : " + string(config.isLightTheme ? "true" : "false") + ",\n";
    content += "    \"areAnimationsEnabled\" : " + string(config.areAnimationsEnabled ? "true" : "false") + ",\n";
    content += "    \"areInputPromptsEnabled\" : " + string(config.areInputPromptsEnabled ? "true" : "false") + ",\n";
    content += "    \"targetFps\" : " + to_string(config.targetFps) + ",\n";
    content += "    \"fontSize\" : " + to_string(config.fontSize) + ",\n";
    content += "    \"fontGlyphSize\" : " + to_string(config.fontGlyphSize) + "\n";
    content += "  },\n"; /* End "video". */
    content += "  \"audio\" :\n"; /* Begin "audio". */
    content += "  {\n";
    content += "    \"isMuted\" : " + string(config.isMuted ? "true" : "false") + ",\n";
    content += "    \"soundVolumeAsPercent\" : " + to_string(config.soundVolumeAsPercent) + ",\n";
    content += "    \"musicVolumeAsPercent\" : " + to_string(config.musicVolumeAsPercent) + "\n";
    content += "  },\n"; /* End "audio". */
    content += "  \"locale\" :\n"; /* Begin "locale". */
    content += "  {\n";
    content += "    \"language\" : \"" + string(config.language) + "\"\n";
    content += "  },\n"; /* End "locale". */
    content += "  \"controls\" :\n"; /* Begin "controls". */
    content += "  {\n";
    content += "    \"keyUp\" : \"" + KeyboardKeyToEnumString(config.keyUp) + "\",\n";
    content += "    \"keyRight\" : \"" + KeyboardKeyToEnumString(config.keyRight) + "\",\n";
    content += "    \"keyDown\" : \"" + KeyboardKeyToEnumString(config.keyDown) + "\",\n";
    content += "    \"keyLeft\" : \"" + KeyboardKeyToEnumString(config.keyLeft) + "\",\n";
    content += "    \"keyAction\" : \"" + KeyboardKeyToEnumString(config.keyAction) + "\",\n";
    content += "    \"keyCancel\" : \"" + KeyboardKeyToEnumString(config.keyCancel) + "\",\n";
    content += "    \"keyMenu\" : \"" + KeyboardKeyToEnumString(config.keyMenu) + "\",\n";
    content += "    \"keyChallenge\" : \"" + KeyboardKeyToEnumString(config.keyChallenge) + "\",\n";
    content += "    \"gamepadIndex\" : \"" + to_string(config.gamepadIndex) + "\",\n";
    content += "    \"joystick\" : \"" + string(config.joystick == JOYSTICK_RIGHT ? "right" : "left") + "\",\n";
    content += "    \"buttonUp\" : \"" + GamepadButtonToEnumString(config.buttonUp) + "\",\n";
    content += "    \"buttonRight\" : \"" + GamepadButtonToEnumString(config.buttonRight) + "\",\n";
    content += "    \"buttonDown\" : \"" + GamepadButtonToEnumString(config.buttonDown) + "\",\n";
    content += "    \"buttonLeft\" : \"" + GamepadButtonToEnumString(config.buttonLeft) + "\",\n";
    content += "    \"buttonAction\" : \"" + GamepadButtonToEnumString(config.buttonAction) + "\",\n";
    content += "    \"buttonCancel\" : \"" + GamepadButtonToEnumString(config.buttonCancel) + "\",\n";
    content += "    \"buttonMenu\" : \"" + GamepadButtonToEnumString(config.buttonMenu) + "\",\n";
    content += "    \"buttonChallenge\" : \"" + GamepadButtonToEnumString(config.buttonChallenge) + "\",\n";
    content += "    \"runOnCancel\" : " + string(config.runOnCancel ? "true" : "false") + "\n";
    content += "  },\n"; /* End "controls". */
    content += "  \"rules\" :\n"; /* Begin "rules". */
    content += "  {\n";
    content += "    \"isOpenEnabled\" : " + string(isOpenEnabled ? "true" : "false") + ",\n";
    content += "    \"isSameEnabled\" : " + string(isSameEnabled ? "true" : "false") + ",\n";
    content += "    \"isSameWallEnabled\" : " + string(isSameWallEnabled ? "true" : "false") + ",\n";
    content += "    \"isSuddenDeathEnabled\" : " + string(isSuddenDeathEnabled ? "true" : "false") + ",\n";
    content += "    \"isRandomEnabled\" : " + string(isRandomEnabled ? "true" : "false") + ",\n";
    content += "    \"isPlusEnabled\" : " + string(isPlusEnabled ? "true" : "false") + ",\n";
    content += "    \"isComboEnabled\" : " + string(isComboEnabled ? "true" : "false") + ",\n";
    content += "    \"isElementalEnabled\" : " + string(isElementalEnabled ? "true" : "false") + "\n";
    content += "  }\n"; /* End "rules". */
    content += "}\n";

    /* Try to write the content of the would-be configuration file to disk. */
    const string path = PathAppend(directory, CONFIG_FILE_NAME);
    if (!SaveFileText(path.c_str(), content.c_str()))
    {
        TraceLog(LOG_WARNING, "DD: Could not write configuration file to \"%s\"", path.c_str());
        return false;
    }

    TraceLog(LOG_INFO, "DD: Wrote configuration file to \"%s\"", path.c_str());
    return true;
}
