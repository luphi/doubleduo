/**
 * @file subscreen.hpp
 * @brief Declaration of an abstract subscreen class, a child of the parent cards screen.
 */

#ifndef _SUBSCREEN_HPP_
#define _SUBSCREEN_HPP_

#include <string> /* std::string */
#include <utility> /* std::pair */
#include <vector> /* std::vector */

using std::pair;
using std::string;
using std::vector;

#include "raylib.h"

#include "globals.hpp"
#include "input.hpp"
#include "map.hpp"

/** @brief Codes for transitions between subscreens or for signaling a transition from this (parent) screen. */
enum
{
    SUBSCREEN_NONE = -1, /**< The lack of a subscreen. Used primarily to indicate a subscreen is not transitioning. */
    SUBSCREEN_PREGAME = 0, /**< The initial, pre-game subscreen where cards are selected for the game. */
    SUBSCREEN_INGAME, /**< The second, in-game subscreen where the game occurs. */
    SUBSCREEN_POSTGAME, /**< The third, post-game subscreen where a card is taken from the loser by the winner. */
    SUBSCREEN_EXIT, /**< Not a subscreen. This value indicates a transition from the (parent) screen. */
};

/**
 * @brief A screen within a screen meant to be nested within the card game screen, CardsScreen.
 *
 * @details This exists because a card game consists of three phases that share very little apart from taking place
 * inside the same map. This strongly resembles the Screen class but has a couple notable additions:
 * 1) Subscreens are passed a map and camera when loaded. This allows them to use elements in the map for their layouts.
 * 2) Subscreens have entry and exit events in a finite-state machine sense.
 */
class Subscreen
{
public:
    bool isPaused; /**< `true` when the subscreen is sorta paused in order to ask the user a question like "EXIT?" or
                        "FORFEIT?" or "SKIP?". */

    /** @brief Default constructor. Assigns initial values to member variables. */
    Subscreen(void);

    /** @brief Empty virtual destructor. Creates defined 'delete' behavior for child classes. */
    virtual ~Subscreen(void);

    /** @brief Called once per time step in order to progress at a fixed rate. */
    virtual void Step(void);

    /**
     * @brief Responds to the given input event. The results of this input will depend on the subscreen and its state.
     * @param input User input from a keyboard, mouse, or gamepad.
     */
    virtual void Respond(const Input& input);

    /** @brief Draws the subscreen. This is called after the (cards room) map has been drawn. */
    virtual void Draw(void);

    /**
     * @brief Performs initialization that requires graphics.
     * @param map Reference of the cards room map the card game will happen in.
     * @param camera The camera used to draw the map. For mapping world coordinates to and from screen coordinates.
     */
    virtual void Load(const Map& map, const Camera2D& camera);

    /** @brief Frees any resources allocated by Load() that would not automatically be destructed. */
    virtual void Unload(void);

    /**
     * @brief Enters the subscreen, in a Finite State Machine (FSM) sense. In other words, "You're in charge now. Go!"
     * @param isDemo Flag indicating if the subscreen should operate in a demonstration mode. Demonstration mode
     *               disables some operations for the purpose of a tutorial.
     */
    virtual void Enter(bool isDemo);

    /** @brief Exits the subscreen, in a Finite State Machine (FSM) sense. */
    virtual void Exit(void);

    /**
     * @brief Gets an ID of the subscreen to transition to, or the "none" ID if this subscreen should remain active.
     * @return Enumeration value indicating a subscreen to transition to.
     */
    virtual int GetTransition(void);

protected:
    bool _isDemo; /**< `true` enables demonstration mode where the subscreen avoids doing things that are not necessary
                       to explain card game concepts. `false` enables a regular card game with user input. */
    int _nextSubscreenId; /**< Enumeration value for the next subscreen. Set to "none" when not transitioning. */

    /**
     * @brief Signals a transition from this subscreen to another.
     * @param toSubscreenId ID of the subscreen to transition to.
     */
    void _TransitionToSubscreen(int toSubscreenId);

    /**
     * @brief Builds a collection of key-value pairs identifying which card rules are on and which are off.
     *
     * @details Builds a collection of pairs intended for use with a KeyValuePairs view. The keys and values are both
     * strings with keys being the rule (e.g. "PLUS") and the value being "ON" or "OFF" depending on the flags in the
     * given parameters.
     *
     * @param params Parameters for the card game whose rules are to be used.
     * @return Collection of key-value pairs detailing card rules, like "SAME" -> "ON".
     */
    static vector<pair<string, string>> _GetRulesPairs(const CardParameters& params);

    /**
     * @brief Gets the appropriate velocity for a card fly-in or fly-out animation for the given start and stop points.
     *
     * @details Determines the correct velocity, in pixels per second, for a card view that will do a fly-in or fly-out
     * animation in which it smoothly translates from one position to another. The velocity is either a constant maximum
     * velocity or the velocity necessary to translate the card within the constant duration, whichever is greater.
     *
     * @param from The start point on the X or Y axis which the card begins at.
     * @param to The stop point on the X or Y axis that the card will fly to.
     * @return Single-axis velocity, in pixels per second, the should be translated at.
     */
    static float _GetFlyVelocity(float from, float to);
};

#endif /* _SUBSCREEN_HPP_ */
