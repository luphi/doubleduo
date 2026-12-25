/**
 * @file config.hpp
 * @brief Declaration of a serializable configuration.
 */

#ifndef _CONFIG_HPP_
#define _CONFIG_HPP_

#include <string> /* std::string */

using std::string;

#include "raylib.h"

/** @brief Serializable configuration with program settings. */
class Config
{
public:
    /**
     * Common display widths to include in the program settings, to be used by and saved to configurations. The last
     * element is a zero, similar to a null terminator in a string.
     */
    const static int sScreenWidths[];

    /**
     * Common display heights to include in the program settings, to be used by and saved to configurations. The last
     * element is a zero, similar to a null terminator in a string.
     */
    const static int sScreenHeights[];

    long fileModificationTime; /**< Timestamp of the configuration file's last modification. */

    bool isDev; /**< `true` enables developer features. */

    /**** Video-related variables. *****/
    int screenWidth; /**< Width, in pixels, of the game's window in windowed mode. */
    int screenHeight; /**< Height, in pixels, of the game's window in windowed mode. */
    bool isFullscreen; /**< `true` enables fullscreen mode. */
    bool isCursorHidden; /**< `true` causes the mouse cursor to be invisible while within the window. */
    bool isLightTheme; /**< `true` enables the light theme with white backgrounds and black text, `false` inverts it. */
    bool areAnimationsEnabled; /**< `true` causes quick, guiding animations for various things, `false` skips them. */
    bool areInputPromptsEnabled; /**< `true` enables input suggestions when input is idle. */
    int targetFps; /**< Framerate, in frames-per-second, to aim for. */
    int fontSize; /**< Height, in pixels, of most text. Applies to the internal resolution (144 pixels tall). */
    int fontGlyphSize; /**< Height, in pixels, at which a single glyph of a font is rendered. */

    /***** Audio-related variables. *****/
    bool isMuted; /**< `true` disables audio. */
    // int volumeAsPercent; /**< Master audio volume as a [0, 100] percentage where 100 is the loudest. */
    int soundVolumeAsPercent; /**< Volume specific to UI sounds as a [0, 100] percentage. */
    int musicVolumeAsPercent; /**< Volume specific to contiuously-played music as a [0, 100] percentage. */

    /**** Localization-related variable(s). *****/
    string language; /**< IETF language tag like "en" (English), "pt-br" (Brazilian Portuguese), etc. */

    /***** Input-related variables. *****/
    KeyboardKey keyUp; /**< "Move up" action like walking north or choosing a menu item above the current. */
    KeyboardKey keyRight; /**< "Move right" action like walking east or choosing a menu item to the right. */
    KeyboardKey keyDown; /**< "Move down" action like walking south or choosing a menu item below the current. */
    KeyboardKey keyLeft; /**< "Move left" action like walking west or choosing a menu item to the left. */
    KeyboardKey keyAction; /**< Talk, examine, confirm, or generic, affirmative action. */
    KeyboardKey keyCancel; /**< Cancel, "go back," or generic, negative action. */
    KeyboardKey keyMenu; /**< Open the/a menu. */
    KeyboardKey keyChallenge; /**< Challenge to a card game. */
    int gamepadIndex; /**< Index/number of the gamepad to be used for all gamepad input. */
    int joystick; /**< Left or right joystick to be used for walking. */
    GamepadButton buttonUp; /**< "Move up" action like walking north or choosing a menu item above the current. */
    GamepadButton buttonRight; /**< "Move right" action like walking east or choosing a menu item to the right. */
    GamepadButton buttonDown; /**< "Move down" action like walking south or choosing a menu item below the current. */
    GamepadButton buttonLeft; /**< "Move left" action like walking west or choosing a menu item to the left. */
    GamepadButton buttonAction; /**< Talk, examine, confirm, or generic, affirmative action. */
    GamepadButton buttonCancel; /**< Cancel, "go back," or generic, negative action. */
    GamepadButton buttonMenu; /**< Open the/a menu. */
    GamepadButton buttonChallenge; /**< Challenge to a card game. */
    bool runOnCancel; /**< `true` means the player will run when the cancel key/button is held and walk by default.
                           `false` means the player will walk when the cancel key/button is held and run by default. */

    /***** Card game-related variables. *****/
    int ruleFlags; /**< Bit flags indicating which rules to apply to card games. */

    /** @brief Default constructor. Constructors a configuration with default, kind-of arbitrary values. */
    Config(void);

    /**
     * @brief Parses a configuration file on disk. Returns a default Config if reading fails.
     *
     * @details Attempts to read a configuration file on disk at a pre-defined path. If no file is found or reading it
     * fails for any reason, a default Config will be returned. If a file is found but is missing values, the returned
     * Config will use default values for those absent ones.
     *
     * @return Config with values read from a file, default values if reading failed, or a combination if a file exists
     * but omitted one or more values.
     */
    static Config Read(void);

    /**
     * @brief Attempts to write a configuration to disk in a fire-and-forget style.
     *
     * @details Queues a delegate on the background thread to write the given configuration to the dedicated file on
     * disk. While this is fire-and-forget by default, an alert is optionally shown to the user if the write fails.
     *
     * @param config Config instance whose values should be written to disk.
     * @param shouldAlert [Optional] Flag indicaing if an alert should be shown in the event writing the configuration
     * to disk fails.
     */
    static void Write(const Config& config, bool shouldAlert = false);

    /**
     * @brief Write a configuration to disk. May fail.
     *
     * @details Attempts to write a configuration to a file on disk at a pre-defined path. This may fail for reasons
     * relating to the disk or permissions. The values of the given Config are not a factor and will be written whatever
     * they may be.
     *
     * @param config Config instance whose values should be written to disk.
     * @return `true` if the Config was successfully written to disk, `false` if not.
     */
    static bool TryWrite(const Config& config);
};

#endif /* _CONFIG_HPP_ */
