/**
 * @file character.hpp
 * @brief Declarations of character models and views.
 */

#ifndef _CHARACTER_HPP_
#define _CHARACTER_HPP_

#include <string> /* std::string */
#include <utility> /* std::pair */
#include <vector> /* std::vector */

using std::pair;
using std::string;
using std::vector;

#include "raylib.h"

#include "common.hpp"
#include "save.hpp"
#include "ui.hpp"

/** @brief Create instances of non-player characters. To be called when the program starts up. */
extern void InitCharacters(void);

/** @brief Load character graphics. To be called when the program is starting up. Requires an OpenGL context. */
extern void LoadCharacters(void);

/** @brief Unload character graphics. To be called when the program is shutting down. Requires an OpenGL context. */
extern void UnloadCharacters(void);

/** @brief Possible movement states of a character: standing still, slowly walking, or quickly running. */
enum
{
    CHARACTER_STATE_IDLE = 0, /**< The character is standling still. Its position is not changing at all. */
    CHARACTER_STATE_WALK, /**< The character is moving from one tile to another at a low speed. */
    CHARACTER_STATE_RUN /**< The character is moving from one tile to another at a high speed. */
};

/**
 * @brief Model of a single character.
 *
 * @details This model meets the requirements for the player character and some for a non-player character (NPC). Due to
 * that, there is another class for NPCs that inherits from this one.
 */
class Character
{
public:
    string name; /**< Unique identifier. Ideally descriptive. Not displayed to the user. */
    int textureIndex; /**< Index of this character's sprite sheet in the texture with all character sprite sheets. */
    int state; /**< Movement-related state: idle, walking, or running. */
    Rectangle rect; /**< Position and size of the character. Accurate to a pixel, not a map tile. */
    Vector2i tile; /**< The tile in a map the character is standing on. When walking, this changes once the character
                        reaches the center of its destination tile.*/
    int direction; /**< Direction the character is facing or walking. */
    Vector2 velocity; /**< Velocity vector representing walking, or running, speed. */

    /** @brief Default and primary constructor. */
    Character(void);

    /** @brief Empty virtual destructor. Provides defiend "delete" behavior for child classes. */
    virtual ~Character(void);

    /**
     * @brief Get the tile (column and row) the character is looking at.
     *
     * @details Get the tile immediately in front of the the character. This tile will be adjacent to the chracter and
     * in the direction the character is facing.
     *
     * @return A tile adjacent to the character it is looking at.
     */
    Vector2i GetLookedAtTile(void) const;

    /**
     * @brief Gets a boolean indicate, if `true`, that this character is walking or running.
     * @return `true` if this character is either walking or running, or `false` if this character is idle.
     */
    bool IsMoving(void) const;
};

class Map; /* Forward declaration. */

/**
 * @brief Model of a single NPC.
 * 
 * @details This model extends the generic character model to add properties and functions needed for Non-Player
 * Characters (NPCs). About half of the NPC-specific properties are determined by its ID (texture, difficulty, available
 * cards, etc.). Another half are determined by its metadata in a map (home tile, if it walks around, etc.).
 */
class NonPlayerCharacter : public Character
{
public:
    /* Properties that depend solely on the NPC's name/ID. */
    int difficulty; /**< Card playing skill. Basically: easy, medium, or hard. */
    int minCardLevelOverride; /**< If 1+, the (inclusive) lower level of cards this NPC may select for a card game. */
    int maxCardLevelOverride; /**< If 1+, the (inclusive) upper level of cards this NPC may select for a card game. */
    int uniqueCardId; /**< An ID of a one-of-a-kind, level 8+ card this NPC carries, or -1 if it carries none. */
    int ruleFlagsOverrides; /**< Bit flags that forcibly enable specific card rules. For use with bosses only. */

    /* Properties derived from maps. */
    Condition condition; /**< Condition(s) under which the NPC may or should appear in the map. */
    Vector2i home; /**< The home, or origin, tile. Where the NPC spawns and the point it roams around, if roaming. */
    int roamDistanceInTiles; /**< If roaming, the distance in tiles on either axis the NPC may walk from its home. */
    bool isRoaming; /**< When true, causes this NPC to occasionally walk around the map. */
    bool isTurning; /**< When true, causes this NPC to occasionally look in other directions while standing still. */
    float actionStopwatchInSeconds; /**< Cumuluative time in seconds since the last action began. */
    float actionDelayInSeconds; /**< Randomized time between new actions (turning or roaming). */

    /** @brief Default constructor. Constructs a valid, but incomplete, NPC. Exists solely for initialization. */
    NonPlayerCharacter(void);

    /**
     * @brief Parameterized constructor. Constructs a NonPlayerCharacter with the given name and texture index.
     * @param name The NPC's unique name, or ID.
     * @param textureIndex Index of this NPC's sprite sheet in the texture with all character sprite sheets.
     * @param difficulty The NPC's difficulty when challenge in a card game. Basically: easy, medium or hard.
     */
    NonPlayerCharacter(const string& name, int textureIndex, int difficulty);

    /**
     * @brief Advance this NPC by turning or walking after an appropriate amount of time.
     * @param mapPtr [Semi-optional] Pointer to the Map model instance this NPC is in. Required if the player is
     * configured to roam.
     */
    bool Step(Map* mapPtr = nullptr);

    /**
     * @brief Gets chat dialogue(s) to be spoken to the player.
     *
     * @details Gets the most appropriate chat dialogue to be displayed as speech. For conditional chat dialogues, the
     * conditions are evaluated at the time this function is called.
     *
     * @return A non-empty collection of strings to be displayed as speech of this NPC.
     */
    vector<string> GetDialogues(void) const;

    /**
     * @brief Gets the name of a cutscene to play when the player speaks to the NPC, if any.
     *
     * @details Try to get the name of a cutscene triggered by chatting with this NPC by evaluating cutscenes'
     * conditions at the time of the call.
     *
     * @param[out] outNamePtr Pointer to a string to be assigned with the name of a cutscene to be played.
     */
    bool TryGetChatCutscene(string* outNamePtr) const;

    /**
     * @brief Get the name of a cutscene to play when the player beats this NPC in a card game, if any.
     *
     * @details Tries to get the name of a cutscene triggered by winning a card game with this NPC by evaluating
     * cutscenes' conditions at the time of the call.
     *
     * @param[out] outNamePtr Pointer to a string to be assigned with the name of a cutscene to be played.
     */
    bool TryGetWinCutscene(string* outNamePtr) const;

    /**
     * @brief Gets a dummy NPC.
     *
     * @details Gets a dummy non-player character (NPC). Intended for use in development but also works as a fallback.
     * This dummy uses default values (level one cards, no dialogue, etc.) but is assigned with the development NPC's
     * texture causing it to look out-of-place.
     *
     * @return A minimal NPC model that takes up space but otherwise does not function.
     */
    static NonPlayerCharacter Dummy(void);

    /**
     * @brief Adds a dialogue, or a series of 1+ messages, for the NPC to speak under the given condition.
     * @param condition A condition that must be met for the associated messages to be spoken.
     * @param dialogue One or more messages the NPC may say to the player character.
     */
    void AddDialogue(const Condition& condition, const vector<string>& dialogue);

    /**
     * @brief Adds a cutscene, by its name, to be triggered when chatting with the NPC under the given condition.
     * @param condition A condition that must be met for the given cutscene to play.
     * @param cutsceneName Unique name of the cutscene to play when the given condition is met.
     */
    void AddChatCutscene(const Condition& condition, const string& cutsceneName);

    /**
     * @brief Adds a cutscene, by its name, to play when the player beats the NPC and the given condition is met.
     * @param condition A condition that must be met for the given cutscene to play.
     * @param cutsceneName Unique name of the cutscene to play when the given condition is met.
     */
    void AddWinCutscene(const Condition& condition, const string& cutsceneName);

private:
    vector<pair<Condition, vector<string>>> _dialogues; /**< Messages the NPC may say to the player. */
    vector<pair<Condition, string>> _chatCutscenes; /**< Cutscenes potentially played when talking to the NPC. */
    vector<pair<Condition, string>> _winCutscenes; /**< Cutscenes potentially played when the NPC loses a card game. */
};

/** @brief Visual representation of a character. */
class CharacterView
{
public:
    int state; /**< Movement-related state: idle, walking, or running. */
    int direction; /**< Direction the character is facing. Determines the row in the sprite sheet. */

    /** @brief Default constructor. Constructs a view that displays nothing. */
    CharacterView(void);

    /**
     * @brief Parameterized constructor. Constructs the view and syncs it with the model.
     * @param model Character model for this view to visually represent.
     */
    CharacterView(const Character& model);

    /**
     * @brief Draws the character's current frame and continues animations.
     *
     * @details Performs the common draw routine for all characters, player and non-player. This draws a single frame
     * from knowing the character's index in the all-in-one characters texture, the state (idle vs moving), and frame
     * time if the character is moving. If moving and, therefore, animating, this also advances the animation.
     */
    virtual void Draw(void);

    /**
     * @brief Updates this view such that it shows the given model.
     * @param model Character model for this view to visually represent.
     */
    void Sync(const Character& model);

protected:
    int _textureIndex; /**< Index of this character's sprite sheet in the texture with all character sprite sheets. */
    int _frame; /**< ID of the current sprite sheet/animation frame. Values are indepdent of direction. */
    float _frameTimeInSeconds; /**< Cumulative time in seconds spent on the current frame. Used to animate walking. */
    Rectangle _sourceRect; /**< Source rectangle from the texture to be drawn. */
    Rectangle _destRect; /**< Rectangle the character is drawn to. */
    Color _color; /**< Color associated with the character. Only used as a fallback when the texture fails to load. */
};

/**
 * @brief Gets a copy of the NPC with the given name. May fail.
 *
 * @details Gets a copy of the non-player character (NPC) model for the NPC with the given name. The NPC's name is its
 * ID and must be a known name.
 *
 * @param name Name of the NPC to get.
 * @param[out] outNpcPtr Pointer to a NonPlayerCharacter to be assiged with a copy of the model, if found.
 * @return `true` if the NPC was successfully found, `false` if not.
 */
extern bool TryGetNpc(const string& name, NonPlayerCharacter* outNpcPtr);

/** @brief Shows a "!" bubble that may be appear above a character (during a cutscene). */
class ThoughtBubble : public View
{
public:
    /** @brief Default constructor. */
    ThoughtBubble(void);

    /** @copydoc View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

private:
    Rectangle _sourceRect; /**< Region from within the texture to be drawn. */
};

#endif /* _CHARACTER_HPP_ */
