/**
 * @file cutscene.cpp
 * @brief Implementation of cutscenes. Defines all cutscene models available for use.
 */

#include "cutscene.hpp"

#include <map> /* std::map */
#include <queue> /* std::queue */
#include <string> /* std::string */

using std::queue;
using std::map;
using std::string;

#include "raylib.h"

#include "card.hpp"
#include "cards_screen.hpp"
#include "common.hpp"
#include "constants.hpp"
#include "globals.hpp"
#include "locale.hpp"
#include "map.hpp"
#include "screen.hpp"
#include "ui.hpp"

/** Collection of all cutscene scripts where the key is the cutscene's name and the value is its model. */
static map<string, CutsceneScript> sScripts;

static void _PopulateScripts(void); /* Forward declaration. */

void InitCutscenes(void)
{
    if (sScripts.size() == 0)
        _PopulateScripts();
    else /* If this initialization function was called at least once before. */
        TraceLog(LOG_WARNING, "DD: Cutscene initialization called more than once");
}

bool TryGetCutsceneScript(const string& name, CutsceneScript* outScriptPtr)
{
    if (!outScriptPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: TryGetCutsceneScript() called with a null output parameter");
        return false; /* Failure. */
    }
     /* Assign an empty script to the output parameter just so it isn't using random memory. */
    *outScriptPtr = CUTSCENESCRIPT_INIT;

    if (sScripts.count(name) == 0) /* If the cutscene's name isn't mapped to a cutscene (i.e. not recognized). */
    {
        TraceLog(LOG_WARNING, "DD: Failed to get unknown cutscene script \"%s\"", name.c_str());
        return false; /* Failure. */
    }
    const CutsceneScript script = sScripts[name]; /* Copy the model from the cache. */

    if (script.isOneOff && gSave.HasCutscenePlayed(name))
        return false; /* This one-time cutscene has already played. Not a failure but it can't be retrieved either. */

    *outScriptPtr = script;
    return true; /* Success. */
}

CardParameters GetTutorialCutsceneCardParameters(void)
{
    CardParameters params;
    params.isDev = false;
    params.cutscene = "tutorialCards";
    /* Add cards to the player's deck. These are the ones the player will select for his/her hand. */
    params.deck[TUTORIAL_CUTSCENE_PLAYER_CARD_ID_0] += 1;
    params.deck[TUTORIAL_CUTSCENE_PLAYER_CARD_ID_1] += 1;
    params.deck[TUTORIAL_CUTSCENE_PLAYER_CARD_ID_2] += 1;
    params.deck[TUTORIAL_CUTSCENE_PLAYER_CARD_ID_3] += 1;
    params.deck[TUTORIAL_CUTSCENE_PLAYER_CARD_ID_4] += 1;
    /* Apply most rules. All of these will be demonstrated in the cutscene. */
    params.ruleFlags = CARD_RULE_BIT_FLAG_OPEN | CARD_RULE_BIT_FLAG_SAME  | CARD_RULE_BIT_FLAG_SAME_WALL |
                       CARD_RULE_BIT_FLAG_PLUS | CARD_RULE_BIT_FLAG_COMBO | CARD_RULE_BIT_FLAG_ELEMENTAL;
    /* Assign specific cards to the player's and opponent's hands. These cards were carefully chosen so they would, */
    /* when played in the right board slots, trigger each rule when intended. */
    params.playerCardIds[0] = TUTORIAL_CUTSCENE_PLAYER_CARD_ID_0;
    params.playerCardIds[1] = TUTORIAL_CUTSCENE_PLAYER_CARD_ID_1;
    params.playerCardIds[2] = TUTORIAL_CUTSCENE_PLAYER_CARD_ID_2;
    params.playerCardIds[3] = TUTORIAL_CUTSCENE_PLAYER_CARD_ID_3;
    params.playerCardIds[4] = TUTORIAL_CUTSCENE_PLAYER_CARD_ID_4;
    params.opponentCardIds[0] = TUTORIAL_CUTSCENE_OPPONENT_CARD_ID_0;
    params.opponentCardIds[1] = TUTORIAL_CUTSCENE_OPPONENT_CARD_ID_1;
    params.opponentCardIds[2] = TUTORIAL_CUTSCENE_OPPONENT_CARD_ID_2;
    params.opponentCardIds[3] = TUTORIAL_CUTSCENE_OPPONENT_CARD_ID_3;
    params.opponentCardIds[4] = TUTORIAL_CUTSCENE_OPPONENT_CARD_ID_4;
    /* Assign elements, or lack thereof, to board slots. */
    params.elements[0][0] = CARD_ELEMENT_LIGHTNING;
    params.elements[0][1] = CARD_ELEMENT_NONE;
    params.elements[0][2] = CARD_ELEMENT_NONE;
    params.elements[1][0] = CARD_ELEMENT_NONE;
    params.elements[1][1] = CARD_ELEMENT_NONE;
    params.elements[1][2] = CARD_ELEMENT_NONE;
    params.elements[2][0] = CARD_ELEMENT_NONE;
    params.elements[2][1] = CARD_ELEMENT_NONE;
    params.elements[2][2] = CARD_ELEMENT_NONE;
    /* Specify the opponent. This is the same NPC that sits by the elevator on the second floor and tells the player */
    /* about the tutorial at the beginning of the game. */
    params.opponentName = "tutorialGuy";
    params.opponentDifficulty = CARD_DIFFICULTY_VIZZINI;
    params.playerScore = 6;
    params.opponentScore = 4;

    return params;
}

CutsceneControl::CutsceneControl(void)
{
    this->onDone = nullptr;
    this->_script = CUTSCENESCRIPT_INIT;
    this->_action = CUTSCENEACTION_INIT;
    this->_elapsedTimeInSeconds = 0.0f;
    this->_overworldScreenPtr = nullptr;
    this->_cardsScreenPtr = nullptr;
}

bool CutsceneControl::Respond(const Input& input)
{
    bool isConsumed = false;

    if (this->_action.op == CUTSCENE_OPCODE_SPEECH || this->_action.op == CUTSCENE_OPCODE_SPEECH_BRANCH ||
        this->_action.op == CUTSCENE_OPCODE_ADD_CARD)
    {
        /* If currently showing a speech bubble. These are dismissed by user input once the user has finished reading */
        /* the message, or if he/she just doesn't care. They may also display binary options which require the user */
        /* to select one. */
        isConsumed = this->_speechBubble.Respond(input); /* Pass the input to the speech bubble. */
    }

    return isConsumed;
}

void CutsceneControl::Draw(void)
{
    switch (this->_action.op)
    {
    case CUTSCENE_OPCODE_SPEECH:
    case CUTSCENE_OPCODE_SPEECH_BRANCH:
    case CUTSCENE_OPCODE_ADD_CARD:
        if (this->_action.op == CUTSCENE_OPCODE_ADD_CARD)
            this->_cardView.Draw(); /* Draw the card view only for the "add a card" operation. */
        this->_speechBubble.Draw(); /* Draw the speech bubble for all three. */
    break;

    default: break;
    }
}

/**
 * @brief Helper function meant for debugging. Takes an opcode as an integer and returns a human-readable string.
 * @param op Cutscene operation code defined in the enumeration.
 * @return A human-readable description of the given opcode.
 */
string OpcodeToString(int op)
{
    switch (op)
    {
    case CUTSCENE_OPCODE_NONE:                      return "NONE";
    case CUTSCENE_OPCODE_ADD_CARD:                  return "add a card";
    case CUTSCENE_OPCODE_ADVANCE_MAIN_QUEST:        return "advance the main quest";
    case CUTSCENE_OPCODE_ADVANCE_HOT_DOG_QUEST:     return "advance the hot dog quest";
    case CUTSCENE_OPCODE_RESET_HOT_DOG_QUEST:       return "reset the hot dog quest";
    case CUTSCENE_OPCODE_ADVANCE_PIGTAIL_QUEST:     return "advance the pigtail quest";
    case CUTSCENE_OPCODE_ADVANCE_CARD_CLUB_QUEST:   return "advance the card club quest";
    case CUTSCENE_OPCODE_SLEEP:                     return "sleep";
    case CUTSCENE_OPCODE_SPEECH:                    return "speech";
    case CUTSCENE_OPCODE_SPEECH_BRANCH:             return "branching speech";
    case CUTSCENE_OPCODE_OVERWORLD_SPAWN:           return "spawn";
    case CUTSCENE_OPCODE_OVERWORLD_DESPAWN:         return "despawn";
    case CUTSCENE_OPCODE_OVERWORLD_TURN:            return "turn";
    case CUTSCENE_OPCODE_OVERWORLD_FACE_EACH_OTHER: return "face each other";
    case CUTSCENE_OPCODE_OVERWORLD_THOUGHT:         return "thought";
    case CUTSCENE_OPCODE_OVERWORLD_WALK:            return "walk";
    case CUTSCENE_OPCODE_OVERWORLD_WALK_TO_PLAYER:  return "walk to player";
    case CUTSCENE_OPCODE_CARDS_SET_SUBSCREEN:       return "set the cards subscreen";
    case CUTSCENE_OPCODE_CARDS_SELECT_CARD:         return "select a card";
    case CUTSCENE_OPCODE_CARDS_RESET_GAME:          return "reset the card game";
    case CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR:      return "animate an avatar";
    case CUTSCENE_OPCODE_CARDS_PLAY_CARD:           return "play a card";
    case CUTSCENE_OPCODE_CARDS_TAKE_CARD:           return "take a card";
    default:                                        return "UNKNOWN";
    }
}

bool CutsceneControl::Step(void)
{
    bool isConsumed = false;

    /* ----------------------------------------------------- */
    /* Check for timeouts.                                   */
    switch (this->_action.op)
    {
    case CUTSCENE_OPCODE_SLEEP:
    case CUTSCENE_OPCODE_OVERWORLD_THOUGHT:
    case CUTSCENE_OPCODE_OVERWORLD_WALK:
    case CUTSCENE_OPCODE_OVERWORLD_WALK_TO_PLAYER:
    case CUTSCENE_OPCODE_CARDS_SET_SUBSCREEN:
    case CUTSCENE_OPCODE_CARDS_SELECT_CARD:
    case CUTSCENE_OPCODE_CARDS_PLAY_CARD:
    case CUTSCENE_OPCODE_CARDS_TAKE_CARD:
        /* For these opcodes, count how long they have been ongoing. */
        this->_elapsedTimeInSeconds += GAME_LOOP_TIME_STEP_IN_SECONDS;
        /* If something has gone wrong and the action has taken too long. */
        if (this->_elapsedTimeInSeconds >= CUTSCENE_ACTION_TIMEOUT_IN_SECONDS)
        {
            /* End the cutscene lest the user be left in a situation where nothing is happening and input is ignored. */
            /* This is not expected to happen short of a bug or unreliable hardware. This is just in case. */
            TraceLog(LOG_WARNING, "DD: A(n) %s action of cutscene \"%s\" timed out after %g seconds",
                OpcodeToString(this->_action.op).c_str(), this->GetName().c_str(),
                CUTSCENE_ACTION_TIMEOUT_IN_SECONDS);
            this->_EndCutscene(false);
            return true;
        }
    break;
    }

    /* ----------------------------------------------------- */
    /* Null checks.                                          */
    switch (this->_action.op)
    {
    case CUTSCENE_OPCODE_OVERWORLD_SPAWN:
    case CUTSCENE_OPCODE_OVERWORLD_DESPAWN:
    case CUTSCENE_OPCODE_OVERWORLD_TURN:
    case CUTSCENE_OPCODE_OVERWORLD_FACE_EACH_OTHER:
    case CUTSCENE_OPCODE_OVERWORLD_THOUGHT:
    case CUTSCENE_OPCODE_OVERWORLD_WALK:
    case CUTSCENE_OPCODE_OVERWORLD_WALK_TO_PLAYER:
        /* All of these operations require a pointer to the overworld screen. */
        if (!this->_overworldScreenPtr) /* Null check. */
        {
            TraceLog(LOG_WARNING, "DD: A(n) %s action of cutscene \"%s\" failed due to a null overworld screen pointer",
                OpcodeToString(this->_action.op).c_str(), this->GetName().c_str());
            this->_NextAction();
            return false;
        }
    break;

    case CUTSCENE_OPCODE_CARDS_SET_SUBSCREEN:
    case CUTSCENE_OPCODE_CARDS_SELECT_CARD:
    case CUTSCENE_OPCODE_CARDS_RESET_GAME:
    case CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR:
    case CUTSCENE_OPCODE_CARDS_PLAY_CARD:
    case CUTSCENE_OPCODE_CARDS_TAKE_CARD:
        /* All of these operations require a pointer to the cards screen. */
        if (!this->_cardsScreenPtr) /* Null check. */
        {
            TraceLog(LOG_WARNING, "DD: A(n) %s action of cutscene \"%s\" failed due to a null cards screen pointer",
                OpcodeToString(this->_action.op).c_str(), this->GetName().c_str());
            this->_NextAction();
            return false;
        }
    break;
    }

    /* ----------------------------------------------------- */
    /* Operation-specific actions.                           */
    switch (this->_action.op)
    {
    case CUTSCENE_OPCODE_ADD_CARD:
        /* This operation involves adding a card to the player's deck as well as displaying the card that was added. */
        /* _ConfigureForAction() implements all of this by adding the card and then dispaying a card view and speech */
        /* bubble that wait for user input to dismiss them. */
    break;

    case CUTSCENE_OPCODE_ADVANCE_MAIN_QUEST:
        if (gSave.chapter < CHAPTER_FINISHED)
        {
            gSave.chapter += 1;
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Advanced the main quest chapter to %d", this->GetName().c_str(),
                gSave.chapter);
        }
        else
        {
            TraceLog(LOG_WARNING, "DD: Cutscene \"%s\" cannot advance the main quest because it has already been "
                "finished (chapter %d)", this->GetName().c_str(), gSave.chapter);
        }
        this->_NextAction(); /* Succeed or fail, we want to move to the next action immediately. */
    break;

    case CUTSCENE_OPCODE_ADVANCE_HOT_DOG_QUEST:
        if (gSave.hotDogChapter < HOT_DOG_CHAPTER_FINISHED)
        {
            gSave.hotDogChapter += 1;
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Advanced the hot dog side quest chapter to %d",
                this->GetName().c_str(), gSave.hotDogChapter);
        }
        else
        {
            TraceLog(LOG_WARNING, "DD: Cutscene \"%s\" cannot advance the hot dog side quest because it has already "
                "been finished (chapter %d)", this->GetName().c_str(), gSave.hotDogChapter);
        }
        this->_NextAction(); /* Succeed or fail, we want to move to the next action immediately. */
    break;

    case CUTSCENE_OPCODE_RESET_HOT_DOG_QUEST:
    {
        gSave.hotDogChapter = HOT_DOG_CHAPTER_UNSTARTED;
        TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Reset the hot dog side quest chapter", this->GetName().c_str());
        this->_NextAction();
    }
    break;

    case CUTSCENE_OPCODE_ADVANCE_PIGTAIL_QUEST:
        if (gSave.pigtailChapter < PIGTAIL_CHAPTER_FINISHED)
        {
            gSave.pigtailChapter += 1;
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Advanced the pigtail side quest chapter to %d",
                this->GetName().c_str(), gSave.pigtailChapter);
        }
        else
        {
            TraceLog(LOG_WARNING, "DD: Cutscene \"%s\" cannot advance the pigtail side quest because it has already "
                "been finished (chapter %d)", gSave.pigtailChapter);
        }
        this->_NextAction(); /* Succeed or fail, we want to move to the next action immediately. */
    break;

    case CUTSCENE_OPCODE_ADVANCE_CARD_CLUB_QUEST:
        if (gSave.cardClubChapter < CARD_CLUB_CHAPTER_FINISHED)
        {
            gSave.cardClubChapter += 1;
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Advanced the card club side quest chapter to %d",
                this->GetName().c_str(), gSave.cardClubChapter);
        }
        else
        {
            TraceLog(LOG_WARNING, "DD: Cutscene \"%s\" cannot advance the card club side quest because it has already "
                "been finished (chapter %d)", gSave.cardClubChapter);
        }
        this->_NextAction(); /* Succeed or fail, we want to move to the next action immediately. */
    break;

    case CUTSCENE_OPCODE_SLEEP:
        /* These is a simple delay. All we need to do is count how much time has passed. */
        this->_elapsedTimeInSeconds += GAME_LOOP_TIME_STEP_IN_SECONDS;
        if (this->_elapsedTimeInSeconds >= this->_action.floatVal)
        {
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Finished sleeping for %f second(s)", this->GetName().c_str(),
                this->_action.floatVal);
            this->_NextAction();
            isConsumed = true;
        }
    break;

    case CUTSCENE_OPCODE_SPEECH:
    case CUTSCENE_OPCODE_SPEECH_BRANCH:
        /* Nothing to step. The progress of a speech bubble is purely dependent on input (see Respond()). */
    break;

    case CUTSCENE_OPCODE_OVERWORLD_SPAWN:
        TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Spawning or placing non-player character \"%s\" on tile %s",
            this->GetName().c_str(), this->_action.stringVal.c_str(), Vector2iToString(this->_action.vecVal).c_str());
        this->_overworldScreenPtr->SpawnNpc(this->_action.stringVal, this->_action.vecVal);
        isConsumed = true;
        this->_NextAction();
    break;

    case CUTSCENE_OPCODE_OVERWORLD_DESPAWN:
        TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Despawning non-player character \"%s\"", this->GetName().c_str(),
            this->_action.stringVal.c_str());
        this->_overworldScreenPtr->DespawnNpc(this->_action.stringVal);
        isConsumed = true;
        this->_NextAction();
    break;

    case CUTSCENE_OPCODE_OVERWORLD_TURN:
        if (this->_action.stringVal.empty()) /* If the player character is being turned. */
        {
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Turning player character %s", this->GetName().c_str(),
                DirectionToString(this->_action.intVal).c_str());
            this->_overworldScreenPtr->TurnPc(this->_action.intVal);
        }
        else /* If the string contains the name of a non-player character to turn. */
        {
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Turning non-player character \"%s\" %s", this->GetName().c_str(),
                this->_action.stringVal.c_str(), DirectionToString(this->_action.intVal).c_str());
            this->_overworldScreenPtr->TurnNpc(this->_action.stringVal, this->_action.intVal);
        }
        isConsumed = true;
        this->_NextAction();
    break;

    case CUTSCENE_OPCODE_OVERWORLD_FACE_EACH_OTHER:
        TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Facing the player and NPC \"%s\" at each other",
            this->GetName().c_str(), this->_action.stringVal.c_str());
        this->_overworldScreenPtr->FaceEachOther(this->_action.stringVal);
        isConsumed = true;
        this->_NextAction();
    break;

    case CUTSCENE_OPCODE_OVERWORLD_THOUGHT:
    case CUTSCENE_OPCODE_OVERWORLD_WALK:
    case CUTSCENE_OPCODE_OVERWORLD_WALK_TO_PLAYER:
    case CUTSCENE_OPCODE_CARDS_SET_SUBSCREEN:
    case CUTSCENE_OPCODE_CARDS_PLAY_CARD:
    case CUTSCENE_OPCODE_CARDS_TAKE_CARD:
        /* These opcodes' actions don't finish immediatley. A callback is run whenever they're actually done. There's */
        /* nothing to do for them other than wait. */
    break;

    case CUTSCENE_OPCODE_CARDS_SELECT_CARD:
        TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Selecting card ID %d during a card pre-game",
            this->GetName().c_str(), this->_action.intVal);
        this->_cardsScreenPtr->SelectCard(this->_action.intVal);
        this->_NextAction();
    break;

    case CUTSCENE_OPCODE_CARDS_RESET_GAME:
        TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Resetting card game", this->GetName().c_str());
        this->_cardsScreenPtr->ResetGame();
        this->_NextAction();
    break;

    case CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR:
        TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Animating %s avatar", this->GetName().c_str(),
            ParticipantToString(this->_action.intVal).c_str());
        this->_cardsScreenPtr->AnimateAvatar(this->_action.intVal);
        this->_NextAction();
    break;

    case CUTSCENE_OPCODE_NONE:
        /* Barring any bugs, a 'none' action simply means no action has been taken from the queue yet. But, if there */
        /* is a bug, this will hopefully recover from it. */
        TraceLog(LOG_WARNING, "DD: Cutscene \"%s\" took a step with a \"none\" opcode", this->GetName().c_str());
        this->_NextAction(); /* Load the next (first) action. */
    break;

    default:
        TraceLog(LOG_WARNING, "DD: Cutscene \"%s\" contained an unrecognized opcode (%d)", this->GetName().c_str(),
            this->_action.op);
        this->_NextAction(); /* Whatever this unrecognized action was, skip it. */
    break;
    }

    return isConsumed;
}

void CutsceneControl::Init(const CutsceneScript& script, ICutsceneControllableOverworld* overworldScreenPtr)
{
    this->_script = script;

    if (!overworldScreenPtr) /* Null check. */
        TraceLog(LOG_WARNING, "DD: Failed to initialize an overworld cutscene because the interface pointer was null");
    else
        this->_overworldScreenPtr = overworldScreenPtr;

    this->_speechBubble.Load();

    if (!this->_script.actions.empty()) /* If the script (correctly) has some actions. */
        this->_ConfigureForAction(this->_script.actions.front()); /* Set up the first action. */
}

void CutsceneControl::Init(const CutsceneScript& script, ICutsceneControllableCards* cardsScreenPtr)
{
    this->_script = script;

    if (!cardsScreenPtr) /* Null check. */
        TraceLog(LOG_WARNING, "DD: Failed to initialize an cards cutscene because the interface pointer was null");
    else
        this->_cardsScreenPtr = cardsScreenPtr;

    this->_speechBubble.Load();

    if (!this->_script.actions.empty()) /* If the script (correctly) has some actions. */
        this->_ConfigureForAction(this->_script.actions.front()); /* Set up the first action. */
}

string CutsceneControl::GetName(void) const
{
    return this->_script.name;
}

bool CutsceneControl::GetIsOneOff(void) const
{
    return this->_script.isOneOff;
}

void CutsceneControl::_ConfigureForAction(const CutsceneAction& action)
{
    this->_action = action;

    /* ----------------------------------------------------- */
    /* Null checks.                                          */
    switch (action.op)
    {
    case CUTSCENE_OPCODE_OVERWORLD_THOUGHT:
    case CUTSCENE_OPCODE_OVERWORLD_WALK:
    case CUTSCENE_OPCODE_OVERWORLD_WALK_TO_PLAYER:
        /* All of these operations require a pointer to the overworld screen. */
        if (!this->_overworldScreenPtr) /* Null check. */
        {
            TraceLog(LOG_WARNING, "DD: A(n) %s action of cutscene \"%s\" failed due to a null overworld screen pointer",
                OpcodeToString(action.op).c_str(), this->GetName().c_str());
            this->_NextAction();
        }
    break;

    case CUTSCENE_OPCODE_CARDS_SET_SUBSCREEN:
    case CUTSCENE_OPCODE_CARDS_PLAY_CARD:
    case CUTSCENE_OPCODE_CARDS_TAKE_CARD:
        /* All of these operations require a pointer to the cards screen. */
        if (!this->_cardsScreenPtr) /* Null check. */
        {
            TraceLog(LOG_WARNING, "DD: A(n) %s action of cutscene \"%s\" failed due to a null cards screen pointer",
                OpcodeToString(action.op).c_str(), this->GetName().c_str());
            this->_NextAction();
        }
    break;

    }

    /* ----------------------------------------------------- */
    /* Operation-specific actions.                           */
    switch (action.op)
    {
    case CUTSCENE_OPCODE_ADD_CARD:
    {
        const int id = this->_action.intVal;
        if (IsValidCardId(id)) /* Validity and bounds check. */
        {
            if (gSave.deck[id] < 0) /* If the deck has negative copies of this card. */
            {
                TraceLog(LOG_WARNING, "DD: Discovered negative copies (%d) of card ID %d while adding a copy as part "
                    "of cutscene \"%s\"", gSave.deck[id], id, this->GetName().c_str());
                gSave.deck[id] = 0;
            }

            /* If the card being added is supposed to be one-of-a-kind but the deck already has a copy. */
            if (IsUniqueCardId(id) && gSave.deck[id] > 0)
            {
                TraceLog(LOG_WARNING, "DD: Deck already contained a copies (%d) of card ID %d while adding a copy as "
                    "part of cutscene \"%s\"", gSave.deck[id], id, this->GetName().c_str());
                gSave.deck[id] = 0; /* Lower the count in the deck to zero before adding a copy. */
            }

            gSave.deck[id] += 1;
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Added one copy of card ID %d to the player's deck",
                this->GetName().c_str(), id);

            /* Configure the speech bubble to say "CARD ACQUIRED" toward the bottom of the screen. */
            this->_speechBubble.onExit = [this](void) { this->_OnSpeechBubbleExit(); };
            this->_speechBubble.Orient(action.boolVal);
            this->_speechBubble.Clear();
            this->_speechBubble.AddDialogue(GetString("CARD ACQUIRED"));
            this->_speechBubble.SetFocus(true);

            /* Create a view of a card with the ID of the card being added and make it big. */
            this->_cardView.SetId(id);
            this->_cardView.Move(GetRectLeftEdgeXi(gRenderParams.uiRect), GetRectTopEdgeYi(gRenderParams.uiRect));
            this->_cardView.Resize(gRenderParams.uiRect.width,
                gRenderParams.uiRect.height - this->_speechBubble.rect.height - PADDING_IN_PIXELS);
        }
        else
        {
            TraceLog(LOG_WARNING, "DD: Cutscene \"%s\" cannot give the player a copy of card ID %d because it is "
                "invalid", this->GetName().c_str(), id);
        }
    }
    break;

    case CUTSCENE_OPCODE_SLEEP:
        if (action.floatVal > 0.0f)
        {
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Sleeping for %f second(s)", this->GetName().c_str(),
                action.floatVal);
            /* The only thing we need to do is reset the timer, _elapsedTimeInSeconds, but that's done for every */
            /* acion so it's already complete. */
        }
        else
        {
            TraceLog(LOG_WARNING, "DD: Cutscene \"%s\" cannot sleep because the associated number of seconds was not a "
                "positive value (%f)", this->GetName().c_str(), action.floatVal);
        }
    break;

    case CUTSCENE_OPCODE_SPEECH:
    case CUTSCENE_OPCODE_SPEECH_BRANCH:
        if (!action.stringVal.empty())
        {
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Displaying a speech bubble with \"%s\"", this->GetName().c_str(),
                action.stringVal.c_str());

            if (action.op == CUTSCENE_OPCODE_SPEECH_BRANCH) /* If the speech bubble has options. */
                this->_speechBubble.onExit = nullptr; /* Force the user to exit the bubble by selecting an option. */
            else /* If the speech bubble does NOT have options. */
                this->_speechBubble.onExit = [this](void) { this->_OnSpeechBubbleExit(); };
            this->_speechBubble.Orient(action.boolVal);
            this->_speechBubble.Clear();
            this->_speechBubble.AddDialogue(action.stringVal);
            this->_speechBubble.SetFocus(true);

            if (action.op == CUTSCENE_OPCODE_SPEECH_BRANCH) /* If showing a bubble with options. */
            {
                this->_speechBubble.AddOption(GetString("YES"), [this](void)
                {
                    /* Causes a branch to 'branches[CUTSCENE_BRANCH_YES]'. */
                    this->_OnSpeechBubbleBranch(CUTSCENE_BRANCH_YES);
                });
                this->_speechBubble.AddOption(GetString("NO"), [this](void)
                {
                    /* Causes a branch to 'branches[CUTSCENE_BRANCH_NO]'. */
                    this->_OnSpeechBubbleBranch(CUTSCENE_BRANCH_NO);
                });
            }
        }
        else
        {
            TraceLog(LOG_WARNING, "DD: Cutscene \"%s\" cannot display a speech bubble because the associated text "
                "parameter is empty", this->GetName().c_str());
        }
    break;

    case CUTSCENE_OPCODE_OVERWORLD_THOUGHT:
    {
        if (action.stringVal.empty()) /* If showing a thought above the player character. */
        {
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Showing a thought above the player for %f second(s)",
                this->GetName().c_str(), action.floatVal);
            this->_overworldScreenPtr->ShowPcThought(action.floatVal, [this](void) { this->_NextAction(); });
        }
        else /* If the string contains the name of a non-player character to show a thought above. */
        {
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Showing a thought bubble above NPC \"%s\" for %f second(s)",
                this->GetName().c_str(), action.stringVal.c_str(), action.floatVal);
            this->_overworldScreenPtr->ShowNpcThought(action.stringVal, action.floatVal,
                [this](void) { this->_NextAction(); });
        }
    }
    break;

    case CUTSCENE_OPCODE_OVERWORLD_WALK:
        if (action.stringVal.empty()) /* If the player character is being walked. */
        {
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Walking the player to tile %s", this->GetName().c_str(),
                Vector2iToString(action.vecVal).c_str());
            this->_overworldScreenPtr->WalkPc(action.vecVal, [this](void) { this->_NextAction(); });
        }
        else /* If the string contains the name of a non-player character to walk. */
        {
            TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Walking NPC \"%s\" to tile %s", this->GetName().c_str(),
                action.stringVal.c_str(), Vector2iToString(action.vecVal).c_str());
            this->_overworldScreenPtr->WalkNpc(action.stringVal, action.vecVal, [this](void) { this->_NextAction(); });
        }
    break;

    case CUTSCENE_OPCODE_OVERWORLD_WALK_TO_PLAYER:
        TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Walking NPC \"%s\" next to the player", this->GetName().c_str(),
            action.stringVal.c_str());
        this->_overworldScreenPtr->WalkNpcToPc(action.stringVal, [this](void) { this->_NextAction(); });
    break;

    case CUTSCENE_OPCODE_CARDS_SET_SUBSCREEN:
        TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Setting cards subscreen to ID %d", this->GetName().c_str(),
            action.intVal);
        this->_cardsScreenPtr->SetSubscreen(action.intVal, [this](void) { this->_NextAction(); });
    break;

    case CUTSCENE_OPCODE_CARDS_PLAY_CARD:
        TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Playing %s card ID %d in slot %s", this->GetName().c_str(),
            action.boolVal ? "player" : "opponent", action.intVal, Vector2iToString(action.vecVal).c_str());
        this->_cardsScreenPtr->PlayCard(action.intVal, action.boolVal ? PARTICIPANT_PLAYER : PARTICIPANT_OPPONENT,
            action.vecVal, [this](void) { this->_NextAction(); });
    break;

    case CUTSCENE_OPCODE_CARDS_TAKE_CARD:
        TraceLog(LOG_DEBUG, "DD: [Cutscene \"%s\"] Taking %s card at index %d", this->GetName().c_str(),
            action.boolVal ? "player" : "opponent", action.intVal, Vector2iToString(action.vecVal).c_str());
        this->_cardsScreenPtr->TakeCard(action.intVal, action.boolVal ? PARTICIPANT_PLAYER : PARTICIPANT_OPPONENT,
            [this](void) { this->_NextAction(); });
    break;

    default: break;
    }
}

void CutsceneControl::_NextAction(void)
{
    /* Reset some member variables potentially used by the previous action. */
    this->_elapsedTimeInSeconds = 0.0f;

    if (!this->_script.actions.empty()) /* If there's 1+ action left in the queue. */
        this->_script.actions.pop(); /* Remove the now-completed action from the queue. */

    if (!this->_script.actions.empty()) /* If there's still some remaining action to be performed. */
    {
        this->_action = this->_script.actions.front(); /* Get the next/current action. */

        /* Set things up for this new action allowing Respond() and Step() to actually progress the cutscene. */
        this->_ConfigureForAction(this->_action);
    }
    else /* If all actions in the cutscene have been performed and the cutscene is, therefore, done. */
        this->_EndCutscene(true);
}

void CutsceneControl::_EndCutscene(bool shouldRecord)
{
    this->_action = CUTSCENEACTION_INIT;

    /* If this cutscene should only be played once and it should be recorded in the global save. */
    if (this->GetIsOneOff() && shouldRecord)
    {
        /* Make a note that this cutscene has been played so it isn't played again. */
        gSave.RecordCutscene(this->GetName());
    }

    if (this->onDone) /* If there's a "call me when the cutscene finishes" callback. */
        this->onDone(); /* Call it. */
}

void CutsceneControl::_OnSpeechBubbleBranch(int index)
{
    CutsceneScript branch; /* Output parameter. */
    if (this->_action.op == CUTSCENE_OPCODE_SPEECH_BRANCH &&
        (index == CUTSCENE_BRANCH_YES || index == CUTSCENE_BRANCH_NO) &&
        TryGetCutsceneScript(this->_action.branches[index], &branch) &&
        (!branch.isOneOff || !gSave.HasCutscenePlayed(branch.name)))
    {
        /* If the branch cutscene's script was retrieved and it either isn't a one-off or it hasn't played yet. */

        /* There are other ways of branching from one cutscene to another. The method here is probably the simplest: */
        /* Replace this cutscene's script with that of the branch. */
        this->_script.name     = branch.name;
        this->_script.isOneOff = branch.isOneOff;
        /* Reconstruct the actions queue with an empty action as its front. The empty action exists only to be popped */
        /* when advancing to the next action. */
        this->_script.actions = queue<CutsceneAction>({ CUTSCENEACTION_INIT });
        while (!branch.actions.empty())
        {
            this->_script.actions.push(branch.actions.front());
            branch.actions.pop();
        }
        this->_speechBubble.SetFocus(false);
        this->_NextAction(); /* Proceed to the first action of the branch cutscene. */
    }
    else /* If branching to the other cutscene failed. */
    {
        if (this->_action.op != CUTSCENE_OPCODE_SPEECH_BRANCH) /* If the opcode was wrong. */
            TraceLog(LOG_WARNING, "DD: Attempted to branch to a cutscene with non-branch opcode %d", this->_action.op);
        if (index != CUTSCENE_BRANCH_YES && index != CUTSCENE_BRANCH_NO) /* If neither expected index. */
            TraceLog(LOG_WARNING, "DD: Attempted to branch to a cutscene with out-of-bounds index %d", index);
        if (index == CUTSCENE_BRANCH_YES || index == CUTSCENE_BRANCH_NO) /* Bounds check. */
        {
            if (!TryGetCutsceneScript(this->_action.branches[index], &branch)) /* If the name isn't known. */
            {
                TraceLog(LOG_WARNING, "DD: Attempted to branch to unrecognized cutscene \"%s\"",
                    this->_action.branches[index].c_str());
            }
            else if (branch.isOneOff && gSave.HasCutscenePlayed(branch.name))
            {
                /* If the cutscene was retrieved without issue but it's flagged as a "play this cutscene only once" */
                /* type and it has already been played. */

                TraceLog(LOG_WARNING, "DD: Attempted to branch to one-off cutscene \"%s\" that has already played",
                    branch.name.c_str());
            }
        }
    }
}

void CutsceneControl::_OnSpeechBubbleExit(void)
{
    this->_speechBubble.SetFocus(false);
    this->_NextAction();
}

/* Forward declarations of functions that construct script models by category. For organization. */
static void _PopulateDevelopmentScripts(void);
static void _PopulateMainQuestScripts(void);
static void _PopulateSideQuestScripts(void);
static void _PopulateTutorialScripts(void);
static void _PopulateUncategorizedScripts(void);

/**
 * @brief Constructs all script models.
 *
 * @details Constructs models for every script and adds them to a name-to-script map for retrievel when they appear as
 * part of an interaction. To be called once per execution as part of cutscene initialization.
 */
static void _PopulateScripts(void)
{
    if (sScripts.size() > 0) /* If this population function was called at least once before. */
    {
        TraceLog(LOG_WARNING, "DD: Cutscene script population called more than once");
        return;
    }

    _PopulateDevelopmentScripts();
    _PopulateMainQuestScripts();
    _PopulateSideQuestScripts();
    _PopulateTutorialScripts();
    _PopulateUncategorizedScripts();
}

static void _PopulateDevelopmentScripts(void)
{
    /* Variables reused to construct cutscene scripts and their series of actions. */
    CutsceneScript script = CUTSCENESCRIPT_INIT;
    CutsceneAction action = CUTSCENEACTION_INIT;

    /* "dev1" : Intended for development. Tests multiple opcodes. To be triggered by a trap in the debug room. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "dev1";
    script.isOneOff = false;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "This cutscene will, in order, spawn an NPC, turn the NPC west, have the player and NPC face "
        "each other, display a thought bubble, walk the PC south, walk the PC west, walk the NPC next to the player, "
        "turn the PC north, sleep for a second, and despawn the NPC.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_SPAWN;
    action.stringVal = "dev"; /* NPC meant for development. Its texture stands out if nothing else. */
    action.vecVal = {/* x: */ 26, /* y: */ 14}; /* Tile (26, 14) of dev.tmx. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.intVal = DIRECTION_WEST;
    action.stringVal = "dev";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SLEEP;
    action.floatVal = 1.5f;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_FACE_EACH_OTHER;
    action.stringVal = "dev";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SLEEP;
    action.floatVal = 1.5f;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_THOUGHT;
    action.floatVal = 1.0f;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK; /* Walk the player, not the NPC. */
    action.vecVal = {/* x: */ 27, /* y: */ 17}; /* Tile (27, 17) of dev.tmx. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK; /* Walk the player, not the NPC. */
    action.vecVal = {/* x: */ 24, /* y: */ 17}; /* Tile (24, 17) of dev.tmx. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK_TO_PLAYER; /* Walk the NPC, not the player. */
    action.stringVal = "dev"; /* Walk the NPC named "dev" to the player. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.intVal = DIRECTION_NORTH;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SLEEP;
    action.floatVal = 1.0f;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_DESPAWN;
    action.stringVal = "dev";
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "dev2" : For development. Has various actions. Triggered by interaction with the dev NPC. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "dev2";
    script.isOneOff = false;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "This is a cutscene. I'll face west and east a couple times, end by facing south, and show a "
        "yes/no speech bubble.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "dev";
    action.intVal = DIRECTION_WEST;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SLEEP;
    action.floatVal = 0.5f;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "dev";
    action.intVal = DIRECTION_EAST;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SLEEP;
    action.floatVal = 0.5f;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "dev";
    action.intVal = DIRECTION_WEST;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SLEEP;
    action.floatVal = 0.5f;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "dev";
    action.intVal = DIRECTION_EAST;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SLEEP;
    action.floatVal = 0.5f;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "dev";
    action.intVal = DIRECTION_SOUTH;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH_BRANCH;
    action.stringVal = "Choose a branch.";
    action.branches[CUTSCENE_BRANCH_YES] = "dev2-yes";
    action.branches[CUTSCENE_BRANCH_NO] = "dev2-no";
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "dev2-yes" : For development. Cutscene "dev2" will branch to this one if "YES" is chosen. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "dev2-yes";
    script.isOneOff = false;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "You chose \"YES.\"";
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "dev2-no" : For development. Cutscene "dev2" will branch to this one if "NO" is chosen. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "dev2-no";
    script.isOneOff = false;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "You chose \"NO.\"";
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "dev3" : For development. Triggered by winning a card game with the dev NPC. Should play after the first win */
    /* against that NPC but not subsequent wins. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "dev3";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "You won a game and this cutscene was triggered upon returning to the overworld screen.";
    script.actions.push(action);
    action.stringVal = "This cutscene is a one-off and will only play once.";
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "dev4" : For development. Triggered by winning a card game with the dev NPC. Should play on the second and */
    /* subsequent wins against that NPC but not the first win. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "dev4";
    script.isOneOff = false;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "You won a game and this cutscene was triggered upon returning to the overworld screen.";
    script.actions.push(action);
    action.stringVal = "This is NOT a one-off cutscene and will play after every win from now on.";
    script.actions.push(action);
    sScripts[script.name] = script;
}

static void _PopulateMainQuestScripts(void)
{
    /* Variables reused to construct cutscene scripts and their series of actions. */
    CutsceneScript script = CUTSCENESCRIPT_INIT;
    CutsceneAction action = CUTSCENEACTION_INIT;

    /* "intro" : Very first thing seen in-game. Triggered in the southwest classroom when beginning a new game. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "intro";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    /* Walk the instructor from her home tile to a tile immediately north of the rival. */
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK;
    action.stringVal = "instructorSw";
    action.vecVal = {/* x: */ 2, /* y: */ 3}; /* Tile (2, 3) of classroom_sw.tmx. */
    script.actions.push(action);
    /* Turn the instructor south to face the rival, although she should already be facing that direction. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "instructorSw";
    action.intVal = DIRECTION_SOUTH;
    script.actions.push(action);
    /* Have the instructor announce the field trip and need for permission. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "We're going to have a field trip to a volcanic cavern.";
    script.actions.push(action);
    action.stringVal = "Have your parents sign a permission slip.";
    script.actions.push(action);
    /* Walk the instructor from the tile north of the rival to the tile north of the player. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK;
    action.stringVal = "instructorSw";
    action.vecVal = {/* x: */ 4, /* y: */ 3}; /* Tile (4, 3) of classroom_sw.tmx. */
    script.actions.push(action);
    /* Turn the instructor south to face the player. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "instructorSw";
    action.intVal = DIRECTION_SOUTH;
    script.actions.push(action);
    /* Have the instructor bluntly tell the player he/she has no parents so the headmaster will determine permission. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "You. Since you're an orphan, you'll need to talk to the headmaster for permission.";
    script.actions.push(action);
    action.stringVal = "His office is on the third floor.";
    script.actions.push(action);
    /* Turn the rival and player so they face each other. The rival turns east and the player turns west. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_FACE_EACH_OTHER;
    action.stringVal = "rival";
    script.actions.push(action);
    /* Have the rival taunt the player and explain his role in the story. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "That's rough.";
    script.actions.push(action);
    action.stringVal = "As your rival, I'll support you by both helping and insulting you.";
    script.actions.push(action);
    /* Walk the player toward the exit of the (southwest) classroom. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK;
    action.vecVal = {/* x: */ 6, /* y: */ 8}; /* Tile (6, 8) of classroom_sw.tmx, a few tiles north of the exit. */
    script.actions.push(action);
    /* Provide a hint on what to do as in the form of a thought. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "(I should head to the elevator down the hall.)";
    script.actions.push(action);
    /* Increment the main quest chapter now. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_MAIN_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "collectEightBadges" : The headmaster's explanation to the player that he/she must get permission from school */
    /* staff members while he thinks about his own opinion. Basically, it's this game's absurd premise for why the */
    /* player must beat eight increasingly-difficult bosses. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "collectEightBadges";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "I see. I see. You need permission for a field trip but do not have a guardian.";
    script.actions.push(action);
    action.stringVal = "I would not be comfortable making this decision alone.";
    script.actions.push(action);
    action.stringVal = "You will need to get 8 badg- permission slips from 8 different gym lea- school staff members.";
    script.actions.push(action);
    action.stringVal = "You can start with the instructor in the northeastern classroom, the one nearest the ballroom.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_MAIN_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "beatBoss" : One of the first seven bosses was beaten in a card game thereby triggering this cutscene. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "beatBoss";
    script.isOneOff = false;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "You win. You have my permission.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_MAIN_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "beatLastBoss" : The headmaster, the final boss, was beaten in a card game and triggered this cutscene as a */
    /* result. He explains that the player has won his permission to go on the field trip thereby completing the main */
    /* quest. He also mentions the basement where an optional superboss can be found. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "beatLastBoss";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Your card skills are so impressive I've decided you can go on the field trip.";
    script.actions.push(action);
    action.stringVal = "As an apology for the wild goose chase, I'll give you permission to go to the basement too.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_MAIN_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /******************************************************************************************************************/
    /* Hints from the rival.                                                                                          */

    /* These cutscenes exist to provide a hint to the player right after beating a boss. The rival is standing on a */
    /* path the player must walk, spots the player, and relays the identify of the next staff member to speak to. */

    /* We'll create a template for these hint cutscenes because the first half of their actions are all the same. */
    CutsceneScript bossHintTemplate = CUTSCENESCRIPT_INIT;
    bossHintTemplate.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_FACE_EACH_OTHER; /* Turn an NPC and the player so they face each other. */
    action.stringVal = "rival"; /* The NPC that will face the player. */
    bossHintTemplate.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_THOUGHT; /* Show a '!' thought bubble. */
    action.stringVal = "rival"; /* The NPC to have the thought. */
    action.floatVal = 1.0f; /* Show the thought for 1.0 second. */
    bossHintTemplate.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK_TO_PLAYER; /* Walk an NPC next to the player. */
    action.stringVal = "rival"; /* The NPC that will walk to the player is "rival". */
    bossHintTemplate.actions.push(action);

    /* "bossHint0" : Plays after beating the first boss, the northeastern classroom instructor, and identifies the */
    /* next boss, the chef. */
    script = bossHintTemplate; /* Begin by copying the template. */
    script.name = "bossHint0";
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "The headmaster said to talk to the chef. You gotta figure she's in the cafeteria on the first "
        "floor, right?";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK;
    action.stringVal = "rival";
    action.vecVal = {/* x: */ 34, /* y: */ 12}; /* Tile (34, 12) of 2f_hall.tmx. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "rival";
    action.intVal = DIRECTION_SOUTH;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "bossHint1" : Plays after beating the second boss, the chef, and identifies the next boss, the head of the */
    /* festival committee. */
    script = bossHintTemplate; /* Begin by copying the template. */
    script.name = "bossHint1";
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "The headmaster said to talk to the head of the festival committee. I think she's in the quad.";
    script.actions.push(action);
    const CutsceneScript bossHint1Subset = script; /* Copy of the script up to this point. For the alt. version. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK;
    action.stringVal = "rival";
    action.vecVal = {/* x: */ 11, /* y: */ 13}; /* Tile (11, 13) of 1f_hall.tmx. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "rival";
    action.intVal = DIRECTION_NORTH;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* bossHint2" : Plays after beating the third boss, the festival commitee head, and identifies the next boss, the */
    /* resident assistant. */
    script = bossHintTemplate; /* Begin by copying the template. */
    script.name = "bossHint2";
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "The headmaster said to talk to the resident assistant. He's probably in the dorms like always.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK;
    action.stringVal = "rival";
    action.vecVal = {/* x: */ 11, /* y: */ 25}; /* Tile (11, 25) of 1f_hall.tmx. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "rival";
    action.intVal = DIRECTION_SOUTH;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "bossHint3" : Plays after beating the fourth boss, the resident assistant, and identifies the next boss, the */
    /* nurse. */
    script = bossHintTemplate; /* Begin by copying the template. */
    script.name = "bossHint3";
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "The headmaster said to talk to the nurse. So go to the infirmary, I guess.  Not the first time "
        "I sent you there, huh?";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK;
    action.stringVal = "rival";
    action.vecVal = {/* x: */ 28, /* y: */ 7}; /* Tile (28, 7) of 1f_hall.tmx. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "rival";
    action.intVal = DIRECTION_SOUTH;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "bossHint4" : Plays after beating the fifth boss, the nurse, and identifies the next boss, the librarian. */
    script = bossHintTemplate; /* Begin by copying the template. */
    script.name = "bossHint4";
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "The headmaster said to talk to the librarian. Just so you know, chicken-wuss, librarians are "
        "usually in a library.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK;
    action.stringVal = "rival";
    action.vecVal = {/* x: */ 11, /* y: */ 41}; /* Tile (11, 41) of 1f_hall.tmx. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "rival";
    action.intVal = DIRECTION_SOUTH;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "bossHint5" : Plays after beating the sixth boss, the librarian, and identifies the next boss, the front gate */
    /* guard. */
    script = bossHintTemplate; /* Begin by copying the template. */
    script.name = "bossHint5";
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "The headmaster said to talk to the front gate guard. And since he's outside, you're allowed to "
        "go through the reception gate now.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK;
    action.stringVal = "rival";
    action.vecVal = {/* x: */ 45, /* y: */ 41}; /* Tile (45, 41) of 1f_hall.tmx. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "rival";
    action.intVal = DIRECTION_SOUTH;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "bossHint6" : Plays after beating the seventh boss, the front gate guard, and tells the player to return to */
    /* the headmaster, the final boss. */
    script = bossHintTemplate; /* Begin by copying the template. */
    script.name = "bossHint6";
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "The headmaster wants to talk with you.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK;
    action.stringVal = "rival";
    action.vecVal = {/* x: */ 28, /* y: */ 60}; /* Tile (28, 60) of 1f_hall.tmx. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN;
    action.stringVal = "rival";
    action.intVal = DIRECTION_NORTH;
    script.actions.push(action);
    sScripts[script.name] = script;
}

static void _PopulateSideQuestScripts(void)
{
    /* Variables reused to construct cutscene scripts and their series of actions. */
    CutsceneScript script = CUTSCENESCRIPT_INIT;
    CutsceneAction action = CUTSCENEACTION_INIT;

    /******************************************************************************************************************/
    /* Pigtail side quest.                                                                                            */

    /* "pigtailSideQuestFirstSend" : Starts the pigtail side quest when speaking to the pigtail girl in the library. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "pigtailSideQuestFirstSend";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Will you deliver this love letter to a boy I have a crush on?";
    script.actions.push(action);
    action.stringVal = "I think he's near the first floor directory.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_PIGTAIL_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "pigtailSideQuestSecondSend" : Continues the pigtail side quest when speaking to the pigtail girl. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "pigtailSideQuestSecondSend";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Will you deliver this love letter to a boy I have a crush on?";
    script.actions.push(action);
    action.stringVal = "I think he went somewhere to nap.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_PIGTAIL_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "pigtailSideQuestThirdSend" : Continues the pigtail side quest when speaking to the pigtail girl. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "pigtailSideQuestThirdSend";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Will you deliver this love letter to a boy I have a crush on?";
    script.actions.push(action);
    action.stringVal = "I think he was invited to some kind of celebration.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_PIGTAIL_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "pigtailSideQuestFourthSend" : Continues the pigtail side quest when speaking to the pigtail girl. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "pigtailSideQuestFourthSend";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Will you deliver this love letter to a boy I have a crush on?";
    script.actions.push(action);
    action.stringVal = "I think he's deep in the forest.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_PIGTAIL_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "pigtailSideQuestFinish" : Finishes the pigtail side quest and rewards the player with a unique card. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "pigtailSideQuestFinish";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Thanks for delivering my letters. Please accept this card.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADD_CARD;
    action.intVal = 105; /* Card ID 105. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_PIGTAIL_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "pigtailSideQuestLostAndFound" : Rewards the player with a unique card again if it has been lost. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "pigtailSideQuestLostAndFound";
    script.isOneOff = false;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Thanks for delivering my letters. Please accept this card.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADD_CARD;
    action.intVal = 105; /* Card ID 105. */
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "pigtailSideQuestFirstDelivery" : Continues the pigtail side quest when speaking to the pigtail boy. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "pigtailSideQuestFirstDelivery";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "A love letter? What? Who? A girl with pigtails? Well, I guess I can read it...";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_PIGTAIL_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "pigtailSideQuestSecondDelivery" : Continues the pigtail side quest when speaking to hte pigtail boy. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "pigtailSideQuestSecondDelivery";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Another letter? The first one was nice. I'll read it. Let her know for me.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_PIGTAIL_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "pigtailSideQuestThirdDelivery" : Continues the pigtail side quest when speaking to hte pigtail boy. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "pigtailSideQuestThirdDelivery";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "I'm starting to look forward to these letters. Thanks.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_PIGTAIL_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "pigtailSideQuestFourthDelivery" : Continues the pigtail side quest when speaking to hte pigtail boy. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "pigtailSideQuestFourthDelivery";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Alright, I've decided. I'm going to read this and then talk to her.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_PIGTAIL_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /******************************************************************************************************************/
    /* Card club side quest.                                                                                          */

    /* "cardClubWinJack" : Begins the card club side quest after the player beats Jack. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "cardClubWinJack";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "I'm the Card Club's Jack. You appear to be a worthy opponent.";
    script.actions.push(action);
    action.stringVal = "If you love cards as much as us, challenge the other Card Club members. There are seven "
        "others.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_CARD_CLUB_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "cardClubWinJoker" : Continues the card club side quest after the player beats Joker. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "cardClubWinJoker";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "There are still six of us left.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_CARD_CLUB_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "cardClubWinClub" : Continues the card club side quest after the player beats Club. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "cardClubWinClub";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "There are still five of us left.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_CARD_CLUB_QUEST;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_SPAWN;
    action.stringVal = "ccDiamond"; /* Spawn card club member ccDiamond, the next opponent in the side quest. Without */
                                    /* this, the player would need to leave and re-enter the map. That's annoying. */
    action.vecVal = {/* x: */ 29, /* y: */ 46}; /* Tile (29, 46) of 1f_hall.tmx. */
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "cardClubWinDiamond" : Continues the card club side quest after the player beats Diamond. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "cardClubWinDiamond";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "There are still four of us left.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_CARD_CLUB_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "cardClubWinSpade" : Continues the card club side quest after the player beats Spade. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "cardClubWinSpade";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "There are still three of us left.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_CARD_CLUB_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "cardClubWinQueen" : Continues the card club side quest after the player beats Queen. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "cardClubWinQueen";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "There are still two of us left.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_CARD_CLUB_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "cardClubWinKing" : Continues the card club side quest after the player beats King. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "cardClubWinKing";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "There is still one of us left.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_CARD_CLUB_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "cardClubWinMasterKing" : Finishes the card club side quest after the player beats Master King. Rewrads the */
    /* player with a unique card. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "cardClubWinMasterKing";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Wow, all of us lost, huh? Here, you've earned this.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADD_CARD;
    action.intVal = 106; /* Card ID 106. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_CARD_CLUB_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "cardClubSideQuestLostAndFound" : Rewards the player with a unique card again if it has been lost. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "cardClubSideQuestLostAndFound";
    script.isOneOff = false;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Wow, all of us lost, huh? Here, you've earned this.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADD_CARD;
    action.intVal = 106; /* Card ID 106. */
    script.actions.push(action);
    sScripts[script.name] = script;

    /******************************************************************************************************************/
    /* Hot dog side quest.                                                                                            */

    /* "hotDogQuiz0" : Starts or restarts the hot dog side quest. The player is asked an easy yes/no question. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "hotDogQuiz0";
    script.isOneOff = false;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Quiz time!";
    script.actions.push(action);
    action.stringVal = "Get it right, and get my friends' quizzes right, and we'll give you something.";
    script.actions.push(action);
    /* Ask the player an easy question. The correct answer is "YES" and will branch to a cutscene saying such. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH_BRANCH;
    action.stringVal = "Jupiter is the largest planet in our solar system.";
    action.branches[CUTSCENE_BRANCH_YES] = "hotDogQuizRight";
    action.branches[CUTSCENE_BRANCH_NO] = "hotDogQuiz0Wrong";
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "hotDogQuiz0Wrong" : "hotDogQuiz0" branches to this cutscene when the player answers incorrectly. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "hotDogQuiz0Wrong";
    script.isOneOff = false;
    /* Tell the player he or she made the wrong choice. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Sorry! Bad call!";
    script.actions.push(action);
    /* Unlike the other hot dog side quest cutscenes, there's no need to reset the side quest's chapter because it is */
    /* already at its initial value, "unstarted." */
    sScripts[script.name] = script;

    /* "hotDogQuiz1" : Second quiz in the hot dog side quest. The player is asked a medium-difficulty yes/no */
    /* question. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "hotDogQuiz1";
    script.isOneOff = false;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Quiz time!";
    script.actions.push(action);
    action.stringVal = "Get it right, and get my friends' quizzes right, and we'll give you something.";
    script.actions.push(action);
    /* Ask the player a medium-difficulty question. The correct answer is "NO" and will branch to a cutscene saying */
    /* such. If "YES", the wrong answer, is chosen then the hot dog side quest chapter is returned to "unstarted." */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH_BRANCH;
    action.stringVal = "A byte is defined as a group of eight bits.";
    action.branches[CUTSCENE_BRANCH_YES] = "hotDogQuizWrong";
    action.branches[CUTSCENE_BRANCH_NO] = "hotDogQuizRight";
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "hotDogQuiz2" : Third quiz in the hot dog side quest. The player is asked a hard yes/no question. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "hotDogQuiz2";
    script.isOneOff = false;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Quiz time!";
    script.actions.push(action);
    action.stringVal = "Get it right, and get my friends' quizzes right, and we'll give you something.";
    script.actions.push(action);
    /* Ask the player a hard question. The correct answer is "NO" and will branch to a cutscene saying such. If */
    /* "YES", the wrong answer, is chosen then the hot dog side quest chapter is returned to "unstarted." */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH_BRANCH;
    action.stringVal = "The fourth-order derivative of sine is negative sine.";
    action.branches[CUTSCENE_BRANCH_YES] = "hotDogQuizWrong";
    action.branches[CUTSCENE_BRANCH_NO] = "hotDogQuizRight";
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "hotDogQuiz3" : Fourth and final quiz in the hot dog side quest. The player is asked a very hard yes/no */
    /* question. Getting this last one right rewards the player with a unique card. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "hotDogQuiz3";
    script.isOneOff = false;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Quiz time!";
    script.actions.push(action);
    action.stringVal = "Get it right and we'll give you something.";
    script.actions.push(action);
    /* Ask the player a very hard question. The correct answer is "YES" and will branch to a cutscene saying such. If */
    /* "NO", the wrong answer, is chosen then the hot dog side quest chapter is returned to "unstarted." */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH_BRANCH;
    action.stringVal = "Every three-dimensional rotation is represented by two quaternions.";
    action.branches[CUTSCENE_BRANCH_YES] = "hotDogQuiz3Right";
    action.branches[CUTSCENE_BRANCH_NO] = "hotDogQuizWrong";
    script.actions.push(action);
    sScripts[script.name] = script;

    /* hotDogQuiz3Right" : "hotDogQuiz3" branches to this cutscene if the player answers correctly. As a reward for */
    /* completing the hot dog side quest, this cutscene adds a unique card to the player's deck. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "hotDogQuiz3Right";
    script.isOneOff = false;
    /* Tell the player he or she chose the correct answer. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "You're absolutely correct!";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADD_CARD;
    action.intVal = 103; /* Card ID 103. */
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_HOT_DOG_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "hotDogSideQuestLostAndFound" : Rewards the player with a unique card again if it has been lost. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "hotDogSideQuestLostAndFound";
    script.isOneOff = false;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADD_CARD;
    action.intVal = 103; /* Card ID 103. */
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "hotDogQuizRight" : The first, second, or third hot dog side quest quiz cutscenes branch to this cutscene when */
    /* the player answers correctly. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "hotDogQuizRight";
    script.isOneOff = false;
    /* Tell the player he or she chose the correct answer and suggest that the player talk to another hot dog fan. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "You're absolutely correct!";
    script.actions.push(action);
    action.stringVal = "My friends have quizzes for you too.";
    script.actions.push(action);
    /* Increment the hot dog side quest chapter. The other hot dog fans in the cafeteria have similar cutscenes that */
    /* are triggered by specific chapters. The next quiz will now trigger when the player talks to the next fan. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADVANCE_HOT_DOG_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "hotDogQuizWrong" : The second, third, or fourth hot dog side quest quiz cutscenes branch to this cutscene */
    /* when the player answers incorrectly. */
    /* This cutscene begins just like "hotDogQuiz0Wrong" but has two more actions. */
    script = sScripts["hotDogQuiz0Wrong"];
    script.name = "hotDogQuizWrong";
    /* Tell the player that he or she needs to return to the first quiz. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Now you have to start over. Go take the first quiz again.";
    script.actions.push(action);
    /* Reset the hot dog side quest's chapter back to "unstarted." The player needs to start over. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_RESET_HOT_DOG_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;
}

static void _PopulateTutorialScripts(void)
{
    /* Variables reused to construct cutscene scripts and their series of actions. */
    CutsceneScript script = CUTSCENESCRIPT_INIT;
    CutsceneAction action = CUTSCENEACTION_INIT;

    /* "tutorialOverworld" : An NPC standing by the elevator on the second floor explains cards, the tutorial, and */
    /* gives the player a starter deck. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "tutorialOverworld";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    /* Show a '!' above the NPC for half a second. */
    action.op = CUTSCENE_OPCODE_OVERWORLD_THOUGHT;
    action.stringVal = "tutorialGuy";
    action.floatVal = 0.5f;
    script.actions.push(action);
    /* Turn the player and NPC toward each other. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_FACE_EACH_OTHER;
    action.stringVal = "tutorialGuy"; /* The NPC to turn towards the player. */
    script.actions.push(action);
    /* Have the NPC explain the basics about this video game and card game within it. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Oh, hey, would you like to have these?";
    script.actions.push(action);
    action.stringVal = "My brother gave me these cards but they're really not my thing. You can have them if you'd "
        "like.";
    script.actions.push(action);
    action.stringVal = "What? How do you play a card game?";
    script.actions.push(action);
    action.stringVal = "Hmmm, I think it'd be best to look at the card game explanation in the Tutorial. I don't know "
        "much about it, really.";
    script.actions.push(action);
    action.stringVal = "If you want to play cards with someone, talk to them with the Challenge button or right-click. "
        "Everyone is a card player.";
    script.actions.push(action);
    /* Give the player his/her first seven cards. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADD_CARD;
    action.intVal = 0;
    script.actions.push(action);
    action.intVal = 1;
    script.actions.push(action);
    action.intVal = 3;
    script.actions.push(action);
    action.intVal = 5;
    script.actions.push(action);
    action.intVal = 6;
    script.actions.push(action);
    action.intVal = 7;
    script.actions.push(action);
    action.intVal = 9;
    script.actions.push(action);
    /* Tell the user about the seven cards. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "(Received 7 cards.)";
    script.actions.push(action);
    /* Advance the main question. */
    action.op = CUTSCENE_OPCODE_ADVANCE_MAIN_QUEST;
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "tutorialCards" : Tutorial taking place in the cards screen that shows all three phases of a card game with */
    /* rule explanations. Can be played any time from the "TUTORIAL" item in the overworld menu. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "tutorialCards";
    script.isOneOff = false;
    /***** Pre-game *****/
    /* Set the cards screen's subscreen to its pre-game one. This also puts it in demonstration (tutorial) mode. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_SET_SUBSCREEN;
    action.intVal = SUBSCREEN_PREGAME;
    script.actions.push(action);
    /* Explain the hand selection that happens in the pre-game phase. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Games involve 2 players, each holding 5 cards. You start by choosing your cards.";
    action.boolVal = true; /* Put the speech bubble at the top of the screen to make the deck widget easier to see. */
    script.actions.push(action);
    /* Show five cards being chosen. These cards may or may not be in the player's deck. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_SELECT_CARD;
    action.intVal = TUTORIAL_CUTSCENE_PLAYER_CARD_ID_0;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SLEEP;
    action.floatVal = 0.2f;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_SELECT_CARD;
    action.intVal = TUTORIAL_CUTSCENE_PLAYER_CARD_ID_1;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SLEEP;
    action.floatVal = 0.2f;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_SELECT_CARD;
    action.intVal = TUTORIAL_CUTSCENE_PLAYER_CARD_ID_2;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SLEEP;
    action.floatVal = 0.2f;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_SELECT_CARD;
    action.intVal = TUTORIAL_CUTSCENE_PLAYER_CARD_ID_3;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SLEEP;
    action.floatVal = 0.2f;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_SELECT_CARD;
    action.intVal = TUTORIAL_CUTSCENE_PLAYER_CARD_ID_4;
    script.actions.push(action);
    /* Explain the exception to hand selection: the random rule. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "However, if the Random rule is enabled, cards are randomly chosen from your deck instead.";
    script.actions.push(action);
    /***** In-game *****/
    /* Set the cards screen's subscreen to its in-game one. This also puts it in demonstration (tutorial) mode. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_SET_SUBSCREEN;
    action.intVal = SUBSCREEN_INGAME;
    script.actions.push(action);
    /* Explain card and slot selections. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Each turn, you or your opponent will select 1 card from a hand of 5.";
    script.actions.push(action);
    action.stringVal = "With a card selected, a slot on the board is selected.";
    script.actions.push(action);
    /***** Rank rule *****/
    /* Place an opponent card on the board to be flipped. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR;
    action.intVal = PARTICIPANT_OPPONENT;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_PLAY_CARD;
    action.intVal = 0; /* Index of the card to play. */
    action.vecVal = {/* x: */ 1, /* y: */ 1}; /* Board slot. This is the center one. */
    action.boolVal = false; /* Indicate this is the opponent's turn, not the player's. */
    script.actions.push(action);
    /* Explain the Rank rule. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR;
    action.intVal = PARTICIPANT_PLAYER;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "When a card is placed on the board, it may flip the cards it touches.";
    script.actions.push(action);
    action.stringVal = "The ranks (numbers) facing each other are compared. If the your card's is greater than the "
        "opponent's, the other card becomes yours. You get 1 point and the opponent loses 1.";
    script.actions.push(action);
    /* Play a player card to flip the first card by the Rank rule. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_PLAY_CARD;
    action.intVal = 0; /* Index of the card to play. */
    action.vecVal = {/* x: */ 2, /* y: */ 1}; /* Board slot. Right of the center. */
    action.boolVal = true; /* Indicate this is the player's turn, not the opponent's. */
    script.actions.push(action);
    /* Elaborate on the mandatory vs. optional nature of rules. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "This Rank rule is always on. All other rules are optional.";
    script.actions.push(action);
    action.stringVal = "However, some opponents can ignore your settings and forcibly enable a rule.";
    script.actions.push(action);
    /***** Elemental rule *****/
    /* Reset the game to clear the board and return cards to the hands. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_RESET_GAME;
    script.actions.push(action);
    /* Begin explaining the Elemental rule. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "The Elemental rule compares a card's element with the board's.";
    script.actions.push(action);
    /* Place an opponent card on the board in the top-left slot. This card and slot both have a lightning element. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR;
    action.intVal = PARTICIPANT_OPPONENT;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_PLAY_CARD;
    action.intVal = 0; /* Index of the card to play. Bottom rank is 4. Will be boosted to 5. */
    action.vecVal = {/* x: */ 0, /* y: */ 0}; /* Board slot. This is the top-left one. */
    action.boolVal = false; /* Indicate this is the opponent's turn, not the player's. */
    script.actions.push(action);
    /* Finish explaining the Elemental rule. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR;
    action.intVal = PARTICIPANT_PLAYER;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "If the elements match, the card's ranks increase by one. If not, they decrease by one. The "
        "icon on the bottom-left shows which.";
    script.actions.push(action);
    /* Play a player card below the opponent's. Without the elemental boost on the opponent's, it would be flipped. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_PLAY_CARD;
    action.intVal = 1; /* Index of the card to play. Top rank is 5. */
    action.vecVal = {/* x: */ 0, /* y: */ 1}; /* Board slot. This is the center-left one. */
    action.boolVal = true; /* Indicate this is the player's turn, not the opponent's. */
    script.actions.push(action);
    /* Elaborate on the importance of the board's element. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Nothing happens if the board slot lacks an element.";
    script.actions.push(action);
    /***** Plus rule *****/
    /* Reset the game to clear the board and return cards to the hands. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_RESET_GAME;
    script.actions.push(action);
    /* Place two opponent cards on the board. These particular cards and slots make them susceptible to being flipped */
    /* by the Plus rule due to a card in the player's hand having just the right ranks. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR;
    action.intVal = PARTICIPANT_OPPONENT;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_PLAY_CARD;
    action.intVal = 1; /* Index of the card to play. Bottom rank is 4. */
    action.vecVal = {/* x: */ 1, /* y: */ 0}; /* Board slot. This is the top-center slot. */
    action.boolVal = false; /* Indicate this is the opponent's turn, not the player's. */
    script.actions.push(action);
    action.intVal = 3; /* Index of the card to play. Right rank is 1. */
    action.vecVal = {/* x: */ 0, /* y: */ 1}; /* Board slot. This is the center-left slot. */
    script.actions.push(action);
    /* Explain the Plus rule. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR;
    action.intVal = PARTICIPANT_PLAYER;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "The Plus rule adds adjacent ranks. If their sums are the same, both cards become yours.";
    script.actions.push(action);
    /* Play a player card between the opponent's. The adjacent ranks have the same sum so the Plus rule flips both. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_PLAY_CARD;
    action.intVal = 4; /* Index of the card to play. Left rank is 5 and top rank is 2. */
    action.vecVal = {/* x: */ 1, /* y: */ 1}; /* Board slot. This is the center one. */
    action.boolVal = true; /* Indicate this is the player's turn, not the opponent's. */
    script.actions.push(action);
    /* Elaborate on the Plus rule in two ways. 1) Explicitly identify the ranks and their sums. 2) Note this applies */
    /* even if one of the touching card is the player's. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Here, 5 + 1 and 2 + 4 have the same sum.";
    script.actions.push(action);
    action.stringVal = "The Plus rule still applies even if only 1 of the adjacent cards is yours.";
    script.actions.push(action);
    /***** Same rule *****/
    /* Reset the game to clear the board and return cards to the hands. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_RESET_GAME;
    script.actions.push(action);
    /* Place two opponent cards on the board. These particular cards and slots make them susceptible to being flipped */
    /* by the Same rule due to a card in the player's hand having just the right ranks. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR;
    action.intVal = PARTICIPANT_OPPONENT;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_PLAY_CARD;
    action.intVal = 3; /* Index of the card to play. Bottom rank is 6. */
    action.vecVal = {/* x: */ 1, /* y: */ 0}; /* Board slot. This is the top-center slot. */
    action.boolVal = false; /* Indicate this is the opponent's turn, not the player's. */
    script.actions.push(action);
    action.intVal = 4; /* Index of the card to play. Right rank is 2. */
    action.vecVal = {/* x: */ 0, /* y: */ 1}; /* Board slot. This is the center-left slot. */
    script.actions.push(action);
    /* Explain the Same rule. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR;
    action.intVal = PARTICIPANT_PLAYER;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "The Same rule compares adjacent ranks. If the ranks facing each other are the same, both cards "
        "become yours.";
    script.actions.push(action);
    /* Play a player card between the opponent's. The adjacent ranks are the same so the Same rule flips both. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_PLAY_CARD;
    action.intVal = 3; /* Index of the card to play. Left rank is 2 and top rank is 6. */
    action.vecVal = {/* x: */ 1, /* y: */ 1}; /* Board slot. This is the center one. */
    action.boolVal = true; /* Indicate this is the player's turn, not the opponent's. */
    script.actions.push(action);
    /* Elaborate on the Same rule in two ways. 1) Explicitly identify the ranks. 2) Note this applies even if one of */
    /* the touching card is the player's. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Here, 2 is facing 2 and 6 is facing 6.";
    script.actions.push(action);
    action.stringVal = "The Same rule still applies even if only 1 of the adjacent cards is yours.";
    script.actions.push(action);
    /***** Same Wall rule *****/
    /* Reset the game to clear the board and return cards to the hands. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_RESET_GAME;
    script.actions.push(action);
    /* Place a player card on the board. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR;
    action.intVal = PARTICIPANT_PLAYER;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_PLAY_CARD;
    action.intVal = 4; /* Index of the card to play. Top rank is 2. */
    action.vecVal = {/* x: */ 2, /* y: */ 1}; /* Board slot. This is the center-right one. */
    action.boolVal = true; /* Indicate this is the player's turn, not the opponent's. */
    script.actions.push(action);
    /* Explain the Same Wall rule. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR;
    action.intVal = PARTICIPANT_OPPONENT;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "The Same Wall rule extends the Same rule by treating the wall/edge of the board as an A rank.";
    script.actions.push(action);
    /* Play an opponent card above the player's. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_PLAY_CARD;
    action.intVal = 2; /* Index of the card to play. Bottom rank is 2 and right rank is A. */
    action.vecVal = {/* x: */ 2, /* y: */ 0}; /* Board slot. This is the top-right one. */
    action.boolVal = false; /* Indicate this is the opponent's turn, not the player's. */
    script.actions.push(action);
    /* Elaborate on the Same Wall rule by explicitly identifying the ranks involved. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Here, 2 is facing 2 and A is facing the wall which is treated as an A rank.";
    script.actions.push(action);
    /***** Combo rule *****/
    /* Reset the game to clear the board and return cards to the hands. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_RESET_GAME;
    script.actions.push(action);
    /* Place three opponent cards on the board. Two will be susceptible to the Same rule and the third will be */
    /* adjacent to one of them with a lower rank. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR;
    action.intVal = PARTICIPANT_OPPONENT;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_PLAY_CARD;
    action.intVal = 0; /* Index of the card to play. Left rank is 4. */
    action.vecVal = {/* x: */ 2, /* y: */ 0}; /* Board slot. This is the top-right one. */
    action.boolVal = false; /* Indicate this is the opponent's turn, not the player's. */
    script.actions.push(action);
    action.intVal = 1; /* Index of the card to play. Right rank is 5. */
    action.vecVal = {/* x: */ 0, /* y: */ 1}; /* Board slot. This is the center-left one. */
    script.actions.push(action);
    action.intVal = 2; /* Index of the card to play. Bottom rank is 2 and right rank is A. */
    action.vecVal = {/* x: */ 1, /* y: */ 0}; /* Board slot. This is the top-center one. */
    script.actions.push(action);
    /* Explain the Combo rule. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_ANIMATE_AVATAR;
    action.intVal = PARTICIPANT_PLAYER;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "The Combo rule causes a flip by the Plus, Same, or Same Wall rule to become its own play.";
    script.actions.push(action);
    /* Play a player card between the opponent's two cards susceptible to the Same rule. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_PLAY_CARD;
    action.intVal = 4; /* Index of the card to play. Left rank is 5 and top rank is 2. */
    action.vecVal = {/* x: */ 1, /* y: */ 1}; /* Board slot. This is the center one. */
    action.boolVal = true; /* Indicate this is the player's turn, not the opponent's. */
    script.actions.push(action);
    /* Elaborate on the Combo rule by explaining the chained nature of the Combo rule. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Here, 2 cards were flipped by the Same rule. The top card then flipped another card by the "
        "Rank rule.";
    script.actions.push(action);
    /***** Sudden Death rule *****/
    /* Reset the game to clear the board and return cards to the hands. This time just to remove distractions. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_RESET_GAME;
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Finally, the Sudden Death rule causes the game to continue until there is a winner. If a game "
        "ends in a draw, it restarts.";
    script.actions.push(action);
    action.stringVal = "However, the game doesn't restart with the same hands. The cards you and your opponent owned "
        "at the end of the previous round will become your hands.";
    script.actions.push(action);
    /***** Post-game *****/
    /* Set the cards screen's subscreen to its post-game one. This also puts it in demonstration (tutorial) mode. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_SET_SUBSCREEN;
    action.intVal = SUBSCREEN_POSTGAME;
    script.actions.push(action);
    /* Explain the taking of a card that takes place in the post-game subscreen. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "If the game doesn't end in a draw, the winner may choose to take 1 card from the loser.";
    script.actions.push(action);
    /* Take a take from one of the hands. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_CARDS_TAKE_CARD;
    action.intVal = 2; /* Index of the card to take. This is the one with the 'A' rank. */
    action.boolVal = false; /* Indicate the card is being taken from the opponent's hand, not the player's. */
    script.actions.push(action);
    /* Explain the return to the overworld. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "After this, or if there was a draw, you will be returned to the overworld.";
    script.actions.push(action);
    sScripts[script.name] = script;
}

static void _PopulateUncategorizedScripts(void)
{
    /* Variables reused to construct cutscene scripts and their series of actions. */
    CutsceneScript script = CUTSCENESCRIPT_INIT;
    CutsceneAction action = CUTSCENEACTION_INIT;

    /* "caveCardReward" : A guy gost lost in the cave adjacent to the dormitory and rewards you for finding him. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "caveCardReward";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Thanks for finding me! I saw the route you took to get here and think I can find my way out "
        "now.";
    script.actions.push(action);
    action.stringVal = "Let me repay you. Here, you can have this card.";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADD_CARD;
    action.intVal = 107; /* Card ID 107. */
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "trashCanMan" : A student hiding in a trash can to avoid the gom- er, an exam. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "trashCanMan";
    script.isOneOff = true;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Hey you! You've been here for quite a while now!";
    script.actions.push(action);
    action.stringVal = "Can you leave? I don't want to draw attention to myself.";
    script.actions.push(action);
    action.stringVal = "I have a field exam that I'm not ready for.";
    script.actions.push(action);
    action.stringVal = "But I have a strategy, if I hide inside here the instructor won't find me.";
    script.actions.push(action);
    action.stringVal = "I've been hiding for six hours now. So leave and don't tell anyone I'm here!";
    script.actions.push(action);
    action.stringVal = "Take this card and go!";
    script.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_ADD_CARD;
    action.intVal = 108; /* Card ID 108. */
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "underTheTruck" : A legendary monster is hiding under a truck in the parking lot and makes a noise. */
    script = CUTSCENESCRIPT_INIT;
    script.name = "underTheTruck";
    script.isOneOff = false;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Myuu!";
    script.actions.push(action);
    sScripts[script.name] = script;

    /******************************************************************************************************************/
    /* Contrived "thirsty guard" cutscene(s) that keep the player from crossing the reception gate.                   */

    /* Characters south of the reception gate, reception.tmx, have relatively high card levels so the player is kept */
    /* from from them until later in the main quest. However, this cutscene isn't really part of said quest itself. */
    /* We'll create a template for these cutscenes because they're nearly identical and differ only in the tile they */
    /* force the player to walk to at the end. */
    CutsceneScript thirstyGuardTemplate = CUTSCENESCRIPT_INIT;
    thirstyGuardTemplate.isOneOff = false;
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN; /* Turn east to face the player. */
    action.stringVal = "receptionGuard";
    action.intVal = DIRECTION_EAST;
    thirstyGuardTemplate.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_THOUGHT; /* Show a '!' above the reception guard for a second. */
    action.stringVal = "receptionGuard"; /* NPC that will have a '!' thought bubble. */
    action.floatVal = 0.5f; /* Time in seconds. */
    thirstyGuardTemplate.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_SPEECH;
    action.stringVal = "Sorry but you don't have permission to pass through here.";
    thirstyGuardTemplate.actions.push(action);
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_TURN; /* Return to facing west, this NPC's original direction. */
    action.stringVal = "receptionGuard";
    action.intVal = DIRECTION_WEST;
    thirstyGuardTemplate.actions.push(action);
    /* Finally, partially configure the action to walk the player. The tile must be assigned for each cutscene. */
    action = CUTSCENEACTION_INIT;
    action.op = CUTSCENE_OPCODE_OVERWORLD_WALK;
    /* By not specifying a name with 'stringVal', the player will be walked. */

    /* "thirstyGuard0" : Forces the player to walk away from the promande/front gate when not allowed there.  */
    script = thirstyGuardTemplate; /* Begin by copying the template. */
    script.name = "thirstyGuard0";
    action.vecVal = {/* x: */ 2, /* y: */ 3}; /* Tile (2, 3) of reception.tmx. */
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "thirstyGuard1" : Forces the player to walk away from the promande/front gate when not allowed there.  */
    script = thirstyGuardTemplate; /* Begin by copying the template. */
    script.name = "thirstyGuard1";
    action.vecVal = {/* x: */ 3, /* y: */ 3}; /* Tile (3, 3) of reception.tmx. */
    script.actions.push(action);
    sScripts[script.name] = script;

    /* "thirstyGuard2" : Forces the player to walk away from the promande/front gate when not allowed there.  */
    script = thirstyGuardTemplate; /* Begin by copying the template. */
    script.name = "thirstyGuard2";
    action.vecVal = {/* x: */ 4, /* y: */ 3}; /* Tile (4, 3) of reception.tmx. */
    script.actions.push(action);
    sScripts[script.name] = script;
}
