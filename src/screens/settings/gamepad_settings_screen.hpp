/**
 * @file gamepad_settings_screen.hpp
 * @brief Declaration of the gamepad settings screen.
 */

#ifndef _GAMEPAD_SETTINGS_SCREEN_HPP_
#define _GAMEPAD_SETTINGS_SCREEN_HPP_

#include "keyboard_settings_screen.hpp"

/** @brief Gamepad settings (bindings) screen. Used to map gamepad buttons to virtual buttons. */
class GamepadSettingsScreen : public KeyboardSettingsScreen
{
public:
    /** @copydoc Screen::Load() */
    void Load(void) override;

private:
    /**
     * @brief Checks the current state of input for an pressed button or tilted joystick to bind.
     *
     * @details Checks for actuated input from an appropriate device and, if found, completes the binding. For example,
     * if the user has opted to bind a gamepad button to the virtual D-pad up button, this checks for any pressed
     * buttons, updates the global configuration with that button, and tries to write the configuration to disk.
     *
     * @param target Target of the binding. An enumeration value.
     * @return `true` to indicate something was bound, `false` if still waiting for input.
     */
    bool _Bind(int target) override;

    /** @copydoc KeyboardSettingsScreen::_OnTargetClicked() */
    void _OnTargetClicked(int target) override;

    /** @copydoc KeyboardSettingsScreen::_OnTargetHovered() */
    void _OnTargetHovered(int target) override;

    /* Note: A half-dozen variables and functions are inherited from KeyboardSettingsScreen. */
};

#endif /* _GAMEPAD_SETTINGS_SCREEN_HPP_ */
