/**
 * @file overworld_screen.hpp
 * @brief Declaration of the overworld screen.
 */

#ifndef _OVERWORLD_SCREEN_HPP_
#define _OVERWORLD_SCREEN_HPP_

#include <functional> /* std::function */
#include <string> /* std::string */

using std::function;
using std::string;

#include "raylib.h"

#include "card.hpp"
#include "character.hpp"
#include "common.hpp"
#include "cutscene.hpp"
#include "fast_travel.hpp"
#include "globals.hpp"
#include "input.hpp"
#include "map.hpp"
#include "screen.hpp"
#include "ui.hpp"

/**
 * @brief Screen in which th player character walks around various maps.
 *
 * @details The "walking around a map and talking to people" screen. This is where a user will probably spend the
 * majority of his or her time, talking to or challenging NPCs to card games, reading signs, etc.
 */
class OverworldScreen : public Screen, public ICutsceneControllableOverworld
{
public:
    /** @brief Default constructor. */
    OverworldScreen(void);

    /***** Functions derived from the parent Screen class. *****/

    /** @copydoc Screen::Step() */
    void Step(void) override;

    /** @copydoc Screen::Respond(Input) */
    void Respond(const Input& input) override;

    /** @copydoc Screen::DrawLoRes() */
    void DrawLoRes(void) override;

    /** @copydoc Screen::DrawHiRes() */
    void DrawHiRes(void) override;

    /** @copydoc Screen::Load() */
    void Load(void) override;

    /** @copydoc Screen::Unload() */
    void Unload(void) override;

    /** @copydoc Screen::Enter(int) */
    void Enter(int fromScreenId) override;

    /** @copydoc Screen::Exit(int) */
    void Exit(int toScreenId) override;

    /***** Cutscene interface. *****/

    void SpawnNpc(const string& name, const Vector2i& tile) override;
    void DespawnNpc(const string& name) override;
    void TurnPc(int direction) override;
    void TurnNpc(const string& name, int direction) override;
    void FaceEachOther(const string& name) override;
    void ShowPcThought(float durationInSeconds, function<void(void)> onDone) override;
    void ShowNpcThought(const string& name, float durationInSeconds, function<void(void)> onDone) override;
    void WalkPc(const Vector2i& tile, function<void(void)> onDone) override;
    void WalkNpc(const string& name, const Vector2i& tile, function<void(void)> onDone) override;
    void WalkNpcToPc(const string& name, function<void(void)> onDone) override;

private:
    /** @brief Parameters of the player character's movement, a walk or run in a particular direction. */
    typedef struct
    {
        int direction; /**< Cardinal direction the player is or will move. */
        bool isRun; /**< `true` if the player is moving at a relatively high speed, `false` if low speed. */
    } MoveData;
    #define MOVEDATA_INIT {/* direction: */ DIRECTION_NONE, /* isRun: */ false}

    int _state; /**< Current state within the screen. Affects input response and what's drawn. */
    Camera2D _camera; /**< Controls the view matrix. We just tell it how much to zoom and where to look. */
    Control* _focusedControlPtr; /**< Pointer to the currently-focused control. Null if none are focused. */
    Menu _overworldMenu; /**< Primary menu with entries for status, cards, settings, saving, exiting, etc. */
    Menu _devMenu; /**< Secondary menu with developer features. Not normally accessible. */
    CardDeckWidget _deck; /**< Shows the deck of cards the player currently owns. */
    Counter _cardTossCounter; /**< Number input for tossing N copies of a card. */
    int _cardTossId; /**< ID of the card who to (potentially) toss. */
    CardView _cardView; /**< Shows a single card. Used to display cards the player finds on the ground. */
    Menu _settingsMenu; /**< For non-program settings. Basically, card rules and animations. */
    SavesDialog _saves; /**< Lists save slots and a "NEW SLOT" option for saving the current game. */
    Menu _elevatorMenu; /**< Used to select a floor when operating the elevator. */
    SpeechBubble _speechBubble; /**< Reusable speech bubble for NPC dialogues, signs, quest hints, etc. */
    ThoughtBubble _thoughtBubble; /**< Shows ellipsis, exclamation, and question thought bubbles above characters. */
    KeyValuePairs _keyValuePairs; /**< Shows play time, number of wins, etc. OR an NPC's card stats. */
    PermissionsView _permissions; /**< Shows the player's current permissions in a grid. */
    FastTravelDialog _fastTravel; /**< Dialog with a map that allows the player to teleport. */
    InputPrompt _statusInputPrompt; /**< Input prompt dedicated to the player's status. */
    InputPrompt _worldInputPrompt; /**< Input prompt dedicated to actions related to what the player is looking at. */
    InputPrompt _mapInputPrompt; /**< Input prompt for map movement and the menu button. */
    bool _isWorldInputPromptDrawn; /**< `true` when the world input prompt should be drawn. */
    function<void(void)> _onThoughtDone; /**< Function to call when a thought bubble is done being drawn. */
    bool _isDebugEnabled; /**< `true` if usually-hidden map elements should be drawn. For development. */

    /* Map variables. */
    Map _map; /**< Model of the current map the player will be placed in. Contains NPCs, signs, portals, etc. */
    MapView _mapView; /**< Visual representation of the map. Gets its state from the map model and camera. */

    /* Player character variables. */
    Character _pc; /**< Model for the player's character. To be placed in the map and controlled by the player. */
    CharacterView _pcView; /**< Visual representation of the player character. Gets its state from the model. */

    /* Player movement variables. */
    MoveData _activeMove; /**< Parameters of the player's current, in-progress movement. */
    MoveData _pendingMove; /**< Parameters for the player's upcoming movement. Derived from user input. */
    Rectangle _activeMoveRect; /**< Debug graphic. Highlights the map tile being moved to now. */
    Rectangle _pendingMoveRect; /**< Debug graphic. Highlights the map tile being moved to after the active one. */
    float _movePauseTimeInSeconds; /**< Tracks how long the player's movement has been ignored after a portal exit. */

    /* Cutscene variables. */
    CutsceneControl _cutscene; /**< Plays out a series of scripted events. Takes control away from the user, mostly. */
    float _thoughtTimeInSeconds; /**< Tracks the time a thought bubble has been drawn. */
    float _thoughtDurationInSeconds; /**< The time a thought bubble should be drawn. */

    /* Camera shake variables. */
    float _shakeTargetOriginY; /**< Initial camera target Y. The target will be offset from here while animating. */
    float _shakeWaveOmega; /**< Angular frequency of the triangle wave ("omega") used during the shake animation. */
    float _shakeTimeInSeconds; /**< Tracks the time the shake has elapsed. A paramter for the triangle wave. */

    /* Save notification variables. */
    Billboard _savedBillboard; /**< Shows a "DATA SAVED" message for a short time after saving the game. */
    bool _isSavedBillboardDrawn; /**< `true` when the "DATA SAVED" billboard should be drawn. */
    float _savedBillboardDrawTimeInSeconds; /**< Tracks the time the "DATA SAVED" billboard has been drawn. */

    /**
     * @brief Enters the given state and configures this screen appropriately.
     * @param state The state to enter.
     */
    void _SetState(int state);

    /**
     * @brief Focuses on the given control and unfocuses the previously-focused one.
     * @param controlPtr Pointer to the control to focus on. Pass null if no controls should be in focus.
     */
    void _SetFocus(Control* controlPtr);

    /**
     * @brief Attempts to load and transition to the map with the given name.
     *
     * @details Switches this overworld screen's active map to the map with the given name by loading it and unloading
     * the previous map. The player is then placed (spawned) in the loaded map at the (optional) portal with the given
     * name or the (optional) given tile. If neither destination is given, the fallback spawn portal is attempted.
     *
     * @param toMapName Name of the map, like "1f_hall.tmx", that should be loaded and made active.
     * @param toPortalNamePtr [Optional] Pointer to a string assigned with the name of an exit portal within the map to
     * spawn the player with.
     * @param toTilePtr [Optional] Pointer to a Vector2i assigned with a specific tile to spawn the player on. Has
     * priority over the portal name if both are given.
     * @return `true` if both loading the map and spawning the player succeeded. `false` if anything failed.
     */
    bool _TryLoadMap(const string& toMapName, const string* toPortalNamePtr = nullptr,
        const Vector2i* toTilePtr = nullptr);

    /**
     * @brief Attempts to leave a portal at its exit.
     *
     * @details For the given exit portal, meaning its outlet, attempt to have the player walk out of it. The player
     * will either be placed immediately on the exit portal or initially be placed on the exit portal and then walk one
     * tile away, depending on the portal's exit type. May fail if the player cannot be placed on the portal's tile.
     *
     * @param portal Portal the player should exit from.
     * @return `true` if the player has or will successfully exit the portal, `false` if exiting isn't possible.
     */
    bool _TryExitThroughPortal(const Portal& portal);

    /**
     * @brief Function called when the player has fully stepped on a tile, either by moving or teleporting.
     * @param tile Tile the player has fully arrived on.
     * @param shouldSkipPortalCheck [Optional] `true` will prevent this function from looking for a portal on the tile.
     * @return `true` if stepping on this tile triggered something that would interrupt the player's moveoment, `false`
     * if the tile is nothing special.
     */
    bool _OnTileArrival(const Vector2i& tile, bool shouldSkipPortalCheck = false);

    /**
     * @brief Function called when the player intends to move to a tile.
     * @param tile Tile the player intends to move to.
     * @return `true` if there is an "on intent" type of portal on the tile, `false` if the tile is nothing special.
     */
    bool _OnTileIntent(const Vector2i& tile);

    /**
     * @brief Function called when a floor is selected in the elevator menu.
     *
     * @details This is a callback associated with the elevator menu that is passed the name of a map (e.g.
     * "1f_hall.tmx"). The map passed is the floor the user wants to go to and this function reassigns the elevator
     * map's sole exit to this selected map. If animations are enabled, the camera will shake up and down as well.
     *
     * @param toMapName The name of the map (e.g. "3f_office.tmx") the user selected in the elevator menu.
     */
    void _OnElevatorFloorSelected(const string& toMapName);

    /**
     * @brief Responds to the player speaking to a Non-Player Character (NPC) by showing dialogue or playing a cutscene.
     * @param npc Reference to the NPC the player is speaking to.
     */
    void _HandleNpcInteraction(const NonPlayerCharacter& npc);

    /**
     * @brief Responds to the player's interesting in challenging a Non-Player Character (NPC) to a card game.
     *
     * @details Responds to a request from the player to challenge an NPC to a card game. Does some quick checks to
     * confirm a game is possible and shows relevant information to the user along with a speech bubble asking the user
     * to confirm the challenge.
     *
     * @param npc Reference to the NPC the player is challenging.
     */
    void _HandleNpcChallenge(const NonPlayerCharacter& npc);

    /**
     * @brief Responds to an interaction between the player and some type of object. The type affects the response.
     * @param interactable Reference to the interactable the player is interacting with.
     * @param input The input event that triggered the interaction. Determines how the player interacts with NPCs.
     */
    void _HandleInteractable(const Interactable& interactable, const Input& input);

    /**
     * @brief Responds to a player interacting with (picking up) an item.
     * @param item Reference to the item the player is picking up.
     */
    void _HandleItem(const Item& item);

    /**
     * @brief Begins playing a cutscene with the given script.
     *
     * @details Configures the overworld screen such that the cutscene can effectively take control of it for the
     * duration of the cutscene. This largely just means cancelling any player movement, putting the screen into an
     * almost "do nothing" state, and provides the cutscene with a pointer to the screen.
     *
     * @param script Reference to the script to be played out in the overworld.
     */
    void _PlayCutscene(const CutsceneScript& script);

    /**
     * @brief Shows a thought bubble one tile above the given tile for the given duration.
     * @param tile Tile of the character having a thought whose head this bubble will appear above.
     * @param durationInSeconds The duration, in seconds, the thought bubble will be shown.
     * @param onDone Function to call when the duration has elapsed.
     */
    void _ShowThought(const Vector2i& tile, float durationInSeconds, function<void(void)> onDone);

    /** @brief Function called when a cutscene finishes. Autosaves and returns to moving around the map. */
    void _OnCutsceneDone(void);

    /** @brief Function called when the overworld menu's "TUTORIAL" item is selected. Shows the card tutorial. */
    void _OnTutorialClicked(void);

    /**
     * @brief Function called when the overworld menu's "HINT" item is selected. Shows a main quest hint to the user.
     */
    void _OnHintClicked(void);

    /**
     * @brief Function called when one of the many cards in the deck widget is selected.
     * @param id ID of the card the user selected.
     */
    void _OnCardDeckSelect(int id);

    /**
     * @brief Function called when some number was entered into a counter, itself spawned from the card deck.
     * @param count The number of copies of some card the user wishes to toss.
     */
    void _OnCardTossCounterSelect(int count);

    /**
     * @brief Function called when the value of a setting in the settings menu changes.
     * @param id ID or code of the setting whose value changed.
     * @param value The new value of the setting.
     */
    void _OnSettingChanged(int id, int value);

    /***** Miscellaneous functions. *****/

    /**
     * @brief Function called by the fast travel dialog or dev menu when a map is selected.
     * @param toMapName Name of the map (e.g. "cafeteria.tmx") that the player should be teleported to.
     */
    void _OnMapSelect(const string& toMapName);

    /**
     * @brief Function called by the saves dialog when a save slot is selected. Writes the save as the slot.
     * @param slot 1+ slot number the save, which is written to disk, will occupy.
     */
    void _OnSaveSelected(int slot);

    /**
     * @brief Modifies the pending player movement according to the given input and, possibly, state of other input.
     * @param input User input from a keyboard, mouse, or gamepad. The same input passed to Respond().
     * @return `true` if the input caused a change to the pending player movement.
     */
    bool _MoveRespond(const Input& input);

    /**
     * @brief Performs the pixel-by-pixel steps of walking/running from one tile to another.
     *
     * @details Performs the smooth translation from tile-to-tile by the player character as it walks or runs around the
     * map. This includes checks for portals and traps that are triggered by stepping on particular tiles or intending
     * to step on one.
     *
     * @return Bit flags indicating which views, if any, must be updated.
     */
    int _MoveStep(void);

    /**
     * @brief Gets the minimum and maximum card levels that non-player characters (NPCs) may have.
     *
     * @details Uses values from both the current map and the given NPC to determine the minimum and maximum card levels
     * from which to decide the card IDs the NPC may use in a card game. If the NPC has valid override values, they have
     * priority. Otherwise, this defaults to the map's values.
     *
     * @param npc NPC being challenged to a card game who may override the map's values.
     * @param[out] outMinCardLevelPtr Pointer to an integer to be set with the minimum card level.
     * @param[out] outMaxCardLevelPtr Pointer to an integer to be set with the maximum card level.
     */
    void _GetMinMaxCardLevel(const NonPlayerCharacter& npc, int* outMinCardLevelPtr, int* outMaxCardLevelPtr) const;

    /**
     * @brief Assigns cards to card parameters that are appropriate for the given non-player character (NPC) and save.
     *
     * @details Attempts to assign cards to the given card parameters in preparation for a card game with the given NPC.
     * This takes unique cards into consideration and, if the NPC has a unique card, it will not be assigned if the
     * player has already taken the card from the NPC. In theory, this should always succeed as anything that would
     * cause a failure are decided at compile time but checks are performed regardless.
     *
     * @param npc NPC whose cards should be assigned.
     * @param save Save containing the player's deck for comparison. Used to prevent unique cards from being used if the
     *             player owns a copy.
     * @param[out] paramsPtr Pointer to the card parameters instance to assign cards to.
     * @return `true` if the cards were successfully assigned to the card parameters, `false` if something went wrong.
     */
    bool _TryAssignOpponentHandAtRandom(const NonPlayerCharacter& npc, const Save& save, int* opponentCardIdsPtr);

    /** @brief Performs an automatic save. Uses the current map, tile, deck, and so on. */
    void _Autosave(void) const;

    /**
     * @brief Tosses a given number of copies of a card in the player's deck.
     * @param id ID of the card to be tossed/removed.
     * @param count Number of copies of the card to be tossed/removed.
     */
    void _TossCard(int id, int count);

    /**
     * @brief Begins a sort-of cutscene where the player "finds" a card laying on the ground.
     *
     * @details Prevents a possible softlock. A player is effectively required to have at least five cards but there are
     * a few ways for a player to end up with less. This function interrupts the player's walking so he/she
     * coincidentally finds a card on the ground, continuing until the player has five cards. The card is shown to the
     * user and input is needed to dismiss it.
     */
    void _FindCard(void);

    /**
     * @brief Begins a sort-of cutscene where the player picks up a card from the ground.
     * @param id ID of the card being picked up.
     * @param isItem `true` if the card picked up is an item in a map. Determines the message shown to the user.
     */
    void _PickUpCard(int id, bool isItem);

    /** @brief Updates the camera's target so that it is looking at (the center of) the player character. */
    void _LookAtPc(void);

    /**
     * @brief Changes the direction a non-player character (NPC) so is facing the player character.
     * @param npc The NPC that should face the player.
     */
    void _TurnNpcTowardsPc(const NonPlayerCharacter& npc);

    /**
     * @brief Changes the direction of the player character (PC) towards the given tile.
     *
     * @details Sets the direction of the PC, model and view, so that is facing the given tile. The direction is
     * determined by calculating the angle to the given tile from the PC's current tile and mapping it to the nearest
     * cardinal direction. Acceptable for tiles in the same colum or row as the PC, but not others.
     *
     * @param tile Column and row of the tile in the current map the player should face.
     */
    void _TurnPcTowardsTile(const Vector2i& tile);

    /**
     * @brief Constructs, populates, sizes, and positions the overworld menu.
     *
     * @details Adds appropriate items to the overworld menu then resizes and moves it. The items added to the menu will
     * vary with configuration (i.e. if developer features are enabled or not) and the chapter in the main quest.
     */
    void _RepopulateOverworldMenu(void);

    /**
     * @brief Constructs, populates, sizes, and positions the elevator menu that lists available floors.
     *
     * @details Adds appropriate floors (e.g. "1F", "2F", etc.) to the elevator menu then resizes and moves it. The
     * items (floors) added to the menu will depend on the main quest chapter. Namely, the basement ("B1F") is only
     * added if the main quest is finished.
     */
    void _RepopulateElevatorMenu(void);

    /** @brief Begins playing the music identified by the current map, or ends playing if none is identified. */
    void _StartOrStopMapMusic(void);

    /** @brief Sets the content of the dynamic input prompt that is placed near NPCs and interactables. */
    void _RepopulateWorldInputPrompt(void);

    /** @brief Sets the content of the static input prompt that appears in the corner of the screen. */
    void _RepopulateMapInputPrompt(void);
};

#endif /* _OVERWORLD_SCREEN_HPP_ */
