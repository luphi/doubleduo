/**
 * @file overworld_screen.cpp
 * @brief Implementation of the overworld screen.
 */

#include "overworld_screen.hpp"

#include <string> /* std::string, std::to_string() */
#include <utility> /* std::make_pair(), std::pair */
#include <vector> /* std::vector */

using std::make_pair;
using std::pair;
using std::string;
using std::to_string;
using std::vector;

#include "raylib.h"

#include "audio.hpp"
#include "card.hpp"
#include "character.hpp"
#include "common.hpp"
#include "config.hpp"
#include "constants.hpp"
#include "globals.hpp"
#include "input.hpp"
#include "locale.hpp"
#include "map.hpp"
#include "save.hpp"
#include "screen.hpp"
#include "ui.hpp"

/** @brief Discrete states of the overworld screen. */
enum
{
    /** Input causes the play character to walk around the map. Little more than the map and NPCs are drawn. */
    OVERWORLD_STATE_MAP = 0,
    /** A cutscene is playing and largely takes control of this screen. Accepts certain input at some times. */
    OVERWORLD_STATE_CUTSCENE,
    /** A thought bubble is being shown as part of a cutscene. */
    OVERWORLD_STATE_CUTSCENE_THOUGHT,
    /** A speech bubble is being shown with text from an NPC, sign, etc. Also used for main quest hints. */
    OVERWORLD_STATE_SPEECH_BUBBLE,
    /** A speech bubble is being shown with a specific message ("PLAY A GAME?") and "YES" and "NO" options. */
    OVERWORLD_STATE_SPEECH_BUBBLE_CHALLENGE,
    /** The primary menu with "STATUS", "SETTINGS", etc. items is shown and consuming input. */
    OVERWORLD_STATE_OVERWORLD_MENU,
    /** The player's deck of cards is shown and consuming input. */
    OVERWORLD_STATE_DECK,
    /** Related to the card deck state. The user is asked for a number of copies of a card to toss. */
    OVERWORLD_STATE_CARD_TOSS,
    /** A card is shown. The card was picked up from the ground. */
    OVERWORLD_STATE_PICK_UP_CARD,
    /** A secondary menu with per-save settings, most card-related things, is shown and consuming input. */
    OVERWORLD_STATE_SETTINGS,
    /** A dialog listing existing save slots, plus a "NEW SLOT" option, is shown and consuming input. */
    OVERWORLD_STATE_SAVES,
    /** A secondary menu listing the floors currently available to the player is shown and consuming input. */
    OVERWORLD_STATE_ELEVATOR_MENU,
    /** The camera shakes up and down to indicate vibration from the elevator's movement. */
    OVERWORLD_STATE_ELEVATOR_SHAKE_ANIMATION,
    /** A view containing play time, number of cards owned, etc. is shown and most inputs will dismiss it. */
    OVERWORLD_STATE_STATUS,
    /** A dialog showing teleport destinations is shown and consuming input. */
    OVERWORLD_STATE_FAST_TRAVEL,
    /** A secondary menu with developer features is shown and consuming input. Not normally accessible. */
    OVERWORLD_STATE_DEV_MENU
};

/** @brief Bit flags returned by the move step function to indicate which graphics need to be updated. */
enum
{
    OVERWORLD_MOVE_UPDATE_NONE = 0, /**< No updates are needed. */
    OVERWORLD_MOVE_UPDATE_CHARACTER = 1 << 0, /**< The player's view must be updated. */
    OVERWORLD_MOVE_UPDATE_CAMERA = 1 << 1, /**< The camera's target must be updated. */
    OVERWORLD_MOVE_UPDATE_PROMPT = 1 << 2 /**< The world input prompt must be updated. */
};

OverworldScreen::OverworldScreen(void) : Screen()
{
    this->_state = OVERWORLD_STATE_MAP;
    this->_camera = CAMERA2D_INIT;
    this->_focusedControlPtr = nullptr;
    this->_cardTossId = -1;
    this->_isWorldInputPromptDrawn = false;
    this->_onThoughtDone = nullptr;
    this->_isDebugEnabled = false;
    this->_activeMove = MOVEDATA_INIT;
    this->_pendingMove = MOVEDATA_INIT;
    this->_activeMoveRect = RECTANGLE_INIT;
    this->_pendingMoveRect = RECTANGLE_INIT;
    this->_movePauseTimeInSeconds = 0.0f;
    this->_thoughtTimeInSeconds = 0.0f;
    this->_thoughtDurationInSeconds = 0.0f;
    this->_shakeTargetOriginY = 0.0f;
    this->_shakeWaveOmega = 0.0f;
    this->_shakeTimeInSeconds = 0.0f;
    this->_isSavedBillboardDrawn = false;
    this->_savedBillboardDrawTimeInSeconds = 0.0f;

    this->_overworldMenu.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_MAP); };
    this->_devMenu.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); };
    this->_deck.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); };
    this->_deck.onSelect = [this](int id) { this->_OnCardDeckSelect(id); };
    this->_cardTossCounter.onSelect = [this](int count) { this->_OnCardTossCounterSelect(count); };
    this->_cardTossCounter.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_DECK); };
    this->_settingsMenu.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); };
    this->_saves.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); };
    this->_saves.onSelect = [this](int slot) { this->_OnSaveSelected(slot); };
    this->_elevatorMenu.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_MAP); };
    this->_fastTravel.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_MAP); };
    this->_fastTravel.onSelect = [this](const string& toMapName) {this->_OnMapSelect(toMapName); };
    this->_cutscene.onDone = [this](void) { this->_OnCutsceneDone(); };
    this->_pc.textureIndex = PLAYER_CHARACTER_TEXTURE_INDEX;
}

void OverworldScreen::Step(void)
{
    if (this->_state == OVERWORLD_STATE_MAP) /* If the player is walking around the map. */
    {
        const bool isMapChanged = this->_map.Step(); /* Update the map by turning or walking NPCs. */
        if (isMapChanged) /* If anything in the map model changed. */
            this->_mapView.Sync(this->_map); /* Update the view to match the model's current state. */

        const int moveFlags = this->_MoveStep(); /* Begin or continue moving, or enter a portal. */
        if (moveFlags & OVERWORLD_MOVE_UPDATE_CHARACTER) /* If the player model changed. */
            this->_pcView.Sync(this->_pc); /* Update the view to match the model's current state. */
        if (moveFlags & OVERWORLD_MOVE_UPDATE_CAMERA) /* If the camera's target (player) has moved. */
            this->_LookAtPc(); /* Point the camera on the center of the player. */
        if (moveFlags & OVERWORLD_MOVE_UPDATE_PROMPT) /* If the tile the player is looking at has changed. */
            this->_RepopulateWorldInputPrompt(); /* Update the input prompt related to things in the world. */
    }
    else if (this->_state == OVERWORLD_STATE_CUTSCENE || /* If a cutscene is playing and in control... */
        this->_state == OVERWORLD_STATE_CUTSCENE_THOUGHT) /* ...or if we're in the thought bubble (sub)state. */
    {
        (void)this->_cutscene.Step(); /* Advance the cutscene. */

        if (this->_state == OVERWORLD_STATE_CUTSCENE_THOUGHT)
        {
            /* Continue counting how long this thought bubble has been shown. */
            this->_thoughtTimeInSeconds += GAME_LOOP_TIME_STEP_IN_SECONDS;

            /* If the thought bubble has been shown the amount of time it was meant to be shown. */
            if (this->_thoughtTimeInSeconds >= this->_thoughtDurationInSeconds)
            {
                const function<void(void)> onThoughtDone = this->_onThoughtDone;
                this->_onThoughtDone = nullptr;
                if (onThoughtDone) /* If a delegate was assigned, to be called now. This should always be the case. */
                    onThoughtDone(); /* Run the delegate. It will return to the parent cutscene state. */
                else /* If there is no "on thought done" routine preprared. */
                {
                    TraceLog(LOG_WARNING, "DD: The overworld screen finished a thought but no \"on thought done\" "
                        "callback was set");
                }
            }
        }
        else /* If in the regular cutscene state, not the thought bubble (sub)state. */
        {
            /* Some cutscenes will have the player or a non-player character walk somewhere. The map manages that. */
            if (this->_map.Step(true)) /* If a character walked any amount of distance. */
            {
                /* Sync the player and NPC views (which are owned by the map view). One of them has moved. */
                this->_pcView.Sync(this->_pc);
                this->_mapView.Sync(this->_map);
                /* In cases where the player moved, we want the camera to follow it. */
                this->_LookAtPc();
            }
        }
    }
}

void OverworldScreen::Respond(const Input& input)
{
    if (this->_state != OVERWORLD_STATE_MAP)
    {
        /* ----------------------------------------------------- */
        /* Non-map controls. Menus, speech bubble, cards, etc.   */

        switch (this->_state)
        {
        case OVERWORLD_STATE_CUTSCENE:
        case OVERWORLD_STATE_CUTSCENE_THOUGHT:
            /* Pass the input to the cutscene. It may pass the input to a speech bubble or ignore it. It varies. */
            (void)this->_cutscene.Respond(input);
        break;

        case OVERWORLD_STATE_SPEECH_BUBBLE:
        case OVERWORLD_STATE_SPEECH_BUBBLE_CHALLENGE:
            (void)this->_speechBubble.Respond(input); /* Pass the input to the speech bubble. */
        break;

        case OVERWORLD_STATE_OVERWORLD_MENU:
            if (IsMouseClick(input) && !CheckCollisionPointReci(input.position, this->_overworldMenu.rect))
            {
                /* If the user left- or right-clicked outside the overworld menu. */

                this->_SetState(OVERWORLD_STATE_MAP); /* Return to moving around the map. */
            }
            else
                (void)this->_overworldMenu.Respond(input); /* Pass the input to the overworld menu. */
        break;

        case OVERWORLD_STATE_DECK:
            if (IsMouseClick(input) && !CheckCollisionPointReci(input.position, this->_deck.rect))
            {
                /* If the user left- or right-clicked outside the deck. */

                this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); /* Return to the overworld menu. */
            }
            else
                (void)this->_deck.Respond(input); /* Pass the input to the card deck. */
        break;

        case OVERWORLD_STATE_CARD_TOSS:
            if (IsMouseClick(input) && !CheckCollisionPointReci(input.position, this->_cardTossCounter.rect))
            {
                /* If the user left- or right-clicked outside the counter. */

                this->_SetState(OVERWORLD_STATE_DECK); /* Return to the card deck. */
            }
            else
                (void)this->_cardTossCounter.Respond(input); /* Pass the input to the counter. */
        break;

        case OVERWORLD_STATE_PICK_UP_CARD:
            /* Just like alerts, a (recognized) keyboard key or gamepad button press is seen as acknowledgement by */
            /* the user that the card has been seen. Left and right mouse clicks are too. If one of those inputs: */
            if (input.action == INPUT_BUTTON_DOWN || input.action == INPUT_MOUSE_LEFT_DOWN ||
                input.action == INPUT_MOUSE_RIGHT_DOWN)
            {
                if (gSave.chapter >= CHAPTER_GIVEN_INITIAL_DECK && gSave.GetNumberOfCards() < NUM_CARDS_PER_HAND)
                {
                    /* If the player still doesn't have enough cards. */

                    this->_FindCard(); /* Find another one. */
                }
                else /* If the player has enough cards for a card game. */
                    this->_SetState(OVERWORLD_STATE_MAP); /* Return to walking around the map. */
            }
        break;

        case OVERWORLD_STATE_SETTINGS:
            if (IsMouseClick(input) && !CheckCollisionPointReci(input.position, this->_settingsMenu.rect))
            {
                /* If the user left- or right-clicked outside the settings menu. */

                this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); /* Return to the overworld menu. */
            }
            else
                (void)this->_settingsMenu.Respond(input); /* Pass the input to the settings menu. */
        break;

        case OVERWORLD_STATE_SAVES:
            if (IsMouseClick(input) && !CheckCollisionPointReci(input.position, this->_saves.rect))
            {
                /* If the user left- or right-clicked outside the saves dialog. */

                this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); /* Return to the overworld menu. */
            }
            else
                (void)this->_saves.Respond(input); /* Pass the input to the saves dialog. */
        break;

        case OVERWORLD_STATE_ELEVATOR_MENU:
            if (IsMouseClick(input) && !CheckCollisionPointReci(input.position, this->_elevatorMenu.rect))
            {
                /* If the user left- or right-clicked outside the elevator menu. */

                this->_SetState(OVERWORLD_STATE_MAP); /* Return to moving around the map. */
            }
            else
                (void)this->_elevatorMenu.Respond(input); /* Pass the input to the elevator menu. */
        break;

        case OVERWORLD_STATE_ELEVATOR_SHAKE_ANIMATION:
            return; /* This animation state can't be interrupted. Ignore the input by returning. */
        break;

        case OVERWORLD_STATE_STATUS:
            /* If any of the right face buttons were pressed or there was a click somewhere outside the status view. */
            if ((input.action == INPUT_BUTTON_DOWN &&
                    (input.button == VIRTUAL_BUTTON_ACTION || input.button == VIRTUAL_BUTTON_CANCEL ||
                    input.button == VIRTUAL_BUTTON_CHALLENGE || input.button == VIRTUAL_BUTTON_MENU)) ||
                ((input.action == INPUT_MOUSE_LEFT_DOWN || input.action == INPUT_MOUSE_RIGHT_DOWN) &&
                    (!CheckCollisionPointReci(input.position, this->_keyValuePairs.rect))))
            {
                this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); /* Return control to the overworld menu. */
            }
        break;

        case OVERWORLD_STATE_FAST_TRAVEL:
            (void)this->_fastTravel.Respond(input);
        break;

        case OVERWORLD_STATE_DEV_MENU:
            if (IsMouseClick(input) && !CheckCollisionPointReci(input.position, this->_devMenu.rect))
            {
                /* If the user left- or right-clicked outside the developer menu. */

                this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); /* Return to the overworld menu. */
            }
            else
                (void)this->_devMenu.Respond(input); /* Pass the input to the developer menu. */
        break;

        default:
            TraceLog(LOG_WARNING, "DD: The overworld screen is in an unrecognized state (%d) - ignoring input...",
                this->_state);
        break;
        }
    }
    else
    {
        /* ----------------------------------------------------- */
        /* Map movement, interaction, and menu opening.          */

        /* The player is moving around the map and input determines which way and how fast the player moves... if the */
        /* input isn't used for something else first. Specifically, interacting with NPCs or interactables (like */
        /* signs) takes priority. The next priority after that is opening the menu. Failing those, the player moves. */
        const bool isLeftClick  = input.action == INPUT_MOUSE_LEFT_DOWN;
        const bool isRightClick = input.action == INPUT_MOUSE_RIGHT_DOWN;
        bool isConsumed = false; /* Set to `true` if the input is used for something. */

        if ((isLeftClick || isRightClick) && !input.isRepetition)
        {
            /* If the left or right mouse button was clicked (for the first time). */

            /* Get the world space position of the mouse from its screen space position. Remember, this game uses a */
            /* low-resolution internal resolution. If that internal resolution is 160x144 and its drawn to a */
            /* 1600x1440 window, then a click at screen pixel (800, 720) needs to be mapped to (80, 72). */
            const Vector2i worldPoint = GetScreenToWorld2Di(input.position, this->_camera);

            /* If the user clicked on a tile within the map and that tile is immediately next to the player. */
            Vector2i tile; /* Output parameter. */
            if (this->_map.TryGetTileAtPoint(worldPoint, &tile) && this->_map.IsAdjacent(this->_pc.tile, tile))
            {
                NonPlayerCharacter npc; /* Output parameter. Potentially used by the first case. */
                Interactable interactable; /* Output parameter. Potentially used by the second case. */
                Item item; /* Output parameter. Potentially used by the third case. */
                if (this->_map.TryGetNpcAt(tile, &npc)) /* If there's a non-player character (NPC) on the tile. */
                {
                    this->_TurnNpcTowardsPc(npc); /* Have the NPC and PC look at each other. It's simply polite. */
                    /* Handle the interaction as chatting or challenging depending on the button clicked. */
                    if (isLeftClick)
                        this->_HandleNpcInteraction(npc);
                    else if (isRightClick)
                        this->_HandleNpcChallenge(npc);
                    isConsumed = true;
                }
                else if (this->_map.TryGetInteractableAt(tile, &interactable))
                {
                    /* If there's an interactable (sign, book, whatever) on the tile. */

                    this->_TurnPcTowardsTile(tile); /* Turn the PC so it's look at the interactable. */
                    /* Show a sign's message, bring up the elevator controls, etc. depending on the interactable. */
                    this->_HandleInteractable(interactable, input);
                    isConsumed = true;
                }
                else if (this->_map.TryGetItemAt(tile, &item)) /* If there's an item sitting on the tile. */
                {
                    this->_TurnPcTowardsTile(tile); /* Turn the PC so it's looking at the item's tile. */
                    /* Pick up the item by giving it to the player and removing it from the map. */
                    this->_HandleItem(item);
                    isConsumed = true;
                }
            }
        }
        else if (input.action == INPUT_BUTTON_DOWN && !input.isRepetition)
        {
            /* If any key/button was pressed down (for the first time). */

            switch (input.button)
            {
            case VIRTUAL_BUTTON_ACTION:
            {
                const Vector2i tile = this->_pc.GetLookedAtTile(); /* Tile the player is looking at. */

                NonPlayerCharacter npc; /* Output parameter. Potentially used by the first case. */
                Interactable interactable; /* Output parameter. Potentially used by the second case. */
                Item item; /* Output parameter. Potentially used by the third case. */
                if (this->_map.TryGetNpcAt(tile, &npc)) /* If there's a non-player character (NPC) on the tile. */
                {
                    this->_TurnNpcTowardsPc(npc); /* Have the NPC and PC look at each other. It's simply polite. */
                    this->_HandleNpcInteraction(npc);
                    isConsumed = true;
                }
                else if (this->_map.TryGetInteractableAt(tile, &interactable))
                {
                    /* If there's an interactable (sign, elevator panel, etc.) on the looked-at tile. */

                    /* Show a sign's message, bring up the elevator controls, etc. depending on the interactable. */
                    this->_HandleInteractable(interactable, input);
                    isConsumed = true;
                }
                else if (this->_map.TryGetItemAt(tile, &item)) /* If there's an item sitting on the tile. */
                {
                    /* Pick up the item by giving it to the player and removing it from the map. */
                    this->_HandleItem(item);
                    isConsumed = true;
                }
            }
            break;

            case VIRTUAL_BUTTON_CHALLENGE:
            {
                const Vector2i tile = this->_pc.GetLookedAtTile(); /* Tile the player is looking at. */

                NonPlayerCharacter npc; /* Output parameter. */
                Interactable interactable; /* Output parameter. */
                if (this->_map.TryGetNpcAt(tile, &npc) || (this->_map.TryGetInteractableAt(tile, &interactable) &&
                    interactable.type == INTERACTABLE_TYPE_NPC_PROXY &&
                    this->_map.TryGetNpcByName(interactable.name, &npc)))
                {
                    /* If there's an NPC on the looked-at tile or an interactable that is a proxy for an NPC. */

                    this->_TurnNpcTowardsPc(npc); /* Have the NPC and PC look at each other. It's simply polite. */
                    this->_HandleNpcChallenge(npc);
                    isConsumed = true;
                }
            }
            break;

            case VIRTUAL_BUTTON_MENU:
                this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); /* Show the overworld menu and send input to it. */
                isConsumed = true;
            break;

            default: break;
            }
        }

        if (!isConsumed) /* If the input hasn't already been used to talk to an NPC, open the menu, etc. */
            isConsumed = this->_MoveRespond(input); /* Apply the input to player movement. */

        if (!isConsumed && isRightClick) /* If the the input still hasn't been used and it was a right-click. */
            this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); /* Show the overworld menu and send input to it. */
    }
}

void OverworldScreen::DrawLoRes(void)
{
    this->_mapView.Animate(); /* Update animated tiles. Should only be called once per frame. */

    /* Draw the map with characters on top using the camera to focus on the area around the player character. */
    BeginMode2D(this->_camera);
    {
        this->_mapView.Draw();

        if (this->_isDebugEnabled) /* If the object groups representing NPCs, portals, etc. should be drawn. */
        {
            /* Draw the map layers that would usually be invisible. */
            string layerName = ENTRANCES_LAYER_NAME;
            Color tint = Fade(BLUE, 0.25f);
            this->_mapView.Draw(&layerName, &tint);
            layerName = EXITS_LAYER_NAME;
            tint = Fade(BLUE, 0.25f);
            this->_mapView.Draw(&layerName, &tint);
            layerName = WALLS_LAYER_NAME;
            tint = Fade(RED, 0.25f);
            this->_mapView.Draw(&layerName, &tint);
            layerName = NPCS_LAYER_NAME;
            tint = Fade(GREEN, 0.25f);
            this->_mapView.Draw(&layerName, &tint);
            layerName = TRAPS_LAYER_NAME;
            tint = Fade(YELLOW, 0.25f);
            this->_mapView.Draw(&layerName, &tint);

            /* Draw a couple rectangles above specific tiles to highlight them. For move algorithm debugging. */
            DrawRectangleRec(this->_activeMoveRect,  Fade(BLUE, 0.25f));
            DrawRectangleRec(this->_pendingMoveRect, Fade(PINK, 0.25f));
        }

        this->_mapView.DrawNpcs();
        this->_pcView.Draw();
        this->_mapView.DrawItems();
    }
    EndMode2D();
}

void OverworldScreen::DrawHiRes(void)
{
    if (this->_isSavedBillboardDrawn) /* If the "DATA SAVED" message should be drawn (briefly, after a game save). */
    {
        this->_savedBillboard.Draw(); /* Draw "DATA SAVED" below anything else. */

        this->_savedBillboardDrawTimeInSeconds += GetFrameTime();
        if (this->_savedBillboardDrawTimeInSeconds >= SAVED_MESSAGE_DURATION_IN_SECONDS) /* If drawn long enough. */
            this->_isSavedBillboardDrawn = false; /* Hide the billboard until another game save. */
    }

    switch (this->_state)
    {
    case OVERWORLD_STATE_MAP:
        if (ShouldShowInputPrompt())
        {
            if (this->_isWorldInputPromptDrawn)
                this->_worldInputPrompt.Draw();
            this->_mapInputPrompt.Draw();
        }
    break;
    case OVERWORLD_STATE_CUTSCENE:
        this->_cutscene.Draw();
    break;
    case OVERWORLD_STATE_CUTSCENE_THOUGHT:
        this->_thoughtBubble.Draw();
    break;
    case OVERWORLD_STATE_SPEECH_BUBBLE:
        this->_speechBubble.Draw();
    break;
    case OVERWORLD_STATE_SPEECH_BUBBLE_CHALLENGE:
        this->_speechBubble.Draw();
        this->_keyValuePairs.Draw();
    break;
    case OVERWORLD_STATE_OVERWORLD_MENU:
        this->_overworldMenu.Draw();
    break;
    case OVERWORLD_STATE_DECK:
        this->_deck.Draw();
    break;
    case OVERWORLD_STATE_CARD_TOSS:
        this->_deck.Draw();
        this->_speechBubble.Draw();
        this->_cardTossCounter.Draw();
    break;
    case OVERWORLD_STATE_PICK_UP_CARD:
        this->_cardView.Draw();
        this->_speechBubble.Draw();
    break;
    case OVERWORLD_STATE_SETTINGS:
        this->_settingsMenu.Draw();
    break;
    case OVERWORLD_STATE_SAVES:
        this->_saves.Draw();
    break;
    case OVERWORLD_STATE_ELEVATOR_MENU:
        this->_elevatorMenu.Draw();
    break;
    case OVERWORLD_STATE_ELEVATOR_SHAKE_ANIMATION:
    {
        this->_shakeTimeInSeconds += GetFrameTime();
        const float wave = TriangleWavef(this->_shakeWaveOmega * this->_shakeTimeInSeconds);
        this->_camera.target.y = this->_shakeTargetOriginY +
            (ELEVATOR_CAMERA_SHAKE_ANIMATION_AMPLITUDE_IN_PIXELS * wave);

        /* If the camera shake animation has finished. */
        if (this->_shakeTimeInSeconds >= ELEVATOR_CAMERA_SHAKE_ANIMATION_TIME_IN_SECONDS)
        {
            this->_LookAtPc(); /* Snap the camera directly on the player to avoid floating-point inaccuracy. */
            this->_SetState(OVERWORLD_STATE_MAP); /* Return to walking around the map. */
        }
    }
    break;
    case OVERWORLD_STATE_STATUS:
        this->_keyValuePairs.Draw();
        this->_permissions.Draw();
        if (ShouldShowInputPrompt())
            this->_statusInputPrompt.Draw();
    break;
    case OVERWORLD_STATE_FAST_TRAVEL:
        this->_fastTravel.Draw();
    break;
    case OVERWORLD_STATE_DEV_MENU:
        this->_devMenu.Draw();
    break;
    }
}

/**
 * @brief IDs for settings to be added to the settings menu. Passed to the "on select" callback to respond accordingly.
 */
enum
{
    SETTING_OPEN = 0, /**< Open rule switch. On or off. */
    SETTING_PLUS, /**< Plus rule switch. On or off. */
    SETTING_SAME, /**< Same rule switch. On or off. */
    SETTING_SAME_WALL, /**< Same Wall rule switch. On or off. */
    SETTING_SUDDEN_DEATH, /**< Sudden Death rule switch. On or off. */
    SETTING_RANDOM, /**< Random rule switch. On or off. */
    SETTING_COMBO, /**< Combo rule switch. On or off. */
    SETTING_ELEMENTAL, /**< Elemental rule switch. On or off. */
    SETTING_RUN_ON_CANCEL, /**< "Run on cancel" switch. Determines if the player character runs by default or if the
                                user must hold the cancel button to do so. */
    SETTING_ANIMATIONS, /**< Animations switch. Determines if the few purely-graphical animations are shown or skipped.
                             Mostly affects card game animations but also elevator camera shake. */
    SETTING_AUDIO, /**< Audio switch. On or off. */
    SETTING_SOUND_VOLUME, /**< UI sound volume, as a percentage. */
    SETTING_MUSIC_VOLUME /**< Music volume, as a perctange. */
};

void OverworldScreen::Load(void)
{
    this->_overworldMenu.Load();
    this->_devMenu.Load();
    this->_deck.Load();
    this->_cardTossCounter.Load();
    this->_settingsMenu.Load();
    this->_saves.Load();
    this->_elevatorMenu.Load();
    this->_speechBubble.Load();
    this->_thoughtBubble.Load();
    this->_keyValuePairs.Load();
    this->_permissions.Load();
    this->_fastTravel.Load();
    this->_statusInputPrompt.Load();
    this->_worldInputPrompt.Load();
    this->_mapInputPrompt.Load();
    this->_savedBillboard.Load();

    this->_RepopulateOverworldMenu(); /* Add items to the overworld menu, then resize and move it. */

    if (gOverworldParams.isDev) /* If this screen is being used for development. */
    {
        /* Populate the developer menu and place it in the top-left corner. */
        this->_devMenu.AddButton(MAP_DEV_NAME, [this](void) { this->_OnMapSelect(MAP_DEV_NAME); });
        this->_devMenu.AddButton(MAP_1F_HALL_NAME, [this](void) { this->_OnMapSelect(MAP_1F_HALL_NAME); });
        this->_devMenu.AddButton(MAP_2F_HALL_NAME, [this](void) { this->_OnMapSelect(MAP_2F_HALL_NAME); });
        this->_devMenu.AddButton(MAP_3F_CAVE_NAME, [this](void) { this->_OnMapSelect(MAP_3F_CAVE_NAME); });
        this->_devMenu.AddButton(MAP_3F_OFFICE_NAME, [this](void) { this->_OnMapSelect(MAP_3F_OFFICE_NAME); });
        this->_devMenu.AddButton(MAP_BALLROOM_NAME, [this](void) { this->_OnMapSelect(MAP_BALLROOM_NAME); });
        this->_devMenu.AddButton(MAP_CAFETERIA_NAME, [this](void) { this->_OnMapSelect(MAP_CAFETERIA_NAME); });
        this->_devMenu.AddButton(MAP_DORMITORY_NAME, [this](void) { this->_OnMapSelect(MAP_DORMITORY_NAME); });
        this->_devMenu.AddButton(MAP_FRONT_GATE_NAME, [this](void) { this->_OnMapSelect(MAP_FRONT_GATE_NAME); });
        this->_devMenu.AddButton(MAP_INFIRMARY_NAME, [this](void) { this->_OnMapSelect(MAP_INFIRMARY_NAME); });
        this->_devMenu.AddButton(MAP_LIBRARY_NAME, [this](void) { this->_OnMapSelect(MAP_LIBRARY_NAME); });
        this->_devMenu.AddButton(MAP_PARKING_NAME, [this](void) { this->_OnMapSelect(MAP_PARKING_NAME); });
        this->_devMenu.AddButton(MAP_QUAD_NAME, [this](void) { this->_OnMapSelect(MAP_QUAD_NAME); });
        this->_devMenu.AddButton(MAP_SILVER_NAME, [this](void) { this->_OnMapSelect(MAP_SILVER_NAME); });
        this->_devMenu.AddButton(MAP_TRAINING_NAME, [this](void) { this->_OnMapSelect(MAP_TRAINING_NAME); });
        this->_devMenu.AddButton("FIND A CARD", [this](void) { this->_FindCard(); });
        this->_devMenu.AddButton("TOGGLE DEBUG", [this](void) { this->_isDebugEnabled = !this->_isDebugEnabled; });
        this->_devMenu.AddButton("BACK", [this](void) { this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); });
        this->_devMenu.Autosize();
        this->_devMenu.Move(GetRectLeftEdgeXi(gRenderParams.uiRect), GetRectTopEdgeYi(gRenderParams.uiRect));
    }

    /* Size and position the card deck. This will place it in the top-right corner. */
    this->_deck.Resize(gRenderParams.uiRect.width, gRenderParams.uiRect.height * 3 / 4);
    this->_deck.Move(GetRectRightEdgeXi(gRenderParams.uiRect) - this->_deck.rect.width,
        GetRectTopEdgeYi(gRenderParams.uiRect));

    /* Populate, position, and size the settings menu. This will place it in the top-right corner. */
    /* Add the settings included with save files. The options (e.g. "ON" and "OFF") will be added to them next. */
    const vector<pair<string, int>> onOffPairs =
    {
        make_pair(GetString("ON"), (int)true),
        make_pair(GetString("OFF"), (int)false)
    };
    this->_settingsMenu.AddSetting(GetString("OPEN"), onOffPairs, (int)IsOpenEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_OPEN, (bool)value); });
    this->_settingsMenu.AddSetting(GetString("PLUS"), onOffPairs, (int)IsPlusEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_PLUS, (bool)value); });
    this->_settingsMenu.AddSetting(GetString("SAME"), onOffPairs, (int)IsSameEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_SAME, (bool)value); });
    this->_settingsMenu.AddSetting(GetString("SAME WALL"), onOffPairs, (int)IsSameWallEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_SAME_WALL, (bool)value); });
    this->_settingsMenu.AddSetting(GetString("SUDDEN DEATH"), onOffPairs, (int)IsSuddenDeathEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_SUDDEN_DEATH, (bool)value); });
    this->_settingsMenu.AddSetting(GetString("RANDOM"), onOffPairs, (int)IsRandomEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_RANDOM, (bool)value); });
    this->_settingsMenu.AddSetting(GetString("COMBO"), onOffPairs, (int)IsComboEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_COMBO, (bool)value); });
    this->_settingsMenu.AddSetting(GetString("ELEMENTAL"), onOffPairs, (int)IsElementalEnabled(gConfig.ruleFlags),
        [this](int value) { this->_OnSettingChanged(SETTING_ELEMENTAL, (bool)value); });
    this->_settingsMenu.AddSetting(GetString("RUN ON CANCEL"), onOffPairs, (int)gConfig.runOnCancel,
        [this](int value) { this->_OnSettingChanged(SETTING_RUN_ON_CANCEL, (bool)value); });
    this->_settingsMenu.AddSetting(GetString("ANIMATIONS"), onOffPairs, (int)gConfig.areAnimationsEnabled,
        [this](int value) { this->_OnSettingChanged(SETTING_ANIMATIONS, (bool)value); });
    this->_settingsMenu.AddSetting(GetString("AUDIO"), onOffPairs, (int)!gConfig.isMuted,
        [this](int value) { this->_OnSettingChanged(SETTING_AUDIO, (bool)value); });
    if (!gConfig.isMuted) /* If not muted (i.e. audio is on) and, therefore, volumes can be set. */
    {
    vector<pair<string, int>> volumePairs;
    for (int volume = VOLUME_PERCENTAGE_MINIMUM; volume <= VOLUME_PERCENTAGE_MAXIMUM; volume += 1)
        volumePairs.push_back(make_pair(to_string(volume), volume));
    this->_settingsMenu.AddSetting(GetString("SOUND VOLUME"), volumePairs, gConfig.soundVolumeAsPercent,
        [this](int value) { this->_OnSettingChanged(SETTING_SOUND_VOLUME, value); });
    this->_settingsMenu.AddSetting(GetString("MUSIC VOLUME"), volumePairs, gConfig.musicVolumeAsPercent,
        [this](int value) { this->_OnSettingChanged(SETTING_MUSIC_VOLUME, value); });
    }
    this->_settingsMenu.AddButton(GetString("BACK"), [this](void) { this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); });
    /* Resize the menu and move it to the bottom-right corner of the screen. */
    this->_settingsMenu.Autosize();
    this->_settingsMenu.Move(GetRectRightEdgeXi(gRenderParams.uiRect) - this->_settingsMenu.rect.width,
        GetRectTopEdgeYi(gRenderParams.uiRect));

    /* Populate the input prompt shown only when the player's status is shown. */
    const int flags = INPUT_PROMPT_FLAG_ACTION | INPUT_PROMPT_FLAG_MENU | INPUT_PROMPT_FLAG_CHALLENGE;
    this->_statusInputPrompt.Add(flags, GetString("DISMISS"));

    /* Populate the input prompt that changes depending on what the player is looking at. */
    this->_RepopulateWorldInputPrompt();

    /* Populate the input prompt that relates to map movement and the overworld menu. */
    this->_RepopulateMapInputPrompt();

    /* Set up a camera that will focus on the player. Ignoring rotation, there are four parameters to care about: */
    /* 'offset' is the difference between the target and what would normally be (0, 0). We want the target to be in */
    /* the center of the screen so we want it offset by half of its width on the x-axis and half of its height on the */
    /* y-axis.*/
    /* 'target' is what the camera will look at, or center on. `target` is set in once a map has been loaded. */
    /* 'rotation' is exactly what it sounds like, We don't want any rotation so this is just set to 0.0f. */
    /* 'zoom' is the scaling factor meaning e.g. 3.0f would enlarge the map and player to three times their size. */
    this->_camera.offset =
    {
        /* x: */ (float)gRenderParams.screenRect.width  / 2.0f,
        /* y: */ (float)gRenderParams.screenRect.height / 2.0f
    };
    this->_camera.rotation = 0.0f; /* No rotation. */
    this->_camera.zoom = 1.0f; /* This camera is just for movement. No need for zoom. */

    /* Set the "DATA SAVED" billboard with the only message it will ever show. */
    this->_savedBillboard.Set(GetString("DATA SAVED")); /* This also autosizes it. */
}

void OverworldScreen::Unload(void)
{
    Map::Unload(&(this->_map));

    this->_overworldMenu.Clear();
    this->_devMenu.Clear();
    this->_settingsMenu.Clear();
    this->_elevatorMenu.Clear();
    this->_speechBubble.Clear();
    this->_statusInputPrompt.Clear();
    this->_worldInputPrompt.Clear();
    this->_mapInputPrompt.Clear();
}

void OverworldScreen::Enter(int fromScreenId)
{
    /* Enter the map state. In this state, input is used to walk or run around the map and interact with stuff. */
    this->_SetState(OVERWORLD_STATE_MAP);

    /* The program settings screen allows (a superset of) configuration values to be changed. So, set the current */
    /* values of the settings menu to the configuration's now, just in case. */
    this->_settingsMenu.SetSelected(GetString("OPEN"), (int)IsOpenEnabled(gConfig.ruleFlags));
    this->_settingsMenu.SetSelected(GetString("PLUS"), (int)IsPlusEnabled(gConfig.ruleFlags));
    this->_settingsMenu.SetSelected(GetString("SAME"), (int)IsSameEnabled(gConfig.ruleFlags));
    this->_settingsMenu.SetSelected(GetString("SAME WALL"), (int)IsSameWallEnabled(gConfig.ruleFlags));
    this->_settingsMenu.SetSelected(GetString("SUDDEN DEATH"), (int)IsSuddenDeathEnabled(gConfig.ruleFlags));
    this->_settingsMenu.SetSelected(GetString("RANDOM"), (int)IsRandomEnabled(gConfig.ruleFlags));
    this->_settingsMenu.SetSelected(GetString("COMBO"), (int)IsComboEnabled(gConfig.ruleFlags));
    this->_settingsMenu.SetSelected(GetString("ELEMENTAL"), (int)IsElementalEnabled(gConfig.ruleFlags));
    this->_settingsMenu.SetSelected(GetString("RUN ON CANCEL"), (int)gConfig.runOnCancel);
    this->_settingsMenu.SetSelected(GetString("ANIMATIONS"), (int)gConfig.areAnimationsEnabled);
    this->_settingsMenu.SetSelected(GetString("AUDIO"), (int)(!gConfig.isMuted));
    this->_settingsMenu.SetSelected(GetString("SOUND VOLUME"), gConfig.soundVolumeAsPercent);
    this->_settingsMenu.SetSelected(GetString("MUSIC VOLUME"), gConfig.musicVolumeAsPercent);

    NonPlayerCharacter npc; /* Output parameter. Potentially used by the second case. */
    string cutsceneName; /* Output parameter. Potentially used by the second case. */
    CutsceneScript script; /* Output parameter. Potentially used by the second case. */
    if (!gOverworldParams.toMapName.empty() && this->_map.name != gOverworldParams.toMapName)
    {
        /* If another screen has assigned a map to load and it differs from the current map. */

        /* Try to load the map identified in the parameters. */
        const string* toPortalNamePtr = gOverworldParams.toPortalName.empty() ? nullptr :
            &(gOverworldParams.toPortalName);
        const Vector2i* toTilePtr = gOverworldParams.toTile.x < 0 || gOverworldParams.toTile.y < 0 ? nullptr :
            &(gOverworldParams.toTile);
        if (!this->_TryLoadMap(gOverworldParams.toMapName, toPortalNamePtr, toTilePtr)) /* If loading the map failed.*/
        {
            /* Log it, show an alert, and return to the last screen. */
            TraceLog(LOG_ERROR, "DD: Failed to load into map \"%s\" when entering the overworld",
                gOverworldParams.toMapName.c_str(), this->_map.name.c_str());
            const int toScreenId = gOverworldParams.isDev ? SCREEN_DEV : SCREEN_MAIN_MENU;
            Alert(GetString("FAILED TO LOAD INTO MAP: ") + gOverworldParams.toMapName,
                [this, toScreenId](void) { this->_TransitionToScreen(toScreenId); });
        }
    }
    else if (fromScreenId == SCREEN_CARDS) /* If returning from the cards screen. */
    {
        if (gCardParams.playerScore > gCardParams.opponentScore) /* If the player won the card game. */
            gSave.numWins += 1; /* Record the player's win. */
        else if (gCardParams.opponentScore > gCardParams.playerScore) /* If the opponent won the card game. */
            gSave.numLosses += 1; /* Record the player's loss. */

        if (gCardParams.playerScore > gCardParams.opponentScore &&
            this->_map.TryGetNpcByName(gCardParams.opponentName, &npc) && npc.TryGetWinCutscene(&cutsceneName) &&
            TryGetCutsceneScript(cutsceneName, &script) && (!script.isOneOff || !gSave.HasCutscenePlayed(cutsceneName)))
        {
            /* If the player won the card game, the NPC that lost to the player has a cutscene to play when the */
            /* player wins, that cutscene could be retrieved, and either that cutscene isn't a one-off or it has not */
            /* already played. (That's a lot of words for "if the player won and that triggered a cutscene.") */

            TraceLog(LOG_DEBUG, "Playing win-triggered cutscene \"%s\"", cutsceneName.c_str());
            this->_PlayCutscene(script);
        }
    }

    /* If the player doesn't have enough cards to build a hand. */
    if (gSave.chapter >= CHAPTER_GIVEN_INITIAL_DECK && gSave.GetNumberOfCards() < NUM_CARDS_PER_HAND)
    {
        /* This can happen if the player lost a card game and, therefore, a card. */
        this->_FindCard(); /* Have the player find a card on the ground. */
    }

    this->_StartOrStopMapMusic(); /* Play the map's music (if it has music). */
    this->_RepopulateWorldInputPrompt(); /* Update the input prompt that suggests inputs for in-world objects. */

    /* If returning from a card game where the player either won or lost. */
    if (fromScreenId == SCREEN_CARDS && gCardParams.opponentScore != gCardParams.playerScore)
        this->_Autosave(); /* This is significant-ish so autosave. */
}

void OverworldScreen::Exit(int toScreenId)
{
    this->_isSavedBillboardDrawn = false; /* Hide it. If shown when entering this screen, it would be confusing. */

    if (toScreenId != SCREEN_CARDS) /* If not transitioning to the cards screen. */
        StopMusic(); /* Stop any music that may be playing. */
}

void OverworldScreen::SpawnNpc(const string& name, const Vector2i& tile)
{
    if (this->_map.TrySpawnNpcOnTile(name, tile)) /* If the NPC was spawned, or moved. */
        this->_mapView.Sync(this->_map); /* Sync the view so the NPC is also visually added. */
    else
    {
        TraceLog(LOG_WARNING, "DD: Failed to spawn NPC \"%s\" on tile %s of map \"%s\" via cutscene interface",
            name.c_str(), Vector2iToString(tile).c_str(), this->_map.name.c_str());
    }
}

void OverworldScreen::DespawnNpc(const string& name)
{
    if (this->_map.TryDespawnNpc(name)) /* If the NPC with this name was successfully despawned. */
        this->_mapView.Sync(this->_map); /* Sync the view so the NPC is also visually removed. */
    else
    {
        TraceLog(LOG_WARNING, "DD: Failed to despawn NPC \"%s\" from map \"%s\" via cutscene interface", name.c_str(),
            this->_map.name.c_str());
    }
}

void OverworldScreen::TurnPc(int direction)
{
    if (IsDirection(direction))
    {
        this->_pc.direction = direction; /* Update the player's model with the (probably) new direction. */
        this->_pcView.Sync(this->_pc); /* Sync the player's view to show its new direction. */
    }
    else
    {
        TraceLog(LOG_WARNING, "DD: Failed to set player direction via cutscene interface because the direction value "
            "(%d) was unrecognized", direction);
    }
}

void OverworldScreen::TurnNpc(const string& name, int direction)
{
    if (!IsDirection(direction))
    {
        TraceLog(LOG_WARNING, "DD: Failed to set the direction of NPC \"%s\" via cutscene interface because the "
            "direction value (%d) was unrecognized", name.c_str(), direction);
    }
    else if (!this->_map.TrySetNpcDirection(name, direction))
    {
        TraceLog(LOG_WARNING, "DD: Failed to set the direction of NPC \"%s\" to %s via custcene interface because the "
            "NPC wasn't found in map \"%s\"", name.c_str(), DirectionToString(direction).c_str(),
            this->_map.name.c_str());
    }
    else /* If everything was successful. */
        this->_mapView.Sync(this->_map); /* Sync the map view to update the NPC's view. */
}

void OverworldScreen::FaceEachOther(const string& name)
{
    NonPlayerCharacter npc; /* Output parameter. */
    if (this->_map.TryGetNpcByName(name, &npc)) /* If the NPC was retrieved. */
    {
        /* Determine the direction the NPC must face to look at the player. */

        /* Determine the direction the NPC must face in order to look at the player by doing some quick vector math. */
        const int npcDirection = GetDirectionFromVector2i(
        {
            /* x: */ this->_pc.tile.x - npc.tile.x,
            /* y: */ this->_pc.tile.y - npc.tile.y
        });
        if (this->_map.TrySetNpcDirection(name, npcDirection))
            this->_mapView.Sync(this->_map); /* Sync the map view to update the NPC's view. */

        /* Conversely, determine the direction the player must face too look at the NPC and turn the player. */
        this->_pc.direction = GetDirectionFromVector2i(
        {
            /* x: */ npc.tile.x - this->_pc.tile.x,
            /* y: */ npc.tile.y - this->_pc.tile.y
        });
        this->_pcView.Sync(this->_pc); /* Sync the player's view to show its new direction. */
    }
    else /* If the NPC couldn't be retrieved from the map (because it's not in the map). */
    {
        TraceLog(LOG_WARNING, "DD: Failed to turn the player and NPC \"%s\" at each other via the cutscene interface "
            "because the NPC cannot be found in map \"%s\"", name.c_str(), this->_map.name.c_str());
    }
}

void OverworldScreen::ShowPcThought(float durationInSeconds, function<void(void)> onDone)
{
    this->_ShowThought(this->_pc.tile, durationInSeconds, onDone);
}

void OverworldScreen::ShowNpcThought(const string& name, float durationInSeconds, function<void(void)> onDone)
{
    NonPlayerCharacter npc; /* Output parameter. */
    if (this->_map.TryGetNpcByName(name, &npc)) /* If the NPC was retrieved. */
        this->_ShowThought(npc.tile, durationInSeconds, onDone);
    else /* If the NPC couldn't be retrieved from the map (because it's not in the map). */
    {
        TraceLog(LOG_WARNING, "DD: Failed to show a thought for NPC \"%s\" via the cutscene interface because the NPC "
            "cannot be found in map \"%s\"", name.c_str(), this->_map.name.c_str());
    }
}

void OverworldScreen::WalkPc(const Vector2i& tile, function<void(void)> onDone)
{
    /* Prepare a delegate to run once the player has finished walking to the destination tile. */
    function<void(const Vector2i&)> onWalkDone = [this, onDone](const Vector2i& tile)
    {
        TraceLog(LOG_DEBUG, "DD: Player finished walking to tile %s of map \"%s\"", Vector2iToString(tile).c_str(),
            this->_map.name.c_str());
        if (onDone) /* If the caller passed a function to call once the walk has finished. */
            onDone(); /* Call it. */
    };

    /* Ask the map to begin the walk. If the map determined it cannot be done. */
    if (!this->_map.TryWalkCharacterTo(&(this->_pc), tile, onWalkDone))
    {
        TraceLog(LOG_WARNING, "DD: Failed to begin a walk of the player (from tile %s to %s of map \"%s\") via the "
            "cutscene interface", Vector2iToString(this->_pc.tile).c_str(), Vector2iToString(tile).c_str(),
            this->_map.name.c_str());
        onWalkDone(tile); /* Run the delegate immediately. Note that the parameter is ignored so it can be anything. */
    }
}

void OverworldScreen::WalkNpc(const string& name, const Vector2i& tile, function<void(void)> onDone)
{
    /* Prepare a delegate to run once the NPC has finished walking to the destination tile. */
    function<void(const Vector2i&)> onWalkDone = [this, name, onDone](const Vector2i& tile)
    {
        TraceLog(LOG_DEBUG, "DD: NPC \"%s\" finished walking to tile %s of map \"%s\"", name.c_str(),
            Vector2iToString(tile).c_str(), this->_map.name.c_str());
        if (onDone) /* If the caller passed a function to call once the walk has finished. */
            onDone(); /* Call it. */
    };

    /* Try to get the NPC from the map and then ask the map to begin the walk. If either failed... */
    NonPlayerCharacter npc; /* Output parameter. */
    if (this->_map.TryGetNpcByName(name, &npc)) /* If the NPC was retrieved from the map. */
    {
        if (!this->_map.TryWalkNpcTo(name, tile, onWalkDone)) /* If the NPC could NOT walk to the tile. */
        {
            TraceLog(LOG_WARNING, "DD: Failed to begin a walk of NPC \"%s\" from tile %s to tile %s of map \"%s\")",
                name.c_str(), Vector2iToString(npc.tile).c_str(), Vector2iToString(tile).c_str(),
                this->_map.name.c_str());
            onWalkDone(tile); /* Run the delegate immediately. */
        }
    }
    else /* If the map could not provide the NPC. */
    {
        TraceLog(LOG_WARNING, "DD: Failed to begin a walk of NPC \"%s\" to tile %s of map \"%s\" because the NPC was "
            "not in the map", name.c_str(), Vector2iToString(tile).c_str(), this->_map.name.c_str());
        onWalkDone(VECTOR2I_INIT); /* Run the delegate immediately. (The parameter is ignored so it can be anything.) */
    }
}

void OverworldScreen::WalkNpcToPc(const string& name, function<void(void)> onDone)
{
    /* Prepare a delegate to run once the NPC has finished walking to a tile next to the player. */
    function<void(const Vector2i&)> onWalkDone = [this, name, onDone](const Vector2i&  tile)
    {
        TraceLog(LOG_DEBUG, "DD: NPC \"%s\" finished walking to the player-adjacent tile %s of map \"%s\"",
            name.c_str(), Vector2iToString(tile).c_str(), this->_map.name.c_str());
        if (onDone) /* If the caller passed a function to call once the walk has finished. */
            onDone(); /* Call it. */
    };

    NonPlayerCharacter npc; /* Output parameter. */
    if (this->_map.TryGetNpcByName(name, &npc)) /* If the NPC was retrieved from the map. */
    {
        /* Get the tile immediately next to the player and in the direction of the NPC. */
        const int direction = GetDirectionFromVector2is(this->_pc.tile, npc.tile);
        const Vector2i tile = this->_map.GetAdjacentTile(this->_pc.tile, direction);

        if (!this->_map.TryWalkNpcTo(name, tile, onWalkDone)) /* If the NPC could NOT walk to the tile. */
        {
            TraceLog(LOG_WARNING, "DD: Failed to begin a walk of NPC \"%s\" from tile %s to player-adjacent tile %s of "
                "map \"%s\"", name.c_str(), Vector2iToString(npc.tile).c_str(),
                Vector2iToString(this->_pc.tile).c_str(), this->_map.name.c_str());
            onWalkDone(tile); /* Run the delegate immediately. */
        }
    }
    else /* If the map could not provide the NPC. */
    {
        TraceLog(LOG_WARNING, "DD: Failed to begin a walk of NPC \"%s\" to a player-adjacent tile in map \"%s\" "
            "because the NPC was not in the map", name.c_str(), this->_map.name.c_str());
        onWalkDone(VECTOR2I_INIT); /* Run the delegate immediately. (The parameter is ignored so it can be anything.) */
    }
}

void OverworldScreen::_SetState(int state)
{
    if (state < OVERWORLD_STATE_MAP || state > OVERWORLD_STATE_DEV_MENU)
    {
        TraceLog(LOG_WARNING, "DD: Tried to enter non-existent overworld state %d", state);
        return;
    }

    switch (state)
    {
    case OVERWORLD_STATE_MAP:
        this->_SetFocus(nullptr); /* None of the controls are focused in this state. */
    break;

    case OVERWORLD_STATE_CUTSCENE:
    case OVERWORLD_STATE_CUTSCENE_THOUGHT:
        this->_SetFocus(&(this->_cutscene));
    break;

    case OVERWORLD_STATE_SPEECH_BUBBLE:
    case OVERWORLD_STATE_SPEECH_BUBBLE_CHALLENGE:
    case OVERWORLD_STATE_PICK_UP_CARD:
        this->_SetFocus(&(this->_speechBubble));
    break;

    case OVERWORLD_STATE_OVERWORLD_MENU:
        this->_SetFocus(&(this->_overworldMenu));
    break;

    case OVERWORLD_STATE_DECK:
        this->_SetFocus(&(this->_deck));
        this->_deck.SetDeck(gSave.deck); /* Supply the deck widget with counts of cards owned by the player. */
    break;

    case OVERWORLD_STATE_CARD_TOSS:
        this->_SetFocus(&(this->_cardTossCounter));
        this->_cardTossCounter.Reset();
    break;

    case OVERWORLD_STATE_SETTINGS:
        this->_SetFocus(&(this->_settingsMenu));
    break;

    case OVERWORLD_STATE_SAVES:
        this->_SetFocus(&(this->_saves));
        InitSaves(); /* Re-read the save files on disk so the list of saves will be up-to-date. */
        this->_saves.Reset(SAVES_DIALOG_MODE_SAVE); /* Rebuild the dialog in the save mode. */
    break;

    case OVERWORLD_STATE_ELEVATOR_MENU:
        this->_SetFocus(&(this->_elevatorMenu));
        this->_RepopulateElevatorMenu();
        /* Use the speech bubble to show a message to the user. */
        this->_speechBubble.onExit = nullptr; /* Not needed right now. The bubble isn't a control here. */
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue(GetString("WHICH FLOOR DO YOU WANT?"));
    break;

    case OVERWORLD_STATE_ELEVATOR_SHAKE_ANIMATION:
        /* Nothing is focused. The camera will shake up and down before returning to the map state. */
        this->_SetFocus(nullptr);
        /* Reset the variables used by this animation. The animation will involve the camera's target shifting up and */
        /* down from this origin using a sine wave for a constant duration. */
        this->_shakeTargetOriginY = this->_camera.target.y;
        this->_shakeTimeInSeconds = 0.0f;
        /* Calculate an ω (angular frequency) value for the triange wave used during the animation. We want the */
        /* camera translate up and down N times over the course of the animation meaning we want this ω to have a */
        /* period that is N times the shake animation's duration where ω = 2 * π / T. */
        this->_shakeWaveOmega = 2.0f * PI /
            (ELEVATOR_CAMERA_SHAKE_ANIMATION_TIME_IN_SECONDS / (float)ELEVATOR_CAMERA_SHAKE_ANIMATION_PERIODS);
    break;

    case OVERWORLD_STATE_STATUS:
    {
        /* None of the controls are focused in this state. Two views are shown but neither is a Control. */
        this->_SetFocus(nullptr);
        /* Populate the name-value pairs with various information a user may want to know. */
        vector<pair<string, string>> pairs;
        pairs.push_back(make_pair(GetString("PLAY TIME"), SecondsToTimeString(gSave.playTimeInSeconds)));
        pairs.push_back(make_pair(GetString("WINS"), to_string(gSave.numWins)));
        pairs.push_back(make_pair(GetString("LOSSES"), to_string(gSave.numLosses)));
        pairs.push_back(make_pair(GetString("CARDS"), to_string(gSave.GetNumberOfCards())));
        this->_keyValuePairs.Set(pairs);
        this->_keyValuePairs.Autosize();
        /* Place the key-value pairs to the in the top-left. */
        this->_keyValuePairs.Move(GetRectLeftEdgeXi(gRenderParams.uiRect), GetRectTopEdgeYi(gRenderParams.uiRect));

        /* Update the view that shows the permissions collected by the player so far. It's like a progress tracker. */
        this->_permissions.Set(gSave);
        /* Resize the permissions view so it uses all available UI width and remainder of the height available. The */
        /* name-value pairs will use the rest of the height, minus some padding between them. */
        this->_permissions.Resize(gRenderParams.uiRect.width,
            gRenderParams.uiRect.height - this->_keyValuePairs.rect.height - PADDING_IN_PIXELS);
        /* Snap it to the bottom of the UI rectangle. */
        this->_permissions.Move(GetRectLeftEdgeXi(gRenderParams.uiRect),
            GetRectBottomEdgeYi(gRenderParams.uiRect) - this->_permissions.rect.height);
        /* Because the key-value pairs and permissions views are not widgets, they don't have input prompts whereas */
        /* input still dismisses them. So, there's one dedicated to this player status state. */
        this->_statusInputPrompt.Autosize();
        /* Move the input prompt just above the permissions view and snapped to its right edge. */
        const int width = this->_statusInputPrompt.rect.width;
        const int height =  this->_statusInputPrompt.rect.height;
        this->_statusInputPrompt.Move(GetRectRightEdgeXi(this->_permissions.rect) - width,
            GetRectTopEdgeYi(this->_permissions.rect) - height - PADDING_IN_PIXELS);
    }
    break;

    case OVERWORLD_STATE_FAST_TRAVEL:
        this->_SetFocus(&(this->_fastTravel));
        this->_fastTravel.Reset(this->_map.name);
    break;

    case OVERWORLD_STATE_DEV_MENU:
        this->_SetFocus(&(this->_devMenu));
    break;
    }

    this->_state = state;
    ResetInputTimer(); /* Make sure input prompts disappear immediately. */
}

void OverworldScreen::_SetFocus(Control* controlPtr)
{
    if (this->_focusedControlPtr) /* If there is a control that is currently in focus. */
        this->_focusedControlPtr->SetFocus(false); /* Tell the control the user's attention is leaving it. */

    if (controlPtr) /* If there's a control to focus on. */
        controlPtr->SetFocus(true); /* Tell the control it's now getting the user's attention. */

    this->_focusedControlPtr = controlPtr; /* Remember the newly-focused control. May be null, if none of focused. */
}

bool OverworldScreen::_TryLoadMap(const string& toMapName, const string* toPortalNamePtr /* = nullptr */,
    const Vector2i* toTilePtr /* = nullptr */)
{
    /* If entering the elevator and still early enough in the story that only the second and third floors are */
    /* availale to the player. */
    if (toMapName == MAP_ELEVATOR_NAME && gSave.chapter < CHAPTER_ELEVATOR_1F_AVAILABLE)
    {
        /* If coming from the second floor, go to the third floor. If coming from the third floor, go to the second */
        /* floor. */
        const string toMapOverride = this->_map.name == MAP_2F_HALL_NAME ? MAP_3F_OFFICE_NAME : MAP_2F_HALL_NAME;
        /* The elevator entrance portal, which is also an exit, shares the same name on all maps. */
        const string toPortalOverride = PORTAL_ELEVATOR_ENTRANCE_NAME;
        TraceLog(LOG_DEBUG, "DD: Bypassing the elevator and loading \"%s\" from \"%s\" because the main quest "
            "chapter (%d) is before the chapter at which the first floor is available (%d)",
            toMapOverride.c_str(), this->_map.name.c_str(), gSave.chapter, CHAPTER_ELEVATOR_1F_AVAILABLE);

        return this->_TryLoadMap(toMapOverride, &toPortalOverride);
    }

    /* Name of the map the player is coming from. Used only with the elevator to set its exit. */
    const string prevMapName = !this->_map.name.empty() ? this->_map.name : gSave.previousMap;
    Map prevMap = Map(this->_map); /* Copy of the current map. Used to either unload it or revert to it. */
    bool isSuccess = false; /* Reassigned to `true` once everything checks out. */

    /* Try to load the map whose name was passed. */
    /* (Because TMX contents are compiled into the executable, failure _should_ be impossible.) */
    Map map; /* Output parameter. */
    if (Map::TryLoad(toMapName, &map)) /* If the map loaded successfully. */
    {
        this->_map = Map(map); /* Remember the mostly-loaded map. For now. Loading may yet fail. */

        /* We now need to find a tile in the loaded map to spawn the player on. This may be a portal identified by */
        /* 'toPortalNamePtr', a specific tile identified by 'toTilePtr', or the map's sort-of-fallback spawn portal. */

        Portal exitPortal; /* Output parameter. Potentially used by the second case. */
        if (toTilePtr) /* Null check. (If a specific tile was passed. This has priority over a portal.) */
        {
            const Vector2i& toTile = *toTilePtr; /* Alias. */
            TraceLog(LOG_DEBUG, "DD: Loading into map \"%s\" at specified tile %s", toMapName.c_str(),
                Vector2iToString(toTile).c_str());

            /* It's possible the user saved with the player standing on the home tile of an NPC. */
            /* If occupied by a character, that character isn't the player, and the NPC here could be retrieved. */
            NonPlayerCharacter npc; /* Output parameter. */
            if (this->_map.IsOccupied(toTile) && !this->_map.IsOccupiedBy(toTile, &(this->_pc)) &&
                this->_map.TryGetNpcAt(toTile, &npc))
            {
                TraceLog(LOG_DEBUG, "DD: Despawning NPC \"%s\" on tile %s of map \"%s\" in order to make room for the "
                    "player", npc.name.c_str(), Vector2iToString(toTile).c_str(), map.name.c_str());
                (void)this->_map.TryDespawnNpc(npc.name);
            }

            /* Try to place the player on the tile. */
            isSuccess = this->_map.TryPlaceCharacterOnTile(&(this->_pc), toTile);
            if (isSuccess)
            {
                TraceLog(LOG_INFO, "DD: Successfully loaded map \"%s\" and spawned player on given tile %s",
                    toMapName.c_str(), Vector2iToString(toTile).c_str());
                this->_pcView.Sync(this->_pc); /* Update the player's graphic to match its model's location. */
                this->_LookAtPc(); /* Ensure the camera is looking at the player, not somewhere random. */
            }
        }
        else if (toPortalNamePtr) /* Null check. (If a specific portal was passed.) */
        {
            const string& toPortalName = *toPortalNamePtr; /* Alias. */
            TraceLog(LOG_DEBUG, "DD: Loading into map \"%s\" at specified portal \"%s\"", toMapName.c_str(),
                toPortalName.c_str());

            /* If an exit portal was identified and found in the map. */
            if (this->_map.TryGetPortalByName(*toPortalNamePtr, &exitPortal))
            {
                isSuccess = this->_TryExitThroughPortal(exitPortal);
                if (isSuccess)
                {
                    TraceLog(LOG_INFO, "DD: Successfully loaded map \"%s\" and exited portal \"%s\"", toMapName.c_str(),
                        toPortalName.c_str());
                }
            }
            else
            {
                TraceLog(LOG_WARNING, "DD: Could not find portal \"%s\" in map \"%s\"", toPortalName.c_str(),
                    this->_map.name.c_str());
            }
        }

        /* If placing the player character in the loaded map has not yet succeeded and a spawn portal was found. */
        if (!isSuccess && this->_map.TryGetPortalByName(PORTAL_SPAWN_NAME, &exitPortal))
        {
            /* The spawn tile is included in each map and functions as both a fallback if the two cases above fail */
            /* but also where the player is placed when using fast travel.*/
            if (toTilePtr || toPortalNamePtr) /* If a tile or portal was specified but failed. */
            {
                TraceLog(LOG_WARNING, "DD: Loading into map \"%s\" with the fallback spawn portal (\"%s\")",
                    toMapName.c_str(), PORTAL_SPAWN_NAME);
            }
            else /* If neither a tile nor a portal were specified when trying to load the map. */
            {
                TraceLog(LOG_INFO, "DD: Loading into map \"%s\" at the default spawn portal (\"%s\")",
                    toMapName.c_str(), PORTAL_SPAWN_NAME);
            }
            isSuccess = this->_TryExitThroughPortal(exitPortal);
            if (isSuccess)
                TraceLog(LOG_INFO, "DD: Loaded map \"%s\" with fallback spawn portal", toMapName.c_str());
        }

        if (!isSuccess) /* If we failed to fully load the new map (e.g. the player failed to spawn). */
        {
            this->_map = Map(prevMap); /* Return the member variable to what it previously was. */
            Map::Unload(&map); /* Unload the (local variable) map. */
        }
    }
    else
        Alert(GetString("FAILED TO LOAD INTO MAP: ") + toMapName);

    if (isSuccess) /* If loading and spawning in the new map succeeded. */
    {
        if (toMapName == MAP_ELEVATOR_NAME) /* If the player just walked or spawned into the elevator. */
        {
            /* The elevator map is a special case in that the elevator menu can be used to reassign the map its sole */
            /* exit portal leads to. At the moment, it must be set to the previous map. */

            if (!prevMapName.empty()) /* If the previous map's name is known. */
                this->_map.SetElevatorExit(prevMapName); /* Set the portal's exit to the previous map. */
            else /* If we ended up inside the elevator without any previous map to act as an exit. */
            {
                /* This is (probably) only possible if the user chose to save inside the elevator, restarted the */
                /* program, and the save file was modified and/or corrupted. The user will just have to choose a */
                /* floor to set the elevator's exit. */
                TraceLog(LOG_WARNING, "DD: Failed to set the elevator exit due to no known previous map");
                Alert(GetString("PREVIOUS MAP UNKNOWN. CHOOSE A FLOOR TO EXIT."));
            }
        }

        gSave.previousMap = prevMapName; /* Remember the name of the map the player came from. */
        /* Update the overworld parameters with this new map and portal/tile. These parameters will be used if we */
        /* return to this screen from another, like the cards screen. */
        gOverworldParams.toMapName = toMapName;
        /* Assign the portal's name to the overworld parameters if provided. Use an invalid empty string otherwise. */
        gOverworldParams.toPortalName = toPortalNamePtr ? *toPortalNamePtr : "";
        /* Assign the portal's tile to the overworld parameters if provided. Use an invalid {-1, -1} otherwise. */
        if (toTilePtr) /* Null check. */
            gOverworldParams.toTile = *toTilePtr;
        else
            gOverworldParams.toTile = {/* x: */ -1, /* y: */ -1};
        Map::Unload(&prevMap); /* Unload the previous map. */
        this->_mapView = MapView(this->_map); /* Sync the map view/graphics with the new map model. */

        this->_StartOrStopMapMusic();
    }

    return isSuccess;
}

bool OverworldScreen::_TryExitThroughPortal(const Portal& portal)
{
    /* Try to place the player on the connected portal in the new map. */
    if (this->_map.TryPlaceCharacterOnTile(&(this->_pc), portal.tile)) /* If the player is now on the portal's tile. */
    {
        if (portal.exitType == PORTAL_EXIT_TYPE_WALK_ONE) /* If exiting through a "walk one" type portal. */
        {
            /* Force the player to walk one tile away from this (exit) portal. */
            this->_activeMove.direction = portal.direction; /* Walk in the portal's direction. */
            this->_activeMove.isRun = false; /* Walking, not running. */
            this->_pc.state = CHARACTER_STATE_WALK;
            /* The move step function will take it form here. */
        }
        else /* If exiting through an "immediate" type portal. */
        {
            /* Stop the player from moving. There's a delay that will prevent the player from moving immediatley */
            /* after exiting a portal. However, the pending move isn't affected so the player will continue to walk */
            /* after the delay if input stays the same. */
            this->_activeMove = MOVEDATA_INIT;
            this->_pc.state = CHARACTER_STATE_IDLE;
        }

        this->_movePauseTimeInSeconds = 0.0f; /* Reset the move pause stopwatch. This is basically a debounce. */
        this->_pc.direction = portal.direction; /* Apply the portal's direction to the player. */
        this->_pcView.Sync(this->_pc); /* Update the player's graphic to match its model. */
        this->_LookAtPc(); /* Have the camera look at the player at its new location. */

        /* Check the tile for traps. This call will skip the check for portals on the tile. Simply put, we don't want */
        /* the player to teleport somewhere only be to immediatley teleported somewhere else. This also avoids */
        /* possible infinite recursion. */
        (void)this->_OnTileArrival(portal.tile, true);

        return true;
    }
    else /* If the player could not be placed on the tile (it's occupied, a wall, etc.) */
    {
        TraceLog(LOG_ERROR, "DD: Failed to spawn the player on exit portal \"%s\" with tile %s of map \"%s\"",
            portal.name.c_str(), Vector2iToString(portal.tile).c_str(), this->_map.name.c_str());
        Alert(GetString("FAILED TO SPAWN PLAYER IN MAP: ") + this->_map.name);
        return false;
    }
}

bool OverworldScreen::_OnTileArrival(const Vector2i& tile, bool shouldSkipPortalCheck /* = false */)
{
    Trap trap; /* Output parameter. Potentially used in the first case. */
    CutsceneScript script; /* Output parameter. Potentially used in the first case. */
    Portal entryPortal; /* Output parameter. Potentially used in the second case. */
    if (this->_map.TryGetTrapAt(tile, &trap) && (trap.condition.Evaluate() || trap.condition.isDefault) &&
        TryGetCutsceneScript(trap.name, &script))
    {
        /* If the player stepped on a trap, the trap should be activated at this time, and the script of the cutscene */
        /* it identifies could be retrieved. */

        TraceLog(LOG_DEBUG, "DD: Playing trap-triggered cutscene \"%s\"", script.name.c_str());
        (void)this->_map.TryPlaceCharacterOnTile(&(this->_pc), tile); /* Snap the player to the tile. */
        this->_PlayCutscene(script); /* Begin playing the trap's cutscene. */
        return true;
    }
    else if (!shouldSkipPortalCheck && this->_map.TryGetPortalAt(tile, &entryPortal) &&
        entryPortal.entryType == PORTAL_ENTRY_TYPE_ARRIVAL) /* If the character stepped on an arrival type portal. */
    {
        /* Try to load into the map the portal identifies. */
        return this->_TryLoadMap(entryPortal.toMapName, &(entryPortal.toPortalName));
    }

    /* Potentially update the input suggests of the world input prompt. Because it suggests actions for in-world */
    /* things on the tile immediately in front of the player, it may need to change with the player on a new tile. */
    this->_RepopulateWorldInputPrompt();

    return false;
}

bool OverworldScreen::_OnTileIntent(const Vector2i& tile)
{
    Portal entryPortal; /* Output parameter. */
    if (this->_map.TryGetPortalAt(tile, &entryPortal) && /* If there's a portal at the tile the player would move to. */
        entryPortal.entryType == PORTAL_ENTRY_TYPE_INTENT) /* If the portal is an intent type. */
    {
        /* Try to load into the map the portal identifies. */
        return this->_TryLoadMap(entryPortal.toMapName, &(entryPortal.toPortalName));
    }

    return false;
}

void OverworldScreen::_OnElevatorFloorSelected(const string& toMapName)
{
    const string prevExit = this->_map.GetElevatorExit();
    this->_map.SetElevatorExit(toMapName); /* Change which map the elevator's portal exit in. */

    if (gConfig.areAnimationsEnabled && prevExit != toMapName) /* If animations are off or shaking isn't' needed. */
        this->_SetState(OVERWORLD_STATE_ELEVATOR_SHAKE_ANIMATION); /* Shake the camera up and down briefly. */
    else /* If animations are off or the the elevator isn't moving from one floor to another. */
        this->_SetState(OVERWORLD_STATE_MAP); /* Close the elevator menu and return to walking around the map. */
}

void OverworldScreen::_HandleNpcInteraction(const NonPlayerCharacter& npc)
{
    string cutsceneName; /* Output parameter. */
    CutsceneScript script; /* Output parameter. */
    if (npc.TryGetChatCutscene(&cutsceneName) && TryGetCutsceneScript(cutsceneName, &script))
    {
        /* If the NPC has a cutscene that should be played at this time and that cutscene could be retrieved. */

        TraceLog(LOG_DEBUG, "DD: Playing NPC-triggered cutscene \"%s\"", script.name.c_str());
        this->_PlayCutscene(script);
    }
    else /* If the interaction with the NPC is a chat rather than a cutscene. */
    {
        this->_SetState(OVERWORLD_STATE_SPEECH_BUBBLE);
        this->_speechBubble.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_MAP); };
        this->_speechBubble.Clear();
        const vector<string> dialogues = npc.GetDialogues();
        for (const string& dialogue : dialogues)
            this->_speechBubble.AddDialogue(dialogue);
    }
}

void OverworldScreen::_HandleNpcChallenge(const NonPlayerCharacter& npc)
{
    /* Before asking the user to play a game, let's do a few checks: */
    /* 1) Confirm the main quest has progressed to the point that the player has at least been given an initial deck. */
    /* 2) Confirm the player has enough cards. */
    /* 3) Confirm the opponent's card hand can be generated from the given NPC. */

    const int numCards = gSave.GetNumberOfCards(); /* Number of cards currently in the player's deck. */
    int opponentCardIds[5] = {-1, -1, -1, -1, -1}; /* Output parameter. Potentially used in the third case. */
    if (gSave.chapter < CHAPTER_GIVEN_INITIAL_DECK)
    {
        TraceLog(LOG_DEBUG, "DD: Refusing to challenge NPC \"%s\" because the main quest chapter (%d) is before the "
            "chapter at which the player receives his/her first deck (%d)", npc.name.c_str(), gSave.chapter,
            CHAPTER_GIVEN_INITIAL_DECK);
    }
    else if (numCards < 5) /* If the player simply doesn't have enough cards to play a card game. */
    {
        TraceLog(LOG_WARNING, "DD: When challenging NPC \"%s\", the player's deck was found to have less than five "
            "cards (%d)", npc.name.c_str(), numCards);
        /* The "player found a card laying on the ground" mechanic should make this case impossible. */
        this->_FindCard(); /* Trigger that mechanic now in the hopes of correcting this. */
    }
    else if (!this->_TryAssignOpponentHandAtRandom(npc, gSave, opponentCardIds))
    {
        /* If choosing the opponent's hand at random somehow failed (e.g. min and max card levels are messed up). */

        TraceLog(LOG_WARNING, "DD: Failed to assign opponent's hand at random when challenging NPC \"%s\"",
            npc.name.c_str());
    }
    else /* If all three checks passed. */
    {
        /* Assign the NPC's values to the card parameters in preparation for this NPC being the opponent. */
        gCardParams = CardParameters();
        for (int i = 0; i < 5; i++)
            gCardParams.opponentCardIds[i] = opponentCardIds[i];
        gCardParams.opponentName = npc.name;
        gCardParams.opponentDifficulty = npc.difficulty;
        /* Copy the player's deck of cards to the car parameters. */
        for (int i = 0; i < NUM_CARDS; i++)
            gCardParams.deck[i] = gSave.deck[i];
        gCardParams.ruleFlags = gConfig.ruleFlags; /* Enable the rules the user wants. */
        gCardParams.ruleFlags |= npc.ruleFlagsOverrides; /* Some NPCs, like bosses, can forcibly enable rules. */

        /* Show a speech bubble asking the user to confirm. This will be accompanied by some info about the NPC. */
        this->_SetState(OVERWORLD_STATE_SPEECH_BUBBLE_CHALLENGE);
        this->_speechBubble.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_MAP); };
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue(GetString("PLAY A GAME?"));
        this->_speechBubble.AddOption(GetString("YES"), [this](void)
        {
            gOverworldParams.toMapName = this->_map.name; /* Remember the map to return to when the game is done. */
            gOverworldParams.toTile = this->_pc.tile; /* Remember the tile to return the player to. */
            this->_TransitionToScreen(SCREEN_CARDS);  /* Transition to the card game. */
        });
        this->_speechBubble.AddOption(GetString("NO"), [this](void)
        {
            if (this->_speechBubble.onExit) /* Null check. */
                this->_speechBubble.onExit();
        });
        /* The user's selection will be checked when the speech bubble is done. */

        /* Show the so we don't drop the player in a card game he/she can't reasonably win. */
        /* Show the user relevant information that is good to know. This includes the level of the cards used by the */
        /* NPC, the NPC's difficulty, if the NPC has a unique card, and any rules this NPC overrides. */
        vector<pair<string, string>> pairs;
        string difficultyString = "";
        switch (npc.difficulty)
        {
        case CARD_DIFFICULTY_VIZZINI: difficultyString = GetString("EASY");   break;
        case CARD_DIFFICULTY_TESLA:   difficultyString = GetString("MEDIUM"); break;
        case CARD_DIFFICULTY_EULER:   difficultyString = GetString("HARD");   break;
        }

        /* Get the minimum and maximum card levels that the NPC would use in a card game. This range may come from */
        /* map or the NPC, if the NPC explicitly overrides the map. */
        int minCardLevel = MINIMUM_CARD_LEVEL;
        int maxCardLevel = MINIMUM_CARD_LEVEL;
        this->_GetMinMaxCardLevel(npc, &minCardLevel, &maxCardLevel);
        pairs.push_back(make_pair(GetString("CARD LEVELS"), to_string(minCardLevel) + "-" + to_string(maxCardLevel)));
        /* Include the NPC's difficulty and if it currently has a one-of-a-kind card the player could win. */
        pairs.push_back(make_pair(GetString("DIFFICULTY"), difficultyString));
        /* The NPC may choose to play with, and subsequently lose (to the player), a one-of-a-kind card if but only */
        /* if hte player doesn't already have it. */
        const bool hasUnique = npc.uniqueCardId >= 0 && gSave.deck[npc.uniqueCardId] == 0;
        pairs.push_back(make_pair(GetString("UNIQUE CARD?"), hasUnique ? "YES" : "NO"));

        if (npc.ruleFlagsOverrides != CARD_RULE_BIT_FLAG_NONE) /* If the NPC forcibly enables 1+ rules. */
        {
            vector<pair<string, string>> rulePairs; /* Key-value pairs specifically for card rules. */
            if (npc.ruleFlagsOverrides & CARD_RULE_BIT_FLAG_OPEN) /* If the open rule is enforced. */
                rulePairs.push_back(make_pair("", GetString("OPEN")));
            if (npc.ruleFlagsOverrides & CARD_RULE_BIT_FLAG_SAME)
                rulePairs.push_back(make_pair("", GetString("SAME")));
            if (npc.ruleFlagsOverrides & CARD_RULE_BIT_FLAG_SAME_WALL)
                rulePairs.push_back(make_pair("", GetString("SAME WALL")));
            if (npc.ruleFlagsOverrides & CARD_RULE_BIT_FLAG_SUDDEN_DEATH)
                rulePairs.push_back(make_pair("", GetString("SUDDEN DEATH")));
            if (npc.ruleFlagsOverrides & CARD_RULE_BIT_FLAG_RANDOM)
                rulePairs.push_back(make_pair("", GetString("RANDOM")));
            if (npc.ruleFlagsOverrides & CARD_RULE_BIT_FLAG_PLUS)
                rulePairs.push_back(make_pair("", GetString("PLUS")));
            if (npc.ruleFlagsOverrides & CARD_RULE_BIT_FLAG_COMBO)
                rulePairs.push_back(make_pair("", GetString("COMBO")));
            if (npc.ruleFlagsOverrides & CARD_RULE_BIT_FLAG_ELEMENTAL)
                rulePairs.push_back(make_pair("", GetString("ELEMENTAL")));

            if (rulePairs.size() > 0) /* Bounds check. */
            {
                /* Change the first key-value pair's key from an empty string to "RULES". */
                rulePairs[0].first = GetString("RULES");
            }

            /* Add the card rules key-value pair(s) to the overall list that the view is set with. */
            for (const pair<string, string>& rulePair : rulePairs)
                pairs.push_back(rulePair);
        }
        this->_keyValuePairs.Set(pairs);
        this->_keyValuePairs.Autosize();
        /* Place the key-value pairs in the top-left. */
        this->_keyValuePairs.Move(GetRectLeftEdgeXi(gRenderParams.uiRect), GetRectTopEdgeYi(gRenderParams.uiRect));
    }
}

void OverworldScreen::_HandleInteractable(const Interactable& interactable, const Input& input)
{
    if (interactable.condition.Evaluate() || interactable.condition.isDefault) /* If applicable at this time. */
    {
        switch (interactable.type)
        {
        case INTERACTABLE_TYPE_SIGN:
        {
            vector<string> dialogues; /* Output parameter. */
            if (Map::TryGetSignMessages(interactable.name, &dialogues)) /* If the sign's text could be retrieved. */
            {
                this->_SetState(OVERWORLD_STATE_SPEECH_BUBBLE);
                this->_speechBubble.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_MAP); };
                this->_speechBubble.Clear();
                for (const string& dialogue : dialogues)
                    this->_speechBubble.AddDialogue(dialogue);
            }
            else /* If something went wrong in getting the text to display. */
            {
                TraceLog(LOG_WARNING, "DD: The player interacted with a sign at tile %s of map \"%s\" whose text "
                    "could not be found", Vector2iToString(interactable.tile).c_str(), this->_map.name.c_str());
            }
        }
        break;

        case INTERACTABLE_TYPE_CUTSCENE:
        {
            CutsceneScript script; /* Output parameter. */
            if (TryGetCutsceneScript(interactable.name, &script))
            {
                TraceLog(LOG_DEBUG, "DD: Playing interactable-triggered cutscene \"%s\"", script.name.c_str());
                this->_PlayCutscene(script);
            }
        }
        break;

        case INTERACTABLE_TYPE_NPC_PROXY:
        {
            NonPlayerCharacter npc; /* Output parameter. */
            if (this->_map.TryGetNpcByName(interactable.name, &npc))
            {
                /* Have the NPC and PC look at each other. It's simply polite. They're having a conversation. */
                this->_TurnNpcTowardsPc(npc);

                if ((input.action == INPUT_BUTTON_DOWN && input.button == VIRTUAL_BUTTON_ACTION) ||
                    input.action == INPUT_MOUSE_LEFT_DOWN) /* If the input is one for chatting with an NPC. */
                {
                    this->_HandleNpcInteraction(npc);
                }
                else if ((input.action == INPUT_BUTTON_DOWN && input.button == VIRTUAL_BUTTON_CHALLENGE) ||
                    input.action == INPUT_MOUSE_RIGHT_DOWN) /* If challenging an NPC to a card game.*/
                {
                    this->_HandleNpcChallenge(npc);
                }
            }
        }
        break;

        case INTERACTABLE_TYPE_ELEVATOR:
            this->_SetState(OVERWORLD_STATE_ELEVATOR_MENU);
        break;

        case INTERACTABLE_TYPE_FAST_TRAVEL:
            this->_SetState(OVERWORLD_STATE_FAST_TRAVEL);
        break;

        default:
            TraceLog(LOG_WARNING, "DD: Interacted with an interactable of an unknown type at tile %s of map \"%s\"",
                Vector2iToString(interactable.tile).c_str(), this->_map.name.c_str());
        break;
        }
    }
}

void OverworldScreen::_HandleItem(const Item& item)
{
    if (gSave.chapter < CHAPTER_GIVEN_INITIAL_DECK)
    {
        TraceLog(LOG_WARNING, "DD: Refusing to pick up item \"%s\" on tile %s of map \"%s\" because the main quest "
            "chapter (%d) is before the chapter at which the player receives his/her first deck (%d)",
            item.name.c_str(), Vector2iToString(item.tile).c_str(), this->_map.name.c_str(), gSave.chapter,
            CHAPTER_GIVEN_INITIAL_DECK);
        return;
    }

    this->_PickUpCard(item.id, true); /* Add the card, the item, to the player's deck and show it to the user. */

    if (this->_map.TryRemoveItem(item.tile)) /* If the item was successfully removed from the map. */
    {
        TraceLog(LOG_DEBUG, "DD: Removed item \"%s\" from tile %s of map \"%s\"", item.name.c_str(),
            Vector2iToString(item.tile).c_str(), this->_map.name.c_str());
        gSave.RecordItem(item.name); /* Make a note that this item has been picked up so it doesn't appear again. */
        this->_mapView.Sync(this->_map); /* Visually remove the item too. */
        this->_RepopulateWorldInputPrompt(); /* Prevent the "PICK UP" input prompt from appearing. */
    }
    else /* If the item could not be removed from the map (doesn't exist, wrong tile, etc.). */
    {
        TraceLog(LOG_WARNING, "DD: Failed to remove item \"%s\" from tile %s of map \"%s\"", item.name.c_str(),
            Vector2iToString(item.tile).c_str(), this->_map.name.c_str());
    }
}

void OverworldScreen::_PlayCutscene(const CutsceneScript& script)
{
    this->_SetState(OVERWORLD_STATE_CUTSCENE);

    /* Forcibly stop the player from moving. */
    this->_activeMove  = MOVEDATA_INIT;
    this->_pendingMove = MOVEDATA_INIT;
    this->_pc.state    = CHARACTER_STATE_IDLE;

    /* Initialize the cutscene by passing it a pointer to this screen so it can be in control. */
    this->_cutscene.Init(script, this);
    /* The cutscene will essentially be in control from here on by stealing input and drawing what it wants. When */
    /* done, the above callback will transition back to the map state. */
}

void OverworldScreen::_ShowThought(const Vector2i& tile, float durationInSeconds, function<void(void)> onDone)
{
    this->_SetState(OVERWORLD_STATE_CUTSCENE_THOUGHT);
    /* Get the tile, as an (X, Y) position, above the character having the thought. */
    const Vector2i tileAboveCharacter = this->_map.GetAdjacentTile(tile, DIRECTION_NORTH);
    /* Get the camera-adjusted rectangle of the tile. This is needed because the bubble is drawn alongside the UI, on */
    /* top of everything else. The camera is not applied to those draws so it must be applied manually. */
    const Rectanglei rect = GetWorldToScreen2DReci(this->_map.GetTileRecti(tileAboveCharacter), this->_camera);
    /* Vertically offset the bubble by moving it north a bit. This is done because characters are vertically offset. */
    this->_thoughtBubble.Move(rect.x, rect.y - (rect.height / 3));
    /* Reset the time counter and remember the duration of the thought bubble. */
    this->_thoughtTimeInSeconds     = 0.0f;
    this->_thoughtDurationInSeconds = durationInSeconds;

    /* Prepare a function to call when the thought bubble has been shown the full duration. */
    this->_onThoughtDone = [this, onDone](void)
    {
        this->_SetState(OVERWORLD_STATE_CUTSCENE); /* Return to the parent cutscene state. */

        if (onDone) /* If the caller passed a function to call once the thought is done. */
            onDone(); /* Call it. */
    };
}

void OverworldScreen::_OnCutsceneDone(void)
{
    const string& name = this->_cutscene.GetName(); /* Alias. */
    TraceLog(LOG_DEBUG, "DD: Finished playing cutscene \"%s\"", name.c_str());

    if (this->_cutscene.GetIsOneOff()) /* If the now-finished cutscene was a one-per-playthrough kind of thing. */
    {
        /* These one-off cutscenes aren't necessarily important but they do tend to relate to some sort of quest */
        /* progress, main quest or side quest. So this is probably a good time to autosave. */
        this->_Autosave();
    }

    /* There is a single cutscene that affects what the world input prompt shows: the overworld tutorial gives the */
    /* player a deck of cards and a deck of cards determines if the "CHALLENGE" prompt is shown. So, update it. */
    if (gSave.chapter == CHAPTER_GIVEN_INITIAL_DECK)
        this->_RepopulateWorldInputPrompt(); /* Add "CHALLNGE" to input prompts. */

    /* There are two cutscenes that affect the items included in the overworld menu: one in which the player is given */
    /* an initial deck of cards and one that makes the entire 1F available, and fast travel as a result. */
    /* If either of those cutscenes. */
    if (gSave.chapter == CHAPTER_GIVEN_INITIAL_DECK || gSave.chapter == CHAPTER_FAST_TRAVEL_AVAILABLE)
        this->_RepopulateOverworldMenu(); /* Add the "CARDS" and/or "FLY" items to the overworld menu. */

    this->_SetState(OVERWORLD_STATE_MAP); /* Return to walking around the map. */
}

void OverworldScreen::_OnTutorialClicked(void)
{
    TraceLog(LOG_DEBUG, "DD: Transitioning to the cards screen in order to play the tutorial cutscene...");
    gCardParams = GetTutorialCutsceneCardParameters();
    this->_TransitionToScreen(SCREEN_CARDS);
}

void OverworldScreen::_OnHintClicked(void)
{
    this->_SetState(OVERWORLD_STATE_SPEECH_BUBBLE);
    this->_speechBubble.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_MAP); };
    this->_speechBubble.Clear();
    this->_speechBubble.AddDialogue(GetString(GetQuestHint(gSave.chapter)));
}

void OverworldScreen::_OnCardDeckSelect(int id)
{
    if (!IsValidCardId(id)) /* Bounds check. */
        TraceLog(LOG_WARNING, "DD: An invalid card ID (%d) was selected to be tossed", id);
    else if (gSave.deck[id] > 0) /* If the player has at least one copy of the card selected. */
    {
        this->_SetState(OVERWORLD_STATE_CARD_TOSS);
        this->_cardTossId = id;

        this->_cardTossCounter.SetRange(0, gSave.deck[id]);
        this->_cardTossCounter.Autosize();
        this->_cardTossCounter.Move(GetRectCenterXi(this->_deck.rect) - (this->_cardTossCounter.rect.width  / 2),
            GetRectCenterYi(this->_deck.rect) - (this->_cardTossCounter.rect.height / 2));

        this->_speechBubble.onExit = nullptr; /* Not needed right now. The bubble isn't a control here. */
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue(GetString("HOW MANY DO YOU WANT TO TOSS?"));
    }
}

void OverworldScreen::_OnCardTossCounterSelect(int count)
{
    if (count > 0) /* If the user entered some 1+ number of copies to toss. */
    {
        /* Toss N copies of the card and decide on what to do next. This will likely return to the deck state but */
        /* may, if the player now has insufficient cards, lead the player to coincidentally find one or more cards on */
        /* the ground. */
        this->_TossCard(this->_cardTossId, count);
    }
}

void OverworldScreen::_OnSettingChanged(int id, int value)
{
    bool isChange = false;

    switch (id)
    {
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
    case SETTING_RUN_ON_CANCEL:
    {
        const bool runOnCancel = (bool)value;
        if (gConfig.runOnCancel != runOnCancel)
        {
            gConfig.runOnCancel = value;
            /* Update the screen input prompt. It shows "HOLD TO RUN" or "HOLD TO WALK" depending on this setting. */
            this->_RepopulateMapInputPrompt();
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
            {
                LoadAudio(); /* Open the audio device and load UI sounds into memory. */
                this->_StartOrStopMapMusic(); /* Play the map's music (if it has music). */
            }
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
    default:
        TraceLog(LOG_WARNING, "DD: Unrecognized setting ID (%d) passed to OverworldScreen::_OnSettingChanged()", id);
        return;
    }

    if (isChange) /* If some configuration value actually changed. */
        Config::Write(gConfig); /* Write the now-updated configuration to disk. Ignore failures. */
}

void OverworldScreen::_OnMapSelect(const string& toMapName)
{
    const string toPortalName = PORTAL_SPAWN_NAME;
    (void)this->_TryLoadMap(toMapName, &(toPortalName));
    this->_SetState(OVERWORLD_STATE_MAP); /* Return to walking around the map. */
}

void OverworldScreen::_OnSaveSelected(int slot)
{
    gSave.slot = slot; /* Assign the slot, the save's sort-of ID, to the save object. */
    gSave.map  = this->_map.name; /* Remember the name of the map to load into when resuming this save. */
    gSave.tile = this->_pc.tile; /* Remember the exact tile to place the player on too. */

    const Save save = gSave; /* Local copy of the global save to be passed to the background thread. */
    QueueForBackgroundThread([this, save](void)
    {
        /* Try to write the save to disk. */
        if (Save::TryWrite(save, save.slot)) /* If writing the save to disk succeeded. */
        {
            /* Show a "DATA SAVED" message for a short time so the user isn't left wondering. */
            this->_isSavedBillboardDrawn = true;
            this->_savedBillboardDrawTimeInSeconds = 0.0f;
        }
        else /* If writing to disk failed. */
        {
            /* This is pretty bad. Log it and tell the user. */
            TraceLog(LOG_ERROR, "DD: Failed to write save (slot %d) to disk", save.slot);
            Alert(GetString("FAILED TO WRITE SAVE TO DISK."));
        }
    });

    this->_SetState(OVERWORLD_STATE_OVERWORLD_MENU); /* Return to the overworld menu. */
}

bool OverworldScreen::_MoveRespond(const Input& input)
{
    if (input.isRepetition)
        return false;

    const MoveData prevPendingMove = this->_pendingMove;

    /* Determine the net D-pad input. This is "net" in that, for example, holding both left and right buttons would */
    /* cancel one another resulting in no horizontal movement. */
    Vector2i dpadVector = VECTOR2I_INIT;
    if (IsButtonPressed(VIRTUAL_BUTTON_UP))
        dpadVector.y -= 1;
    if (IsButtonPressed(VIRTUAL_BUTTON_RIGHT))
        dpadVector.x += 1;
    if (IsButtonPressed(VIRTUAL_BUTTON_DOWN))
        dpadVector.y += 1;
    if (IsButtonPressed(VIRTUAL_BUTTON_LEFT))
        dpadVector.x -= 1;
    if (dpadVector.x != 0 || dpadVector.y != 0) /* If there is a net direction resulting from D-pad input. */
        this->_pendingMove.direction = GetDirectionFromVector2i(dpadVector);

    if (input.action == INPUT_MOUSE_HOVER || input.action == INPUT_MOUSE_LEFT_DOWN)
    {
        /* Calculate the mouse's position relative to the screen's center. */
        const Vector2i screenCenterPoint = GetRectCenterPointi(gRenderParams.uiRect);
        const Vector2i vectorFromCenter =
        {
            /* x: */ input.position.x - screenCenterPoint.x,
            /* y: */ input.position.y - screenCenterPoint.y
        };

        /* If the left mouse button is pressed down. (Either just pressed now or previously.) */
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            /* Calculate the direction nearest this vector. Basically, if the user clicked to the right of the */
            /* player, the direction is set to east. If above the player, north. Etc. */
            this->_pendingMove.direction = GetDirectionFromVector2i(vectorFromCenter);
        }
    }

    /* If the current state of the D-pad buttons and the left mouse button result in no movement. */
    if (dpadVector.x == 0 && dpadVector.y == 0 && !IsMouseButtonDown(MOUSE_LEFT_BUTTON))
        this->_pendingMove.direction = DIRECTION_NONE;

    /* Determine if the player will walk or run. */
    /* The "run on cancel" setting means the player should run, as opposed to walk, while the user is actively */
    /* pressing the cancel key/button. So if it's on (`true`) and cancel is pressed, the player runs. If it's off */
    /* (`false`) and cancel is pressed, the player walks. */
    this->_pendingMove.isRun = gConfig.runOnCancel == IsButtonPressed(VIRTUAL_BUTTON_CANCEL);

    return this->_pendingMove.isRun != prevPendingMove.isRun ||
           this->_pendingMove.direction != prevPendingMove.direction;
}

int OverworldScreen::_MoveStep(void)
{
    this->_movePauseTimeInSeconds += GAME_LOOP_TIME_STEP_IN_SECONDS;
    if (this->_movePauseTimeInSeconds < PORTAL_MOVE_PAUSE_IN_SECONDS)
        return false;

    const int prevDirection = this->_pc.direction;
    const bool wasMoving    = this->_pc.IsMoving();
    const bool wantsToMove  = this->_pendingMove.direction != DIRECTION_NONE;
    int moveFlags           = OVERWORLD_MOVE_UPDATE_NONE;

    if (!wasMoving && wantsToMove) /* If the player is not moving at the time of this step but wants to. */
    {
        /* Set the direction the player wants to move, even if the player can't move this direction. */
        this->_pc.direction = this->_pendingMove.direction;
        /* Tell the caller to update the player's view and the world input prompt. */
        moveFlags |= (OVERWORLD_MOVE_UPDATE_CHARACTER | OVERWORLD_MOVE_UPDATE_PROMPT);

        /* Determine the destination tile based on the player's current tile and direction it would move. */
        const Vector2i destTile = this->_map.GetAdjacentTile(this->_pc.tile, this->_pc.direction);

         /* If the player can move to the destination tile and the intention to move to it did NOT trigger a portal. */
        if (this->_map.CanMoveTo(&(this->_pc), destTile) && !this->_OnTileIntent(destTile))
        {
            /* Begin walking or running to the tile. */
            this->_pc.state = this->_pendingMove.isRun ? CHARACTER_STATE_RUN : CHARACTER_STATE_WALK;
            /* Reserve the destination tile for the player. The player now technically occupies two tiles. */
            this->_map.SetOccupiedBy(destTile, &(this->_pc));
            /* Remember the parameters as they are so they can be used during the next step regardless of input. */
            this->_activeMove = this->_pendingMove;
        }
    }

    /* If the player is currently walking or running. Doesn't matter if it started right now or not. */
    if (this->_pc.IsMoving())
    {
        /* Calculate where the player is going and how fast it will be moving towards that destination */
        const Vector2 velocity  = GetVelocityVectorFromDirection(this->_activeMove.direction, this->_activeMove.isRun);
        const Vector2 prevPoint = GetRectCenterPoint(this->_pc.rect);
        const Vector2i destTile = this->_map.GetAdjacentTile(this->_pc.tile, this->_activeMove.direction);
        const Vector2 destPoint = GetRectCenterPoint(this->_map.GetTileRect(destTile));

        /* Take the step and get the player's new center point for comparison against the destination. */
        this->_pc.rect.x += velocity.x * GAME_LOOP_TIME_STEP_IN_SECONDS;
        this->_pc.rect.y += velocity.y * GAME_LOOP_TIME_STEP_IN_SECONDS;
        moveFlags |= OVERWORLD_MOVE_UPDATE_CAMERA; /* Tell the caller to move the camera's target. */
        const Vector2 currPoint = GetRectCenterPoint(this->_pc.rect);

        /* If this step caused the player to move to the other side of the destination point. */
        if (Sign(currPoint.x - destPoint.x) != Sign(prevPoint.x - destPoint.x) ||
            Sign(currPoint.y - destPoint.y) != Sign(prevPoint.y - destPoint.y))
        {
            this->_map.SetOccupiedBy(this->_pc.tile, nullptr); /* Unreserve/empty the player's previous tile. */
            this->_pc.tile = destTile; /* The player is now on the destination tile. Update the model to reflect it. */

            /* Check for traps or portals on this tile that may trigger a cutscene or teleportation, respectively. */
            if (!this->_OnTileArrival(destTile)) /* If stepping on this tile did NOT trigger anything. */
            {
                /* Figure out where, if anywhere, the player will be going from here. */
                const bool wantsToMove      = this->_pendingMove.direction != DIRECTION_NONE;
                const Vector2i nextDestTile = this->_map.GetAdjacentTile(destTile, this->_pendingMove.direction);
                const bool canMove          = this->_map.CanMoveTo(&(this->_pc), nextDestTile);
                const bool willTurn         = wantsToMove && this->_pc.direction != this->_pendingMove.direction;

                if (!wantsToMove || !canMove || willTurn) /* If coming to a stop or moving in another direction. */
                {
                    /* Movement is done in floating-point steps so, chances are, the player overshot the tile */
                    /* slightly. Correct that by snapping the player to the tile perfectly. */
                    (void)this->_map.TryPlaceCharacterOnTile(&(this->_pc), this->_pc.tile);
                }

                if (wantsToMove) /* If input indicates the user wants the player to move or face some direction. */
                {
                    /* Set the direction the player wants to move, even if the player can't move this direction. */
                    this->_pc.direction = this->_pendingMove.direction;
                    /* Tell the caller to update the player's view and the world input prompt. */
                    moveFlags |= (OVERWORLD_MOVE_UPDATE_CHARACTER | OVERWORLD_MOVE_UPDATE_PROMPT);
                }

                if (wantsToMove && canMove) /* If the player wants to and can move to some tile. */
                {
                    /* If intending to move to the tile did NOT trigger a portal. */
                    if (!this->_OnTileIntent(nextDestTile))
                    {
                        /* Update the player's state to match the desired movement speed. */
                        this->_pc.state = this->_pendingMove.isRun ? CHARACTER_STATE_RUN : CHARACTER_STATE_WALK;
                        this->_map.SetOccupiedBy(nextDestTile, &(this->_pc)); /* Reserve the tile for the player. */
                        this->_activeMove = this->_pendingMove; /* The pending move is now the active one. */
                    }
                }
                else /* If the player does not want to move or the tile to move to is off-limits. */
                {
                    this->_pc.state             = CHARACTER_STATE_IDLE;
                    this->_activeMove.direction = DIRECTION_NONE;
                }
            }
        }
    }

    if (this->_isDebugEnabled) /* If debug graphics, meant to help developers, are enabled. */
    {
        /* Calculate where the player is moving and will move, assuming there are no changes to input. */
        const Vector2i activeDestTile  = this->_map.GetAdjacentTile(this->_pc.tile, this->_activeMove.direction);
        const Vector2i pendingDestTile = this->_map.GetAdjacentTile(activeDestTile, this->_pendingMove.direction);
        /* Calculate the rectangle of the above tiles and remember them. These will be drawn. */
        this->_activeMoveRect  = this->_map.GetTileRect(activeDestTile);;
        this->_pendingMoveRect = this->_map.GetTileRect(pendingDestTile);
    }

    if (this->_pc.IsMoving() || wasMoving || this->_pc.direction != prevDirection)
        moveFlags |= OVERWORLD_MOVE_UPDATE_CHARACTER; /* Tell the caller to update the player's view. */

    return moveFlags;
}

void OverworldScreen::_GetMinMaxCardLevel(const NonPlayerCharacter& npc, int* outMinCardLevelPtr,
    int* outMaxCardLevelPtr) const
{
    if (!outMinCardLevelPtr || !outMaxCardLevelPtr)
    {
        TraceLog(LOG_WARNING, "DD: OverworldScreen::_GetMinMaxCardLevel() was passed at least one null output "
            "parameter");
        return;
    }

    /* Initially assign the minimum card level to both outputs. They'll be reassigned if nothing goes wrong. */
    *outMinCardLevelPtr = MINIMUM_CARD_LEVEL;
    *outMaxCardLevelPtr = MINIMUM_CARD_LEVEL;

    /* If the map defines valid minimum and maximum card levels. */
    if (this->_map.minCardLevel >= MINIMUM_CARD_LEVEL && this->_map.minCardLevel < UNIQUE_CARD_LEVEL &&
        this->_map.maxCardLevel >= MINIMUM_CARD_LEVEL && this->_map.maxCardLevel < UNIQUE_CARD_LEVEL &&
        this->_map.minCardLevel <= this->_map.maxCardLevel)
    {
        *outMinCardLevelPtr = this->_map.minCardLevel;
        *outMaxCardLevelPtr = this->_map.maxCardLevel;
    }

    /* If the NPC overrides the map's values and this NPC's minimum and maximum values are acceptable. */
    if (npc.minCardLevelOverride >= MINIMUM_CARD_LEVEL && npc.minCardLevelOverride < UNIQUE_CARD_LEVEL &&
        npc.maxCardLevelOverride >= MINIMUM_CARD_LEVEL && npc.maxCardLevelOverride < UNIQUE_CARD_LEVEL &&
        npc.minCardLevelOverride <= npc.maxCardLevelOverride)
    {
        *outMinCardLevelPtr = npc.minCardLevelOverride;
        *outMaxCardLevelPtr = npc.maxCardLevelOverride;
    }
}

bool OverworldScreen::_TryAssignOpponentHandAtRandom(const NonPlayerCharacter& npc, const Save& save,
    int* opponentCardIdsPtr)
{
    if (!opponentCardIdsPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: OverworldScreen::_TryAssignOpponentHandAtRandom() called with a null output "
            "parameter");
        return false;
    }

    /* Get the minimum and maximum card levels that determine the range of card IDs to randomly select cards from. */
    int minCardLevel = MINIMUM_CARD_LEVEL;
    int maxCardLevel = MINIMUM_CARD_LEVEL;
    this->_GetMinMaxCardLevel(npc, &minCardLevel, &maxCardLevel);

    bool includeUnique = false; /* Will be reassigned to `true` if this particular hand should include a unique card. */
    /* If the NPC has a unique card and the player does not already own it. */
    if (npc.uniqueCardId >= 0 && npc.uniqueCardId < NUM_CARDS && save.deck[npc.uniqueCardId] <= 0)
        includeUnique = GetRandomValue(0, 1) == 1; /* 50% chance of including the unique card. */

    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
    {
        if (i == 0 && includeUnique) /* If this is the first card in the hand and the hand should include it. */
            opponentCardIdsPtr[i] = npc.uniqueCardId; /* Assign the unique card ID's to the first index. */
        else /* If this card should be selected randomly. */
        {
            /* Get a random integer to use as the card ID from the minimum and maximum values determined earlier. */
            opponentCardIdsPtr[i] = GetRandomValue((minCardLevel - 1)  * NUM_CARDS_PER_LEVEL,
                (maxCardLevel * NUM_CARDS_PER_LEVEL) - 1);
        }
    }

    return true;
}

void OverworldScreen::_Autosave(void) const
{
    gSave.map  = this->_map.name;
    gSave.tile = this->_pc.tile;
    Save::Autosave();
}

void OverworldScreen::_TossCard(int id, int count)
{
    if (IsValidCardId(id)) /* If the card exists. Also a bounds check for the save's 'deck' array. */
    {
        /* Verify the count to toss is no more than the count the player has, or restrict it if not. */
        int countToToss = count;
        if (countToToss > gSave.deck[id])
        {
            TraceLog(LOG_WARNING, "DD: Tried to toss %d %s of card with ID %d but %d are held", count,
                countToToss == 1 ? "copy" : "copies", id, gSave.deck[id]);
            countToToss = gSave.deck[id];
        }

        if (countToToss > 0)
        {
            /* Toss N copies of the card of this ID by simply decrementing the value of this array index. This array */
            /* is constructed such that each index is a card ID. */
            gSave.deck[id] -= countToToss;
            TraceLog(LOG_DEBUG, "DD: Tossed %d %s of card ID %d resulting in %d remaining", countToToss,
                countToToss == 1 ? "copy" : "copies", id, gSave.deck[id]);
            this->_deck.SetDeck(gSave.deck); /* Update the deck's values with the new ones. */

            this->_Autosave(); /* This seems like something worthy of an autosave. */
        }
        else
            TraceLog(LOG_WARNING, "DD: Declining to toss a non-positive count (%d) of card ID %d", countToToss, id);
    }
    else /* If the card, as determined by the ID, does not exist. */
    {
        /* This shouldn't be possible. Log it. */
        TraceLog(LOG_WARNING, "DD: Tried to toss a card with an invalid ID (%d)", id);
    }

    if (gSave.chapter >= CHAPTER_GIVEN_INITIAL_DECK && gSave.GetNumberOfCards() < NUM_CARDS_PER_HAND)
    {
        /* If tossing the card(s) lead to the player having too few cards. */

        this->_FindCard(); /* Find a card. This will recursively continue if more than one card is needed. */
    }
    else /* If the player still has at least the minimum number of total cards. */
        this->_SetState(OVERWORLD_STATE_DECK); /* Return to the card deck. */
}

void OverworldScreen::_FindCard(void)
{
    /* Choose a random ID from among the level one cards. This is the card the player "found." */
    const int id = GetRandomValue(0, NUM_CARDS_PER_LEVEL - 1); /* Both are inclusive. */
    this->_PickUpCard(id, false); /* Add the card with the chosen ID to the player's deck and show it to the user. */
}

void OverworldScreen::_PickUpCard(int id, bool isItem)
{
    if (!IsValidCardId(id)) /* If the ID doesn't identify a known card. */
    {
        TraceLog(LOG_WARNING, "DD: Attempted to pick up an invalid card (ID %d)", id);
        return;
    }
    else if (IsUniqueCardId(id)) /* If the ID corresponds to a one-of-a-kind card. */
    {
        /* Someone will inevitably think they're clever and modify a map so an item is a unique card. Deny it. */
        TraceLog(LOG_WARNING, "DD: Attempted to pick up a one-of-a-kind card (ID %d)", id);
        return;
    }

    /* Show a speech bubble telling the user about picking up a card. */
    this->_SetState(OVERWORLD_STATE_PICK_UP_CARD);

    /* Configure the speech bubble to say something about finding a card and move it toward the bottom of the screen. */
    this->_speechBubble.onExit = [this](void) { this->_SetState(OVERWORLD_STATE_MAP); };
    this->_speechBubble.Orient(false);
    this->_speechBubble.Clear();
    if (isItem)
        this->_speechBubble.AddDialogue(GetString("(PICKED UP A CARD.)"));
    else
        this->_speechBubble.AddDialogue(GetString("(YOU FOUND A CARD ON THE GROUND.)"));

    /* Create a view of a card with the ID of the card being added and make it big. */
    this->_cardView.SetId(id);
    this->_cardView.Move(GetRectLeftEdgeXi(gRenderParams.uiRect), GetRectTopEdgeYi(gRenderParams.uiRect));
    this->_cardView.Resize(gRenderParams.uiRect.width,
        gRenderParams.uiRect.height - this->_speechBubble.rect.height - PADDING_IN_PIXELS);

    TraceLog(LOG_DEBUG, "DD: Picked up a copy of card ID %d", id);
    gSave.deck[id] += 1; /* Add a single copy of the card with this ID to the player's deck. */
    this->_Autosave();
}

void OverworldScreen::_LookAtPc(void)
{
    this->_camera.target = GetRectCenterPoint(this->_pc.rect);
}

void OverworldScreen::_TurnNpcTowardsPc(const NonPlayerCharacter& npc)
{
    /* Determine the direction the NPC must face to look at the player. */
    const int directionToPc = GetDirectionFromVector2is(npc.tile, this->_pc.tile);
    if (!IsDirection(directionToPc)) /* If we failed to get the direction for some unknown reason. */
        return; /* Do nothing. */

    if (this->_map.TrySetNpcDirection(npc.name, directionToPc)) /* Have the NPC look at the player. */
        this->_mapView.Sync(this->_map); /* Update the map view, and its NPCs, with the map model. */

    /* Conversely, determine the direction the player must face too look at the NPC and turn the player. */
    this->_TurnPcTowardsTile(npc.tile);
}

void OverworldScreen::_TurnPcTowardsTile(const Vector2i& tile)
{
    /* Determine ethe direction the PC must face to look at the tile. */
    const int directionToTile = GetDirectionFromVector2is(this->_pc.tile, tile);
    if (!IsDirection(directionToTile)) /* If we failed to get the direction for some unknown reason. */
        return; /* Do nothing. */

    this->_pc.direction = directionToTile;
    this->_pcView.Sync(this->_pc);
}

void OverworldScreen::_RepopulateOverworldMenu(void)
{
    this->_overworldMenu.Clear();
    /* Populate the primary menu accessible with the menu button and place it in the top-right of the screen. */
    this->_overworldMenu.AddButton(GetString("STATUS"), [this](void) { this->_SetState(OVERWORLD_STATE_STATUS); });
    if (gSave.chapter >= CHAPTER_GIVEN_INITIAL_DECK) /* If the player has, or is allowed to have, cards. */
        this->_overworldMenu.AddButton(GetString("CARDS"), [this](void) { this->_SetState(OVERWORLD_STATE_DECK); });
    this->_overworldMenu.AddButton(GetString("SETTINGS"), [this](void) { this->_SetState(OVERWORLD_STATE_SETTINGS); });
    this->_overworldMenu.AddButton(GetString("TUTORIAL"), [this](void) { this->_OnTutorialClicked(); });
    this->_overworldMenu.AddButton(GetString("HINT"), [this](void) { this->_OnHintClicked(); });
    if (gSave.chapter >= CHAPTER_FAST_TRAVEL_AVAILABLE) /* If the player is allowed to use fast travel (to fly). */
    {
        this->_overworldMenu.AddButton(GetString("FLY"),
            [this](void) { this->_SetState(OVERWORLD_STATE_FAST_TRAVEL); });
    }
    this->_overworldMenu.AddButton(GetString("SAVE"), [this](void) { this->_SetState(OVERWORLD_STATE_SAVES); });
    if (gOverworldParams.isDev) /* If developer features are enabled. */
        this->_overworldMenu.AddButton(GetString("DEV"), [this](void) { this->_SetState(OVERWORLD_STATE_DEV_MENU); });
    this->_overworldMenu.AddButton(GetString("EXIT"), [this](void)
    {
        gOverworldParams.isDev ? this->_TransitionToScreen(SCREEN_DEV) : this->_TransitionToScreen(SCREEN_MAIN_MENU);
    });
    this->_overworldMenu.Autosize();
    this->_overworldMenu.Move(GetRectRightEdgeXi(gRenderParams.uiRect) - this->_overworldMenu.rect.width,
        GetRectTopEdgeYi(gRenderParams.uiRect));
}

void OverworldScreen::_RepopulateElevatorMenu(void)
{
    this->_elevatorMenu.Clear();
    if (gSave.chapter >= CHAPTER_ELEVATOR_B1F_AVAILABLE)
    {
        this->_elevatorMenu.AddButton(GetString("B1F"),
            [this](void) { this->_OnElevatorFloorSelected(MAP_BASEMENT_NAME); });
    }
    if (gSave.chapter >= CHAPTER_ELEVATOR_1F_AVAILABLE)
    {
        this->_elevatorMenu.AddButton(GetString("1F"),
            [this](void) { this->_OnElevatorFloorSelected(MAP_1F_HALL_NAME); });
    }
    this->_elevatorMenu.AddButton(GetString("2F"),
        [this](void) { this->_OnElevatorFloorSelected(MAP_2F_HALL_NAME); });
    this->_elevatorMenu.AddButton(GetString("3F"),
        [this](void) { this->_OnElevatorFloorSelected(MAP_3F_OFFICE_NAME); });
    this->_elevatorMenu.Autosize();
    /* Place the elevator menu in the top-right. */
    this->_elevatorMenu.Move(GetRectRightEdgeXi(gRenderParams.uiRect) - this->_elevatorMenu.rect.width,
        GetRectTopEdgeYi(gRenderParams.uiRect));
}

void OverworldScreen::_StartOrStopMapMusic(void)
{
    if (this->_map.musicFileName.empty()) /* If the map lacks a "music" property. */
    {
        /* Lacking a "music" property means the map should be silent. Stop the music. */
        TraceLog(LOG_DEBUG, "DD: [%s] Stopping map-derived music", this->_map.name.c_str());
        StopMusic();
    }
    else /* If the map identifies a song to play (by base file name). */
    {
        TraceLog(LOG_DEBUG, "DD: [%s] Playing map-derived music \"%s\"", this->_map.name.c_str(),
            this->_map.musicFileName.c_str());
        PlayMusic(this->_map.musicFileName);
    }
}

void OverworldScreen::_RepopulateWorldInputPrompt(void)
{
    this->_worldInputPrompt.Clear();
    /* Determine what the contents of the world input prompt should be based on what the player, in the world, is */
    /* currently looking at on the tile immediately in front of it. */
    const Vector2i tile = this->_pc.GetLookedAtTile();
    NonPlayerCharacter npc; /* Output parameter. Potentially used by the first case. */
    Interactable interactable; /* Output parameter. Potentially used by the first or second case. */
    if (this->_map.TryGetNpcAt(tile, &npc) ||
        (this->_map.TryGetInteractableAt(tile, &interactable) && interactable.type == INTERACTABLE_TYPE_NPC_PROXY))
    {
        /* If there's an NPC, or a proxy for one, on the adjacent tile. */

        this->_isWorldInputPromptDrawn = true;
        /* The player can talk to NPCs or challenge them to a card game (if far enough into the story to have cards). */
        this->_worldInputPrompt.Add(INPUT_PROMPT_FLAG_ACTION, GetString("TALK"));
        if (gSave.chapter >= CHAPTER_GIVEN_INITIAL_DECK)
            this->_worldInputPrompt.Add(INPUT_PROMPT_FLAG_CHALLENGE, GetString("CHALLENGE"));
    }
    else if (this->_map.TryGetInteractableAt(tile, &interactable)) /* If there's an interactable at the tile. */
    {
        /* Most interactables are things that someone would "read" but the elevator is more of a "use" thing. */
        if (interactable.type == INTERACTABLE_TYPE_ELEVATOR)
            this->_worldInputPrompt.Add(INPUT_PROMPT_FLAG_ACTION, GetString("USE"));
        else
            this->_worldInputPrompt.Add(INPUT_PROMPT_FLAG_ACTION, GetString("READ"));
        this->_isWorldInputPromptDrawn = true;
    }
    else if (gSave.chapter >= CHAPTER_GIVEN_INITIAL_DECK && this->_map.HasItem(tile))
    {
        /* If the player is allowed to have cards and there's an item (card) sitting on the adjacent tile. */

        this->_worldInputPrompt.Add(INPUT_PROMPT_FLAG_ACTION, GetString("PICK UP"));
        this->_isWorldInputPromptDrawn = true;
    }
    else /* If there is nothing at/on the adjacent tile the player is looking at. */
        this->_isWorldInputPromptDrawn = false; /* Disable this input prompt for now. */

    if (this->_isWorldInputPromptDrawn)
    {
        /* Resize the world input prompt to fit its content and move it to the bottom-right corner, opposite the */
        /* screen input prompt. */
        this->_worldInputPrompt.Autosize();
        this->_worldInputPrompt.Move(
            GetRectRightEdgeXi(gRenderParams.screenRect) - this->_worldInputPrompt.rect.width - PADDING_IN_PIXELS,
            GetRectBottomEdgeYi(gRenderParams.screenRect) - this->_worldInputPrompt.rect.height - PADDING_IN_PIXELS);
    }
}

void OverworldScreen::_RepopulateMapInputPrompt(void)
{
    this->_mapInputPrompt.Clear();
    const int flags = INPUT_PROMPT_FLAG_UP | INPUT_PROMPT_FLAG_RIGHT | INPUT_PROMPT_FLAG_DOWN | INPUT_PROMPT_FLAG_LEFT;
    this->_mapInputPrompt.Add(flags, GetString("MOVE"));
    this->_mapInputPrompt.Add(INPUT_PROMPT_FLAG_MENU, GetString("MENU"));
    this->_mapInputPrompt.Add(INPUT_PROMPT_FLAG_CANCEL,
        gConfig.runOnCancel ? GetString("HOLD TO RUN") : GetString("HOLD TO WALK"));

    /* Resize the screen input prompt to fit its content and move it to the top-left corner, opposite the world input */
    /* prompt. */
    this->_mapInputPrompt.Autosize();
    this->_mapInputPrompt.Move(GetRectLeftEdgeXi(gRenderParams.screenRect) + PADDING_IN_PIXELS,
        GetRectTopEdgeYi(gRenderParams.screenRect) + PADDING_IN_PIXELS);
}
