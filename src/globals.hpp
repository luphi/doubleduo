/**
 * @file globals.hpp
 * @brief Declarations of global variables, functions, and types for some.
 */

#ifndef _GLOBALS_HPP_
#define _GLOBALS_HPP_

#include <functional> /* std::function */
#include <string> /* std::string */

using std::function;
using std::string;

#include "raylib.h"

#include "card.hpp"
#include "common.hpp"
#include "config.hpp"
#include "constants.hpp"
#include "save.hpp"

/** @brief Information about the low, internal resolution used to render most visuals. */
class RenderParameters
{
public:
    bool isLandscape; /**< `true` when the screen is as wide or wider than the native render resolution, generally
                           called landscape orientation. `false` when the screen is taller than the native resolution,
                           generally called portrait orientation. */
    Rectanglei screenRect; /**< Rectangle representing the screen in low-resolution coordinates. */
    Rectanglei uiRect; /**< Low-resolution rectangle within which any user interface may be drawn. */
    Rectangle target; /**< Destination rectangle, in low-res coordinates, that the render texture will be drawn to. */
    Rectangle source; /**< Region within the low resolution render texture to be drawn to the screen. */
    float zoom; /**< Zoom factor for a camera that will fit the texture to screen. */

    /** @brief Default constructor. */
    RenderParameters(void)
    {
        this->isLandscape = true;
        this->screenRect = RECTANGLEI_INIT;
        this->uiRect = RECTANGLEI_INIT;
        this->target = RECTANGLE_INIT;
        this->source = RECTANGLE_INIT;
        this->zoom = 1.0f;
    }
};

/** @brief Object read by the overworld screen with instructions for it. */
class OverworldParameters
{
public:
    bool isDev; /**< `true` if the overworld screen is being loaded for development purposes, `false` otherwise. */
    string toMapName; /**< Name of the initial map to load. */
    string toPortalName; /**< Name of the portal within the initial map to enter through. */
    Vector2i toTile; /**< Specific tile within the initial map to place the player on. If assigned, this has priority
                          over the portal. */

    /** @brief Default constructor. */
    OverworldParameters(void)
    {
        this->isDev = false;
        this->toMapName = "";
        this->toPortalName = "";
        this->toTile = {/* x: */ -1, /* y: */ -1};
    }
};

/** @brief Object read by the cards screen and its subscreens with instructions for them. */
class CardParameters
{
public:
    bool isDev; /**< `true` if the cards screen is being loaded for development purposes, `false` otherwise. */
    string cutscene; /**< Cutscene to be played within the cards screen when entered. */

    /* Needed pre-game or later: */
    int deck[NUM_CARDS]; /**< Deck from which the player chooses cards for a hand of five. The indices of this array are
                              card IDs in the [0, NUM_CARDS - 1] range and whose values are the number of copies of that
                              card owned by the player. */
    int ruleFlags; /**< Bit flags indicating which rules are in effect. */

    /* Needed in-game or later: */
    int playerCardIds[5]; /**< IDs of the cards in the player's hand. */
    int opponentCardIds[5]; /**< IDs of the cards in the opponent's hand. */
    int elements[3][3]; /**< 2D array of elements, or lack thereof, to be used by the 3x3 board. */
    string opponentName; /**< Name of the non-player character acting as the opponent. */
    int opponentDifficulty; /**< Card playing skill. Basically: easy, medium, or hard. Usually derived from NPC ID. */

    /* Needed post-game: */
    int playerScore; /**< The player's score after the game has ended. */
    int opponentScore; /**< The opponent's score after the game has ended. */

    /** @brief Default constructor. */
    CardParameters(void)
    {
        this->isDev = false;
        this->cutscene = "";
        for (int i = 0; i < NUM_CARDS; i++)
            this->deck[i] = 0;
        this->ruleFlags = CARD_RULE_BIT_FLAG_NONE;
        for (int i = 0; i < 5; i++)
        {
            this->playerCardIds[i] = 0;
            this->opponentCardIds[i] = 0;
        }
        for (int i = 0; i < 3; i++)
        {
            for (int j = 0; j < 3; j++)
                this->elements[i][j] = CARD_ELEMENT_NONE;
        }
        this->opponentName = "";
        this->opponentDifficulty = CARD_DIFFICULTY_TESLA;
        this->playerScore = 5;
        this->opponentScore = 5;
    }
};

extern RenderTexture2D gRenderTexture; /**< Surface used to draw low-resolution parts of a frame. */
extern RenderParameters gRenderParams; /**< Parameters used by the low-resolution render texture. */
extern Camera2D gScreenCamera; /**< Zoom-only camera that scales the low-resolution render texture to the screen. */
extern OverworldParameters gOverworldParams; /**< Parameter to pass to the overworld screen. */
extern CardParameters gCardParams; /**< Parameters to pass to the cards screen and subscreens. */
extern Config gConfig; /**< Program configuration (hopefully) read from disk. Has technical setttings. */
extern Save gSave; /**< Active save (probably) read from disk. Has information about the player's progress. */
extern Font gFont; /**< Font appropriate for the configured language. Basically a texture atlas for drawing text. */
extern string gLogFilePath; /**< Absolute path to the log file for the current execution. */
extern float gTextSpacing; /**< Spacing between characters in pixels. Derived from the global font size. */
extern unsigned int gFrameNumber; /**< Counter. Incremented by one each frame. May overflow. */

/**
 * @brief Shows a message to the user in a way that's impossible to ignore.
 *
 * @details Shows an important message to the user and wait for confirmation it has been seen. This is done on top of
 * whatever the active screen may be. Uses of this should be limited to anything that would produce an error-level log
 * message.
 *
 * @param message A localized message to be displayed.
 * @param onExit [Optional] Function to call when the alert has been dismissed.
 */
extern void Alert(const string& message, function<void(void)> onExit = nullptr);

/**
 * @brief Queue a delegate to be executed on the background thread.
 * @param delegate A void function, lambda, etc. to be invoked.
 */
extern void QueueForBackgroundThread(function<void(void)> delegate);

/**
 * @brief Queue a delegate to be executed on the main/draw thread.
 * @param delegate A void function, lambda, etc. to be invoked.
 */
extern void QueueForMainThread(function<void(void)> delegate);

/**
 * @brief Force screens that have already been loaded to be unloaded and loaded again. Reapplies program-level changes.
 *
 * @details Screens are typically loaded only once per execution (of the program) and load textures, set sizes, and set
 * positions of things in them. This forces them to do that again. Meant for use by the program settings screen.
 */
extern void ReloadScreens(void);

/**
 * @brief Loads the render texture used for low-resolution draws. Unloads the previous render texture if needed.
 *
 * @details Allocates a new render texture that acts as the target for low-resolution drawing. Frees the previous render
 * texture if one was allocated before. This updates three global variables (render parameters, render texture, screen
 * camera) and must be run during a sync.
 */
extern void ReloadRenderTarget(void);

#endif /* _GLOBALS_HPP_ */
