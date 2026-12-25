/**
 * @file main_menu_screen.hpp
 * @brief Declaration of the main menu screen.
 */

#ifndef _MAIN_MENU_SCREEN_HPP_
#define _MAIN_MENU_SCREEN_HPP_

#include "input.hpp"
#include "screen.hpp"
#include "ui.hpp"

/** @brief Effectively the program's entry point. This screen has the main/root menu. */
class MainMenuScreen : public Screen
{
public:
    /** @brief Default constructor. */
    MainMenuScreen(void);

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

private:
    int _state; /**< Discrete screen state. Affects input response and what is drawn. */
    Menu _mainMenu; /**< Primary menu with "CONTINUE", "SETTINGS", etc. options. */
    Menu _settingsMenu; /**< Secondary menu that lists the three settings screens. */
    SavesDialog _saves; /**< Save dialog that allows one to be selected to continue. */

    /**
     * @brief Enters the given state and configures this screen appropriately.
     * @param state The state to enter.
     */
    void _SetState(int state);

    /** @brief Populates, or repopulates, the main menu with appropriate items based on the configuration and saves. */
    void _RepopulateMenu(void);

    /** @brief Function called when the "NEW GAME" entry of the menu is selected. */
    void _OnNewGameClicked(void);

    /**
     * @brief Function called when a save of the saves dialoged is selected.
     * @param slot Save to load and continue.
     */
    void _OnSaveSelected(int slot);
};

#endif /* _MAIN_MENU_SCREEN_HPP_ */
