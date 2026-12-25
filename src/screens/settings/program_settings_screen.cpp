/**
 * @file program_settings_screen.cpp
 * @brief Implementation of the program settings screen.
 */

 #include "program_settings_screen.hpp"

#include <cstddef> /* size_t */
#include <cstdio> /* remove() */
#include <cstring> /* strcmp() */
#include <set> /* std::set */
#include <string> /* std::string, std::to_string() */
#include <utility> /* std::make_pair(), std::pair */
#include <vector> /* std::vector */

using std::make_pair;
using std::pair;
using std::set;
using std::string;
using std::to_string;
using std::vector;

#include "raylib.h"

#include "audio.hpp"
#include "card.hpp"
#include "common.hpp"
#include "config.hpp"
#include "constants.hpp"
#include "filesystem.hpp"
#include "globals.hpp"
#include "locale.hpp"
#include "input.hpp"
#include "screen.hpp"
#include "ui.hpp"

/** @brief Discrete states of the program settings screen. */
enum
{
    PROGRAM_SETTINGS_SCREEN_STATE_MENU = 0, /**< This screen's main menu is in focus and fed input. */
    PROGRAM_SETTINGS_SCREEN_STATE_SAVES /**< The saves dialog is in focus. */
};

/** @brief IDs for settings to be added to the menu. Passed to the "on select" callback to respond accordingly. */
enum
{
    SETTING_THEME = 0, /**< Theme switch. Light or dark. */
    SETTING_FULLSCREEN, /**< Fullscreen switch. On or off (fullscreen or windowed, respectively). */
    SETTING_HIDE_CURSOR, /**< Switch that makes the mouse cursor visible or invisible in fullscreen. */
    SETTING_SCREEN_WIDTH, /**< Width, in pixels, of the screen/window. */
    SETTING_SCREEN_HEIGHT, /**< Height, in pixels, of the screen/window. */
    SETTING_FONT_SIZE, /**< Height, in pixels, of nearly all text shown to the user. */
    SETTING_ANIMATIONS, /**< Animations switch. Determines if the few purely-graphical animations are shown or skipped.
                             Mostly affects card game animations but also elevator camera shake. */
    SETTING_INPUT_PROMPTS, /**< Input prompts switch. On or off. */
    SETTING_LANGUAGE, /**< Language spinner. Options are based on the available localizations. */
    SETTING_RUN_ON_CANCEL, /**< "Run on cancel" switch. Determines if the player character runs by default or if the
                                user must hold the cancel button to do so. */
    SETTING_AUDIO, /**< Audio switch. On or off. */
    SETTING_SOUND_VOLUME, /**< UI sound volume, as a percentage. */
    SETTING_MUSIC_VOLUME, /**< Music volume, as a perctange. */
    SETTING_OPEN, /**< Open rule switch. On or off. */
    SETTING_PLUS, /**< Plus rule switch. On or off. */
    SETTING_SAME, /**< Same rule switch. On or off. */
    SETTING_SAME_WALL, /**< Same Wall rule switch. On or off. */
    SETTING_SUDDEN_DEATH, /**< Sudden Death rule switch. On or off. */
    SETTING_RANDOM, /**< Random rule switch. On or off. */
    SETTING_COMBO, /**< Combo rule switch. On or off. */
    SETTING_ELEMENTAL /**< Elemental rule switch. On or off. */
};

ProgramSettingsScreen::ProgramSettingsScreen(void) : Screen()
{
    this->_state = PROGRAM_SETTINGS_SCREEN_STATE_MENU;
    this->_hoveredIndex = -1;

    this->_menu.onExit = [this](void) { this->_TransitionToScreen(SCREEN_MAIN_MENU); };
    this->_saves.onExit = [this](void) { this->_SetState(PROGRAM_SETTINGS_SCREEN_STATE_MENU); };
    this->_saves.onSelect = [this](int slot) { this->_OnSaveSelected(slot); };
}

void ProgramSettingsScreen::Respond(const Input& input)
{
    switch (this->_state)
    {
    case PROGRAM_SETTINGS_SCREEN_STATE_MENU:
        if (this->_menu.Respond(input))
            this->_hoveredIndex = this->_menu.GetHoveredIndex();
    break;
    case PROGRAM_SETTINGS_SCREEN_STATE_SAVES:
        (void)this->_saves.Respond(input);
    break;
    }
}

void ProgramSettingsScreen::DrawHiRes(void)
{
    switch (this->_state)
    {
    case PROGRAM_SETTINGS_SCREEN_STATE_MENU:  this->_menu.Draw();  break;
    case PROGRAM_SETTINGS_SCREEN_STATE_SAVES: this->_saves.Draw(); break;
    }
}

void ProgramSettingsScreen::Load(void)
{
    /* Borrow the reload function to perform this initial load. _Reload() is meant to immediately apply settings */
    /* modified in this screen and works equally well for applying the current settings. */
    this->_Reload(this->_hoveredIndex);
}

void ProgramSettingsScreen::Unload(void)
{
    this->_menu.Clear();
}

void ProgramSettingsScreen::Enter(int /* fromScreenId */)
{
    /* A subset of the options in the menu may have been changed in the overworld screen. Set the current value shown */
    /* in the menu with those from the configuration. */
    this->_menu.SetSelected(GetString("ANIMATIONS"), (int)gConfig.areAnimationsEnabled);
    this->_menu.SetSelected(GetString("RUN ON CANCEL"), (int)gConfig.runOnCancel);
    this->_menu.SetSelected(GetString("AUDIO"), (int)(!gConfig.isMuted));
    this->_menu.SetSelected(GetString("SOUND VOLUME"), gConfig.soundVolumeAsPercent);
    this->_menu.SetSelected(GetString("MUSIC VOLUME"), gConfig.musicVolumeAsPercent);
    this->_menu.SetSelected(GetString("OPEN"), (int)IsOpenEnabled(gConfig.ruleFlags));
    this->_menu.SetSelected(GetString("PLUS"), (int)IsPlusEnabled(gConfig.ruleFlags));
    this->_menu.SetSelected(GetString("SAME"), (int)IsSameEnabled(gConfig.ruleFlags));
    this->_menu.SetSelected(GetString("SAME WALL"), (int)IsSameWallEnabled(gConfig.ruleFlags));
    this->_menu.SetSelected(GetString("SUDDEN DEATH"), (int)IsSuddenDeathEnabled(gConfig.ruleFlags));
    this->_menu.SetSelected(GetString("RANDOM"), (int)IsRandomEnabled(gConfig.ruleFlags));
    this->_menu.SetSelected(GetString("COMBO"), (int)IsComboEnabled(gConfig.ruleFlags));
    this->_menu.SetSelected(GetString("ELEMENTAL"), (int)IsElementalEnabled(gConfig.ruleFlags));

    this->_SetState(PROGRAM_SETTINGS_SCREEN_STATE_MENU);
}

void ProgramSettingsScreen::_SetState(int state)
{
    if (state < PROGRAM_SETTINGS_SCREEN_STATE_MENU || state > PROGRAM_SETTINGS_SCREEN_STATE_SAVES)
    {
        TraceLog(LOG_WARNING, "DD: Tried to enter non-existent program settings state %d", state);
        return;
    }

    switch (state)
    {
    case PROGRAM_SETTINGS_SCREEN_STATE_MENU:
        this->_state = PROGRAM_SETTINGS_SCREEN_STATE_MENU;
        this->_menu.SetFocus(true);
        this->_saves.SetFocus(false);
    break;

    case PROGRAM_SETTINGS_SCREEN_STATE_SAVES:
        this->_state = PROGRAM_SETTINGS_SCREEN_STATE_SAVES;
        this->_menu.SetFocus(false);
        this->_saves.SetFocus(true);
        InitSaves(); /* Re-read the save files on disk so the list of saves will be up-to-date. */
        this->_saves.Reset(SAVES_DIALOG_MODE_DELETE); /* Rebuild the dialog in the delete mode. */
    break;
    }

    this->_state = state;
    ResetInputTimer(); /* Make sure input prompts disappear immediately. */
}

void ProgramSettingsScreen::_Reload(int hoveredIndex)
{
    this->_menu.Load();
    this->_saves.Load();

    this->_menu.Clear(); /* Clear the previous menu items. We're going to add them again. */

    /* Populate the theme options, light or dark, with an initial value matching the current configuration. */
    const vector<pair<string, int>> lightDarkPairs =
    {
        make_pair(GetString("LIGHT"), (int)true),
        make_pair(GetString("DARK"), (int)false)
    };
    this->_menu.AddSetting(GetString("THEME"), lightDarkPairs, (int)gConfig.isLightTheme,
        [this](int value) { this->_OnSettingChanged(SETTING_THEME, value); });

    /* Add a fullscreen toggle. */
    const vector<pair<string, int>> onOffPairs =
    {
        make_pair(GetString("ON"), (int)true),
        make_pair(GetString("OFF"), (int)false)
    };
    this->_menu.AddSetting(GetString("FULLSCREEN"), onOffPairs, (int)gConfig.isFullscreen,
        [this](int value) { this->_OnSettingChanged(SETTING_FULLSCREEN, value); });

    /* Add a toggle that hides the mouse cursor when fullscreen mode is active. */
    this->_menu.AddSetting(GetString("HIDE CURSOR"), onOffPairs, (int)gConfig.isCursorHidden,
        [this](int value) { this->_OnSettingChanged(SETTING_HIDE_CURSOR, value); });

    if (!gConfig.isFullscreen) /* If not in fullscreen mode and, therefore, the width and height can be set. */
    {
        /* Populate the screen width options with widths possible for the monitor. */
        vector<pair<string, int>> screenWidthPairs;
        const int monitorWidth = GetMonitorWidth(GetCurrentMonitor());
        for (int i = 0; Config::sScreenWidths[i] <= monitorWidth; i++)
        {
            const int width = Config::sScreenWidths[i];
            if (width == 0) /* If the loop reached the end of the array (zero is used as a terminator). */
                break;
            screenWidthPairs.push_back(make_pair(to_string(width), width));
        }
        this->_menu.AddSetting(GetString("SCREEN WIDTH"), screenWidthPairs, gConfig.screenWidth,
            [this](int value) { this->_OnSettingChanged(SETTING_SCREEN_WIDTH, value); });

        /* Populate the screen height options with heights possible for the monitor. */
        vector<pair<string, int>> screenHeightPairs;
        const int monitorHeight = GetMonitorHeight(GetCurrentMonitor());
        for (int i = 0; Config::sScreenHeights[i] <= monitorHeight; i++)
        {
            const int height = Config::sScreenHeights[i];
            if (height == 0) /* If the loop reached the end of the array (zero is used as a terminator). */
                break;
            screenHeightPairs.push_back(make_pair(to_string(height), height));
        }
        this->_menu.AddSetting(GetString("SCREEN HEIGHT"), screenHeightPairs, gConfig.screenHeight,
            [this](int value) { this->_OnSettingChanged(SETTING_SCREEN_HEIGHT, value); });
    }

    /* Populate the font size options. Font size is the height of text, in pixels, and relative to the internal */
    /* render resolution where minimum, maximum, and step values are constants. */
    vector<pair<string, int>> fontSizePairs;
    for (int fontSize = FONT_SIZE_MINIMUM; fontSize <= FONT_SIZE_MAXIMUM; fontSize += 1)
        fontSizePairs.push_back(make_pair(to_string(fontSize), fontSize));
    this->_menu.AddSetting(GetString("FONT SIZE"), fontSizePairs, gConfig.fontSize,
        [this](int value) { this->_OnSettingChanged(SETTING_FONT_SIZE, value); });

    /* Add a toggle for animations. */
    this->_menu.AddSetting(GetString("ANIMATIONS"), onOffPairs, (int)gConfig.areAnimationsEnabled,
        [this](int value) { this->_OnSettingChanged(SETTING_ANIMATIONS, value); });

    /* Add a toggle for input prompts. */
    this->_menu.AddSetting(GetString("INPUT PROMPTS"), onOffPairs, (int)gConfig.areInputPromptsEnabled,
        [this](int value) { this->_OnSettingChanged(SETTING_INPUT_PROMPTS, value); });

    /* Populate the language options with an initial value matching th current configuration. The options will depend */
    /* on the localizations loaded at startup. */
    vector<pair<string, int>> languagePairs;
    this->_languageTags.clear();
    const set<string> languageTags = GetLanguageTags();
    /* Construct a map of language tags whose key is an integer value to be passed to the callback. This integer is */
    /* used to retrieve the language from knowing its value. */
    this->_languageTags.clear();
    int value        = 0;
    int initialValue = 0;
    for (const string& tag : languageTags)
    {
        if (gConfig.language == tag) /* If this language tag matches the currently-configured language. */
            initialValue = value; /* Remember this value so it can be set as the initial value soon. */
        this->_languageTags[value] = tag; /* Map the integer value (key) to the IETF language tag (value). */
        languagePairs.push_back(make_pair(tag, value));
        value += 1;
    }
    this->_menu.AddSetting(GetString("LANGUAGE"), languagePairs, initialValue,
        [this](int value) { this->_OnSettingChanged(SETTING_LANGUAGE, value); });

    /* Add a toggle for "run on cance." */
    this->_menu.AddSetting(GetString("RUN ON CANCEL"), onOffPairs, (int)gConfig.runOnCancel,
        [this](int value) { this->_OnSettingChanged(SETTING_RUN_ON_CANCEL, value); });

    /* Populate the audio options, on or off, with an initial value matching the current configuration. */
    this->_menu.AddSetting(GetString("AUDIO"), onOffPairs, (int)(!gConfig.isMuted),
        [this](int value) { this->_OnSettingChanged(SETTING_AUDIO, value); });

    if (!gConfig.isMuted) /* If not muted (i.e. audio is on) and, therefore, volumes can be set. */
    {
        /* Populate the "SOUND VOLUME" and "MUSIC VOLUME" options. Volume is a percentage where minimum, maximum, and */
        /* step values are constants. */
        vector<pair<string, int>> volumePairs;
        for (int volume = VOLUME_PERCENTAGE_MINIMUM; volume <= VOLUME_PERCENTAGE_MAXIMUM; volume += 1)
            volumePairs.push_back(make_pair(to_string(volume), volume));
        this->_menu.AddSetting(GetString("SOUND VOLUME"), volumePairs, gConfig.soundVolumeAsPercent,
            [this](int value) { this->_OnSettingChanged(SETTING_SOUND_VOLUME, value); });
        this->_menu.AddSetting(GetString("MUSIC VOLUME"), volumePairs, gConfig.musicVolumeAsPercent,
            [this](int value) { this->_OnSettingChanged(SETTING_MUSIC_VOLUME, value); });
    }

    /* Add toggles for all card rules. */
    this->_menu.AddSetting(GetString("OPEN"), onOffPairs, (int)IsOpenEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_OPEN, (bool)value); });
    this->_menu.AddSetting(GetString("PLUS"), onOffPairs, (int)IsPlusEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_PLUS, (bool)value); });
    this->_menu.AddSetting(GetString("SAME"), onOffPairs, (int)IsSameEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_SAME, (bool)value); });
    this->_menu.AddSetting(GetString("SAME WALL"), onOffPairs, (int)IsSameWallEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_SAME_WALL, (bool)value); });
    this->_menu.AddSetting(GetString("SUDDEN DEATH"), onOffPairs, (int)IsSuddenDeathEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_SUDDEN_DEATH, (bool)value); });
    this->_menu.AddSetting(GetString("RANDOM"), onOffPairs, (int)IsRandomEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_RANDOM, (bool)value); });
    this->_menu.AddSetting(GetString("COMBO"), onOffPairs, (int)IsComboEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_COMBO, (bool)value); });
    this->_menu.AddSetting(GetString("ELEMENTAL"), onOffPairs, (int)IsElementalEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_ELEMENTAL, (bool)value); });

    /* Add the three buttons, not settings, to the end of the menu. */
    this->_menu.AddButton(GetString("CLEAR LOGS"), [this](void)
    {
        this->_OnClearLogsClicked(); /* Clear the logs with the background thread and show an alert when done. */
    });
    this->_menu.AddButton(GetString("DELETE SAVES"), [this](void)
    {
        /* Enter the saves state where a saves dialog in shown. The user can select a saved game to delete. */
        this->_SetState(PROGRAM_SETTINGS_SCREEN_STATE_SAVES);
    });
    this->_menu.AddButton(GetString("BACK"), [this](void)
    {
        this->_TransitionToScreen(SCREEN_MAIN_MENU); /* Transition back to the root main menu screen. */
    });

    /* Automatically size and place the menu in the center of the screen. */
    this->_menu.Autosize();
    this->_menu.Move(GetRectCenterXi(gRenderParams.uiRect) - (this->_menu.rect.width / 2),
        GetRectCenterYi(gRenderParams.uiRect) - (this->_menu.rect.height / 2));
    /* Choose a specific index in the menu for the cursor to initially hover over. The idea here is to hover over the */
    /* previous index if a setting change caused this menu to be reloaded. */
    if (hoveredIndex >= 0)
        this->_menu.SetHoveredIndex(hoveredIndex);
}

void ProgramSettingsScreen::_OnSettingChanged(int id, int value)
{
    bool isChange = false;

    switch (id)
    {
    case SETTING_THEME:
    {
        const bool isLightTheme = (bool)value;
        if (gConfig.isLightTheme != isLightTheme)
        {
            gConfig.isLightTheme = isLightTheme; /* Reassign the global configuration's flag. */
            ReloadScreens(); /* Reload (other) screens forcing them to use the correct theme's textures and colors. */
            this->_Reload(this->_menu.GetHoveredIndex()); /* Reload this screen's UI to adapt to the changes. */
            isChange = true;
        }
    }
    break;

    case SETTING_FULLSCREEN:
    {
        const bool isFullscreen = (bool)value;
        if (gConfig.isFullscreen != isFullscreen)
        {
            PauseInput(); /* Temporarily pause input events. Phantom or unwanted inputs are possible here. */
            /* Toggle fullscreen. If going from windowed to fullscreen, this changes the window to a */
            /* pseudo-fullscreen in which the window is resized to match the monitor and its border is removed. (This */
            /* is different from the old-fashioned method of asking the OS to change the monitor's resolution.) */
            ToggleBorderlessWindowed();
            ResumeInput(); /* Resume inputs. It should be safe now. */
            gConfig.isFullscreen = isFullscreen; /* Reassign (flip) the global configuration's flag. */
            ReloadRenderTarget(); /* Allocate a new render texture, recalculate zoom, etc.for the new dimensions. */
            this->_Reload(this->_menu.GetHoveredIndex()); /* Reload this screen's UI to adapt to the changes. */
            isChange = true;
        }
    }
    break;

    case SETTING_HIDE_CURSOR:
    {
        const bool isCursorHidden = (bool)value;
        if (gConfig.isCursorHidden != isCursorHidden)
        {
            gConfig.isCursorHidden = isCursorHidden;
            if (isCursorHidden) /* If the cursor should be hidden/invisible while in the bounds of the window. */
                HideCursor(); /* Hide it such that nothing whatsoever appears where the mouse cursor is. */
            else /* If the mouse cursor should be visible. */
                ShowCursor(); /* Allow the system to show its mouse cursor at the mouse's position. */
            /* No need to reload for this one. The two functions above apply immediately. */
            isChange = true;
        }
    }
    break;

    case SETTING_SCREEN_WIDTH:
    {
        const int screenWidth = value;
        if (gConfig.screenWidth != screenWidth && screenWidth >= SCREEN_WIDTH_MINIMUM &&
            screenWidth <= SCREEN_WIDTH_MAXIMUM)
        {
            if (IsWindowFullscreen()) /* If, due to being fullscreen, the screen width is derived from the monitor. */
            {
                /* Deny the setting change by reverting the selected option. */
                this->_menu.SetSelected(GetString("SCREEN WIDTH"), gConfig.screenWidth);
            }
            else /* If the screen width can be applied. */
            {
                gConfig.screenWidth = screenWidth; /* Reassign the global configuration's screen width. */
                SetWindowSize(gConfig.screenWidth, gConfig.screenHeight);
                ReloadRenderTarget();
                this->_Reload(this->_menu.GetHoveredIndex()); /* Reload this screen's UI to adapt to the changes. */
                isChange = true;
            }
        }
    }
    break;

    case SETTING_SCREEN_HEIGHT:
    {
        const int screenHeight = value;
        if (gConfig.screenHeight != screenHeight && screenHeight >= SCREEN_HEIGHT_MINIMUM &&
            screenHeight <= SCREEN_HEIGHT_MAXIMUM)
        {
            if (IsWindowFullscreen()) /* If, due to being fullscreen, the screen height is derived from the monitor. */
            {
                /* Deny the setting change by reverting the selected option. */
                this->_menu.SetSelected(GetString("SCREEN HEIGHT"), gConfig.screenHeight);
            }
            else /* If the screen height can be applied. */
            {
                gConfig.screenHeight = screenHeight; /* Reassign the global configuration's screen height. */
                SetWindowSize(gConfig.screenWidth, gConfig.screenHeight);
                ReloadRenderTarget();
                this->_Reload(this->_menu.GetHoveredIndex()); /* Reload this screen's UI to adapt to the changes. */
                isChange = true;
            }
        }
    }
    break;

    case SETTING_FONT_SIZE:
    {
        const int fontSize = value;
        if (gConfig.fontSize != fontSize && fontSize >= FONT_SIZE_MINIMUM && fontSize <= FONT_SIZE_MAXIMUM)
        {
            gConfig.fontSize = fontSize; /* Reassign the global configuration's font size. */
            /* Update the global text spacing which is derived from font size. It's just a simple ratio. */
            gTextSpacing = (float)gConfig.fontSize * TEXT_SPACING_FROM_FONT_SIZE_RATIO;
            ReloadScreens(); /* Reload (other) screens forcing them to use the correct theme's textures and colors. */
            this->_Reload(this->_menu.GetHoveredIndex()); /* Reload this screen's UI to adapt to the changes. */
            isChange = true;
        }
    }
    break;

    case SETTING_ANIMATIONS:
    {
        const bool areAnimationsEnabled = (bool)value;
        if (gConfig.areAnimationsEnabled != areAnimationsEnabled)
        {
            /* Update the flag in the global configuration. It will be checked when animations are supposed to begin */
            /* (or not begin, if `false`). */
            gConfig.areAnimationsEnabled = areAnimationsEnabled;
            /* No need to reload for this setting. Changing the global configuration's value is enough. */
            isChange = true;
        }
    }
    break;

    case SETTING_INPUT_PROMPTS:
    {
        const bool areInputPromptsEnabled = (bool)value;
        if (gConfig.areInputPromptsEnabled != areInputPromptsEnabled)
        {
            /* Reset the timer related to input prompts. This is probably overkill but will avoid the case in which */
            /* input is idle when the setting is toggled causing an input prompt to appear for, like, 0.1 seconds. */
            ResetInputTimer();
            gConfig.areInputPromptsEnabled = areInputPromptsEnabled; /* Flip the global configuration's flag. */
            /* No need to reload for this setting. Changing the global configuration's value is enough. */
            isChange = true;
        }
    }
    break;

    case SETTING_LANGUAGE:
        if (this->_languageTags.count(value) > 0) /* If the code is mapped to a language tag. */
        {
            const string& tag = this->_languageTags[value];
            if (gConfig.language != tag)
            {
                gConfig.language = tag; /* Reassign the global configuration's IETF language tag. */
                gFont = GetFont(tag); /* Update, and probably load, the new global font. */
                ReloadScreens(); /* Reload (other) screens forcing them to use strings in the new language. */
                this->_Reload(this->_menu.GetHoveredIndex()); /* Reload this screen's UI to adapt to the changes. */
                isChange = true;
            }
        }
    break;

    case SETTING_RUN_ON_CANCEL:
    {
        const bool runOnCancel = (bool)value;
        if (gConfig.runOnCancel != runOnCancel)
        {
            gConfig.runOnCancel = value;
            /* No need to reload for this setting. Changing the global configuration's value is enough. */
            isChange = true;
        }
    }
    break;

    case SETTING_AUDIO:
    {
        const bool isMuted = !((bool)value); /* The options are "ON" and "OFF" so `true` ("ON") means "not muted." */
        if (gConfig.isMuted != isMuted)
        {
            gConfig.isMuted = isMuted; /* Reassign the global configuration's flag. */
            if (isMuted) /* If audio was on and should now be off. */
                UnloadAudio(); /* Close the audio device and unload UI sounds from memory. */
            else /* If audio was off and should now be on. */
                LoadAudio(); /* Open the audio device and load UI sounds into memory. */
            isChange = true;
        }
    }
    break;

    case SETTING_SOUND_VOLUME:
    {
        const int volumeAsPercent = value;
        if (gConfig.soundVolumeAsPercent != volumeAsPercent && volumeAsPercent >= VOLUME_PERCENTAGE_MINIMUM &&
            volumeAsPercent <= VOLUME_PERCENTAGE_MAXIMUM)
        {
            gConfig.soundVolumeAsPercent = volumeAsPercent; /* Reassign the global configuration's volume. */
            SetSoundVolumePercent(volumeAsPercent); /* Update the actual volume known to the audio device. */
            isChange = true;
        }
    }
    break;

    case SETTING_MUSIC_VOLUME:
    {
        const int volumeAsPercent = value;
        if (gConfig.musicVolumeAsPercent != volumeAsPercent && volumeAsPercent >= VOLUME_PERCENTAGE_MINIMUM &&
            volumeAsPercent <= VOLUME_PERCENTAGE_MAXIMUM)
        {
            gConfig.musicVolumeAsPercent = volumeAsPercent; /* Reassign the global configuration's volume. */
            SetMusicVolumePercent(volumeAsPercent); /* Update the actual volume known to the audio device. */
            isChange = true;
        }
    }
    break;

    case SETTING_OPEN:
    {
        const bool isOpenEnabled = (bool)value;
        if (IsOpenEnabled(gConfig.ruleFlags) != isOpenEnabled)
        {
            if (isOpenEnabled)
                gConfig.ruleFlags |= CARD_RULE_BIT_FLAG_OPEN;
            else
                gConfig.ruleFlags &= ~CARD_RULE_BIT_FLAG_OPEN;
            isChange = true;
        }
    }
    break;

    case SETTING_PLUS:
    {
        const bool isPlusEnabled = (bool)value;
        if (IsPlusEnabled(gConfig.ruleFlags) != isPlusEnabled)
        {
            if (isPlusEnabled)
                gConfig.ruleFlags |= CARD_RULE_BIT_FLAG_PLUS;
            else
                gConfig.ruleFlags &= ~CARD_RULE_BIT_FLAG_PLUS;
            isChange = true;
        }
    }
    break;

    case SETTING_SAME:
    {
        const bool isSameEnabled = (bool)value;
        if (IsSameEnabled(gConfig.ruleFlags) != isSameEnabled)
        {
            if (isSameEnabled)
                gConfig.ruleFlags |= CARD_RULE_BIT_FLAG_SAME;
            else
                gConfig.ruleFlags &= ~CARD_RULE_BIT_FLAG_SAME;
            isChange = true;
        }
    }
    break;

    case SETTING_SAME_WALL:
    {
        const bool isSameWallEnabled = (bool)value;
        if (IsSameWallEnabled(gConfig.ruleFlags) != isSameWallEnabled)
        {
            if (isSameWallEnabled)
                gConfig.ruleFlags |= CARD_RULE_BIT_FLAG_SAME_WALL;
            else
                gConfig.ruleFlags &= ~CARD_RULE_BIT_FLAG_SAME_WALL;
            isChange = true;
        }
    }
    break;

    case SETTING_SUDDEN_DEATH:
    {
        const bool isSuddenDeathEnabled = (bool)value;
        if (IsSuddenDeathEnabled(gConfig.ruleFlags) != isSuddenDeathEnabled)
        {
            if (isSuddenDeathEnabled)
                gConfig.ruleFlags |= CARD_RULE_BIT_FLAG_SUDDEN_DEATH;
            else
                gConfig.ruleFlags &= ~CARD_RULE_BIT_FLAG_SUDDEN_DEATH;
            isChange = true;
        }
    }
    break;

    case SETTING_RANDOM:
    {
        const bool isRandomEnabled = (bool)value;
        if (IsRandomEnabled(gConfig.ruleFlags) != isRandomEnabled)
        {
            if (isRandomEnabled)
                gConfig.ruleFlags |= CARD_RULE_BIT_FLAG_RANDOM;
            else
                gConfig.ruleFlags &= ~CARD_RULE_BIT_FLAG_RANDOM;
            isChange = true;
        }
    }
    break;

    case SETTING_COMBO:
    {
        const bool isComboEnabled = (bool)value;
        if (IsComboEnabled(gConfig.ruleFlags) != isComboEnabled)
        {
            if (isComboEnabled)
                gConfig.ruleFlags |= CARD_RULE_BIT_FLAG_COMBO;
            else
                gConfig.ruleFlags &= ~CARD_RULE_BIT_FLAG_COMBO;
            isChange = true;
        }
    }
    break;

    case SETTING_ELEMENTAL:
    {
        const bool isElementalEnabled = (bool)value;
        if (IsElementalEnabled(gConfig.ruleFlags) != isElementalEnabled)
        {
            if (isElementalEnabled)
                gConfig.ruleFlags |= CARD_RULE_BIT_FLAG_ELEMENTAL;
            else
                gConfig.ruleFlags &= ~CARD_RULE_BIT_FLAG_ELEMENTAL;
            isChange = true;
        }
    }
    break;

    default:
        TraceLog(LOG_WARNING, "DD: Unrecognized setting ID (%d) passed ProgramSettingsScreen::_OnSettingChanged()", id);
    break;
    }

    if (isChange) /* If a value in the configuration actually changed. */
        Config::Write(gConfig, true); /* Write the now-updated configuration to disk. Show an alert if this fails. */
}

void ProgramSettingsScreen::_OnClearLogsClicked(void)
{
    /* Removing files isn't graphical and can take a couple seconds so do it on the background thread. */
    QueueForBackgroundThread([](void)
    {
        /* Get a list of all log files in the logs directory. Note: The period in ".log" is important. */
        FilePathList pathList = LoadDirectoryFilesEx(GetLogsDirectory().c_str(), ".log", false);

        if (pathList.count > 0) /* If there are 1+ log files in the log files directory. */
        {
            /* Cycle through each ".log" file and attempt to remove them, or give up if any fail. */
            for (size_t i = 0; i < pathList.count; i++)
            {
                const char* path = pathList.paths[i];
                if (!path) /* Null check. */
                {
                    TraceLog(LOG_WARNING, "DD: Skipping removal of log file %d of %u because its path is null",
                        (int)i + 1, pathList.count);
                    continue;
                }
                else if (strcmp(path, gLogFilePath.c_str()) == 0)
                {
                    TraceLog(LOG_DEBUG, "DD: Skipping removal of the current log file \"%s\"", gLogFilePath.c_str());
                    continue;
                }

                TraceLog(LOG_INFO, "DD: Removing log \"%s\"", path);
                if (remove(path) != 0) /* If removing the file fails for any reason. */
                {
                    TraceLog(LOG_WARNING, "DD: Failed to remove log file \"%s\" - giving up...", path);
                    break;
                }
            }
        }

        UnloadDirectoryFiles(pathList); /* Free the memory allocated by LoadDirectoryFilesEx(). */

        Alert(GetString("LOGS CLEARED"));
    });
}

void ProgramSettingsScreen::_OnSaveSelected(int slot)
{
    if (Save::TryDelete(slot))
    {
        /* Re-enter the current state to reload the saves dialog without the now-removed saved. */
        this->_SetState(PROGRAM_SETTINGS_SCREEN_STATE_SAVES);
    }
    else
        Alert("FAILED TO DELETE SAVE SLOT " + to_string(slot));
}
