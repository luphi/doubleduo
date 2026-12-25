/**
 * @file program_settings_screen.hpp
 * @brief Declaration of the program settings screen.
 */

#ifndef _PROGRAM_SETTINGS_SCREEN_HPP_
#define _PROGRAM_SETTINGS_SCREEN_HPP_

#include <map> /* std::map */
#include <string> /* std::string */

using std::map;
using std::string;

#include "input.hpp"
#include "screen.hpp"
#include "ui.hpp"

/** @brief Screen that allows program-level settings to be reconfigured. */
class ProgramSettingsScreen : public Screen
{
public:
    /** @brief Default constructor. */
    ProgramSettingsScreen(void);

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
    Menu _menu; /**< Primary menu with "FONT SIZE", "THEME", etc. settings. */
    SavesDialog _saves; /**< Save dialog that allows save files to be individually deleted. */
    int _hoveredIndex; /**< Index within the menu that the cursor is currently hovering over. */
    map<int, string> _languageTags; /**< Maps an integer to an associated IETF langauge tag. */

    /**
     * @brief Enters the given state and configures this screen appropriately.
     * @param state The state to enter.
     */
    void _SetState(int state);

    /**
     * @brief (Re)constructs a majority of this screen's UI elements in order to immediately apply settings changes.
     * @param hoveredIndex The index within the menu to initially highlight. This is meant to be the
     *                     previously-highlighted index prior to reloading.
     */
    void _Reload(int hoveredIndex);

    /**
     * @brief Function called when the value of one of the settings changes.
     * @param id ID or code of the setting whose value changed.
     * @param value The new value of the setting.
     */
    void _OnSettingChanged(int id, int value);

    /**
     * @brief Function called when the user selects the "CLEAR LOGS" menu item. Deletes logs in the background thread.
     */
    void _OnClearLogsClicked(void);

    /**
     * @brief Function called when a save is selected in the saves dialog. Deletes the save.
     * @param slot Slot number of the selected save that should be deleted.
     */
    void _OnSaveSelected(int slot);
};

#endif /* _PROGRAM_SETTINGS_SCREEN_HPP_ */
