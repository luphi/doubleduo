/**
 * @file character.cpp
 * @brief Implementation of character models and views. Constructs all non-player character models available for use.
 */

#include "character.hpp"

#include <map> /* std::map */
#include <string> /* std::string */
#include <utility> /* std::make_pair(), std::pair */
#include <vector> /* std::vector */

using std::make_pair;
using std::map;
using std::pair;
using std::string;
using std::vector;

#include "raylib.h"

#include "common.hpp"
#include "constants.hpp"
#include "filesystem.hpp"
#include "globals.hpp"
#include "locale.hpp"
#include "map.hpp"

static map<string, NonPlayerCharacter> sNpcs; /**< Map of all NPCs. Keys are names and values are models. */
static Texture2D sCharactersTexture = TEXTURE2D_INIT; /**< Texture containing all character sprite sheets. */
static Texture2D sThoughtTexture = TEXTURE2D_INIT; /**< Texture for ThoughtBubble. */

static void _PopulateNpcs(void); /* Forward declaration. */

void InitCharacters(void)
{
    if (sNpcs.size() == 0)
        _PopulateNpcs();
    else /* If this initialization function was called at least once before. */
        TraceLog(LOG_WARNING, "DD: Character initialization called more than once");
}

void LoadCharacters(void)
{
    /* There's only one image to load from disk as a texture. The player character's sprite sheet and all non-player */
    /* character sprite sheets are in it. */
    const string texturePath = PathAppend(GetCharactersDirectory(), CHARACTERS_TEXTURE_FILE_NAME);
    sCharactersTexture = LoadTexture(texturePath.c_str());

    if (!IsTextureValid(sCharactersTexture)) /* If the characters texture failed to load. */
    {
        /* While characters can function without sprites, this is severe enough to be an error and deserves an alert. */
        TraceLog(LOG_ERROR, "DD: Failed to load characters texture \"%s\"", texturePath.c_str());
        Alert(GetString("FAILED TO LOAD THE CHARACTERS TEXTURE."));
    }

    /* Generate the thought bubble texture programatically. This textures is small enough that this is reasonable and */
    /* allows it to be used even if no assets are found on disk. */
    /* To see what this looks like, visually, open thought.xcf in the "dev" assets. */
    const Color b = COLOR_GB_BLACK; /* 'b' for "black." */
    const Color w = WHITE; /* 'w' for "white." */
    const Color t = BLANK; /* 't' for "transparent" since 'b' is already used. */
    Color thoughtData[] =
    {
        /* The upper half of this image is the thought bubble of the light theme. */
        t, t, b, b, b, b, b, b, b, b, b, b, b, b, t, t,
        t, b, w, w, w, w, w, w, w, w, w, w, w, w, b, t,
        b, w, w, w, w, w, w, b, b, w, w, w, w, w, w, b,
        b, w, w, w, w, w, w, b, b, w, w, w, w, w, w, b,
        b, w, w, w, w, w, w, b, b, w, w, w, w, w, w, b,
        b, w, w, w, w, w, w, b, b, w, w, w, w, w, w, b,
        b, w, w, w, w, w, w, b, b, w, w, w, w, w, w, b,
        b, w, w, w, w, w, w, b, b, w, w, w, w, w, w, b,
        b, w, w, w, w, w, w, b, b, w, w, w, w, w, w, b,
        b, w, w, w, w, w, w, w, w, w, w, w, w, w, w, b,
        b, w, w, w, w, w, w, b, b, w, w, w, w, w, w, b,
        b, w, w, w, w, w, w, b, b, w, w, w, w, w, w, b,
        t, b, w, w, w, w, w, w, w, w, w, w, w, w, b, t,
        t, t, b, b, b, b, b, b, b, b, b, b, b, b, t, t,
        t, t, t, t, t, t, t, b, b, b, b, t, t, t, t, t,
        t, t, t, t, t, t, t, b, b, t, t, t, t, t, t, t,
        /* The wower hawf of this image is the thought bubbwe of the bark theme. */
        t, t, w, w, w, w, w, w, w, w, w, w, w, w, t, t,
        t, w, b, b, b, b, b, b, b, b, b, b, b, b, w, t,
        w, b, b, b, b, b, b, w, w, b, b, b, b, b, b, w,
        w, b, b, b, b, b, b, w, w, b, b, b, b, b, b, w,
        w, b, b, b, b, b, b, w, w, b, b, b, b, b, b, w,
        w, b, b, b, b, b, b, w, w, b, b, b, b, b, b, w,
        w, b, b, b, b, b, b, w, w, b, b, b, b, b, b, w,
        w, b, b, b, b, b, b, w, w, b, b, b, b, b, b, w,
        w, b, b, b, b, b, b, w, w, b, b, b, b, b, b, w,
        w, b, b, b, b, b, b, b, b, b, b, b, b, b, b, w,
        w, b, b, b, b, b, b, w, w, b, b, b, b, b, b, w,
        w, b, b, b, b, b, b, w, w, b, b, b, b, b, b, w,
        t, w, b, b, b, b, b, b, b, b, b, b, b, b, w, t,
        t, t, w, w, w, w, w, w, w, w, w, w, w, w, t, t,
        t, t, t, t, t, t, t, w, w, w, w, t, t, t, t, t,
        t, t, t, t, t, t, t, w, w, t, t, t, t, t, t, t
    };
    const Image thoughtImage =
    {
        /* data: */ thoughtData,
        /* width: */ 16, /* 16 pixels wide. */
        /* height: */ 32, /* 32 pixels tall. */
        /* mipmaps: */ 1,
        /* format: */ PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 /* Typical RGBA. */
    };
    sThoughtTexture = LoadTextureFromImage(thoughtImage);
}

void UnloadCharacters(void)
{
    UnloadTexture(sCharactersTexture);
    UnloadTexture(sThoughtTexture);
}

Character::Character(void)
{
    this->name = "PLAYER";
    this->textureIndex = DEV_CHARACTER_TEXTURE_INDEX;
    this->state = CHARACTER_STATE_IDLE;
    this->rect =
    {
        /* x: */ 0.0f,
        /* y: */ 0.0f,
        /* width: */ CHARACTER_FRAME_WIDTH_IN_PIXELS,
        /* height: */ CHARACTER_FRAME_HEIGHT_IN_PIXELS
    };
    this->tile = VECTOR2I_INIT;
    this->direction = DIRECTION_SOUTH;
    this->velocity = VECTOR2_INIT;
}

Character::~Character(void)
{
}

Vector2i Character::GetLookedAtTile(void) const
{
    Vector2i tile = this->tile;

    switch (this->direction)
    {
    default: /* Fall through to south in case of unexpected values. */
    case DIRECTION_SOUTH: tile.y += 1; break;
    case DIRECTION_EAST:  tile.x += 1; break;
    case DIRECTION_NORTH: tile.y -= 1; break;
    case DIRECTION_WEST:  tile.x -= 1; break;
    }

    return tile;
}

bool Character::IsMoving(void) const
{
    return this->state == CHARACTER_STATE_WALK || this->state == CHARACTER_STATE_RUN;
}

NonPlayerCharacter::NonPlayerCharacter(void) : Character()
{
    this->name = "UNINITIALIZED";
    this->textureIndex = DEV_CHARACTER_TEXTURE_INDEX;
    this->difficulty = CARD_DIFFICULTY_TESLA;
    this->minCardLevelOverride = 0;
    this->maxCardLevelOverride = 0;
    this->uniqueCardId = -1;
    this->ruleFlagsOverrides = CARD_RULE_BIT_FLAG_NONE;
    this->condition = Condition::Default();
    this->home = VECTOR2I_INIT;
    this->roamDistanceInTiles = 0;
    this->isRoaming = false;
    this->isTurning = false;
    this->actionStopwatchInSeconds = 0.0f;
    this->actionDelayInSeconds = 0.0f;
}

NonPlayerCharacter::NonPlayerCharacter(const string& name, int textureIndex, int difficulty) : Character()
{
    this->name = name;
    this->textureIndex = textureIndex;
    this->difficulty = difficulty;
    this->minCardLevelOverride = 0;
    this->maxCardLevelOverride = 0;
    this->uniqueCardId = -1;
    this->ruleFlagsOverrides = CARD_RULE_BIT_FLAG_NONE;
    this->condition = Condition::Default();
    this->home = VECTOR2I_INIT;
    this->roamDistanceInTiles = 0;
    this->isRoaming = false;
    this->isTurning = false;
    this->actionStopwatchInSeconds = 0.0f;
    this->actionDelayInSeconds = 0.0f;
}

bool NonPlayerCharacter::Step(Map* mapPtr /* = nullptr */)
{
    const int prevDirection = this->direction;

    this->actionStopwatchInSeconds += GAME_LOOP_TIME_STEP_IN_SECONDS; /* Continue the stopwatch. */

    if (this->actionStopwatchInSeconds >= this->actionDelayInSeconds) /* If it's time for the next action. */
    {
        bool shouldTurn = false;
        bool shouldRoam = false;

        if (this->isTurning && this->isRoaming) /* If the NPC may both turn or roam. */
        {
            /* Randomly choose which of the two it should do this time. */
            shouldTurn = GetRandomValue(0, 1) == 0;
            shouldRoam = !shouldTurn;
        }
        else if (this->isTurning) /* If the NPC should only turn. */
            shouldTurn = true;
        else if (this->isRoaming) /* If the NPC should only roam. */
            shouldRoam = true;

        if (shouldTurn) /* If this NPC should face another direction. */
            this->direction = GetRandomValue(DIRECTION_SOUTH, DIRECTION_WEST); /* Face a (probably) new direction. */
        else if (shouldRoam) /* If t his NPC should walk around. */
        {
            if (mapPtr) /* Null check. */
            {
                /* Try to find a tile to walk to at random. Because tiles may be walls or occupied, this continues */
                /* until an empty tile is found (or the cap is reached). */
                for (int attempts = 0; attempts < MAXIMUM_ROAM_ATTEMPTS; attempts++)
                {
                    /* Randomly pick a tile within range of the home tile. */
                    const Vector2i tile =
                    {
                        /* x: */ this->home.x + GetRandomValue(-this->roamDistanceInTiles, this->roamDistanceInTiles),
                        /* y: */ this->home.y + GetRandomValue(-this->roamDistanceInTiles, this->roamDistanceInTiles)
                    };

                    /* Have the map walk the NPC to the tile. */
                    bool isWalking = mapPtr->TryWalkNpcTo(this->name, tile);
                    if (isWalking) /* If the map could find a path and the NPC has begun walking. */
                        break;
                }
            }
            else
                TraceLog(LOG_WARNING, "DD: NPC \"%s\" was going to roam but lacks a map pointer", this->name.c_str());
        }

        /* Reset the stopwatch and decide on a delay for the next action. (An action being turning or roaming.) */
        this->actionStopwatchInSeconds = 0.0f;
        this->actionDelayInSeconds = (float)GetRandomValue(NON_PLAYER_CHARACTER_MINIMUM_ACTION_INTERVAL_IN_SECONDS,
            NON_PLAYER_CHARACTER_MAXIMUM_ACTION_INTERVAL_IN_SECONDS);
    }

    return this->direction != prevDirection || this->IsMoving();
}

vector<string> NonPlayerCharacter::GetDialogues(void) const
{
    /* Default to an ellipsis. Most (all?) languages have some variant of this to indicate a lack of speech. */
    vector<string> dialogues = { "..." };

    if (this->name == "stopQuotingPapa") /* If getting dialogues of this one particular NPC. */
    {
        /* This NPC is unique in that it iterates through a series of quotes until it runs out. Why do this? Because */
        /* I, the author of this code, really like a certain game and want to include references to it. */
        string dialogue = "...";
        static int s_index = 0;
        if (s_index >= 15) /* If we've iterated through all of the quotes. */
            s_index = 0; /* Loop back around to the first quote. */
        switch (s_index)
        {
        case 0:  dialogue = "For those who come after."; break;
        case 1:  dialogue = "You know, hobbies don't always have to be useful."; break;
        case 2:  dialogue = "I'm enjoying the uselessness of today and readying my usefulness for tomorrow."; break;
        case 3:  dialogue = "Parry it!"; break;
        case 4:  dialogue = "Men trip not on mountains, they stumble upon stones."; break;
        case 5:  dialogue = "GET OUT OF MY WAY."; break;
        case 6:  dialogue = "I am clearly a TURTLE."; break;
        case 7:  dialogue = "For those who come after, right?"; break;
        case 8:  dialogue = "My, what lovely feet."; break;
        case 9:  dialogue = "Great art is both a window and a mirror. Whether it's your mask or theirs."; break;
        case 10: dialogue = "We must accept things as they ARE, not as we want them to be."; break;
        case 11: dialogue = "Life keeps forcing cruel choices."; break;
        case 12: dialogue = "Your friends speak truth, and it changes nothing."; break;
        case 13: dialogue = "You're okay."; break;
        case 14: dialogue = "So here I write my final message. Bare naked muscle will save the world!"; break;
        }
        s_index += 1;
        dialogues = vector<string> { dialogue };
    }
    else if (!this->_dialogues.empty()) /* If the NPC's collection of dialogues has 1+ dialogues. */
    {
        for (const pair<Condition, vector<string>>& pair : this->_dialogues)
        {
            if (pair.first.isDefault) /* If the Condition is the default, fallback one. */
                dialogues = pair.second; /* These dialogues will be returned if nothing better is found. */
            else if (pair.first.Evaluate()) /* If a more specific Condition is currently met. */
            {
                /* These dialogues have priority over the default. Return them. */
                dialogues = pair.second;
                break;
            }
        }
    }
    else /* If the NPC's collection of dialogues is empty. */
        TraceLog(LOG_WARNING, "DD: Failed to get chat dialogues of NPC \"%s\" because it has none", this->name.c_str());

    return dialogues;
}

bool NonPlayerCharacter::TryGetChatCutscene(string* outNamePtr) const
{
    if (!outNamePtr) /* Null check. */
        return false;
    *outNamePtr = ""; /* Assign an empty string to the output so it isn't based on random memory. */

    if (this->_chatCutscenes.empty()) /* If this NPC simply doesn't have any chat cutscenes associated with it. */
        return false;

    for (const pair<Condition, string>& pair : this->_chatCutscenes)
    {
        if (pair.first.Evaluate()) /* If the specific Condition is currently met. */
        {
            *outNamePtr = pair.second; /* Return this cutscene's name. */
            return true;
        }
    }

    return false;
}

bool NonPlayerCharacter::TryGetWinCutscene(string* outNamePtr) const
{
    if (!outNamePtr) /* Null check. */
        return false;
    *outNamePtr = ""; /* Assign an empty string to the output so it isn't based on random memory. */

    if (this->_winCutscenes.empty()) /* If this NPC simply doesn't have any win cutscenes associated with it. */
        return false;

    for (const pair<Condition, string>& pair : this->_winCutscenes)
    {
        if (pair.first.Evaluate()) /* If the specific Condition is currently met. */
        {
            *outNamePtr = pair.second; /* Return this cutscene's name. */
            return true;
        }
    }

    return false;
}

/* static */ NonPlayerCharacter NonPlayerCharacter::Dummy(void)
{
    return NonPlayerCharacter();
}

void NonPlayerCharacter::AddDialogue(const Condition& condition, const vector<string>& dialogue)
{
    this->_dialogues.push_back(make_pair(condition, dialogue));
}

void NonPlayerCharacter::AddChatCutscene(const Condition& condition, const string& cutsceneName)
{
    this->_chatCutscenes.push_back(make_pair(condition, cutsceneName));
}

void NonPlayerCharacter::AddWinCutscene(const Condition& condition, const string& cutsceneName)
{
    this->_winCutscenes.push_back(make_pair(condition, cutsceneName));
}

/** @brief Indices of character animation frames. */
enum
{
    CHARACTER_FRAME_IDLE = 0, /**< Lack of an animation. The character is standing still. */
    CHARACTER_FRAME_1, /**< First animation frame. Uses the walking frame. */
    CHARACTER_FRAME_2, /**< Second animation frame. Uses the idle frame. */
    CHARACTER_FRAME_3, /**< Third animationi frame. Uses the walking frame. May be mirrored. */
    CHARACTER_FRAME_4 /**< Fourth animation frame. Uses the idle frame. */
};

/**
 * @brief Gets the source rectangle for a character's, player's or non-player's, frame.
 *
 * @details Gets the source rectangle of a single frame within the characters texture given 1) the character, as
 * identified by index, 2) the direction the character is facing, and 3) the current frame of the character's animation.
 *
 * @param index Index of the character within the characters texture. [0, 31].
 * @param direction Direction the character is facing.
 * @param frame ID of the animation state: idle, first walking frame, or second walking frame.
 * @return Source rectangle for a single frame within the characters texture, or a zeroed rectangle if something failed.
 */
static Rectangle _GetCharacterFrameSourceRect(int index, int direction, int frame)
{
    Rectanglei sourceRect = RECTANGLEI_INIT;

    if (index < 0 || index >= CHARACTERS_TEXTURE_INDEX_LENGTH || frame < CHARACTER_FRAME_IDLE ||
        frame > CHARACTER_FRAME_4) /* If the index of the character or frame are out-of-bounds. */
    {
        return RECTANGLE_INIT; /* Return a zeroed rectangle. The character will not be visible. */
    }

    /* Character sprite sheets are organized as six frames in a 2x3 (WxH) arrangement. */
    /* The top row shows the character facing south. The middle row shows the character facing east. The bottom row */
    /* shows the character facing north. There is no row showing the character facing west; the middle row's frame is */
    /* simply mirrored. */
    /* The left column shows the character idling/standing while the right column shows the character moving. To */
    /* animate movement, the north- and south-facing frames are mirrored periodically so they have the appearance of */
    /* stepping with one foot forward and then mirrored to put the other foot forward. For east- and west-facing */
    /* movement animations, no mirroring is done. Instead, the view switches between the moving frame and the idle */
    /* frame. */

    /* Calculate the position of the top-left corner of this character's region. Inside this region are this */
    /* character's six frames. This position may shift after this, depending on the direction and animation frame. */
    sourceRect.x = (index % CHARACTERS_TEXTURE_NUM_COLUMNS) * CHARACTER_FRAME_WIDTH_IN_PIXELS * 2;
    sourceRect.y = (index / CHARACTERS_TEXTURE_NUM_COLUMNS) * CHARACTER_FRAME_HEIGHT_IN_PIXELS * 3;

    /* For all cases, the source rectangle's height will be the same. */
    sourceRect.height = CHARACTER_FRAME_HEIGHT_IN_PIXELS;
    /* For 3/4 cases, the source rectangle's width will be the same. For the remaining case, it will be inverted. */
    sourceRect.width = CHARACTER_FRAME_WIDTH_IN_PIXELS;

    /* Set the X coordinate: */
    switch (frame)
    {
    case CHARACTER_FRAME_IDLE:
    case CHARACTER_FRAME_2:
    case CHARACTER_FRAME_4:
        /* Leave the X position as it is. */
    break;
    case CHARACTER_FRAME_1:
    case CHARACTER_FRAME_3:
        sourceRect.x += CHARACTER_FRAME_WIDTH_IN_PIXELS; /* Shift to the right column. */
    break;
    }

    /* Set the Y coordinate: */
    switch (direction)
    {
    case DIRECTION_SOUTH:
        /* Leave the Y position as it is. */
    break;
    case DIRECTION_EAST:
    case DIRECTION_WEST:
        sourceRect.y += CHARACTER_FRAME_HEIGHT_IN_PIXELS; /* Shift to the middle row. */
    break;
    case DIRECTION_NORTH:
        sourceRect.y += 2 * CHARACTER_FRAME_HEIGHT_IN_PIXELS; /* Shift to the bottom row. */
    break;
    }

    if (direction == DIRECTION_WEST) /* If the character is facing west. */
        sourceRect.width *= -1; /* Mirror the east-facing frame so it appears west-facing. */

    /* If the character is facing south or north and is on the third animation frame. */
    if (frame == CHARACTER_FRAME_3 && (direction == DIRECTION_SOUTH || direction == DIRECTION_NORTH))
        sourceRect.width *= -1; /* Mirror the frame so it appears the character is stepping with the other foot. */

    return RectangleiToRectangle(sourceRect);
}

CharacterView::CharacterView(void)
{
    this->direction = DIRECTION_SOUTH;
    this->state = CHARACTER_STATE_IDLE;
    this->_textureIndex = DEV_CHARACTER_TEXTURE_INDEX;
    this->_frame = CHARACTER_FRAME_IDLE;
    this->_frameTimeInSeconds = 0.0f;
    this->_sourceRect = _GetCharacterFrameSourceRect(this->_textureIndex, this->direction, this->_frame);
    this->_destRect = RECTANGLE_INIT;
}

CharacterView::CharacterView(const Character& model) : CharacterView()
{
    this->Sync(model);
}

void CharacterView::Draw(void)
{
    if (this->state == CHARACTER_STATE_WALK || this->state == CHARACTER_STATE_RUN) /* If animating a walk or run. */
    {
        /* Increment the frame time counter so we know how long we've spent on the current frame. */
        this->_frameTimeInSeconds += GetFrameTime();
        if (this->state == CHARACTER_STATE_RUN) /* If running. */
            this->_frameTimeInSeconds += GetFrameTime(); /* Halve the animation frame time. */

        /* If we've spent enough time on this animation frame. */
        if (this->_frameTimeInSeconds >= CHARACTER_FRAME_TIME_IN_SECONDS)
        {
            /* Step the frame time counter back so it can continue incrementing towards the threshold. */
            this->_frameTimeInSeconds -= CHARACTER_FRAME_TIME_IN_SECONDS;
            /* Continue to the next frame and wrap around to the first frame if this was the last one. */
            this->_frame += 1;
            if (this->_frame > CHARACTER_FRAME_4)
                this->_frame = CHARACTER_FRAME_1;
            /* Update the source rectangle in order to draw the appropriate portion of the texture. */
            this->_sourceRect = _GetCharacterFrameSourceRect(this->_textureIndex, this->direction, this->_frame);
        }
    }

    if (IsTextureValid(sCharactersTexture)) /* If the characters texture was successfully loaded from disk. */
    {
        /* Draw the current frame. Exactly which frame this is will depend on the character's direction and state. */
        if (gConfig.isLightTheme)
            DrawTexturePro(sCharactersTexture, this->_sourceRect, this->_destRect, VECTOR2_INIT, 0.0f, TINT_LIGHT);
        else
            DrawTexturePro(sCharactersTexture, this->_sourceRect, this->_destRect, VECTOR2_INIT, 0.0f, TINT_DARK);
    }
    else /* If the character's texture failed to be loaded disk. */
    {
        /* This is definitely not something we want but there's enough information to draw _something_. */
        DrawRectangleRec(this->_destRect, this->_color);
    }
}

void CharacterView::Sync(const Character& model)
{
    /* Copy the model's position and dimensions... */
    this->_destRect = model.rect;
    /* ...with one change. This character view will be vertically offset by a quarter of the height. Visually, this */
    /* has the effect of making the character appear to be standing in the center of the tile. */
    this->_destRect.y -= model.rect.height / 4;

    this->direction = model.direction;
    this->_textureIndex = model.textureIndex;

    if (this->state != model.state) /* If the character began to walk or run, or stood still. */
    {
        this->state = model.state;

        if (model.IsMoving()) /* If walking or running. */
            this->_frame = CHARACTER_FRAME_1; /* Change to the first animation frame. */
        else /* If standing still. */
            this->_frame = CHARACTER_FRAME_IDLE; /* Change to the idle frame. */
    }

    /* Update the source rectangle in order to draw the appropriate frame. */
    this->_sourceRect = _GetCharacterFrameSourceRect(this->_textureIndex, this->direction, this->_frame);

    /* Get a color to associated with this character. This is derived from a deterministic hash created from the */
    /* character's name. Hopefully, however, this color will never be seen. It's only meant as a fallback. */
    this->_color = GetColorFromDjb2(model.name);
}

bool TryGetNpc(const string& name, NonPlayerCharacter* outNpcPtr)
{
    if (!outNpcPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: TryGetNpc() called with a null output parameter");
        return false; /* Failure. */
    }
    *outNpcPtr = NonPlayerCharacter::Dummy(); /* Initialize with a dummy model. This should be reassigned. */

    if (sNpcs.count(name) == 0) /* If the NPC's name isn't mapped to a NonPlayerCharacter (i.e. not recognized). */
    {
        TraceLog(LOG_WARNING, "DD: Failed to get NPC \"%s\" because it is not recognized", name.c_str());
        return false; /* Failure. */
    }
    *outNpcPtr = sNpcs[name]; /* Copy the model from the cache. */

    /* There are a handful of NPCs whose properties change depending on (side) quest chapters. */

    if (name == "rival") /* If getting the main quest's rival NPC. */
    {
        /* This NPC, the player's rival, gains better cards throughout the main quest. */
        switch (gSave.chapter)
        {
        case CHAPTER_NEW_GAME:
        case CHAPTER_POST_INTRO:
        case CHAPTER_GIVEN_INITIAL_DECK:
            outNpcPtr->minCardLevelOverride = 1;
            outNpcPtr->maxCardLevelOverride = 2;
        break;
        case CHAPTER_BOSS_CLASSROOM_INSTRUCTOR:
            outNpcPtr->minCardLevelOverride = 2;
            outNpcPtr->maxCardLevelOverride = 3;
        break;
        case CHAPTER_BOSS_CHEF:
            outNpcPtr->minCardLevelOverride = 3;
            outNpcPtr->maxCardLevelOverride = 4;
        break;
        case CHAPTER_BOSS_COMMITTEE_HEAD:
            outNpcPtr->minCardLevelOverride = 4;
            outNpcPtr->maxCardLevelOverride = 5;
        break;
        case CHAPTER_BOSS_RESIDENT_ASSISTANT:
        case CHAPTER_BOSS_NURSE:
            outNpcPtr->minCardLevelOverride = 5;
            outNpcPtr->maxCardLevelOverride = 6;
        break;
        case CHAPTER_BOSS_LIBRARIAN:
        case CHAPTER_BOSS_GATE_GUARD:
            outNpcPtr->minCardLevelOverride = 5;
            outNpcPtr->maxCardLevelOverride = 7;
        break;
        case CHAPTER_BOSS_HEADMASTER:
        case CHAPTER_FINISHED:
            outNpcPtr->minCardLevelOverride = 6;
            outNpcPtr->maxCardLevelOverride = 7;
        break;
        }
    }
    else if (name == "pigtailGirl" || name == "pigtailBoy") /* If getting either NPC in the pigtail side quest. */
    {
        /* The goal here is to kinda reward the player for completing the pigtail side quest in steps. As the side */
        /* quest's chapters increase, the level of cards used by the NPCs go up. */

        if (gSave.pigtailChapter > PIGTAIL_CHAPTER_UNSTARTED && gSave.pigtailChapter <= PIGTAIL_CHAPTER_FIRST_DELIVERED)
        {
            outNpcPtr->minCardLevelOverride = 1;
            outNpcPtr->maxCardLevelOverride = 2;
        }
        else if (gSave.pigtailChapter > PIGTAIL_CHAPTER_FIRST_DELIVERED &&
            gSave.pigtailChapter <= PIGTAIL_CHAPTER_SECOND_DELIVERED)
        {
            outNpcPtr->minCardLevelOverride = 3;
            outNpcPtr->maxCardLevelOverride = 4;
        }
        else if (gSave.pigtailChapter > PIGTAIL_CHAPTER_SECOND_DELIVERED &&
            gSave.pigtailChapter <= PIGTAIL_CHAPTER_THIRD_DELIVERED)
        {
            outNpcPtr->minCardLevelOverride = 5;
            outNpcPtr->maxCardLevelOverride = 6;
        }
        else if (gSave.pigtailChapter > PIGTAIL_CHAPTER_THIRD_DELIVERED &&
            gSave.pigtailChapter <= PIGTAIL_CHAPTER_FOURTH_DELIVERED)
        {
            outNpcPtr->minCardLevelOverride = 6;
            outNpcPtr->maxCardLevelOverride = 7;
        }
        else if (gSave.pigtailChapter == PIGTAIL_CHAPTER_FOURTH_DELIVERED)
        {
            /* As a gift for finishing the side quest, both pigtail NPCs will have the highest level of cards (that */
            /* are not one-of-a-kind) and will be easy to defeat. */
            outNpcPtr->difficulty = CARD_DIFFICULTY_VIZZINI;
            outNpcPtr->minCardLevelOverride = 7;
            outNpcPtr->maxCardLevelOverride = 7;
        }
    }
    else if (name == "ccQueen" && gSave.cardClubChapter > CARD_CLUB_CHAPTER_UNSTARTED)
    {
        /* If getting the headmaster's assistant, ccQueen, and the card club side quest has begun. */

        /* ccKing is a part of the card club side quest, hence "cc," and should now be more difficult. */
        outNpcPtr->difficulty = CARD_DIFFICULTY_EULER;
        outNpcPtr->minCardLevelOverride = 5;
        outNpcPtr->maxCardLevelOverride = 6;
        outNpcPtr->ruleFlagsOverrides = CARD_RULE_BIT_FLAG_PLUS | CARD_RULE_BIT_FLAG_SAME;
    }
    else if (name == "ccKing" && gSave.cardClubChapter > CARD_CLUB_CHAPTER_UNSTARTED)
    {
        /* If getting the school doctor, ccKing, and the card club side quest has begun. */

        /* ccKing is a part of the card club side quest, hence "cc," and should now be more difficult. */
        outNpcPtr->difficulty = CARD_DIFFICULTY_EULER;
        outNpcPtr->minCardLevelOverride = 5;
        outNpcPtr->maxCardLevelOverride = 6;
        outNpcPtr->ruleFlagsOverrides = CARD_RULE_BIT_FLAG_PLUS | CARD_RULE_BIT_FLAG_SAME;
    }
    else if (name == "ccMasterKing" && gSave.cardClubChapter > CARD_CLUB_CHAPTER_UNSTARTED)
    {
        /* If getting the northwest classroom's instructor, ccMasterKing, and the card club side quest has begun. */

        /* ccMasterKing is a part of the card club side quest, hence "cc," and should now be more difficult. */
        outNpcPtr->difficulty = CARD_DIFFICULTY_EULER;
        outNpcPtr->minCardLevelOverride = 6;
        outNpcPtr->maxCardLevelOverride = 6;
        outNpcPtr->ruleFlagsOverrides = CARD_RULE_BIT_FLAG_PLUS | CARD_RULE_BIT_FLAG_SAME;
    }

    return true; /* Success. */
}

ThoughtBubble::ThoughtBubble(void) : View()
{
    this->_sourceRect = RECTANGLE_INIT;
}

void ThoughtBubble::Load(void)
{
    /* The thought texture has two rows, one for the light theme and one for the dark theme. */
    const float height = (float)sThoughtTexture.height / 2.0f;
    this->_sourceRect =
    {
        /* x: */ 0.0f,
        /* y: */ height * (gConfig.isLightTheme ? 0.0f : 1.0f),
        /* width: */ (float)sThoughtTexture.width,
        /* height: */ height
    };
    this->Resize(sThoughtTexture.width, height);
}

void ThoughtBubble::Draw(void)
{
    DrawTexturePro(sThoughtTexture, this->_sourceRect, RectangleiToRectangle(this->rect), VECTOR2_INIT, 0.0f, WHITE);
}

/* Forward declarations of functions that construct NPC models by category. For organization. */
static void _PopulateMainQuestNpcs(void);
static void _PopulateSideQuestNpcs(void);
static void _PopulateUniqueCardNpcs(void);
static void _PopulateUncategorizedNpcs(void);

/**
 * @brief Constructs all NPC models and adds them to a map.
 *
 * @details Construct models for every non-player character (NPC) and add them to a name-to-NPC map for retrievel when
 * they appear in a map or card game. To be called once per execution as part of character initialization.
 */
static void _PopulateNpcs(void)
{
    if (sNpcs.size() > 0) /* If this population function was called at least once before. */
    {
        TraceLog(LOG_WARNING, "DD: NPC population called more than once");
        return;
    }

    /* Development NPC. Also used as a dummy in case of errors. */
    NonPlayerCharacter npc("dev", DEV_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    npc.uniqueCardId = 109;
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "This is a chat test.",
        "Second line."
    });
    Condition condition(CONDITION_VARIABLE_RANDOM_1_IN_10, CONDITION_OPERATOR_GREATER_THAN, 5);
    npc.AddChatCutscene(condition, "dev2");
    npc.AddWinCutscene(Condition::Default(), "dev3"); /* One-off. */
    npc.AddWinCutscene(Condition::Default(), "dev4"); /* Repeatable. */
    sNpcs[npc.name] = npc;

    _PopulateMainQuestNpcs();
    _PopulateSideQuestNpcs();
    _PopulateUniqueCardNpcs();
    _PopulateUncategorizedNpcs();
}

static void _PopulateMainQuestNpcs(void)
{
    /* The main quest's deuteragonist. */
    NonPlayerCharacter npc("rival", BLUE_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    /* Note: This particular NPC's min and max card levels vary with the chapter in the main quest. See TryGetNpc(). */
    Condition condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_LESS_THAN, CHAPTER_BOSS_CHEF);
    npc.AddDialogue(condition, vector<string>
    {
        "That's rough, chicken-wuss."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_CHEF);
    npc.AddDialogue(condition, vector<string>
    {
        "The headmaster said to talk to the chef. You gotta figure she's in the cafeteria on the first floor, right?"
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_COMMITTEE_HEAD);
    npc.AddDialogue(condition, vector<string>
    {
        "The headmaster said to talk to the head of the festival committee. I think she's in the quad."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_RESIDENT_ASSISTANT);
    npc.AddDialogue(condition, vector<string>
    {
        "The headmaster said to talk to the resident assistant. He's probably in the dorms like always."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_NURSE);
    npc.AddDialogue(condition, vector<string>
    {
        "The headmaster said to talk to the nurse. So go to the infirmary, I guess.  Not the first time I sent you "
        "there, huh?"
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_LIBRARIAN);
    npc.AddDialogue(condition, vector<string>
    {
        "The headmaster said to talk to the librarian. Just so you know, chicken-wuss, librarians are usually in a "
        "library."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_GATE_GUARD);
    npc.AddDialogue(condition, vector<string>
    {
        "The headmaster said to talk to the front gate guard. And since he's outside, you're allowed to go through the "
        "reception gate now."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_HEADMASTER);
    npc.AddDialogue(condition, vector<string>
    {
        "The headmaster wants to talk with you."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_FINISHED);
    npc.AddDialogue(condition, vector<string>
    {
        "Still playin', chicken-wuss?",
        "You should explore the basement."
    });
    sNpcs[npc.name] = npc;

    /* The player's instructor. Found in the southwest classroom. */
    npc = NonPlayerCharacter("instructorSw", FEMALE_5_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_LESS_THAN, CHAPTER_BOSS_CLASSROOM_INSTRUCTOR);
    npc.AddDialogue(condition, vector<string>
    {
        "You'll need to talk to the headmaster on the third floor."
    });
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Some people have a one-of-a-kind card.",
        "If you beat them, you can take it."
    });
    sNpcs[npc.name] = npc;

    /* Found in the northern end of his office on the third floor. */
    npc = NonPlayerCharacter("headmaster", HEADMASTER_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.minCardLevelOverride = 7;
    npc.maxCardLevelOverride = 7;
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_CLASSROOM_INSTRUCTOR);
    npc.AddDialogue(condition, vector<string>
    {
        "You need to ask eight school staff members for permission.",
        "Try asking the instructor in the classroom nearest the ballroom."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_CHEF);
    npc.AddDialogue(condition, vector<string>
    {
        "Try asking the chef."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_COMMITTEE_HEAD);
    npc.AddDialogue(condition, vector<string>
    {
        "Try asking the head of the festival committee."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_RESIDENT_ASSISTANT);
    npc.AddDialogue(condition, vector<string>
    {
        "Try asking the resident assistant."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_NURSE);
    npc.AddDialogue(condition, vector<string>
    {
        "Try asking the nurse."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_LIBRARIAN);
    npc.AddDialogue(condition, vector<string>
    {
        "Try asking the librarian."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_GATE_GUARD);
    npc.AddDialogue(condition, vector<string>
    {
        "Try asking the front gate security guard."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_HEADMASTER);
    npc.AddDialogue(condition, vector<string>
    {
        "After some thought, I've realized you really only need my permission so the rest were pointless.",
        "Beat me and you've got it."
    });
    /* Post-game dialogue. The game is technically over but I really wanted to make a superboss reminiscent of */
    /* another game that inspired this one. */
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_GREATER_THAN_OR_EQUAL, CHAPTER_FINISHED);
    npc.AddDialogue(condition, vector<string>
    {
        "You're free to go to the basement. The elevator can take you there."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_GIVEN_INITIAL_DECK);
    npc.AddChatCutscene(condition, "collectEightBadges");
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_HEADMASTER);
    npc.AddWinCutscene(condition, "beatLastBoss");
    sNpcs[npc.name] = npc;

    /* In cooperation with other NPCs, this one occupies a particular tile without moving in order to block specific */
    /* paths in the second floor hall. Where this NPC is placed will depend on the main quest's chapter. */
    npc = NonPlayerCharacter("blockadeExMachina0", CHILD_0_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "........"
    });
    sNpcs[npc.name] = npc;

    /* Like blockadeExMachina0, also blocks the player. */
    npc = NonPlayerCharacter("blockadeExMachina1", FEMALE_2_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "........"
    });
    sNpcs[npc.name] = npc;

    /* Like blockadeExMachina1, also blocks the player. */
    npc = NonPlayerCharacter("blockadeExMachina2", MALE_6_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "........"
    });
    sNpcs[npc.name] = npc;

    /* Like blockadeExMachina2, also blocks the player. */
    npc = NonPlayerCharacter("blockadeExMachina3", MALE_2_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "........"
    });
    sNpcs[npc.name] = npc;

    /* Like blockadeExMachina3, also blocks the player. */
    npc = NonPlayerCharacter("blockadeExMachina4", FEMALE_9_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "........"
    });
    sNpcs[npc.name] = npc;

    /* Like blockadeExMachina4, also blocks the player. */
    npc = NonPlayerCharacter("blockadeExMachina5", MALE_1_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "........"
    });
    sNpcs[npc.name] = npc;

    /* Like blockadeExMachina5, also blocks the player BUT goes further by offering up some lore. */
    npc = NonPlayerCharacter("blockadeExMachina6", MALE_7_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "We're waiting for the dance to start!"
    });
    sNpcs[npc.name] = npc;

    /* Like blockadeExMachina6, also blocks the player and offers lore. */
    npc = NonPlayerCharacter("blockadeExMachina7", CHILD_1_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "We're waiting for the dance to start!"
    });
    sNpcs[npc.name] = npc;

    /* Like blockadeExMachina7, also blocks the player and offers lore. */
    npc = NonPlayerCharacter("blockadeExMachina8", FEMALE_0_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "We're waiting for the dance to start!"
    });
    sNpcs[npc.name] = npc;

    /* Explains the basics of cards and points the usr to the Tutorial for more info via a cutscene. */
    npc = NonPlayerCharacter("tutorialGuy", MALE_2_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Open the menu to see your Cards or the Tutorial."
    });
    /* This guy's cutscene is supposed to trigger when the player steps in front of him. In the event the player is */
    /* inquisative and talks to him from another tile, trigger the cutscene ever so slightly sooner. */
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_LESS_THAN, CHAPTER_GIVEN_INITIAL_DECK);
    npc.AddChatCutscene(condition, "tutorialOverworld");
    sNpcs[npc.name] = npc;

    /* Instructor found in the northeastern classroom on the second floor. The first boss. */
    npc = NonPlayerCharacter("instructorNe", FEMALE_7_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    /* Dialogue for the main quest chapter in which the player is seeking this character's permission. */
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_CLASSROOM_INSTRUCTOR);
    npc.AddDialogue(condition, vector<string>
    {
        "Need permission for a field trip? Beat me in a card game and it's yours."
    });
    /* Dialogue for all other times. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Some students inconsiderately block the hallways but they eventually move."
    });
    /* The condition for the post-win cutscene is the same as one above so 'condition' needn't change. */
    npc.AddWinCutscene(condition, "beatBoss");
    sNpcs[npc.name] = npc;

    /* The school's chef standing behind the counter in the cafeteria. She is the second boss and also hints at the */
    /* hot dog side quest. */
    npc = NonPlayerCharacter("chef", FEMALE_2_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    /* Dialogue for the main quest chapter in which the player is seeking this character's permission. */
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_CHEF);
    npc.AddDialogue(condition, vector<string>
    {
        "Need permission for a field trip? Beat me in a card game and it's yours."
    });
    /* Dialogue for all other times. Hints at the hot dog side quest. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "The four students at that table are quizzing others.",
        "\"What is your name?\", \"What is the capital of Assyria?\"",
        "Maybe there's a reward for getting them right."
    });
    /* The condition for the post-win cutscene is the same as one above so 'condition' needn't change. */
    npc.AddWinCutscene(condition, "beatBoss");
    sNpcs[npc.name] = npc;

    /* The head of the festival committee standing in the grass in front of the stage in the quad. The third boss. */
    npc = NonPlayerCharacter("festivalCommitteeHead", FEMALE_11_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    /* Dialogue for the main quest chapter in which the player is seeking this character's permission. */
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_COMMITTEE_HEAD);
    npc.AddDialogue(condition, vector<string>
    {
        "Need permission for a field trip? Beat me in a card game and it's yours."
    });
    /* Dialogue for all other times. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "I love trains."
    });
    /* The condition for the post-win cutscene is the same as one above so 'condition' needn't change. */
    npc.AddWinCutscene(condition, "beatBoss");
    sNpcs[npc.name] = npc;

    /* Resident assisstant that manages the dormitory and is found in the outer dormitory room. The fourth boss. */
    npc = NonPlayerCharacter("residentAssistant", MALE_6_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    /* Dialogue for the main quest chapter in which the player is seeking this character's permission. */
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_RESIDENT_ASSISTANT);
    npc.AddDialogue(condition, vector<string>
    {
        "Need permission for a field trip? Beat me in a card game and it's yours."
    });
    /* Dialogue for all other times. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "There's something weird about the corner of this room."
    });
    /* The condition for the post-win cutscene is the same as one above so 'condition' needn't change. */
    npc.AddWinCutscene(condition, "beatBoss");
    sNpcs[npc.name] = npc;

    /* Nurse found at the center desk in the infirmary. The fifth boss. */
    npc = NonPlayerCharacter("nurse", MALE_2_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    /* Dialogue for the main quest chapter in which the player is seeking this character's permission. */
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_NURSE);
    npc.AddDialogue(condition, vector<string>
    {
        "Need permission for a field trip? Beat me in a card game and it's yours."
    });
    /* Dialogue for all other times. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        /* There's no deep meaning to this. It's just that I, the developer, have veins like this and nurses have */
        /* commented on it. The nurse needs to say _something_ so why not this? */
        "You know how some people have really prominent veins?",
        "Nurses like them."
    });
    /* The condition for the post-win cutscene is the same as one above so 'condition' needn't change. */
    npc.AddWinCutscene(condition, "beatBoss");
    sNpcs[npc.name] = npc;

    /* Found in the library at the front desk. The sixth boss. */
    npc.name = "librarian";
    npc.textureIndex = FEMALE_4_CHARACTER_TEXTURE_INDEX;
    npc.difficulty = CARD_DIFFICULTY_TESLA;
    /* Dialogue for the main quest chapter in which the player is seeking this character's permission. */
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_LIBRARIAN);
    npc.AddDialogue(condition, vector<string>
    {
        "Need permission for a field trip? Beat me in a card game and it's yours."
    });
    /* Dialogue for all other times. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "The following acts are prohibited within the library: talking loudly, eating, drinking, and brooding."
    });
    /* The condition for the post-win cutscene is the same as one above so 'condition' needn't change. */
    npc.AddWinCutscene(condition, "beatBoss");
    sNpcs[npc.name] = npc;

    /* Security guard blocking the sole entrance/exit at the front gate. The seventh boss. */
    npc = NonPlayerCharacter("gateGuard", MALE_5_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    /* Dialogue for the main quest chapter in which the player is seeking this character's permission. */
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_GATE_GUARD);
    npc.AddDialogue(condition, vector<string>
    {
        "Need permission for a field trip? Beat me in a card game and it's yours."
    });
    /* Dialogue after the main quest has ended. */
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_GREATER_THAN_OR_EQUAL, CHAPTER_FINISHED);
    npc.AddDialogue(condition, vector<string>
    {
        "Did you think you'd be allowed to go to the cavern now?",
        "Sorry, it doesn't exist. That's too much artwork."
    });
    /* Dialogue for all other times. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "No students are allowed past here yet."
    });
    condition = Condition(CONDITION_VARIABLE_CHAPTER, CONDITION_OPERATOR_EQUAL, CHAPTER_BOSS_GATE_GUARD);
    npc.AddWinCutscene(condition, "beatBoss");
    sNpcs[npc.name] = npc;
}

static void _PopulateSideQuestNpcs(void)
{
    /******************************************************************************************************************/
    /* Pigtail side quest.                                                                                            */

    /* Found in the library. Part of the pigtail side quest. Asks the player to find a boy she's crushing on. */
    NonPlayerCharacter npc("pigtailGirl", FEMALE_10_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    /* Note: This particular NPC's min and max card levels vary with the chapter in her side quest. See TryGetNpc(). */
    /* If the pigtail girl recently asked the player to deliver a love letter, she will repeat the clue about the */
    /* boy's location. If the side quest has been finished, she says thanks. */
    Condition condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_LESS_THAN_OR_EQUAL,
        PIGTAIL_CHAPTER_FIRST_SENT);
    npc.AddDialogue(condition, vector<string>
    {
        "Thanks for agreeing to deliver my letter.",
        "I think he's near the first floor directory."
    });
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_LESS_THAN_OR_EQUAL,
        PIGTAIL_CHAPTER_SECOND_SENT);
    npc.AddDialogue(condition, vector<string>
    {
        "Thanks for agreeing to deliver my letter.",
        "I think he went somewhere to nap."
    });
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_LESS_THAN_OR_EQUAL,
        PIGTAIL_CHAPTER_THIRD_SENT);
    npc.AddDialogue(condition, vector<string>
    {
        "Thanks for agreeing to deliver my letter.",
        "I think he was invited to some kind of celebration."
    });
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_LESS_THAN_OR_EQUAL,
        PIGTAIL_CHAPTER_FOURTH_SENT);
    npc.AddDialogue(condition, vector<string>
    {
        "Thanks for agreeing to deliver my letter.",
        "I think he's deep in the forest."
    });
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Thanks for delivering all of my love letters.",
        "We're married now."
    });
    /* Add cutscenes based on the progress of the pigtail side quest. Basically, if the side quest hasn't been */
    /* started yet or the player just delivered a love letter, a one-off cutscene will play. */
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_EQUAL, PIGTAIL_CHAPTER_UNSTARTED);
    npc.AddChatCutscene(condition, "pigtailSideQuestFirstSend");
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_EQUAL,
        PIGTAIL_CHAPTER_FIRST_DELIVERED);
    npc.AddChatCutscene(condition, "pigtailSideQuestSecondSend");
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_EQUAL,
        PIGTAIL_CHAPTER_SECOND_DELIVERED);
    npc.AddChatCutscene(condition, "pigtailSideQuestThirdSend");
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_EQUAL,
        PIGTAIL_CHAPTER_THIRD_DELIVERED);
    npc.AddChatCutscene(condition, "pigtailSideQuestFourthSend");
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_EQUAL,
        PIGTAIL_CHAPTER_FOURTH_DELIVERED);
    npc.AddChatCutscene(condition, "pigtailSideQuestFinish");
    /* Add a cutscene that will re-reward the player with a unique card if that card was lost. */
    condition = Condition(vector<Condition::ConditionExpression>
    {
        /* If the pigtail side quest has been finished. */
        {
            /* var: */ CONDITION_VARIABLE_PIGTAIL_CHAPTER,
            /* op: */ CONDITION_OPERATOR_EQUAL,
            /* val: */ PIGTAIL_CHAPTER_FINISHED,
            /* varVal: */ 0
        },
        /* If the player has less than one copy of card ID 105, the one awarded for finishing the side quest. */
        {
            /* var: */ CONDITION_VARIABLE_NUMBER_OF_CARD_N,
            /* op: */ CONDITION_OPERATOR_LESS_THAN,
            /* val: */ 1,
            /* varVal: */ 105 /* Card ID 105. */
        }
    }, CONDITION_LOGICAL_OPERATOR_AND);
    npc.AddChatCutscene(condition, "pigtailSideQuestLostAndFound");
    sNpcs[npc.name] = npc;

    /* Found in various places. Part of the pigtail side quest. The girls' love letters are delivered to him. */
    npc = NonPlayerCharacter("pigtailBoy", MALE_10_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    /* Note: This particular NPC's min and max card levels vary with the chapter in his side quest. See TryGetNpc(). */
    /* If the pigtail girl's love letter was recently delivered, the pigtail boy will repeat the same thing that */
    /* implies the player should talk to the pigtail girl again. If the side quest is complete and he's standing next */
    /* to the pigtail girl in the library, he says something unrelated to the side quest. */
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_EQUAL, PIGTAIL_CHAPTER_FINISHED);
    npc.AddDialogue(condition, vector<string>
    {
        /* If it wasn't already clear who this boy is, let's give another hint. */
        "I really like her.",
        "Not as much as I like hot dogs, but it's close."
    });
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Please tell her I got the letter."
    });
    /* Add cutscenes based on the progress of the pigtail side quest. Basically, if the player has most recently been */
    /* asked to deliver a love letter by the pigtail girl, a one-off cutscene will play. */
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_EQUAL, PIGTAIL_CHAPTER_FIRST_SENT);
    npc.AddChatCutscene(condition, "pigtailSideQuestFirstDelivery");
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_EQUAL, PIGTAIL_CHAPTER_SECOND_SENT);
    npc.AddChatCutscene(condition, "pigtailSideQuestSecondDelivery");
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_EQUAL, PIGTAIL_CHAPTER_THIRD_SENT);
    npc.AddChatCutscene(condition, "pigtailSideQuestThirdDelivery");
    condition = Condition(CONDITION_VARIABLE_PIGTAIL_CHAPTER, CONDITION_OPERATOR_EQUAL, PIGTAIL_CHAPTER_FOURTH_SENT);
    npc.AddChatCutscene(condition, "pigtailSideQuestFourthDelivery");
    sNpcs[npc.name] = npc;

    /******************************************************************************************************************/
    /* Card club side quest.                                                                                          */

    /* Found in the first floor hall just northeast of the directory. Just a mechanism for telling the user about the */
    /* Card Club side quest and offering hints about club members' locations. */
    npc = NonPlayerCharacter("cardClubRumorMill", MALE_8_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    /* Chat dialogue to use before starting the card club side quest. Implies the player should talk to NPCs to look */
    /* for the card club members. (The first member, Jack [ccJack] is standing near this NPC.) */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_UNSTARTED);
    npc.AddDialogue(condition, vector<string>
    {
        "Hey, have you heard? There is a card club here.",
        "They're looking for worthy oppponents day and night."
    });
    /* Chat dialogue to use after one card club member was defeated. Hints at another members's location. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_JOKER);
    npc.AddDialogue(condition, vector<string>
    {
        "Joker spends a lot of his time training. Find him and challenge him."
    });
    /* Chat dialogue to use after two card club members were defeated. Hints at another member's location */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_CLUB);
    npc.AddDialogue(condition, vector<string>
    {
        "Club is always lingering midway between the cafeteria and quad."
    });
    /* Chat dialogue to use after three card club members were defeated. Hints at another member's location. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_DIAMOND);
    npc.AddDialogue(condition, vector<string>
    {
        "Diamond likes to hang around Jack."
    });
    /* Chat dialogue to use after four card club members were defeated. Hints at another member's location. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_SPADE);
    npc.AddDialogue(condition, vector<string>
    {
        "Spade has a friend that likes to teach people about cards without asking. They're probably together."
    });
    /* Chat dialogue to use after five card club members were defeated. Hints at another member's location. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_QUEEN);
    npc.AddDialogue(condition, vector<string>
    {
        "Queen works with the headmaster."
    });
    /* Chat dialogue to use after six card club members were defeated. Hints at another member's location. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_KING);
    npc.AddDialogue(condition, vector<string>
    {
        "You've probably met King. She's a doctor."
    });
    /* Chat dialogue to use after seven card club members were defeated. Hints at the last member's location. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL,
        CARD_CLUB_CHAPTER_MASTER_KING);
    npc.AddDialogue(condition, vector<string>
    {
        "Who's Master King? She's an instructor.",
        "Not your instructor, but the one next door."
    });
    /* Chat dailogue to use after the completion of the card club side question. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_FINISHED);
    npc.AddDialogue(condition, vector<string>
    {
        "Congrats! You beat the whole card club."
    });
    sNpcs[npc.name] = npc;

    /* Found in the first floor hall southwest of the directory. Part of the card club side quest. */
    npc = NonPlayerCharacter("ccJack", MALE_7_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.minCardLevelOverride = 1;
    npc.maxCardLevelOverride = 1;
    npc.ruleFlagsOverrides = CARD_RULE_BIT_FLAG_PLUS | CARD_RULE_BIT_FLAG_SAME;
    /* Cutscene to play after the player beats this NPC in a card game. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_UNSTARTED);
    npc.AddWinCutscene(condition, "cardClubWinJack");
    /* Chat dialogue to use at all times. Shared with the other card club members. Should make them easier to find. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Man, I love cards."
    });
    sNpcs[npc.name] = npc;

    /* Found in the the center of the training center after defeating ccJack. Part of the card club side quest. */
    npc = NonPlayerCharacter("ccJoker", MALE_9_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.minCardLevelOverride = 2;
    npc.maxCardLevelOverride = 2;
    npc.ruleFlagsOverrides = CARD_RULE_BIT_FLAG_PLUS | CARD_RULE_BIT_FLAG_SAME;
    /* Cutscene to play after the player beats this NPC in a card game. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_JOKER);
    npc.AddWinCutscene(condition, "cardClubWinJoker");
    /* Chat dialogue to use at all times. Shared with the other card club members. Should make them easier to find. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Man, I love cards."
    });
    sNpcs[npc.name] = npc;

    /* Found in the first floor hall halfway between the cafeteria and quad. Part of the card club side quest. */
    npc = NonPlayerCharacter("ccClub", MALE_1_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.minCardLevelOverride = 3;
    npc.maxCardLevelOverride = 3;
    npc.ruleFlagsOverrides = CARD_RULE_BIT_FLAG_PLUS | CARD_RULE_BIT_FLAG_SAME;
    /* Cutscene to play after the player beats this NPC in a card game. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_CLUB);
    npc.AddWinCutscene(condition, "cardClubWinClub");
    /* Chat dialogue to use at all times. Shared with the other card club members. Should make them easier to find. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Man, I love cards."
    });
    sNpcs[npc.name] = npc;

    /* Found in the first floor hall immediately in front of the directory. Part of the card club side quest. */
    npc = NonPlayerCharacter("ccDiamond", FEMALE_5_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.minCardLevelOverride = 4;
    npc.maxCardLevelOverride = 4;
    npc.ruleFlagsOverrides = CARD_RULE_BIT_FLAG_PLUS | CARD_RULE_BIT_FLAG_SAME;
    /* Cutscene to play after the player beats this NPC in a card game. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_DIAMOND);
    npc.AddWinCutscene(condition, "cardClubWinDiamond");
    /* Chat dialogue to use at all times. Shared with the other card club members. Should make them easier to find. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Man, I love cards."
    });
    sNpcs[npc.name] = npc;

    /* Found on the second floor hall near the elevator next to tutorialGuy. Part of the card club side quest. */
    npc = NonPlayerCharacter("ccSpade", MALE_6_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.minCardLevelOverride = 5;
    npc.maxCardLevelOverride = 5;
    npc.ruleFlagsOverrides = CARD_RULE_BIT_FLAG_PLUS | CARD_RULE_BIT_FLAG_SAME;
    /* Cutscene to play after the player beats this NPC in a card game. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_SPADE);
    npc.AddWinCutscene(condition, "cardClubWinSpade");
    /* Chat dialogue to use at all times. Shared with the other card club members. Should make them easier to find. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Man, I love cards."
    });
    sNpcs[npc.name] = npc;

    /* Found in the third floor office southeast of the desk. Always in the map but also part of the card club side */
    /* quest. */
    npc = NonPlayerCharacter("ccQueen", FEMALE_4_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    /* Note: This particular NPC's min and max card levels vary with the chapter in the card club side quest quest. */
    /* See TryGetNpc(). */
    /* Cutscene to play after the player beats this NPC in a card game during the card club side quest. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_QUEEN);
    npc.AddWinCutscene(condition, "cardClubWinQueen");
    /* Chat dialogue to use during the card club side quest but not before nor after. */
    condition = Condition(vector<Condition::ConditionExpression>
    {
        {
            /* var: */ CONDITION_VARIABLE_CARD_CLUB_CHAPTER,
            /* op: */ CONDITION_OPERATOR_GREATER_THAN,
            /* val: */ CARD_CLUB_CHAPTER_UNSTARTED,
            /* varVal: */ 0
        },
        {
            /* var: */ CONDITION_VARIABLE_CARD_CLUB_CHAPTER,
            /* op: */ CONDITION_OPERATOR_LESS_THAN,
            /* val: */ CARD_CLUB_CHAPTER_FINISHED,
            /* varVal: */ 0
        }
    }, CONDITION_LOGICAL_OPERATOR_AND);
    npc.AddDialogue(condition, vector<string>
    {
        "Man, I love cards."
    });
    /* Non-card club side quest dialogue. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "I study stuff as the headmaster's aide.",
        "We recently discovered memory loss is a possible side effect of... what was it again?"
        /* You know, the memory loss thing seems like something they'd have noticed. Like, if you're 18 and, like, 10 */
        /* years of your life were just missing from your memory... you'd notice, right? */
    });
    sNpcs[npc.name] = npc;

    /* Found in the infirmary sitting at a desk. Always in the map but also part of the card club side quest. */
    npc = NonPlayerCharacter("ccKing", FEMALE_0_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    /* Note: This particular NPC's min and max card levels vary with the chapter in the card club side quest quest. */
    /* See TryGetNpc(). */
    /* Cutscene to play after the player beats this NPC in a card game during the card club side quest. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL, CARD_CLUB_CHAPTER_KING);
    npc.AddWinCutscene(condition, "cardClubWinKing");
    /* Chat dialogue to use during the card club side quest but not before nor after. */
    condition = Condition(vector<Condition::ConditionExpression>
    {
        {
            /* var: */ CONDITION_VARIABLE_CARD_CLUB_CHAPTER,
            /* op: */ CONDITION_OPERATOR_GREATER_THAN,
            /* val: */ CARD_CLUB_CHAPTER_UNSTARTED,
            /* varVal: */ 0
        },
        {
            /* var: */ CONDITION_VARIABLE_CARD_CLUB_CHAPTER,
            /* op: */ CONDITION_OPERATOR_LESS_THAN,
            /* val: */ CARD_CLUB_CHAPTER_FINISHED,
            /* varVal: */ 0
        }
    }, CONDITION_LOGICAL_OPERATOR_AND);
    npc.AddDialogue(condition, vector<string>
    {
        "Man, I love cards."
    });
    /* Non-card club side quest dialogue. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Being the school doctor is a busy job.",
        "Can't you kids just not get sick? Is that so hard?"
    });
    sNpcs[npc.name] = npc;

    /* Found in the northwestern classroom. Always in the map as the instructor standing at the desk but also part of */
    /* the card club side quest. */
    npc = NonPlayerCharacter("ccMasterKing", FEMALE_5_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    /* Note: This particular NPC's min and max card levels vary with the chapter in the card club side quest quest. */
    /* See TryGetNpc(). */
    /* Cutscene to play after the player beats this NPC in a card game during the card club side quest. */
    condition = Condition(CONDITION_VARIABLE_CARD_CLUB_CHAPTER, CONDITION_OPERATOR_EQUAL,
        CARD_CLUB_CHAPTER_MASTER_KING);
    npc.AddWinCutscene(condition, "cardClubWinMasterKing");
    /* Chat dialogue to use during the card club side quest but not before nor after. */
    condition = Condition(vector<Condition::ConditionExpression>
    {
        {
            /* var: */ CONDITION_VARIABLE_CARD_CLUB_CHAPTER,
            /* op: */ CONDITION_OPERATOR_GREATER_THAN,
            /* val: */ CARD_CLUB_CHAPTER_UNSTARTED,
            /* varVal: */ 0
        },
        {
            /* var: */ CONDITION_VARIABLE_CARD_CLUB_CHAPTER,
            /* op: */ CONDITION_OPERATOR_LESS_THAN,
            /* val: */ CARD_CLUB_CHAPTER_FINISHED,
            /* varVal: */ 0
        }
    }, CONDITION_LOGICAL_OPERATOR_AND);
    npc.AddDialogue(condition, vector<string>
    {
        "Man, I love cards."
    });
    /* Add a cutscene that will re-reward the player with a unique card if that card was lost. */
    condition = Condition(vector<Condition::ConditionExpression>
    {
        /* If the card club side quest has been finished. */
        {
            /* var: */ CONDITION_VARIABLE_CARD_CLUB_CHAPTER,
            /* op: */ CONDITION_OPERATOR_EQUAL,
            /* val: */ CARD_CLUB_CHAPTER_FINISHED,
            /* varVal: */ 0
        },
        /* If the player has less than one copy of card ID 106, the one awarded for finishing the side quest. */
        {
            /* var: */ CONDITION_VARIABLE_NUMBER_OF_CARD_N,
            /* op: */ CONDITION_OPERATOR_LESS_THAN,
            /* val: */ 1,
            /* varVal: */ 106 /* Card ID 106. */
        }
    }, CONDITION_LOGICAL_OPERATOR_AND);
    npc.AddChatCutscene(condition, "cardClubSideQuestLostAndFound");
    /* Non-card club side quest dialogue. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Tomorrow's lesson covers underwater basket weaving."
    });
    sNpcs[npc.name] = npc;

    /******************************************************************************************************************/
    /* Hot dog side quest.                                                                                            */

    /* Found in the cafeteria, in the southeast seat of the center north table. Part of the hot dog side quest. */
    npc = NonPlayerCharacter("hotDogFan0", MALE_4_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    /* Mid-quest dialogue. */
    condition = Condition(CONDITION_VARIABLE_HOT_DOG_CHAPTER, CONDITION_OPERATOR_LESS_THAN, HOT_DOG_CHAPTER_FINISHED);
    npc.AddDialogue(condition, vector<string>
    {
        "My friends have quizzes for you too."
    });
    /* Post-quest dialogue. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "We work together to buy all the hot dogs before this one blond guy can get any."
    });
    /* Trigger a cutscene if the hot dog side quest has not yet started. This is the first quiz of four in the side */
    /* quest. */
    condition = Condition(CONDITION_VARIABLE_HOT_DOG_CHAPTER, CONDITION_OPERATOR_EQUAL, HOT_DOG_CHAPTER_UNSTARTED);
    npc.AddChatCutscene(condition, "hotDogQuiz0");
    sNpcs[npc.name] = npc;

    /* Found in the cafeteria, in the northeast seat of the center north table. Part of the hot dog side quest. */
    npc = NonPlayerCharacter("hotDogFan1", CHILD_1_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    /* Pre-question and post-quest dialogue. This condition has two expressions that can be read as: */
    /* "if ((hot dog chapter < second quiz) || (hot dog chapter >= finished))" where this NPC gives the second quiz. */
    condition = Condition(vector<Condition::ConditionExpression>
    {
        {
            /* var: */ CONDITION_VARIABLE_HOT_DOG_CHAPTER,
            /* op: */ CONDITION_OPERATOR_LESS_THAN,
            /* val: */ HOT_DOG_CHAPTER_SECOND_QUIZ,
            /* varVal: */ 0
        },
        {
            /* var: */ CONDITION_VARIABLE_HOT_DOG_CHAPTER,
            /* op: */ CONDITION_OPERATOR_GREATER_THAN_OR_EQUAL,
            /* val: */ HOT_DOG_CHAPTER_FINISHED,
            /* varVal: */ 0
        }
    }, CONDITION_LOGICAL_OPERATOR_OR);
    npc.AddDialogue(condition, vector<string>
    {
        "Sonoran hot dogs are my favorite."
    });
    /* Mid-quest dialogue. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "My friends have quizzes for you too."
    });
    /* Trigger a cutscene if the hot dog side quest has progressed to the second quiz. This cutscene and the ones */
    /* after it will reset the hot dog side quest chapter if the player chooses the wrong answer. */
    condition = Condition(CONDITION_VARIABLE_HOT_DOG_CHAPTER, CONDITION_OPERATOR_EQUAL, HOT_DOG_CHAPTER_SECOND_QUIZ);
    npc.AddChatCutscene(condition, "hotDogQuiz1");
    sNpcs[npc.name] = npc;

    /* Found in the cafeteria, in the northwest seat of the center north table. Part of the hot dog side quest. */
    npc = NonPlayerCharacter("hotDogFan2", FEMALE_9_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    /* Pre-question and post-quest dialogue. This condition has two expressions that can be read as: */
    /* "if ((hot dog chapter < third quiz) || (hot dog chapter >= finished))" where this NPC gives the third quiz. */
    condition = Condition(vector<Condition::ConditionExpression>
    {
        {
            /* var: */ CONDITION_VARIABLE_HOT_DOG_CHAPTER,
            /* op: */ CONDITION_OPERATOR_LESS_THAN,
            /* val: */ HOT_DOG_CHAPTER_THIRD_QUIZ,
            /* varVal: */ 0
        },
        {
            /* var: */ CONDITION_VARIABLE_HOT_DOG_CHAPTER,
            /* op: */ CONDITION_OPERATOR_GREATER_THAN_OR_EQUAL,
            /* val: */ HOT_DOG_CHAPTER_FINISHED,
            /* varVal: */ 0
        }
    }, CONDITION_LOGICAL_OPERATOR_OR);
    npc.AddDialogue(condition, vector<string>
    {
        "Do ya think ya'd still like hot dogs if you knew what's in 'em?"
    });
    /* Mid-quest dialogue. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "My friends have quizzes for you too."
    });
    /* Trigger a cutscene if the hot dog side quest has progressed to the third quiz. This cutscene and the ones */
    /* immediately before and after it will reset the hot dog side quest if the player chooses the wrong answer. */
    condition = Condition(CONDITION_VARIABLE_HOT_DOG_CHAPTER, CONDITION_OPERATOR_EQUAL, HOT_DOG_CHAPTER_THIRD_QUIZ);
    npc.AddChatCutscene(condition, "hotDogQuiz2");
    sNpcs[npc.name] = npc;

    /* Found in the cafeteria, in the southwest seat of the center north table. Part of the hot dog side quest. */
    npc = NonPlayerCharacter("hotDogFan3", MALE_7_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Who cares if hot dogs are sandwiches or not? They taste good so I eat them."
    });
    /* Trigger a cutscene if the hot dog side quest has progressed to the fourth and final quiz. This cutscene will */
    /* reset the hot dog side quest if the player chooses the wrong answer. If, however, the player chooses the right */
    /* answer then the player is rewarded with a unique card. */
    condition = Condition(CONDITION_VARIABLE_HOT_DOG_CHAPTER, CONDITION_OPERATOR_EQUAL, HOT_DOG_CHAPTER_FOURTH_QUIZ);
    npc.AddChatCutscene(condition, "hotDogQuiz3");
    /* Add a cutscene that will re-reward the player with a unique card if that card was lost. */
    condition = Condition(vector<Condition::ConditionExpression>
    {
        /* If the hot dog side quest has been finished. */
        {
            /* var: */ CONDITION_VARIABLE_HOT_DOG_CHAPTER,
            /* op: */ CONDITION_OPERATOR_EQUAL,
            /* val: */ HOT_DOG_CHAPTER_FINISHED,
            /* varVal: */ 0
        },
        /* If the player has less than one copy of card ID 103, the one awarded for finishing the side quest. */
        {
            /* var: */ CONDITION_VARIABLE_NUMBER_OF_CARD_N,
            /* op: */ CONDITION_OPERATOR_LESS_THAN,
            /* val: */ 1,
            /* varVal: */ 103 /* Card ID 103. */
        }
    }, CONDITION_LOGICAL_OPERATOR_AND);
    npc.AddChatCutscene(condition, "hotDogSideQuestLostAndFound");
    sNpcs[npc.name] = npc;
}

static void _PopulateUniqueCardNpcs(void)
{
    /* Found in the parking lot between the two benches. She took a very long time to realize something obvious. */
    NonPlayerCharacter npc("definitionOfSlow", FEMALE_3_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 47; /* Card ID 47. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "One of my favorite games has cities with names like \"Cerulean\" and \"Lavender.\"",
        "It was years, decades even, before I realized they were all color references."
    });
    sNpcs[npc.name] = npc;

    /* Guard stationed at the reception turnstyles between the first floor hall and the promenade. */
    npc = NonPlayerCharacter("receptionGuard", MALE_5_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.uniqueCardId = 77; /* Card ID 77. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "I'm on guard duty.",
        "Gee, I'm thirsty."
    });
    sNpcs[npc.name] = npc;

    /* Found in the northwest room of the infirmary. Needs medical attention or a reunion at the northern crater. */
    npc = NonPlayerCharacter("sickGuy", MALE_6_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    npc.uniqueCardId = 78; /* Card ID 78. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "ooh......aaah.........aghhhh......"
    });
    sNpcs[npc.name] = npc;

    /* Found in the northeast infirmary room. Dreamt he was a machine gun-wielding moron with frequent leg cramps. */
    npc = NonPlayerCharacter("dreamer", MALE_3_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 79; /* Card ID 79. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "I dreamt I was a moron..."
    });
    sNpcs[npc.name] = npc;

    /* Found in the library, sitting at a desk in the northeast corner. She has time magic that allows her to commit */
    /* crimes across decades where she forces current-day people to possess people in the past without the consent */
    /* of either party. */
    npc = NonPlayerCharacter("timeCriminal", FEMALE_8_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 80; /* Card ID 80. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "You can find out things about the past that you never knew.",
        "And from what you've learned, you may see some things differently in the present.",
        "You're the one that changes. Not the past."
    });
    sNpcs[npc.name] = npc;

    /* Found in the path to the parking lot. Dismisses the "he's dead and the rest of the story is just the dream of */
    /* a dying mind" theory. */
    npc = NonPlayerCharacter("notDead", MALE_11_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 81; /* Card ID 81. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "He's not dead.",
        "It was just ice magic he'd survived a hundred times before and it clearly hit him in the shoulder anyway."
    });
    sNpcs[npc.name] = npc;

    /* Found in the ballrom. Expresses the correct opinion about extra tight clothing. */
    npc = NonPlayerCharacter("cerealGoldstein", MALE_4_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 82; /* Card ID 82. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Spandex: it's a privilege, not a right."
    });
    sNpcs[npc.name] = npc;

    /* Found in the outer dormitory room. Speaks highly of his grandpa's card deck while having a terrible one. */
    npc = NonPlayerCharacter("highSchoolPharaoh", MALE_9_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.minCardLevelOverride = 1;
    npc.maxCardLevelOverride = 1;
    npc.uniqueCardId = 83; /* Card ID 83. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "My grandpa's deck has no pathetic cards." /* Nah, it only has pathetic cards. That's the joke. */
    });
    sNpcs[npc.name] = npc;

    /* Found in the second floor hall in the northwestern corner by the door that isn't a door. Has an "ignorance is */
    /* bliss" philosophy regarding video games. */
    npc = NonPlayerCharacter("videoGameMysteries", FEMALE_3_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 84; /* Card ID 84. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "When playing a video game, just forget words like \"how\" or \"why.\" You'll be happier that way.",
        "Is there a town with a dozen people but only two houses and one bed between them? Don't worry about it."
    });
    sNpcs[npc.name] = npc;

    /* Found in the first floor hall by the northern exit to the dormitory. Quotes true but unfortunate song lyrics. */
    npc = NonPlayerCharacter("depressingLyrics", CHILD_0_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 85; /* Card ID 85. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "16 just held such better days. Days when I still felt alive.",
        "I couldn't wait 'til I got home. To pass the time in my room alone."
    });
    sNpcs[npc.name] = npc;

    /* Found at the front gate conveniently blocking the eastern path. Quotes true and fortunate song lyrics. */
    npc = NonPlayerCharacter("hopefulLyrics", FEMALE_1_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 86; /* Card ID 86. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "It's just a bad day, not a bad life."
    });
    sNpcs[npc.name] = npc;

    /* Found in the training center's northeastern corner. Does anything he must to achieve his dream. */
    npc = NonPlayerCharacter("falconOfLight", CHILD_1_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 87; /* Card ID 87. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "I want wings."
    });
    sNpcs[npc.name] = npc;

    /* Sitting in the southwestern seat of the cafeteria. A culturally ambiguous thief with a mature view of death. */
    npc = NonPlayerCharacter("afraidOfLightning", FEMALE_9_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 88; /* Card ID 88. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Memories are nice, but that's all they are."
    });
    sNpcs[npc.name] = npc;

    /* Standing on the western side of the promende. Talks about a magical lamp with el diablo trapped inside. */
    npc = NonPlayerCharacter("magicLamp", MALE_8_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 89; /* Card ID 89. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "I once found a magical lamp with a demon inside.",
        "Where'd I find it? Don't worry about that."
    });
    sNpcs[npc.name] = npc;

    /* Walking around the stage in the quad. A struggler. */
    npc = NonPlayerCharacter("blackSwordsman", MALE_0_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 90; /* Card ID 90. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "I guess even if you force back what was lost, it still won't be the way it was."
    });
    sNpcs[npc.name] = npc;

    /* Found in the promenade, on the eastern side near the southern exit(s). A mild self-insert. */
    npc = NonPlayerCharacter("modernTech", CHILD_2_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 91; /* Card ID 91. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Technology is so cool. Things get faster, easier, and just better over time.",
        "Except the web and printers. They get worse."
    });
    sNpcs[npc.name] = npc;

    /* On the eastern side of the first-floor hall. Asks an uncomfortable question about the school's nature. */
    npc = NonPlayerCharacter("kidsShouldntBeSoldiers", CHILD_1_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 92; /* Card ID 92. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "This school is so peaceful.",
        "What if there was a school that taught kids to be soldiers?",
        "That would be messed up."
    });
    sNpcs[npc.name] = npc;

    /* Found west of the first floor elevator. Worries about how much he enjoys nostalgia. Another self-insert. */
    npc = NonPlayerCharacter("nostalgia", MALE_2_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 93; /* Card ID 93. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "I've heard seeking nostalgia means you're unhappy with your current life.",
        "I replay and rewatch things from my childhood all the time.",
        "Am I okay?"
    });
    sNpcs[npc.name] = npc;

    /* Found roaming around the northwestern corner of the northern half of the quad path. Thinks too much. */
    npc = NonPlayerCharacter("anxiousTeenBoy", MALE_11_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 94; /* Card ID 94. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "I hate having nothing to do. It gets me thinking too much."
    });
    sNpcs[npc.name] = npc;

    /* Standing at the bend of the library path. Shares well-known wisdom that is rarely followed. */
    npc = NonPlayerCharacter("disciplineNotMotivation", FEMALE_1_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 95; /* Card ID 95. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Motivation seems like a good thing. The problem is you don't have it when you need it.",
        "Discipline is better."
    });
    sNpcs[npc.name] = npc;

    /* Standing at the northern end of the cafeteria path right outside the cafeteria. Has a good idea. */
    npc = NonPlayerCharacter("moreHotDogs", FEMALE_0_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 96; /* Card ID 96. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "The cafeteria always runs out of hot dogs. Why don't they just make more?"
    });
    sNpcs[npc.name] = npc;

    /* Sitting at the infirmary's southwestern desk. Has advice I once read and liked so it's being shared. */
    npc = NonPlayerCharacter("windUpBird", MALE_6_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 97; /* Card ID 97. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Spend your money on the things money can buy. Spend your time on the things money can't buy."
    });
    sNpcs[npc.name] = npc;

    /* Found in the southwestern corner of the training center. Shares a quote from some guy's journal. */
    npc = NonPlayerCharacter("marcus", MALE_9_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 98; /* Card ID 98. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "I have often wondered how it is that every man loves himself more than all the rest of men, but yet sets less "
        "value on his own opinion of himself than on the opinion of others."
    });
    sNpcs[npc.name] = npc;

    /* Found at the front gate. Enjoys quoting a very French video game. */
    npc = NonPlayerCharacter("stopQuotingPapa", CHILD_1_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 99; /* Card ID 99. */
    /* This character's dialogue is a special case. It's determined when the model is retrieved. See TryGetNpc(). */
    sNpcs[npc.name] = npc;

    /* Found in the southeast classroom behind the instructor's desk. Enjoys thinking for its own sake. */
    npc = NonPlayerCharacter("epictetus", MALE_11_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.uniqueCardId = 100; /* Card ID 100. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "If you want to improve, be content to be thought foolish and stupid."
    });
    sNpcs[npc.name] = npc;

    /* Found in the path to the dormitory. The player's long-forgotten sister with some sage wisdom. */
    npc = NonPlayerCharacter("wiseSister", FEMALE_6_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 101; /* Card ID 101. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "If you think and worry too much, everything tends to turn bad."
    });
    sNpcs[npc.name] = npc;

    /* Found in the path to the infirmary. Has all the cats eight bits will allow him to have. */
    npc = NonPlayerCharacter("middleAgedPsycho", MALE_2_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 102; /* Card ID 102. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "My house, there's like 256 cats, yeah.",
        "Yeah, but what's weird is I can't count no more than that."
    });
    sNpcs[npc.name] = npc;

    /* Card ID 103 is a reward for completing the hot dog side quest. In that sense, it's held by NPC "hotDogFan3" */
    /* who is defined elsewhere and whose chat cutscene may give the card to the player. */

    /* Broods on the training center deck's western edge. */
    npc = NonPlayerCharacter("insecureTeenBoy", MALE_11_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 104; /* Card ID 104. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "To tell you the truth... I worry too much about what others think of me."
    });
    sNpcs[npc.name] = npc;

    /* Card ID 105 is a reward for completing the pigtail side quest. In that sense, it's held by NPC "pigtailGirl" */
    /* who is defined elsewhere and whose chat cutscene gives the card to the player. */

    /* Card ID 106 is a reward for completing the card club side quest. In that sense, it's held by NPC */
    /* "ccMasterKing" who is defined elsewhere and whose win cutscene give the card to the player. */

    /* Got lost in the cave accessible from the dormitory. If the player finds him, a cutscene rewards the player */
    /* with a unique card (ID 107). */
    npc = NonPlayerCharacter("lostSpelunker", MALE_2_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Thanks again for finding me!"
    });
    /* This cutscene is triggered by the player having less than one copy of card ID 107. */
    const int cardId = 107;
    Condition condition(CONDITION_VARIABLE_NUMBER_OF_CARD_N, CONDITION_OPERATOR_LESS_THAN, 1, &cardId);
    npc.AddChatCutscene(condition, "caveCardReward");
    sNpcs[npc.name] = npc;

    /* The character with card ID 108 would go here if he was a character. The player is rewarded with card 108 if */
    /* he/she finds the trash can man, a non-existent character that is part of the "trashCanMan" cutscene. In this */
    /* cutscene, the player is technically speaking to a trash can rather than a character. */

    /* Walks around his (northeastern) dorm room. Appears to distance himself from others by showing a lack of */
    /* interest or concern. And, yeah, the character was supposed to be all "life is simpler if I don't let anyone */
    /* get close to me." On the other hand, the things they translated to "...Whatever" were more like "nothing in */
    /* particular," "sure, good enough," or "my bad." He said "my bad" (悪かったな) often enough that the terrorist */
    /* girl was able to predict he'd say it in the space scene. But that makes him overly apologetic, right? Not */
    /* emotionally distant. Still, this NPC needs a name and I grew up with the English version so... */
    npc = NonPlayerCharacter("emotionallyDistantTeenBoy", MALE_11_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.uniqueCardId = 109; /* Card ID 109. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "...Whatever."
    });
    sNpcs[npc.name] = npc;
}

static void _PopulateUncategorizedNpcs(void)
{
    /* Superboss. Has the highest difficulty and high-level cards. He was the champion before the player. */
    NonPlayerCharacter npc("red", RED_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.minCardLevelOverride = 7;
    npc.maxCardLevelOverride = 7;
    npc.ruleFlagsOverrides = CARD_RULE_BIT_FLAG_OPEN | CARD_RULE_BIT_FLAG_PLUS | CARD_RULE_BIT_FLAG_SAME;
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "........"
    });
    sNpcs[npc.name] = npc;

    /* Cafeteria lady standing behind the counter. Proclaims the sad state of the hot dog supply. */
    /* (Just so there is no confusion, her name is a reference to The Soup Nazi, an episode of Seinfeld.) */
    npc = NonPlayerCharacter("theHotDogNazi", FEMALE_2_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "No more hot dogs today."
        /* Note: There are never any hot dogs. I'm sorry, this is a card game. There's no food. */
    });
    sNpcs[npc.name] = npc;

    /* In the basement cave lobby/entrance. Gives the user a warning before the superboss fight. */
    npc = NonPlayerCharacter("superBossWarning", FEMALE_6_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "The guy ahead is tough. You should save."
    });
    sNpcs[npc.name] = npc;

    /* Found in the northwest room of the infirmary. Explains that the guy next to her are sick. */
    npc = NonPlayerCharacter("friendOfSickGuy", FEMALE_4_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "This guy are sick."
    });
    sNpcs[npc.name] = npc;

    /* Found in the second floor hall outside the southeastern classroom. She's just a cruel joke. */
    npc = NonPlayerCharacter("randomRule", FEMALE_5_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    npc.ruleFlagsOverrides = CARD_RULE_BIT_FLAG_RANDOM; /* Please forgive me. */
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "The \"Random\" rule has spread throughout this region.",
        "Scared ya, didn't I?"
    });
    sNpcs[npc.name] = npc;

    /* Walks around the promenade. Complains about students skateboarding. Dude needs to chill. */
    npc = NonPlayerCharacter("skateboardHater", MALE_5_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "No skateboarding!"
    });
    sNpcs[npc.name] = npc;

    /* Found in the parking lot next to the truck he got stuck after trying a three-point turn. */
    npc = NonPlayerCharacter("internationalManOfMystery", MALE_1_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Three-point turns are hard."
    });
    sNpcs[npc.name] = npc;

    /* Found in the parking lot next to the stuck truck. Mocks the driver for doing it once before. */
    npc = NonPlayerCharacter("fembot", FEMALE_5_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "He's done this before. In a super villain's lair."
    });
    sNpcs[npc.name] = npc;

    /* Found in the ballroom, standing against the west wall. He's the best looking guy there. */
    npc = NonPlayerCharacter("bestLookingGuy", MALE_8_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.minCardLevelOverride = 6;
    npc.maxCardLevelOverride = 7;
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "I'm the best looking guy here."
    });
    sNpcs[npc.name] = npc;

    /* Found anywhere. A generic character meant for reuse in different maps. */
    npc = NonPlayerCharacter("generic0", MALE_4_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "If your cards are low levels, try using the Plus rule.",
        "It can be even more powerful with the Combo rule."
    });
    sNpcs[npc.name] = npc;

    /* Found anywhere. A generic character meant for reuse in different maps. */
    npc = NonPlayerCharacter("generic1", FEMALE_7_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Did you know you can \"FLY\" to specific places?",
        "It's what they call \"fast travel.\""
    });
    sNpcs[npc.name] = npc;

    /* Found anywhere. A generic character meant for reuse in different maps. */
    npc = NonPlayerCharacter("generic2", MALE_3_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "You can choose which rules are used in a card game.",
        "People call it \"SETTINGS\" I think.",
        "But a handful of people can still insist on specific rules."
    });
    sNpcs[npc.name] = npc;

    /* Found anywhere. A generic character meant for reuse in different maps. */
    npc = NonPlayerCharacter("generic3", CHILD_1_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_TESLA);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Check out your \"STATUS\" if you're curious about your progress."
    });
    sNpcs[npc.name] = npc;

    /* Found anywhere. A generic character meant for reuse in different maps. */
    npc = NonPlayerCharacter("generic4", FEMALE_4_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Be careful with who you challenge.",
        "Losing a game means losing a card."
    });
    sNpcs[npc.name] = npc;
 
    /* Found anywhere. A generic character meant for reuse in different maps. */
    npc = NonPlayerCharacter("generic5", MALE_4_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Check \"HINT\" if you don't know what to do."
    });
    sNpcs[npc.name] = npc;

    /* Found anywhere. A generic character meant for reuse in different maps. */
    npc = NonPlayerCharacter("generic6", FEMALE_2_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Did you know you're allowed to run here?",
        "You can run by holding the cancel button or making it the default speed in \"SETTINGS.\""
    });
    sNpcs[npc.name] = npc;

    /* Found anywhere. A generic character meant for reuse in different maps. */
    npc = NonPlayerCharacter("generic7", MALE_1_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_VIZZINI);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Your progress is saved automatically when you win, lose, get a new card, and other times.",
        "But you can also save whenever you want."
    });
    sNpcs[npc.name] = npc;

    /* Found anywhere. A generic character meant for reuse in different maps. Hints at the trash can man side quest. */
    npc = NonPlayerCharacter("generic8", MALE_9_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "You can interact with more than just people.",
        "There's the map in the main hall and signs and... trash cans if you're a bit odd."
    });
    sNpcs[npc.name] = npc;

    /* Found anywhere. A generic character meant for reuse in different maps. Hints at the pigtail side quest. */
    npc = NonPlayerCharacter("generic9", FEMALE_3_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "There's a girl in the library with a crush.",
        "She's a bit shy and could probably use some help."
    });
    sNpcs[npc.name] = npc;

    /* Found anywhere. A generic character meant for reuse in different maps. Hints at the hot dog side quest. */
    npc = NonPlayerCharacter("generic10", CHILD_2_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "I met some people in the cafeteria doing something like a game of trivia.",
        "I wasn't smart enough though."
    });
    sNpcs[npc.name] = npc;

    /* Found anywhere. A generic character meant for reuse in different maps. Hints at the card club side quest. */
    npc = NonPlayerCharacter("generic11", CHILD_0_CHARACTER_TEXTURE_INDEX, CARD_DIFFICULTY_EULER);
    npc.AddDialogue(Condition::Default(), vector<string>
    {
        "Hey, have you heard? There is a card club here.",
        "They're looking for worthy oppponents day and night."
    });
    sNpcs[npc.name] = npc;
}
