/**
 * @file input.hpp
 * @brief Declarations of input-related functions and types.
 */

#ifndef _INPUT_HPP_
#define _INPUT_HPP_

#include <string> /* std::string */

using std::string;

#include "raylib.h"

#include "common.hpp"

/** @brief Types of input. These essentially indicate the user pressed, released, or moved some peripheral. */
enum
{
    INPUT_NONE = 0, /**< No input event. */
    INPUT_BUTTON_DOWN, /**< A button, or key, was pressed. */
    INPUT_BUTTON_UP, /**< A button, or key, was released. */
    INPUT_MOUSE_HOVER, /**< The mouse cursor's position changed. */
    INPUT_MOUSE_SCROLL_UP, /**< The mouse scroll wheel moved counterclockwise. */
    INPUT_MOUSE_SCROLL_DOWN, /**< The mouse scroll wheel moved clockwise. */
    INPUT_MOUSE_LEFT_DOWN, /**< Press of a mouse's left button. */
    INPUT_MOUSE_LEFT_UP, /**< Release of a mouse's left button. */
    INPUT_MOUSE_RIGHT_DOWN, /**< Press of a mouse's right button. */
    INPUT_MOUSE_RIGHT_UP /**< Release of a mouse's right button. */
};

/**
 * @brief Virtual buttons that actual buttons, or keys, may map to. Each virtual button implies a particular response.
 */
enum
{
    VIRTUAL_BUTTON_NONE = 0, /**< No button. */
    VIRTUAL_BUTTON_UP, /**< Directional up. */
    VIRTUAL_BUTTON_RIGHT, /**< Directional right. */
    VIRTUAL_BUTTON_DOWN, /**< Directional down. */
    VIRTUAL_BUTTON_LEFT, /**< Directional left. */
    VIRTUAL_BUTTON_ACTION, /**< Talk, examine, confirm, or other affirmative action that may vary based on context. */
    VIRTUAL_BUTTON_CANCEL, /**< Cancel, "go back," or generic, negative action that may vary based on context. */
    VIRTUAL_BUTTON_MENU, /**< Open the/a menu. */
    VIRTUAL_BUTTON_CHALLENGE, /**< Challenge to a card game. */
    VIRTUAL_BUTTON_LENGTH /**< Not a button. This value is used as the length of this enumeration of buttons. */
};

/** @brief Codes identifying a specific gamepad joystick, left or right. */
enum
{
    JOYSTICK_NONE = 0, /**< Neither gamepad joystick. */
    JOYSTICK_LEFT, /**< Left gamepad joystick. */
    JOYSTICK_RIGHT /**< Right gamepad joystick. */
};

/** @brief Codes identifying a peripheral, device, etc. that may have produced input. */
enum
{
    INPUT_DEVICE_NONE = 0, /**< Equivalent to null. Effectively means there has not yet been any input. */
    INPUT_DEVICE_GAMEPAD, /**< Input from a gamepad/controller. */
    INPUT_DEVICE_DESKTOP /**< Input from a desktop with a keyboard and mouse. This does not mean the device has a
                              desktop form factor; it may actually be a laptop, tablet, etc. */
};

/** @brief Codes identifying the possible sources of directional input from a gamepad. D-pad, joystick, or neither. */
enum
{
    GAMEPAD_DIRECTIONAL_NONE = 0, /**< Equivalent to null. Effectively means a gamepad isn't in use at the moment. */
    GAMEPAD_DIRECTIONAL_DPAD, /**< The D-pad (directional pad) is being used to input directions. */
    GAMEPAD_DIRECTIONAL_JOYSTICK /**< The joystick is being used to input directions. */
};

/** @brief Represents a single input event along with relevant information like "what" and "where". */
typedef struct
{
    int action; /**< The type of input. A keyboard key pressed, gamepad button released, etc. */
    int button; /**< For keyboard and gamepad input. The button pressed or released. */
    Vector2i position; /**< For mouse input. The mouse's (X, Y) position in low-resolution coordinates. */
    bool isRepetition;  /**< `true` if this input is a subsequent reptition of a held key or button. */
} Input;
#define INPUT_INIT {/* action: */ INPUT_NONE, /* button: */ VIRTUAL_BUTTON_NONE, /* position: */ VECTOR2I_INIT, \
    /* isRepetition: */ false}

/** @brief Initializes private variables and sets default values. To be called when the program is starting up. */
extern void InitInput(void);

/** @brief Releases resources used for input. To be called when the program is shutting down. */
extern void DestroyInput(void);

/**
 * @brief Check for and collect input events performed by a user.
 *
 * @details Checks the current state of multiple sources of input for new presses, releases, and movements. New events
 * are appended to a queue to be popped via PopInput(). Due to the underlying implementation in raylib, this must be
 * called by the main/draw thread.
 */
extern void PollInput(void);

/**
 * @brief Get input events that happened since the last call to this function.
 *
 * @details Try to get a recent input event found while polling. If there is an input event awaiting processing, this
 * function will 1) return `true` and 2) assign the output parameter with the event. Called until `false` is returned.
 *
 * @param outInputPtr [Output] A pointer to an Input instance to be assigned with a new input event.
 * @return `true` if there is at least one queued input event, `false` if there no (remaining) recent input.
 */
extern bool PopInput(Input* outInputPtr);

/**
 * @brief Prevent input events from being queued.
 *
 * @details Ignore input events. Input processing can be un-ignored with ResumeInput(). This is intended for temporary
 * use at times when phantom input is possible. For example, when toggling switching in or out of fullscreen mode.
 */
extern void PauseInput(void);

/**
 * @brief Allow input events to be queued.
 *
 * @details Continue processing input events. This undoes PauseInput(). This resumption is more of a request in that a
 * small delay will be applied before input events actually resume.
 */
extern void ResumeInput(void);

/**
 * @brief Returns `true` if input has been idle for some time.
 *
 * @details Returns `true` if input from any source has been missing for some non-trivial amount of time. This means,
 * for example, no key/button has been pressed for a few seconds and a focused widget may show an input prompt.
 *
 * @returns `true` if no input has been received recently, `false` if the user has been presses keys or similar.
 */
extern bool IsInputIdle(void);

/**
 * @brief Returns `true` if input prompts should be shown.
 *
 * @details Returns `true` at times when an input prompt would be helpful to a user. This becomes `true` after input has
 * been missing for a few seconds or so and continues for a very brief time after receiving the next input.
 *
 * @return `true if input is idle or has recently been idle and suggestions to a user are appropriate.
 */
extern bool ShouldShowInputPrompt(void);

/**
 * @brief Resets input timers/counters.
 *
 * @details Resets timing-related variables to zero or false. This has the effect of un-idling input and ignoring the
 * cooldown and, for example, hiding input prompts immediately.
 */
extern void ResetInputTimer(void);

/**
 * @brief Determines if the given input was produced by a mouse (e.g. left-click, the cursor moved, etc.).
 * @param input An input event.
 * @return `true` if the event was prodcued by a mouse, `false` if not.
 */
extern bool IsMouseInput(const Input& input);

/**
 * @brief Determines if the given input was a left or right mouse click.
 * @param input An input event.
 * @return `true` if the event was a mouse left-click or right-click, `false` if not.
 */
extern bool IsMouseClick(const Input& input);

/**
 * @brief Determines if the given button, either as a keyboard key or gamepad button, is currently pressed/down.
 * @param button A button whose status is sought.
 * @return `true` if the button is currently pressed/down, `false` if not.
 */
extern bool IsButtonPressed(int button);

/**
 * @brief Determines if a keyboard key is pressed and, if so, gets it.
 *
 * @details Determines if any keyboard key is pressed at the time this function is called. If a key is pressed, the
 * output parameter will be assigned with its value. In the event more than one key is pressed, the output parameter
 * will be assigned with the most recent key pressed.
 *
 * @param[out] outKeyPtr Pointer to a KeyboardKey instance to be assigned with the most recent keyboard key to be
 * pressed, if a key is pressed.
 * @return `true` if a keyboard key is pressed, `false` if none are.
 */
extern bool IsAnyKeyboardKeyPressed(KeyboardKey* outKeyPtr);

/**
 * @brief Determines if a gamepad button is pressed and, if so, gets it.
 *
 * @details Determines if any gamepad (contoller) button is pressed at the time this function is called. If a button is
 * pressed, the output parameter will be assigned with its value. In the event more than one button is pressed, the
 * output paramter will be assigned with the most recent button pressed.
 *
 * @param[out] outButtonPtr Pointer to a GamepadButton instance to be assigned with the one most recent gamepad button
 * to be pressed, if a button is pressed.
 * @return `true` if a gamepad button is pressed, `false` if none are.
 */
extern bool IsAnyGamepadButtonPressed(GamepadButton* outButtonPtr);

/**
 * @brief Determines if either joystick is tilted/moved and, if so, identifies which.
 *
 * @details Determines if either joystick, left or right, of the given gamepad is currently tilted away from its upright
 * resting position. If either joystick is tilted, the output parameter will be assigned with the left or right value to
 * indicate which. In the event both are tilted, the output parameter will be assigned with the left value.
 *
 * @param gamepadIndex Index, ID, etc. of a connected gamepad (controller) whose joysticks will be checked.
 * @param[out] outJoystickPtr Pointer to an integer instance to be assigned with a value indicating which joystick, left
 * or right, is tilted, if either.
 * @return `true` if either joystick of the given gamepad is tilted, `false` if neither are.
 */
extern bool IsGamepadJoystickTilted(int gamepadIndex, int* outJoystickPtr);

/**
 * @brief Determines if the given gamepad is being operated, actuated, used, etc.
 *
 * @details For the given gamepad, determines if any button is pressed or if either joystick is tilted at the time this
 * function is called. If the gamepad with the given index doesn't exist, this will immediately return `false.`
 *
 * @param gamepadIndex Index, ID, etc. of a connected gamepad (controller) to be checked for active input.
 * @return `true` if any button or either joystick of the gamepad is being pressed or tilted, or `false` if not.
 */
extern bool IsGamepadActuated(int gamepadIndex);

/**
 * @brief Gets a code indicating which device most-recently produced consumed input.
 *
 * @details Gets a code indicating which peripheral was last used to produce input to this program. In other words, get
 * "gamepad" or "desktop." Note that the input that isn't bound does not affect this.
 *
 * @return An enumeration value identifying the most recent device to provide input.
 */
extern int GetLastInputDevice(void);

/**
 * @brief Gets a code indicating which source of directional input is being used on a gamepad: D-pad or joystick.
 *
 * @details Gets a code indicating whether the source of up, right, down, left input from a gamepad is coming from a
 * D-pad or joystick. If a gamepad is not in use at the moment, a code for none or neither is returned.
 *
 * @return An enumeration value identifying which part of a gamepad is being used to input directions.
 */
extern int GetLastGamepadDirectionSource(void);

/**
 * @brief Gets the keyboard key enum value as a string as it would be in a source file (e.g. "KEY_APOSTROPHE").
 * @param key Enumeration value for a keyboard key.
 * @return The enum value as a programmer would write it, or an empty string if the value is unknown.
 */
 extern string KeyboardKeyToEnumString(KeyboardKey key);

/**
 * @brief Gets the given keyboard key as a string. The string will be a colloquial term for the key.
 *
 * @details Returns an unabbreviated string that a human would be able to read equivalent to the given 'KeyboardKey'
 * value. For example, passing the enumeration value KEY_LEFT_CONTROL would return "LEFT CONTROL".
 *
 * @param key A value in the 'KeyboardKey' enumeration.
 * @return A string naming the key using terminology a normal person would understand.
 */
extern string KeyboardKeyToReadableString(KeyboardKey key);

/**
 * @brief Gets the gamepad button enum value as a string as it would be in a source file (e.g. "GAMEPAD_BUTTON_MIDDLE").
 * @param button Enumeration value for a gamepad button.
 * @return The enum value as a programmer would write it, or an empty string if the value is unknown.
 */
extern string GamepadButtonToEnumString(GamepadButton button);

/**
 * @brief Gets the enum value as a human-readable string that a user could understand (e.g. "D-PAD UP").
 * @param button Enumeration value for a gamepad button.
 * @return A short, human-readable description of the gamepad button, or an empty string if the value is unknown.
 */
extern string GamepadButtonToReadableString(GamepadButton button);

/**
 * @brief Gets the keyboard enum value (e.g. KEY_APOSTROPHE) equivalent to the given string (e.g. "KEY_APOSTROPHE").
 * @param str A keyboard key enum value as a string.
 * @return The keyboard key enum value of the given string.
 */
extern KeyboardKey EnumStringToKeyboardKey(const string& str);

/**
 * @brief Gets the gamepad button enum value equivalent to the given string (e.g. "GAMEPAD_BUTTON_MIDDLE").
 * @param str A gamepad button enum value as a string.
 * @return The gamepad button enum value of the given string.
 */
extern GamepadButton EnumStringToGamepadButton(const string& str);

#endif /* _INPUT_HPP_ */
