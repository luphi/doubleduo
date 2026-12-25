/**
 * @file gamepad_settings_screen.cpp
 * @brief Implementation of the gamepad settings screen.
 */

#include "gamepad_settings_screen.hpp"

#include <string> /* std::string, std::to_string() */

using std::string;
using std::to_string;

#include "raylib.h"

#include "config.hpp"
#include "constants.hpp"
#include "globals.hpp"
#include "input.hpp"
#include "locale.hpp"
#include "screen.hpp"
#include "ui.hpp"

#ifndef MAX_GAMEPADS /* Used by raylib internally and may or may not be defined by an included header. */
    #define MAX_GAMEPADS 4
#endif

void GamepadSettingsScreen::Load(void)
{
    this->_menu.Load();
    this->_kvp.Load();

    /* This screen's general layout looks like: */
    /*                                                           */
    /*                ---------------------------                */
    /*                |   BOUND TO:             |                */
    /*                |              D-PAD UP   |                */
    /*                ---------------------------                */
    /*                                                           */
    /*                   ---------------------                   */
    /*                   | > UP              |                   */
    /*                   |   RIGHT           |                   */
    /*                   |   LEFT            |                   */
    /*                   |   DOWN            |                   */
    /*                   |   CANCEL          |                   */
    /*                   |   CHALLENGE       |                   */
    /*                   |   MENU            |                   */
    /*                   |   ACTION          |                   */
    /*                   |   JOYSTICK        |                   */
    /*                   |   GAMEPAD         |                   */
    /*                   |   BACK            |                   */
    /*                   ---------------------                   */
    /*                                                           */
    /* The menu on the bottom allows rebinding. For example, clicking the "UP" button will cause this screen to wait */
    /* for gamepad input. Whatever button is pressed at that time will then be bound as the up (direction) button. */
    /* The "BOUND TO: D-PAD UP" key-value pair is reused for a couple things. It primarily shows the currently-bound */
    /* button. Secondarily, it will give the user instructions like "PRESS A BUTTON" or "TILT A JOYSTICK", or a give */
    /* the user a message like "TIMED OUT". */

    /* Populate the menu with entries for each virtual button that can be bound to a gamepad button. */
    this->_menu.AddButton(GetString("UP"), [this](void) { this->_OnTargetClicked(BINDING_TARGET_DPAD_UP); },
        [this](void) { this->_OnTargetHovered(BINDING_TARGET_DPAD_UP); });
    this->_menu.AddButton(GetString("RIGHT"), [this](void) { this->_OnTargetClicked(BINDING_TARGET_DPAD_RIGHT); },
        [this](void) { this->_OnTargetHovered(BINDING_TARGET_DPAD_RIGHT); });
    this->_menu.AddButton(GetString("LEFT"), [this](void) { this->_OnTargetClicked(BINDING_TARGET_DPAD_LEFT); },
        [this](void) { this->_OnTargetHovered(BINDING_TARGET_DPAD_LEFT); });
    this->_menu.AddButton(GetString("DOWN"), [this](void) { this->_OnTargetClicked(BINDING_TARGET_DPAD_DOWN); },
        [this](void) { this->_OnTargetHovered(BINDING_TARGET_DPAD_DOWN); });
    this->_menu.AddButton(GetString("CANCEL"), [this](void) { this->_OnTargetClicked(BINDING_TARGET_CANCEL); },
        [this](void) { this->_OnTargetHovered(BINDING_TARGET_CANCEL); });
    this->_menu.AddButton(GetString("CHALLENGE"), [this](void) { this->_OnTargetClicked(BINDING_TARGET_CHALLENGE); },
        [this](void) { this->_OnTargetHovered(BINDING_TARGET_CHALLENGE); });
    this->_menu.AddButton(GetString("MENU"), [this](void) { this->_OnTargetClicked(BINDING_TARGET_MENU); },
        [this](void) { this->_OnTargetHovered(BINDING_TARGET_MENU); });
    this->_menu.AddButton(GetString("ACTION"), [this](void) { this->_OnTargetClicked(BINDING_TARGET_ACTION); },
        [this](void) { this->_OnTargetHovered(BINDING_TARGET_ACTION); });
    this->_menu.AddButton(GetString("JOYSTICK"), [this](void) { this->_OnTargetClicked(BINDING_TARGET_JOYSTICK); },
        [this](void) { this->_OnTargetHovered(BINDING_TARGET_JOYSTICK); });
    this->_menu.AddButton(GetString("GAMEPAD"), [this](void) { this->_OnTargetClicked(BINDING_TARGET_GAMEPAD); },
        [this](void) { this->_OnTargetHovered(BINDING_TARGET_GAMEPAD); });
    this->_menu.AddButton(GetString("BACK"), [this](void) { this->_TransitionToScreen(SCREEN_MAIN_MENU); },
        [this](void) { this->_OnTargetHovered(BINDING_TARGET_NONE); });
    /* Borrow the hover callback to set the initial text, and size, of the key-value pair (KVP). */
    this->_OnTargetHovered(BINDING_TARGET_DPAD_UP);
    /* Automatically size the menu and cap its height to what's remaining after substracting the height of the KVP. */
    const int maxHeight = gRenderParams.uiRect.height - this->_kvp.rect.height;
    this->_menu.Autosize(&maxHeight);
    /* Horizontally center it and vertically align it towards the bottom of the screen. */
    this->_menu.Move(GetRectCenterXi(gRenderParams.uiRect) - (this->_menu.rect.width / 2),
        GetRectBottomEdgeYi(gRenderParams.uiRect) - this->_menu.rect.height);

    /* The instruction to give to the user. Specific to this gamepad screen. The other one says "key." */
    this->_instruction = GetString("PRESS A BUTTON");
}

bool GamepadSettingsScreen::_Bind(int  target)
{
    if (target >= BINDING_TARGET_DPAD_UP && target <= BINDING_TARGET_ACTION)
    {
        /* If binding one of the D-pad or face buttons. */

        /* If a gamepad button was pressed. (This function also outputs the button that was pressed.) */
        GamepadButton pressedButton; /* Output parameter. */
        if (IsAnyGamepadButtonPressed(&pressedButton))
        {
            /* Update the appropriate binding in the global config with the button that was just pressed. */
            switch (target)
            {
            case BINDING_TARGET_DPAD_UP:    gConfig.buttonUp        = pressedButton; break;
            case BINDING_TARGET_DPAD_RIGHT: gConfig.buttonRight     = pressedButton; break;
            case BINDING_TARGET_DPAD_LEFT:  gConfig.buttonLeft      = pressedButton; break;
            case BINDING_TARGET_DPAD_DOWN:  gConfig.buttonDown      = pressedButton; break;
            case BINDING_TARGET_CANCEL:     gConfig.buttonCancel    = pressedButton; break;
            case BINDING_TARGET_CHALLENGE:  gConfig.buttonChallenge = pressedButton; break;
            case BINDING_TARGET_MENU:       gConfig.buttonMenu      = pressedButton; break;
            case BINDING_TARGET_ACTION:     gConfig.buttonAction    = pressedButton; break;
            }

            this->_OnTargetHovered(target); /* Show the newly-bound button. */
            Config::Write(gConfig, true); /* Try to write the now-updated configuration to disk. */
            ResetInputTimer(); /* Reset timers so input prompts don't confusingly and briefly appear. */
            return true;
        }
    }
    else if (target == BINDING_TARGET_JOYSTICK) /* If choosing the joystick to use. */
    {
        int joystick; /* Output parameter. */
        if (IsGamepadJoystickTilted(gConfig.gamepadIndex, &joystick))
        {
            gConfig.joystick = joystick; /* Update the global configuration with the tilted joystick. */
            this->_OnTargetHovered(target); /* Show the newly-bound joystick. */
            Config::Write(gConfig, true); /* Try to write the now-updated configuration to disk. */
            ResetInputTimer(); /* Reset timers so input prompts don't confusingly and briefly appear. */
            return true;
        }
    }
    else if (target == BINDING_TARGET_GAMEPAD) /* If choosing which gamepad to use. */
    {
        /* Cycle through the possible gamepads and check them for any input. */
        for (int index = 0; index < MAX_GAMEPADS; index++)
        {
            if (IsGamepadActuated(index))
            {
                gConfig.gamepadIndex = index; /* Update the global configuration with this gamepad. */
                this->_OnTargetHovered(target); /* Show the newly-bound gamepad. */
                Config::Write(gConfig, true); /* Try to write the now-updated configuration to disk. */
                ResetInputTimer(); /* Reset timers so input prompts don't appear. */
                return true;
            }
        }
    }

    return false;
}

void GamepadSettingsScreen::_OnTargetClicked(int target)
{
    if (target >= BINDING_TARGET_DPAD_UP && target <= BINDING_TARGET_GAMEPAD)
    {
        this->_state = SETTINGS_STATE_DEBOUNCE;
        this->_target = target;
        this->_countdownInSeconds = INPUT_BINDING_DEBOUNCE_TIME_IN_SECONDS;

        switch (target)
        {
        case BINDING_TARGET_DPAD_UP:
        case BINDING_TARGET_DPAD_RIGHT:
        case BINDING_TARGET_DPAD_LEFT:
        case BINDING_TARGET_DPAD_DOWN:
        case BINDING_TARGET_CANCEL:
        case BINDING_TARGET_CHALLENGE:
        case BINDING_TARGET_MENU:
        case BINDING_TARGET_ACTION:   this->_instruction = GetString("PRESS A BUTTON");  break;
        case BINDING_TARGET_JOYSTICK: this->_instruction = GetString("TILT A JOYSTICK"); break;
        case BINDING_TARGET_GAMEPAD:  this->_instruction = GetString("USE A GAMEPAD");   break;
        }

        this->_SetKeyValuePair(this->_instruction, to_string((int)INPUT_BINDING_TIMEOUT_IN_SECONDS) + GetString("..."));
        this->_isKvpDrawn = true;

        PauseInput();
    }
}

void GamepadSettingsScreen::_OnTargetHovered(int target)
{
    if (target >= BINDING_TARGET_DPAD_UP && target <= BINDING_TARGET_GAMEPAD)
    {
        string value = "";
        switch (target)
        {
        case BINDING_TARGET_DPAD_UP:    value = GamepadButtonToReadableString(gConfig.buttonUp);        break;
        case BINDING_TARGET_DPAD_RIGHT: value = GamepadButtonToReadableString(gConfig.buttonRight);     break;
        case BINDING_TARGET_DPAD_LEFT:  value = GamepadButtonToReadableString(gConfig.buttonLeft);      break;
        case BINDING_TARGET_DPAD_DOWN:  value = GamepadButtonToReadableString(gConfig.buttonDown);      break;
        case BINDING_TARGET_CANCEL:     value = GamepadButtonToReadableString(gConfig.buttonCancel);    break;
        case BINDING_TARGET_CHALLENGE:  value = GamepadButtonToReadableString(gConfig.buttonChallenge); break;
        case BINDING_TARGET_MENU:       value = GamepadButtonToReadableString(gConfig.buttonMenu);      break;
        case BINDING_TARGET_ACTION:     value = GamepadButtonToReadableString(gConfig.buttonAction);    break;
        case BINDING_TARGET_JOYSTICK:
            value = gConfig.joystick == JOYSTICK_LEFT ? GetString("LEFT") : GetString("RIGHT");
        break;
        case BINDING_TARGET_GAMEPAD:    value = GetGamepadName(gConfig.gamepadIndex);                   break;
        }

        this->_SetKeyValuePair(GetString("BOUND TO:"), value);
        this->_isKvpDrawn = true;
    }
    else
        this->_isKvpDrawn = false;
}
