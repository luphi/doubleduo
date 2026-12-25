/**
 * @file main_menu_screen.cpp
 * @brief Implementation of the main menu screen.
 */

#include "main_menu_screen.hpp"

#include "raylib.h"

#include "audio.hpp"
#include "common.hpp"
#include "config.hpp"
#include "constants.hpp"
#include "globals.hpp"
#include "input.hpp"
#include "locale.hpp"
#include "save.hpp"
#include "screen.hpp"
#include "ui.hpp"

/** @brief Discrete states of the main menu screen. */
enum
{
    MAIN_MENU_STATE_MAIN = 0, /**< Navigating the main menu with "NEW GAME", "SETTINGS", etc. options. */
    MAIN_MENU_STATE_SETTINGS, /**< Navigating the settings menu with "PROGRAM", "GAMEPAD", and "KEYBOARD" options. */
    MAIN_MENU_STATE_SAVES /**< The saves dialog is displayed so the user can choose a save to load. */
};

MainMenuScreen::MainMenuScreen(void) : Screen()
{
    this->_state = MAIN_MENU_STATE_MAIN;

    this->_settingsMenu.onExit = [this](void) { this->_SetState(MAIN_MENU_STATE_MAIN); };
    this->_saves.onExit = [this](void) { this->_SetState(MAIN_MENU_STATE_MAIN); };
    this->_saves.onSelect = [this](int slot) { this->_OnSaveSelected(slot); };
}

void MainMenuScreen::Respond(const Input& input)
{
    switch (this->_state)
    {
    case MAIN_MENU_STATE_MAIN:     (void)this->_mainMenu.Respond(input);     break;
    case MAIN_MENU_STATE_SETTINGS: (void)this->_settingsMenu.Respond(input); break;
    case MAIN_MENU_STATE_SAVES:    (void)this->_saves.Respond(input);        break;
    }
}

void MainMenuScreen::DrawHiRes(void)
{
    switch (this->_state)
    {
    case MAIN_MENU_STATE_MAIN:     this->_mainMenu.Draw();     break;
    case MAIN_MENU_STATE_SETTINGS: this->_settingsMenu.Draw(); break;
    case MAIN_MENU_STATE_SAVES:    this->_saves.Draw();        break;
    }
}

void MainMenuScreen::Load(void)
{
    this->_mainMenu.Load();
    this->_settingsMenu.Load();
    this->_saves.Load();

    this->_RepopulateMenu(); /* Populate the main menu and center it. */

    /* Populate the settings menu and center it. */
    this->_settingsMenu.AddButton(GetString("PROGRAM"), [this](void)
    {
        /* Transition to the program settings screen where program-level parameters can be modified. */
        this->_TransitionToScreen(SCREEN_PROGRAM_SETTINGS);
    });
    this->_settingsMenu.AddButton(GetString("GAMEPAD"), [this](void)
    {
        /* Transition to the gamepad settings screen where gamepad bindings can be modified. */
        this->_TransitionToScreen(SCREEN_GAMEPAD_SETTINGS);
    });
    this->_settingsMenu.AddButton(GetString("KEYBOARD"), [this](void)
    {
        /* Transition to the keyboard settings screen where keyboarding bindings can be modified. */
        this->_TransitionToScreen(SCREEN_KEYBOARD_SETTINGS);
    });
    this->_settingsMenu.AddButton(GetString("BACK"), [this](void)
    {
        /* Return to the main menu state that we originally transitioned from. */
        this->_SetState(MAIN_MENU_STATE_MAIN);
    });
    /* Automatically size the settings menu and place it in the center of the screen. */
    this->_settingsMenu.Autosize();
    this->_settingsMenu.Move(GetRectCenterXi(gRenderParams.uiRect) - (this->_settingsMenu.rect.width / 2),
        GetRectCenterYi(gRenderParams.uiRect) - (this->_settingsMenu.rect.height / 2));

    this->_saves.Reset(SAVES_DIALOG_MODE_LOAD); /* Rebuild the saves dialog in the load mode. */
}

void MainMenuScreen::Unload(void)
{
    this->_mainMenu.Clear();
    this->_settingsMenu.Clear();
}

void MainMenuScreen::Enter(int fromScreenId)
{
    /* If coming from the overworld, program settings, or developer screen. These can modify save files. */
    if (fromScreenId == SCREEN_OVERWORLD || fromScreenId == SCREEN_PROGRAM_SETTINGS || fromScreenId == SCREEN_DEV)
    {
        InitSaves(); /* Check the disk for changes to the save files. */
        this->_RepopulateMenu(); /* Repopulate the main menu so "LOAD" is appropriately included or excluded. */
        this->_saves.Reset(SAVES_DIALOG_MODE_LOAD); /* Rebuild the saves dialog in the load mode. */
    }

    this->_SetState(MAIN_MENU_STATE_MAIN);
}

void MainMenuScreen::_SetState(int state)
{
    if (state < MAIN_MENU_STATE_MAIN || state > MAIN_MENU_STATE_SAVES)
    {
        TraceLog(LOG_WARNING, "DD: Tried to enter non-existent main menu state %d", state);
        return;
    }

    switch (state)
    {
    case MAIN_MENU_STATE_MAIN:
        this->_mainMenu.SetFocus(true);
        this->_settingsMenu.SetFocus(false);
        this->_saves.SetFocus(false);
    break;

    case MAIN_MENU_STATE_SETTINGS:
        this->_mainMenu.SetFocus(false);
        this->_settingsMenu.SetFocus(true);
        this->_saves.SetFocus(false);
    break;

    case MAIN_MENU_STATE_SAVES:
        this->_mainMenu.SetFocus(false);
        this->_settingsMenu.SetFocus(false);
        this->_saves.SetFocus(true);
    break;
    }

    this->_state = state;
    ResetInputTimer(); /* Make sure input prompts disappear immediately. */
}

void MainMenuScreen::_RepopulateMenu(void)
{
    this->_mainMenu.Clear(); /* Remove all items from the menu. */

    /* Populate the main menu. */
    if (Save::GetSavesCount() > 0) /* If 1+ saves were read from disk and may be loaded. */
    {
        this->_mainMenu.AddButton(GetString("LOAD"), [this](void)
        {
            /* Enter the saves state where a saves dialog in shown. The user can select a saved game to load. */
            this->_SetState(MAIN_MENU_STATE_SAVES);
        });
    }
    this->_mainMenu.AddButton(GetString("NEW GAME"), [this](void)
    {
        /* Configure a couple global objects before transitioning to the overworld screen. */
        this->_OnNewGameClicked();
    });
    this->_mainMenu.AddButton(GetString("SETTINGS"), [this](void)
    {
        /* Enter the settings menu state where a different menu is shown. */
        this->_SetState(MAIN_MENU_STATE_SETTINGS);
    });
    if (gConfig.isDev) /* If configured for development via the configuration file. */
    {
        this->_mainMenu.AddButton(GetString("DEV MENU"), [this](void)
        {
            /* Transition to the developer menu/screen that makes testing certain features easier. */
            this->_TransitionToScreen(SCREEN_DEV);
        });
    }
    this->_mainMenu.AddButton(GetString("QUIT"), [this](void)
    {
        /* Exit the whole program by having main() return. */
        this->_TransitionToScreen(SCREEN_EXIT);
    });

    /* Automatically size the main menu to fit its entries and place it in the center of the screen. */
    this->_mainMenu.Autosize();
    this->_mainMenu.Move(GetRectCenterXi(gRenderParams.uiRect) - (this->_mainMenu.rect.width / 2),
        GetRectCenterYi(gRenderParams.uiRect) - (this->_mainMenu.rect.height / 2));
}

void MainMenuScreen::_OnNewGameClicked(void)
{
    /* Construct a new save model and make it the active one by assigning it to the global variable. */
    gSave = Save();
    /* Set parameters for the overworld that will place the player where the main quest begins. */
    gOverworldParams              = OverworldParameters();
    gOverworldParams.isDev        = false;
    gOverworldParams.toMapName    = MAP_CLASSROOM_SOUTHWEST_NAME;
    gOverworldParams.toPortalName = PORTAL_MAIN_QUEST_START_NAME;
    /* Transition to the overworld screen which will load its scene based on the above save and parameters. */
    this->_TransitionToScreen(SCREEN_OVERWORLD);
}

void MainMenuScreen::_OnSaveSelected(int slot)
{
    Save save; /* Output parameter. */
    if (Save::TryGetSave(slot, &save))
    {
        gSave = save; /* Assign the retrieved save model to the global one. */
        /* Set the parameters for the overworld that will place the player where he/she was previously. */
        gOverworldParams           = OverworldParameters();
        gOverworldParams.toMapName = save.map; /* Tell the overworld screen which map to initially load. */
        gOverworldParams.toTile    = save.tile; /* Tell the overworld screen which tile to place the player on. */
        /* Transition to the overworld screen which will load its scene based on the above save and parameters. */
        this->_TransitionToScreen(SCREEN_OVERWORLD);
    }
    else
        TraceLog(LOG_WARNING, "DD: Failed to get save slot %d", slot);
}
