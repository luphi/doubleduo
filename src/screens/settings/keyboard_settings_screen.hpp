/**
 * @file keyboard_settings_screen.hpp
 * @brief Declaration of the keyboard settings screen.
 */

#ifndef _KEYBOARD_SETTINGS_SCREEN_HPP_
#define _KEYBOARD_SETTINGS_SCREEN_HPP_

#include <string> /* std::string */

using std::string;

#include "input.hpp"
#include "screen.hpp"
#include "ui.hpp"

/** @brief Discrete states of the keyboard and gamepad settings screens. */
enum
{
    SETTINGS_STATE_MENU = 0, /**< Input is going to the menu. */
    SETTINGS_STATE_DEBOUNCE, /**< Very brief pause coming and going from the other states. Prevents unwanted input. */
    SETTINGS_STATE_BINDING /**< The screen is waiting for the user to press a key, button, etc. to be bound. */
};

/** @brief Codes of virtual buttons and similar that may be bound with actual keyboard keys or gamepad buttons. */
enum
{
    BINDING_TARGET_NONE = 0, /**< Lack of a virtual key/button. Indicates no input is being bound. */
    BINDING_TARGET_DPAD_UP, /**< Up directional pad (D-pad) button. */
    BINDING_TARGET_DPAD_RIGHT, /**< Right directional pad (D-pad) button. */
    BINDING_TARGET_DPAD_LEFT, /**< Left directional pad (D-pad) button. */
    BINDING_TARGET_DPAD_DOWN, /**< Down directional pad (D-pad) button. */
    BINDING_TARGET_CANCEL, /**< Cancel button. */
    BINDING_TARGET_CHALLENGE, /**< Challenge button. */
    BINDING_TARGET_MENU, /**< Menu button. */
    BINDING_TARGET_ACTION, /**< Generic, affirmative action button. */
    BINDING_TARGET_JOYSTICK, /**< Left vs. right joystick. */
    BINDING_TARGET_GAMEPAD, /**< Gamepad index. */
    BINDING_TARGET_LENGTH /**< Count of binding targets. Useful as an array length. */
};

/** @brief Keyboard settings (bindings) screen. Used to map keyboard keys to virtual buttons. */
class KeyboardSettingsScreen : public Screen
{
public:
    /** @brief Default constructor. */
    KeyboardSettingsScreen(void);

    /** @copydoc Screen::Step() */
    void Step(void) override;

    /** @copydoc Screen::Respond(Input) */
    void Respond(const Input& input) override;

    /** @copydoc Screen::DrawHiRes() */
    void DrawHiRes(void) override;

    /** @copydoc Screen::Load() */
    void Load(void) override;

    /** @copydoc Screen::Unload() */
    void Unload(void) override;

    /** @copydoc Screen::Enter(int) */
    void Enter(int fromScreenId) override;

protected:
    int _state;
    int _target; /**< Identifier of the current binding target, or lack thereof. */
    float _countdownInSeconds; /**< Count of seconds since binding began. Used to cancel binding with a timeout. */
    Menu _menu; /**< The sole menu in the screen which lists binding targets, plus a "BACK" button. */
    KeyValuePairs _kvp; /**< Key-value pair showing what the hovered menu item (e.g. "D-PAD UP") is currently bound to
                             (e.g. "UP ARROW"), instructions for the user (e.g. "PRESS A KEY"), or "TIMED OUT". */
    bool _isKvpDrawn; /**< `true` when the key-value pairs of descriptions and bindings should be shown. */
    string _instruction; /**< "PRESS A KEY" or "PRESS A BUTTON" or similar instruction for the user. */

    /**
     * @brief Sets the displayed key-value pairs, resizes them, and centers them at the top of the screen.
     * @param key The key of the key-value pair (e.g. "BOUND TO:").
     * @param value The value of the key-value pair (e.g. "UP ARROW").
     */
    void _SetKeyValuePair(const string& key, const string& value);

    /**
     * @brief Checks the current state of input for a pressed key to bind.
     *
     * @details Checks for actuated input from an appropriate device and, if found, completes the binding. For example,
     * if the user has opted to bind a keyboard key to the virtual D-pad up button, this checks for any pressed keys,
     * updates the global configuration with that key, and tries to write the configuration to disk.
     *
     * @param target Target of the binding. An enumeration value.
     * @return `true` to indicate something was bound, `false` if still waiting for input.
     */
    virtual bool _Bind(int target);

    /**
     * @brief Function called when the user selects one of the binding targets in the menu.
     *
     * @details Begins a binding by setting the text of the key-value pair at the top of the screen to give the user an
     * instruction, sets the binding target variable, and resets the cowndown timer.
     *
     * @param target Code for the specific virtual input to be bound.
     */
    virtual void _OnTargetClicked(int target);

    /**
     * @brief Function called when the user hovers over one of the binding targets in the menu.
     *
     * @details Sets the text of the key-value pair at the top of the screen to a human-readable description of the
     * input that would be bound (if the menu item is selected).
     *
     * @param target Code for the specific virtual input that would be bound if the hovered menu item is selected.
     */
    virtual void _OnTargetHovered(int target);
};

#endif /* _KEYBOARD_SETTINGS_SCREEN_HPP_ */
