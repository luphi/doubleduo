/**
 * @file cutscene.hpp
 * @brief Declaration of cutscene models.
 */

#ifndef _CUTSCENE_HPP_
#define _CUTSCENE_HPP_

#include <functional> /* std::function */
#include <queue> /* std::queue */
#include <string> /* std::string */

using std::function;
using std::queue;
using std::string;

#include "card.hpp"
#include "common.hpp"
#include "globals.hpp"
#include "input.hpp"
#include "ui.hpp"

/** @brief Operation codes for individual actions in a cutscene. */
enum
{
    CUTSCENE_OPCODE_NONE = 0, /**< Lack of an opcode. */

    /** Add one copy a card to the player's deck. Uses the 'intVal' property for the card's ID. */
    CUTSCENE_OPCODE_ADD_CARD,
    /** Increment the main quest's chapter by one. */
    CUTSCENE_OPCODE_ADVANCE_MAIN_QUEST,
    /** Increment the hot dog side quest's chapter by one. */
    CUTSCENE_OPCODE_ADVANCE_HOT_DOG_QUEST,
    /** Return the hot dog side quest chapter to zero (unstarted). */
    CUTSCENE_OPCODE_RESET_HOT_DOG_QUEST,
    /** Increment the pigtail side quest's chapter by one. */
    CUTSCENE_OPCODE_ADVANCE_PIGTAIL_QUEST,
    /** Increment the card club side quest's chapter by one. */
    CUTSCENE_OPCODE_ADVANCE_CARD_CLUB_QUEST,
    /** Pause the cutscene. Uses the 'floatVal' property for the duration in seconds. */
    CUTSCENE_OPCODE_SLEEP,
    /** Display text as a speech bubble. Uses the 'stringVal' and 'boolValue' properties for the text and deciding if
     *  the bubble is at the top of the screen, respectively. */
    CUTSCENE_OPCODE_SPEECH,
    /** Display text as a speech bubble with "YES" and "NO" choices. Uses the 'stringVal', 'boolValue', and 'branches'
     *  properties for the text, deciding if the bubble is at the top of the screen, and the names of the cutscenes to
     *  branch to, respectivley. */
    CUTSCENE_OPCODE_SPEECH_BRANCH,

    /** Load and/or place a character at/on a tile. Uses the 'stringVal' and 'vecVal' properties for the character's
     * name and tile, respectively. */
    CUTSCENE_OPCODE_OVERWORLD_SPAWN,
    /** Remove an NPC from the map. Uses the 'stringVal' property for the NPC's name. */
    CUTSCENE_OPCODE_OVERWORLD_DESPAWN,
    /** Turn a character in some direction. Uses the 'stringVal' and 'intVal' properties for the character's name and
     *  direction, respectively. An empty 'stringVal' indicates the player character. */
    CUTSCENE_OPCODE_OVERWORLD_TURN,
    /** Turn the player and an NPC towards one another. Uses the 'stringVal' property for the NPC's name. */
    CUTSCENE_OPCODE_OVERWORLD_FACE_EACH_OTHER,
    /** Shows a thought bubble above a character. Uses the 'stringVal' and 'floatVal' properties for the character's
     *  name and duration in seconds, respectively. An empty 'stringVal' indicates the player. */
    CUTSCENE_OPCODE_OVERWORLD_THOUGHT,
    /** Have a character walk to a tile. Uses the 'stringVal' and 'vecVal' properties for the character's name and
     *  destination tile, respectively. An empty 'stringVal' indicates the player character. */
    CUTSCENE_OPCODE_OVERWORLD_WALK,
    /** Have a character walk to a tile next to the player. Uses the 'stringVal' property for the character's name. */
    CUTSCENE_OPCODE_OVERWORLD_WALK_TO_PLAYER,

    /** Set the cards screen's subscreen: pre-game, in-game, or post-game. */
    CUTSCENE_OPCODE_CARDS_SET_SUBSCREEN,
    /** Select one copy of a card from the deck to select for a game. Uses the 'intVal' property for the card's ID. Must
     *  be in the pre-game subscreen. */
    CUTSCENE_OPCODE_CARDS_SELECT_CARD,
    /** Reset the game in progress by returning cards from the table to the hands and returning the score to 5-5. Must
     *  be in the in-game subscreen. */
    CUTSCENE_OPCODE_CARDS_RESET_GAME,
    /** Begin the animation of the player's or opponent's avatar. Or neither. Uses the 'intVal' property to identify the
     *  participant. Must be in the in-game subscreen. */
    CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR,
    /** Play a card from a hand at a particular index to a particular board slot. Uses the 'intVal', 'boolVal', and
     * 'vecVal' properties for the index, participant (`true` = player, `false` = opponent), and slot, respectively.
     * Must be in the in-game subscreen. */
    CUTSCENE_OPCODE_CARDS_PLAY_CARD,
    /** Take a card from a hand at a particular index. Uses the 'intVal' and 'boolVal' properties for the index and
     * participant (`true`=player, `false`=opponent), respectively. Must be in the post-game subscreen. */
    CUTSCENE_OPCODE_CARDS_TAKE_CARD
};

/** @brief Enumeration used like a #define that defines indices for the branchable speech bubble options. */
enum
{
    CUTSCENE_BRANCH_YES = 0, /**< Index of the "YES" option. */
    CUTSCENE_BRANCH_NO = 1, /**< Index of the "NO" option. */
    CUTSCENE_BRANCH_LENGTH = 2 /**< Not an index. Indicates the length of this enumeration. */
};

/** @brief Represents an individual action, step, etc. within a cutscene along with possible parameters. */
typedef struct
{
    int op; /**< Specific action to perform like walk, turn, etc. Likely requires 1+ other parameters. */
    int intVal; /**< Arbitrary integer value. */
    float floatVal; /**< Arbitrary floating-point value. */
    bool boolVal; /**< Arbitrary boolean value. */
    string stringVal; /**< Arbitrary string value. */
    Vector2i vecVal; /** Arbitrary vector value. */
    string branches[CUTSCENE_BRANCH_LENGTH]; /**< Names of cutscenes to branch to. */
} CutsceneAction;
#define CUTSCENEACTION_INIT {/* op: */ CUTSCENE_OPCODE_NONE, /* intVal: */ 0, /* floatVal: */ 0.0f, \
    /* boolVal: */ false, /* stringVal: */ "", /* vecVal: */ VECTOR2I_INIT, /* branches: */ {"", ""}}

/** @brief Describes a series of pre-determined actions to play like a movie. */
typedef struct
{
    string name; /**< Unique name for/of this cutscene. */
    bool isOneOff; /**< `true` indicates this cutscene should play only once. */
    queue<CutsceneAction> actions; /**< Ordered queue/stack of actions to be played out. */
} CutsceneScript;
#define CUTSCENESCRIPT_INIT {/* name: */ "", /* isOneOff: */ false, /* actions: */ {}}

/** @brief Initializes private variables and read definitions from disk. To be called when the program starts up. */
extern void InitCutscenes(void);

/**
 * @brief Get a copy of the script for the cutscene with the given name. May fail.
 * @param name Name of the cutscene whose script should be retrieved.
 * @param[out] outScriptPtr Pointer to a CutsceneScript to be assiged with a copy of the script, if found.
 * @return `true` if the script was successfully found, `false` if not.
 */
extern bool TryGetCutsceneScript(const string& name, CutsceneScript* outScriptPtr);

/**
 * @brief Gets the parameters for the read-only card game that is the tutorial.
 *
 * @details Gets the card deck, opponent hand, rule flags, etc. that the tutorial cutscene are in effect in the cards
 * screen. This cutscene makes assumptions about which cards are in both hands, which board slots have which elements,
 * and so on. These parameters match those assumptions and allow the cutscene to demonstrate most aspects of a game.
 *
 * @return Card parameters to be given to the cards screen appropriate for the tutorial cutscene.
 */
extern CardParameters GetTutorialCutsceneCardParameters(void);

/** @brief Interface to be implemented by the overworld screen that allows a cutscene to control it. */
class ICutsceneControllableOverworld
{
public:
    virtual void SpawnNpc(const string& name, const Vector2i& tile) = 0;
    virtual void DespawnNpc(const string& name) = 0;
    virtual void TurnPc(int direction) = 0;
    virtual void TurnNpc(const string& name, int direction) = 0;
    virtual void FaceEachOther(const string& name) = 0;
    virtual void ShowPcThought(float durationInSeconds, function<void(void)> onDone) = 0;
    virtual void ShowNpcThought(const string& name, float durationInSeconds, function<void(void)> onDone) = 0;
    virtual void WalkPc(const Vector2i& tile, function<void(void)> onDone) = 0;
    virtual void WalkNpc(const string& name, const Vector2i& tile, function<void(void)> onDone) = 0;
    virtual void WalkNpcToPc(const string& name, function<void(void)> onDone) = 0;
};

/** @brief Interface to be implemented by the cards screen that allows a cutscene to control it. */
class ICutsceneControllableCards
{
public:
    virtual void SetSubscreen(int id, function<void(void)> onDone) = 0;
    virtual void SelectCard(int id) = 0;
    virtual void ResetGame(void) = 0;
    virtual void AnimateAvatar(int participant) = 0;
    virtual void PlayCard(int index, int participant, const Vector2i& slot, function<void(void)> onDone) = 0;
    virtual void TakeCard(int index, int participant, function<void(void)> onDone) = 0;
};

/**
 * @brief Manages a series of scripted actions. Like a play that occasionally takes user input.
 *
 * @details While this is a control that occasionally takes user input, it primary performs actions in place of user
 * input in order to play out a scene similar to a movie. 
 */
class CutsceneControl : public Control
{
public:
    function<void(void)> onDone; /**< Function to call when this cutscene has finished. */

    /** @brief Default constructor. Constructs an empty cutscene. */
    CutsceneControl(void);

    /**
     * @brief Responds to an input event. Returns `true` if something happened.
     * @param input Single input event from any input source.
     * @return `true` if the input was consumed and a response was triggered, `false` if nothing happened.
     */
    bool Respond(const Input& input) override;

    /** @brief Draws the cutscene. In practice, this means drawing a speech bubble for actions that use it. */
    void Draw(void);

    /**
     * @brief Advances the cutscene, both in terms of doing temporal updates as well as continuing to the next action.
     *
     * @details Performs dual purposes by proceeding to the next action in the cutscene for actions that take effect
     * instantly and by counting time for actions which have specific durations (i.e. sleeps or thoughts). The return
     * value, when `true`, indicates that something, anything was changed.
     *
     * @return `true` if there has been a change within the cutscene or made by the cutscene, `false` if idle.
     */
    bool Step(void);

    /**
     * @brief Initializes this cutscene by providing it with a screen it may control.
     *
     * @details Initalizes this cutscene by giving it a pointer to the screen it will control. This is for cutscenes
     * that take place in the overworld screen.
     *
     * @param script The series of actions to be played.
     * @param overworldScreenPtr Pointer to the screen implementing the overworld interface. In practice, this is the
     * overworld screen which will allow this cutscene to externally control it.
     */
    void Init(const CutsceneScript& script, ICutsceneControllableOverworld* overworldScreenPtr);

    /**
     * @brief Initializes this cutscene by providing it with a screen it may control.
     *
     * @details Initializes this cutscene by giving it a pointer to the screen it will control. This is for cutscenes
     * that take place in the cards screen.
     *
     * @param script The series of actions to be played.
     * @param cardsScreenPtr Pointer to the screen implementing the cards interface. In practice, this is the cards
     * screen which will allow this cutscene to externally control it.
     */
    void Init(const CutsceneScript& script, ICutsceneControllableCards* cardsScreenPtr);

    /**
     * @brief Gets the name of this cutscene.
     * @return Unique name of the cutscene used to identify it (e.g. "trashCanMan").
     */
    string GetName(void) const;

    /**
     * @brief Gets a boolean indicating if this cutscene is one that should only play once.
     * @return `true` indicates this cutscene is to be played just once. `false` indicates it may play repeatedly.
     */
    bool GetIsOneOff(void) const;

private:
    CutsceneScript _script; /**< The series of actions currently being played. */
    CutsceneAction _action; /**< The action currently being played out, including its metadata. */
    SpeechBubble _speechBubble; /**< Used for the "speech" and "speech branch" opcodes. */
    CardView _cardView; /**< Used for the "add card" opcode (to show the card added). */
    float _elapsedTimeInSeconds; /**< Time counter for some actions. Used for delays, also used as a watchdog. */
    ICutsceneControllableOverworld* _overworldScreenPtr; /**< Pointer to the overworld screen. */
    ICutsceneControllableCards* _cardsScreenPtr; /**< Pointer to the cards screen. */

    /**
     * @brief Sets, or resets, variables as needed for a given action.
     *
     * @details Assign the given action as the current one and configure this cutscene to execute it (e.g. construct a
     * speech bubble for a "speech" action).
     *
     * @param action Cutscene action to be set as the current one and prepare for.
     */
    void _ConfigureForAction(const CutsceneAction& action);

    /** @brief Begins the next action in the cutscene or flag the cutscene as done. */
    void _NextAction(void);

    /**
     * @brief Ends the cutscene by clearing all actions and calling the "on done" callback.
     * @param shouldRecord `true` if the cutscene should be recorded as played. Only done for one-off cutscenes.
     */
    void _EndCutscene(bool shouldRecord);

    /**
     * @brief Branches to the cutscene with the given name, then exits the speech bubble.
     * @param index Index of the branch in the current action's 'branches' to branch to.
     */
    void _OnSpeechBubbleBranch(int index);

    /** @brief Function called when a speech bubble is exited/done. */
    void _OnSpeechBubbleExit(void);
};

#endif /* _CUTSCENE_HPP_ */
