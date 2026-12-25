/**
 * @file screen.hpp
 * @brief Declaration of an abstract screen class.
 */

 #ifndef _SCREEN_HPP_
#define _SCREEN_HPP_

#include "input.hpp"

/** @brief IDs of to specific screens as well as a couple codes relating to transitions. */
enum
{
    SCREEN_NONE = -2, /**< Lack of a screen. Used primarily to indicate a screen is not transitioning. */
    SCREEN_EXIT = -1, /**< Not a screen. Indicates a transition from the program (i.e. main() should exit). */
    SCREEN_MAIN_MENU = 0, /**< Main menu screen. */
    SCREEN_PROGRAM_SETTINGS, /**< Program settings screen. */
    SCREEN_GAMEPAD_SETTINGS, /**< Gamepad (binding) settings screen. */
    SCREEN_KEYBOARD_SETTINGS, /**< Keyboard (binding) settings screen. */
    SCREEN_OVERWORLD, /**< Overworld screen. */
    SCREEN_CARDS, /**< Cards screen, or card game screen. */
    SCREEN_DEV, /**< Developer screen. Not normally accessible. */
    SCREEN_LENGTH /**< Not a screen. Indicates the number of usable screen IDs.  */
};

/**
 * @brief Manages input response, drawing, and temporal updates for a single game state.
 *
 * @details Definition of a game screen or state. At any given point, this program is expected to respond to user input
 * and show something. The manner in which it responds and what it shows will depend on the screen. For example, while
 * in a card game, user input determines which card is selected and where it is placed while the hands of cards and
 * board on which they're placed are shown (plus scores, etc.).
 * Screens also have startup and shutdown functionss necessary to structure the overall program. During those calls, the
 * screen will initialize models, load assets, etc. and unload assets, etc., respectively.
 */
class Screen
{
public:
    /** @brief Default constructor. Responsible for assigning initial values for member variables in child classes. */
    Screen(void);

    /** @brief Empty virtual destructor. Provides defiend "delete" behavior for child classes. */
    virtual ~Screen(void);

    /** @brief Called once per time step in order to advance at a fixed rate. */
    virtual void Step(void);

    /**
     * @brief Responds to the given user input.
     *
     * @details Responds to the given input event based on the current context. Exactly what actions this input
     * triggers, if any, will depend on the screen and its current state.
     *
     * @param input User input from a keyboard, mouse, or gamepad.
     */
    virtual void Respond(const Input& input);

    /**
     * @brief Draws low-resolution parts of the frame.
     *
     * @details Draws low-resolution parts of a single frame. Exactly what those parts are will very but generally
     * includes non-text visuals like maps and characters. This draw targets a render texture.
     */
    virtual void DrawLoRes(void);

    /**
     * @brief Draws high-resolution parts of the frame.
     *
     * @details Draws high-resolution parts of a single frame. This includes text but isn't reserved for text alone.
     * This draw call targets the framebuffer and utilizes a camera (with zoom).
     */
    virtual void DrawHiRes(void);

    /** @brief Performs initialization that requires graphics. */
    virtual void Load(void);

    /** @brief Frees any resources allocated by Load() that would not automatically be destructed. */
    virtual void Unload(void);

    /**
     * @brief Enters this screen.
     *
     * @details Enters this screen. This is an idea borrowed from Finite State Machines (FSMs) and means the program is
     * transitioning to this screen (state) and the screen should configure itself appropriately.
     *
     * @param fromScreenId Code of the screen being transitioned from. In other words, the previous screen.
     */
    virtual void Enter(int fromScreenId);

    /**
     * @brief Exits this screen.
     *
     * @details Exits this screen. This is an idea borrowed from Finite State Machines (FSMs) and means the program is
     * tranistioning from this screen (state) and the screen should pause itself.
     *
     * @param toScreenId Code of the screen being transitioned to. In other words, the next screen.
     */
    virtual void Exit(int toScreenId);

    /**
     * @brief Gets an ID of the screen to transition to, or the "none" ID if this screen should remain active.
     *
     * @return Enumeration value indicating a screen to transition to.
     */
    virtual int GetTransition(void);

protected:
    int _nextScreenId; /**< Enumeration value for the next screen. Set to "none" when not transitioning. */

    /**
     * @brief Signals a transition from this screen to another.
     * @param toScreenId ID of the screen to transition to.
     */
    void _TransitionToScreen(int toScreenId);
};

#endif /* _SCREEN_HPP_ */
