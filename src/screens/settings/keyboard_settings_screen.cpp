/**
 * @file keyboard_settings_screen.cpp
 * @brief Implementation of the keyboard settings screen.
 */

#include "keyboard_settings_screen.hpp"

#include <cmath> /* ceilf() */
#include <string> /* std::string, std::to_string() */
#include <utility> /* std::make_pair(), std::pair */
#include <vector> /* std::vector */

using std::make_pair;
using std::pair;
using std::string;
using std::to_string;
using std::vector;

#include "raylib.h"

#include "common.hpp"
#include "config.hpp"
#include "constants.hpp"
#include "globals.hpp"
#include "input.hpp"
#include "locale.hpp"
#include "screen.hpp"
#include "ui.hpp"

KeyboardSettingsScreen::KeyboardSettingsScreen(void) : Screen()
{
    this->_state = SETTINGS_STATE_MENU;
    this->_target = BINDING_TARGET_NONE;
    this->_countdownInSeconds = 0.0f;
    this->_isKvpDrawn = false;
    this->_instruction = "";

    this->_menu.onExit = [this](void) { this->_TransitionToScreen(SCREEN_MAIN_MENU); };
}

void KeyboardSettingsScreen::Step(void)
{
    /* If in the brief window of time between states where checking input state is questionable. */
    if (this->_state == SETTINGS_STATE_DEBOUNCE)
    {
        this->_countdownInSeconds -= GAME_LOOP_TIME_STEP_IN_SECONDS; /* Continue counting down. */

        if (this->_countdownInSeconds <= 0.0f) /* If the debounce time has elapsed. */
        {
            if (this->_target != BINDING_TARGET_NONE) /* If transitioining TO the binding state. */
            {
                this->_state = SETTINGS_STATE_BINDING;
                this->_countdownInSeconds = INPUT_BINDING_TIMEOUT_IN_SECONDS;
            }
            else /* If transitioning AWAY from the binding state. */
                this->_state = SETTINGS_STATE_MENU; /* Binding is done so return input to the menu. */
        }
    }

    if (this->_state == SETTINGS_STATE_BINDING) /* If currently binding an input to a virtual button. */
    {
        const int prevCountdownAsInt = (int)ceilf(this->_countdownInSeconds);
        this->_countdownInSeconds   -= GAME_LOOP_TIME_STEP_IN_SECONDS;
        const int currCountdownAsInt = (int)ceilf(this->_countdownInSeconds);

        if (currCountdownAsInt!= prevCountdownAsInt) /* If a full second has passed (e.g. 3 -> 2). */
            this->_SetKeyValuePair(this->_instruction, to_string(currCountdownAsInt) + GetString("..."));

        /* Check for an appropriate input for the target. This returns `true` if such input was found. */
        const bool isBound = this->_Bind(this->_target);

        /* If some real input was bound to the virtual input or the user failed to provide input in time. */
        if (isBound || this->_countdownInSeconds <= 0.0f)
        {
            this->_state = SETTINGS_STATE_DEBOUNCE;
            this->_target = BINDING_TARGET_NONE;
            this->_countdownInSeconds = INPUT_BINDING_DEBOUNCE_TIME_IN_SECONDS;

            if (!isBound) /* If binding timed out. */
                this->_SetKeyValuePair(this->_instruction, GetString("TIMED OUT"));

            ResumeInput();
            ResetInputTimer(); /* Reset timers so the input prompt doesn't confusingly and briefly appear. */
        }
    }
}

void KeyboardSettingsScreen::Respond(const Input& input)
{
    if (this->_state == SETTINGS_STATE_MENU) /* If input is going to the menu, not to binding. */
        (void)this->_menu.Respond(input); /* Pass the input to the menu. */
}

void KeyboardSettingsScreen::DrawHiRes(void)
{
    if (this->_isKvpDrawn)
        this->_kvp.Draw();

    this->_menu.Draw(); /* Do this second so its input prompt can be drawn on top of the KVP. */
}

void KeyboardSettingsScreen::Load(void)
{
    this->_menu.Load();
    this->_kvp.Load();

    /* This screen's general layout looks like: */
    /*                                                           */
    /*                ---------------------------                */
    /*                |   BOUND TO:             |                */
    /*                |              UP ARROW   |                */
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
    /*                   |   BACK            |                   */
    /*                   ---------------------                   */
    /*                                                           */
    /* The menu on the bottom allows rebinding. For example, clicking the "UP" button will cause this screen to wait */
    /* for keyboard input. Whatever key is pressed at that time will then be bound as the up (direction) button. */
    /* The "BOUND TO: UP ARROW" key-value pair is reused for a couple things. It primarily shows the currently-bound */
    /* key. Secondarily, it will give the user instructions like "PRESS A KEY" or a give the user a message like */
    /* "TIMED OUT". */

    /* Populate the menu with entries for each virtual button that can be bound to a keyboard key. */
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
    this->_menu.AddButton(GetString("BACK"), [this](void) { this->_TransitionToScreen(SCREEN_MAIN_MENU); },
        [this](void) { this->_OnTargetHovered( BINDING_TARGET_NONE); });
    /* Borrow the hover callback to set the initial text, and size, of the key-value pair (KVP). */
    this->_OnTargetHovered(BINDING_TARGET_DPAD_UP);
    /* Automatically size the menu and cap its height to what's remaining after substracting the height of the KVP. */
    const int maxHeight = gRenderParams.uiRect.height - this->_kvp.rect.height;
    this->_menu.Autosize(&maxHeight);
    /* Horizontally center it and vertically align it towards the bottom of the screen. */
    this->_menu.Move(GetRectCenterXi(gRenderParams.uiRect) - (this->_menu.rect.width / 2),
        GetRectBottomEdgeYi(gRenderParams.uiRect) - this->_menu.rect.height);

    /* The instruction to give to the user. Specific to this keyboard screen. The other one says "button." */
    this->_instruction = GetString("PRESS A KEY");
}

void KeyboardSettingsScreen::Unload(void)
{
    this->_menu.Clear();
}

void KeyboardSettingsScreen::Enter(int /* fromScreenId */)
{
    this->_menu.SetFocus(true);
}

void KeyboardSettingsScreen::_SetKeyValuePair(const string& key, const string& value)
{
    this->_kvp.Set(vector<pair<string, string>> { make_pair(key, value) });
    this->_kvp.Autosize();
    this->_kvp.Move(GetRectCenterXi(gRenderParams.uiRect) - (this->_kvp.rect.width / 2),
        GetRectTopEdgeYi(gRenderParams.uiRect));
}

bool KeyboardSettingsScreen::_Bind(int target)
{
    if (target >= BINDING_TARGET_DPAD_UP && target <= BINDING_TARGET_ACTION)
    {
        /* If a keyboard key was pressed. (This function also outputs the key that was pressed.) */
        KeyboardKey pressedKey; /* Output parameter. */
        if (IsAnyKeyboardKeyPressed(&pressedKey))
        {
            /* Update the appropriate binding in the global config with the key that was just pressed. */
            switch (target)
            {
            case BINDING_TARGET_DPAD_UP:    gConfig.keyUp        = pressedKey; break;
            case BINDING_TARGET_DPAD_RIGHT: gConfig.keyRight     = pressedKey; break;
            case BINDING_TARGET_DPAD_LEFT:  gConfig.keyLeft      = pressedKey; break;
            case BINDING_TARGET_DPAD_DOWN:  gConfig.keyDown      = pressedKey; break;
            case BINDING_TARGET_CANCEL:     gConfig.keyCancel    = pressedKey; break;
            case BINDING_TARGET_CHALLENGE:  gConfig.keyChallenge = pressedKey; break;
            case BINDING_TARGET_MENU:       gConfig.keyMenu      = pressedKey; break;
            case BINDING_TARGET_ACTION:     gConfig.keyAction    = pressedKey; break;
            }

            this->_OnTargetHovered(target); /* Show the newly-bound key. */
            Config::Write(gConfig, true); /* Try to write the now-updated configuration to disk. */
            ResetInputTimer(); /* Reset timers so the input prompt doesn't confusingly and briefly appear. */
            return true;
        }
    }

    return false;
}

void KeyboardSettingsScreen::_OnTargetClicked(int target)
{
    if (target >= BINDING_TARGET_DPAD_UP && target <= BINDING_TARGET_ACTION)
    {
        this->_state = SETTINGS_STATE_DEBOUNCE;
        this->_target = target;
        this->_countdownInSeconds = INPUT_BINDING_DEBOUNCE_TIME_IN_SECONDS;

        /* Set the key-value pair at the top of the screen so it will (initially) say: */
        /*   PRESS A KEY   */
        /*          3...   */
        /* With "2..." and "1..." following as time goes by. */
        this->_SetKeyValuePair(this->_instruction, to_string((int)INPUT_BINDING_TIMEOUT_IN_SECONDS) + GetString("..."));
        this->_isKvpDrawn = true;

        PauseInput();
    }
}

void KeyboardSettingsScreen::_OnTargetHovered(int target)
{
    if (target >= BINDING_TARGET_DPAD_UP && target <= BINDING_TARGET_ACTION)
    {
        string value = "";
        switch (target)
        {
        case BINDING_TARGET_DPAD_UP:    value = KeyboardKeyToReadableString(gConfig.keyUp);        break;
        case BINDING_TARGET_DPAD_RIGHT: value = KeyboardKeyToReadableString(gConfig.keyRight);     break;
        case BINDING_TARGET_DPAD_LEFT:  value = KeyboardKeyToReadableString(gConfig.keyLeft);      break;
        case BINDING_TARGET_DPAD_DOWN:  value = KeyboardKeyToReadableString(gConfig.keyDown);      break;
        case BINDING_TARGET_CANCEL:     value = KeyboardKeyToReadableString(gConfig.keyCancel);    break;
        case BINDING_TARGET_CHALLENGE:  value = KeyboardKeyToReadableString(gConfig.keyChallenge); break;
        case BINDING_TARGET_MENU:       value = KeyboardKeyToReadableString(gConfig.keyMenu);      break;
        case BINDING_TARGET_ACTION:     value = KeyboardKeyToReadableString(gConfig.keyAction);    break;
        }

        this->_SetKeyValuePair(GetString("BOUND TO:"), value);
        this->_isKvpDrawn = true;
    }
    else
        this->_isKvpDrawn = false;
}
