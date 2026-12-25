/**
 * @file input.cpp
 * @brief Implementation of input and related functions.
 */

#include "input.hpp"

#include <cmath> /* fabsf(), roundf() */
#include <string> /* std::string, std::to_string() */

using std::string;
using std::to_string;

#include "raylib.h"

#include "common.hpp"
#include "config.hpp"
#include "constants.hpp"
#include "globals.hpp"

/* This double-expansion preprocessor trick essentially turns #define'd constants into strings. For example, */
/* TO_STRING(KEY_RIGHT) would produce "KEY_RIGHT" as a string constant. */
#define STRINGIFY(s) #s
#define TO_STRING(s) STRINGIFY(s)

/** Circular buffer that holds recent input events. */
static Input sInputBuffer[INPUT_BUFFER_LENGTH];

/** @brief Codes corresponding to forms of input that may be held down. */
enum
{
    /* Keyboard and gamepad buttons. These intentionally match their equivalent VIRTUAL_BUTTON_* values. */
    INPUT_EVENT_UP = 1, /**< D-pad up. */
    INPUT_EVENT_RIGHT, /**< D-pad right. */
    INPUT_EVENT_DOWN, /**< D-pad down. */
    INPUT_EVENT_LEFT, /**< D-pad left. */
    INPUT_EVENT_ACTION, /**< Generic, affirmative action button. */
    INPUT_EVENT_CANCEL, /**< Cancel button. */
    INPUT_EVENT_MENU, /**< Menu button. */
    INPUT_EVENT_CHALLENGE, /**< Challenge button. */
    /* Mouse buttons. */
    INPUT_EVENT_LEFT_MOUSE, /**< Left mouse button. */
    INPUT_EVENT_RIGHT_MOUSE, /**< Right mouse button. */

    INPUT_EVENT_LENGTH /**< Not an event. This value is used as the length of this enumeration of events. */
};

/** @brief Data relating to some input that is held and how long it has been held. */
typedef struct
{
    bool isHeld; /**< `true` indicates the key or button is currently held down, `false` indicates it's relaxed. */
    float timeHeld; /**< Total time, in seconds, the key or button has been held. */
    float accumulator; /**< Counter, in seconds, that tracks the time since the last repeated input push. */
} InputEvent;
#define INPUTEVENT_INIT {/* isHeld: */ false, /* timeHeld: */ 0.0f, /* accumulator: */ 0.0f}

/** Array holding data about keyboard keys, gamepad buttons, or mouse buttons that may be held. Each index is a
 * different event/button. These held events cause repetition of that event if held long enough. So, for example,
 * holding the left mouse button will result in periodic left-clicks. */
static InputEvent sHeldEvents[INPUT_EVENT_LENGTH];

/** Index in the buffer at which the next write of an input event will be done.
 * When this write index is equal to the read index, the buffer is effectively empty. */
static int sInputWriteIndex = 0;

/** Index in the buffer from which the next read (get) will be done.
 * When this read index is equal to the write index, the buffer is effectively empty. */
static int sInputReadIndex = 0;

/** Previous mouse position in low-resolution render coordinates, before the last poll. */
static Vector2i sPrevLoResMousePosition = VECTOR2I_INIT;

/** Simple flag indicating if the joystick is tilted in any direction, as of the most recent poll. */
static bool sIsJoystickTilted = false;

/**
 * D-pad button equivalent of the joystick tilt. For example, pushing the joystick upward is equivalent to a D-pad up.
 */
static int sJoystickAsDpad = VIRTUAL_BUTTON_NONE;

/** Simple flag indicating that input should be ignored if `true`. */
static bool sIsPaused = false;

/** Indicates which peripheral was last used to produce input. */
static int sMostRecentDevice = INPUT_DEVICE_NONE;

/** Indicates which source of directional input, D-pad or joystick, was last used on a gamepad. */
static int sMostRecentGamepadDirectional = GAMEPAD_DIRECTIONAL_NONE;

/** Tracks the time, in seconds, since the last-known key press, button press, mouse movement, etc. */
static float sTimeSinceLastInputInSeconds = 0.0f;

/** Flag set to `true` after input has been idle (i.e. there have been no key/button for some amount of time). */
static bool sIsInputIdle = false;

void InitInput(void)
{
    for (int i = 0; i < INPUT_BUFFER_LENGTH; i++)
        sInputBuffer[i] = INPUT_INIT;
    for (int i = 0; i < INPUT_EVENT_LENGTH; i++)
        sHeldEvents[i] = INPUTEVENT_INIT;

    sInputWriteIndex = 0;
    sInputReadIndex = 0;
    sPrevLoResMousePosition = VECTOR2I_INIT;
    sIsJoystickTilted = false;
    sJoystickAsDpad = VIRTUAL_BUTTON_NONE;
}

void DestroyInput(void)
{
}

/* Forward declaration. */
static void _PushInput(int action, int button, Vector2i position, bool isRepetition, int device, int directional);

void PollInput(void)
{
    /* Track the time since there was any kind of recognized input. (This is incremented by the frame time due to */
    /* input polling in raylib [unfortunately] being done at the end of a frame draw.) */
    sTimeSinceLastInputInSeconds += GetFrameTime();
    sIsInputIdle = sTimeSinceLastInputInSeconds > INPUT_IDLE_TIME_IN_SECONDS;

    /* ----------------------------------------------------- */
    /* Joystick input                                        */

    /* Try to get the current state of the joystick. A joystick has two axes so we'll represent it with a 2D vector. */
    Vector2 joystickTilt = VECTOR2_INIT;
    if (gConfig.joystick == JOYSTICK_LEFT)
    {
        joystickTilt.x = GetGamepadAxisMovement(gConfig.gamepadIndex, GAMEPAD_AXIS_LEFT_X);
        joystickTilt.y = GetGamepadAxisMovement(gConfig.gamepadIndex, GAMEPAD_AXIS_LEFT_Y);
    }
    else if (gConfig.joystick == JOYSTICK_RIGHT)
    {
        joystickTilt.x = GetGamepadAxisMovement(gConfig.gamepadIndex, GAMEPAD_AXIS_RIGHT_X);
        joystickTilt.y = GetGamepadAxisMovement(gConfig.gamepadIndex, GAMEPAD_AXIS_RIGHT_Y);
    }
    /* Determine if the joystick is tilted based on how far it has moved from its home, idle position. */
    const bool wasJoystickTilted = sIsJoystickTilted;
    sIsJoystickTilted = fabsf(joystickTilt.x) > JOYSTICK_THRESHOLD || fabsf(joystickTilt.y) > JOYSTICK_THRESHOLD;

    /* Map the joystick's direction to an equivalent D-pad button. */
    const int prevJoystickAsDpad = sJoystickAsDpad;
    switch (GetDirectionFromVector2(joystickTilt))
    {
    case DIRECTION_SOUTH: sJoystickAsDpad = VIRTUAL_BUTTON_DOWN;  break;
    case DIRECTION_EAST:  sJoystickAsDpad = VIRTUAL_BUTTON_RIGHT; break;
    case DIRECTION_NORTH: sJoystickAsDpad = VIRTUAL_BUTTON_UP;    break;
    case DIRECTION_WEST:  sJoystickAsDpad = VIRTUAL_BUTTON_LEFT;  break;
    }

    if (sIsJoystickTilted && !wasJoystickTilted) /* If newly tilted. */
    {
        _PushInput(INPUT_BUTTON_DOWN, sJoystickAsDpad, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_JOYSTICK);
    }
    else if (!sIsJoystickTilted && wasJoystickTilted) /* If newly idle. */
    {
        _PushInput(INPUT_BUTTON_UP, prevJoystickAsDpad, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_JOYSTICK);
    }
    else if (sIsJoystickTilted && sJoystickAsDpad != prevJoystickAsDpad)
    {
        /* If the joystick was and still is tilted, but the direction changed. */

        /* Let's say the joystick was tilted upward and is now tilted rightward. */
        /* Push an input event indicating the up D-pad button was released... */
        _PushInput(INPUT_BUTTON_UP, prevJoystickAsDpad, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_JOYSTICK);
        /* ...and an input event indicating the right D-pad button was pressed. */
        _PushInput(INPUT_BUTTON_DOWN, sJoystickAsDpad, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_JOYSTICK);
    }

    /* ----------------------------------------------------- */
    /* Keyboard key input                                    */

    if (IsKeyPressed(gConfig.keyUp))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_UP, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }
    else if (IsKeyReleased(gConfig.keyUp))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_UP, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }

    if (IsKeyPressed(gConfig.keyRight))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_RIGHT, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }
    else if (IsKeyReleased(gConfig.keyRight))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_RIGHT, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }

    if (IsKeyPressed(gConfig.keyDown))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_DOWN, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }
    else if (IsKeyReleased(gConfig.keyDown))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_DOWN, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }

    if (IsKeyPressed(gConfig.keyLeft))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_LEFT, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }
    else if (IsKeyReleased(gConfig.keyLeft))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_LEFT, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }

    if (IsKeyPressed(gConfig.keyAction))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_ACTION, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }
    else if (IsKeyReleased(gConfig.keyAction))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_ACTION, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }

    if (IsKeyPressed(gConfig.keyCancel))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_CANCEL, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }
    else if (IsKeyReleased(gConfig.keyCancel))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_CANCEL, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }

    if (IsKeyPressed(gConfig.keyMenu))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_MENU, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }
    else if (IsKeyReleased(gConfig.keyMenu))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_MENU, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }

    if (IsKeyPressed(gConfig.keyChallenge))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_CHALLENGE, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }
    else if (IsKeyReleased(gConfig.keyChallenge))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_CHALLENGE, VECTOR2I_INIT, false, INPUT_DEVICE_DESKTOP,
            GAMEPAD_DIRECTIONAL_NONE);
    }

    /* ----------------------------------------------------- */
    /* Gamepad button input                                  */

    if (IsGamepadButtonPressed(gConfig.gamepadIndex, gConfig.buttonUp))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_UP, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_DPAD);
    }
    else if (IsGamepadButtonReleased(gConfig.gamepadIndex, gConfig.buttonUp))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_UP, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_DPAD);
    }

    if (IsGamepadButtonPressed(gConfig.gamepadIndex, gConfig.buttonRight))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_RIGHT, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_DPAD);
    }
    else if (IsGamepadButtonReleased(gConfig.gamepadIndex, gConfig.buttonRight))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_RIGHT, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_DPAD);
    }

    if (IsGamepadButtonPressed(gConfig.gamepadIndex, gConfig.buttonDown))
    {

        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_DOWN, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_DPAD);
    }
    else if (IsGamepadButtonReleased(gConfig.gamepadIndex, gConfig.buttonDown))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_DOWN, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_DPAD);
    }

    if (IsGamepadButtonPressed(gConfig.gamepadIndex, gConfig.buttonLeft))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_LEFT, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_DPAD);
    }
    else if (IsGamepadButtonReleased(gConfig.gamepadIndex, gConfig.buttonLeft))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_LEFT, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_DPAD);
    }

    if (IsGamepadButtonPressed(gConfig.gamepadIndex, gConfig.buttonAction))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_ACTION, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_NONE);
    }
    else if (IsGamepadButtonReleased(gConfig.gamepadIndex, gConfig.buttonAction))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_ACTION, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_NONE);
    }

    if (IsGamepadButtonPressed(gConfig.gamepadIndex, gConfig.buttonCancel))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_CANCEL, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_NONE);
    }
    else if (IsGamepadButtonReleased(gConfig.gamepadIndex, gConfig.buttonCancel))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_CANCEL, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_NONE);
    }

    if (IsGamepadButtonPressed(gConfig.gamepadIndex, gConfig.buttonMenu))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_MENU, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_NONE);
    }
    else if (IsGamepadButtonReleased(gConfig.gamepadIndex, gConfig.buttonMenu))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_MENU, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_NONE);
    }

    if (IsGamepadButtonPressed(gConfig.gamepadIndex, gConfig.buttonChallenge))
    {
        _PushInput(INPUT_BUTTON_DOWN, VIRTUAL_BUTTON_CHALLENGE, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_NONE);
    }
    else if (IsGamepadButtonReleased(gConfig.gamepadIndex, gConfig.buttonChallenge))
    {
        _PushInput(INPUT_BUTTON_UP, VIRTUAL_BUTTON_CHALLENGE, VECTOR2I_INIT, false, INPUT_DEVICE_GAMEPAD,
            GAMEPAD_DIRECTIONAL_NONE);
    }

    /* ----------------------------------------------------- */
    /* Mouse input                                           */

    /* Get the mouse's position in screen coordinates and with floating-point values. */
    const Vector2 screenMousePosition = GetMousePosition();
    /* Calculate the equivalent position of the mouse in the low, internal resolution. For example, a click at pixel */
    /* (16, 16) will map to (1, 1). */
    const Vector2 loResMousePosition = GetScreenToWorld2D(screenMousePosition, gScreenCamera);
    /* Calculate the final, low resolution mouse position with integer values. */
    const Vector2i mousePosition =
    {
        /* x: */ (int)roundf(loResMousePosition.x),
        /* y: */ (int)roundf(loResMousePosition.y)
    };
    const Rectangle screenRect =
    {
        /* x: */ 0.0f,
        /* y: */ 0.0f,
        /* width: */ (float)GetScreenWidth(),
        /* height: */ (float)GetScreenHeight()
    };

    if (CheckCollisionPointRec(screenMousePosition, screenRect)) /* If the mouse is within the screen. */
    {
        /* If the mouse has moved. */
        if (mousePosition.x != sPrevLoResMousePosition.x || mousePosition.y != sPrevLoResMousePosition.y)
        {
            _PushInput(INPUT_MOUSE_HOVER, VIRTUAL_BUTTON_NONE, mousePosition, false, INPUT_DEVICE_DESKTOP,
                GAMEPAD_DIRECTIONAL_NONE);
            sPrevLoResMousePosition = mousePosition;
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            _PushInput(INPUT_MOUSE_LEFT_DOWN, VIRTUAL_BUTTON_NONE, mousePosition, false, INPUT_DEVICE_DESKTOP,
                GAMEPAD_DIRECTIONAL_NONE);
        }
        else if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        {
            _PushInput(INPUT_MOUSE_LEFT_UP, VIRTUAL_BUTTON_NONE, mousePosition, false, INPUT_DEVICE_DESKTOP,
                GAMEPAD_DIRECTIONAL_NONE);
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
        {
            _PushInput(INPUT_MOUSE_RIGHT_DOWN, VIRTUAL_BUTTON_NONE, mousePosition, false, INPUT_DEVICE_DESKTOP,
                GAMEPAD_DIRECTIONAL_NONE);
        }
        else if (IsMouseButtonReleased(MOUSE_BUTTON_RIGHT))
        {
            _PushInput(INPUT_MOUSE_RIGHT_UP, VIRTUAL_BUTTON_NONE, mousePosition, false, INPUT_DEVICE_DESKTOP,
                GAMEPAD_DIRECTIONAL_NONE);
        }
    }

    /* Get the mouse's scroll wheel movement. This value is the Y-axis movement and should be +1.0f or -1.0f. */
    const float mouseScrollY = GetMouseWheelMove();

    /* If the mouse scroll wheel has moved. */
    if (fabsf(mouseScrollY) > FLOAT_EPSILON)
    {
        if (mouseScrollY > 0.0f)
        {
            _PushInput(INPUT_MOUSE_SCROLL_UP, VIRTUAL_BUTTON_NONE, mousePosition, false, INPUT_DEVICE_DESKTOP,
                GAMEPAD_DIRECTIONAL_NONE);
        }
        else
        {
            _PushInput(INPUT_MOUSE_SCROLL_DOWN, VIRTUAL_BUTTON_NONE, mousePosition, false, INPUT_DEVICE_DESKTOP,
                GAMEPAD_DIRECTIONAL_NONE);
        }
    }

    /* ----------------------------------------------------- */
    /* Held button repetition                                */

    /* Iterate through the buttons that may be held (D-pad down arrow, left mouse, etc.). */
    for (int i = 0; i < INPUT_EVENT_LENGTH; i++)
    {
        if (sHeldEvents[i].isHeld) /* If the button is currently being held. */
        {
            /* Begin or continue counting the time it has been held. */
            sHeldEvents[i].timeHeld += GetFrameTime();

            /* If it has been held long enough to begin periodically repeating the event. */
            if (sHeldEvents[i].timeHeld >= HELD_BUTTON_DELAY_IN_SECONDS)
                sHeldEvents[i].accumulator += GetFrameTime();

            /* If it has been held long enough that another event should be pushed. */
            if (sHeldEvents[i].accumulator >= HELD_BUTTON_PERIOD_IN_SECONDS)
            {
                if (i >= INPUT_EVENT_UP && i <= INPUT_EVENT_CHALLENGE) /* Keyboard or gamepad button. */
                    _PushInput(INPUT_BUTTON_DOWN, i, VECTOR2I_INIT, true, INPUT_DEVICE_NONE, GAMEPAD_DIRECTIONAL_NONE);
                else if (i == INPUT_EVENT_LEFT_MOUSE) /* Left mouse button. */
                {
                    _PushInput(INPUT_MOUSE_LEFT_DOWN, VIRTUAL_BUTTON_NONE, mousePosition, true, INPUT_DEVICE_NONE,
                        GAMEPAD_DIRECTIONAL_NONE);
                }
                else if (i == INPUT_EVENT_RIGHT_MOUSE) /* Right mouse button. */
                {
                    _PushInput(INPUT_MOUSE_RIGHT_DOWN, VIRTUAL_BUTTON_NONE, mousePosition, true, INPUT_DEVICE_NONE,
                        GAMEPAD_DIRECTIONAL_NONE);
                }

                /* Take a step back in time. With this, as time accumulation continues, another push will be */
                /* triggered after the period has elapsed again. This will repeat until the button is released. */
                sHeldEvents[i].accumulator -= HELD_BUTTON_PERIOD_IN_SECONDS;
            }
        }
    }
}

bool PopInput(Input* outInputPtr)
{
    if (!outInputPtr) /* Null check. */
        return false;

    if (sInputWriteIndex == sInputReadIndex) /* If the buffer is empty, return the default no-op value. */
        return false;

    /* Grab the oldest input event. */
    *outInputPtr = sInputBuffer[sInputReadIndex];
    /* Increment the read index by one or wrap around to zero. */
    sInputReadIndex = (sInputReadIndex + 1) % INPUT_BUFFER_LENGTH;

    return true;
}

/**
 * @brief Appends a single input event to the queue for the game to respond to.
 * @param action The type of input. A keyboard key pressed, gamepad button released, etc.
 * @param button For keyboard and gamepad input. The button pressed or released.
 * @param position For mouse input. The mouse's (X, Y) position in low-resolution coordinates.
 * @param isRepetition `true` if this input is a subsequent reptition of a held key or button.
 * @param device Code indicating where this input came from. Gamepad or desktop (i.e. keyboard and mouse).
 * @param directional Code indicating which part of a gamepad, D-pad or joystick (or neither), was used.
 */
static void _PushInput(int action, int button, Vector2i position, bool isRepetition, int device, int directional)
{
    /* Update the most-recent input device with the device of this latest input. Even if input is paused. */
    sMostRecentDevice = device;

    if (directional != GAMEPAD_DIRECTIONAL_NONE) /* If directional input from a gamepad. */
        sMostRecentGamepadDirectional = directional; /* Similarly update the most-recent gamepad directional source. */

    if (sIsPaused)
        return;

    ResetInputTimer(); /* Reset the time since the last known input. Whatever was pushed just now, it's known input. */

    /* Determine the "event" code. This is in preparation of tracking how long buttons have been held. */
    int event = 0;
    if (button >= VIRTUAL_BUTTON_UP && button <= VIRTUAL_BUTTON_CHALLENGE)
        event = (int)button;
    else if (action == INPUT_MOUSE_LEFT_DOWN  || action == INPUT_MOUSE_LEFT_UP)
        event = INPUT_EVENT_LEFT_MOUSE;
    else if (action == INPUT_MOUSE_RIGHT_DOWN || action == INPUT_MOUSE_RIGHT_UP)
        event = INPUT_EVENT_RIGHT_MOUSE;

    if ((action == INPUT_BUTTON_DOWN || action == INPUT_MOUSE_LEFT_DOWN ||
        action == INPUT_MOUSE_RIGHT_DOWN) && event > 0 && event < INPUT_EVENT_LENGTH)
    {
        /* If a keyboard/gamepad or mouse button is down/pressed/held. */

        /* Remember this so we can periodically push this event while the button is still held. */
        sHeldEvents[event].isHeld = true;
        /* Note: This function will be called periodically while held. Do not modify the time variables. */
    }
    else if ((action == INPUT_BUTTON_UP || action == INPUT_MOUSE_LEFT_UP ||
        action == INPUT_MOUSE_RIGHT_UP) && event > 0 && event < INPUT_EVENT_LENGTH)
    {
        /* If a keyboard/gamepad or mouse button is up/released. */

        /* Forget that it was held so we no longer periodically push this event. */
        sHeldEvents[event] = INPUTEVENT_INIT;
    }

    if ((sInputWriteIndex + 1) % INPUT_BUFFER_LENGTH == sInputReadIndex)
    {
        TraceLog(LOG_WARNING, "DD: Input buffer is full, event(s) will be dropped");
        return;
    }

    /* Insert the input event FIFO-style. */
    sInputBuffer[sInputWriteIndex] =
    {
        /* action: */ action,
        /* button: */ button,
        /* position: */ position,
        /* isRepetition: */ isRepetition
    };

    /* Increment the write index by one or wrap around to zero. */
    sInputWriteIndex = (sInputWriteIndex + 1) % INPUT_BUFFER_LENGTH;
}

void PauseInput(void)
{
    sIsPaused = true;
}

void ResumeInput(void)
{
    InitInput();

    sIsPaused = false;
}

bool IsInputIdle(void)
{
    return sIsPaused || sIsInputIdle;
}

bool ShouldShowInputPrompt(void)
{
    return !sIsPaused && sIsInputIdle && gConfig.areInputPromptsEnabled;
}

void ResetInputTimer(void)
{
    sTimeSinceLastInputInSeconds = 0.0f;
    sIsInputIdle = false;
}

bool IsMouseInput(const Input& input)
{
    return input.action == INPUT_MOUSE_HOVER       || input.action == INPUT_MOUSE_SCROLL_UP  ||
           input.action == INPUT_MOUSE_SCROLL_DOWN || input.action == INPUT_MOUSE_LEFT_DOWN  ||
           input.action == INPUT_MOUSE_LEFT_UP     || input.action == INPUT_MOUSE_RIGHT_DOWN ||
           input.action == INPUT_MOUSE_RIGHT_UP;
}

bool IsMouseClick(const Input& input)
{
    return input.action == INPUT_MOUSE_LEFT_DOWN || input.action == INPUT_MOUSE_RIGHT_DOWN;
}

bool IsButtonPressed(int button)
{
    switch (button)
    {
    case VIRTUAL_BUTTON_UP: return IsKeyDown(gConfig.keyUp) ||
        IsGamepadButtonDown(gConfig.gamepadIndex, gConfig.buttonUp) ||
        (sIsJoystickTilted && sJoystickAsDpad == VIRTUAL_BUTTON_UP);
    case VIRTUAL_BUTTON_RIGHT: return IsKeyDown(gConfig.keyRight) ||
        IsGamepadButtonDown(gConfig.gamepadIndex, gConfig.buttonRight) ||
        (sIsJoystickTilted && sJoystickAsDpad == VIRTUAL_BUTTON_RIGHT);
    case VIRTUAL_BUTTON_DOWN: return IsKeyDown(gConfig.keyDown) ||
        IsGamepadButtonDown(gConfig.gamepadIndex, gConfig.buttonDown)  ||
        (sIsJoystickTilted && sJoystickAsDpad == VIRTUAL_BUTTON_DOWN);
    case VIRTUAL_BUTTON_LEFT: return IsKeyDown(gConfig.keyLeft) ||
        IsGamepadButtonDown(gConfig.gamepadIndex, gConfig.buttonLeft) ||
        (sIsJoystickTilted && sJoystickAsDpad == VIRTUAL_BUTTON_LEFT);
    case VIRTUAL_BUTTON_ACTION: return IsKeyDown(gConfig.keyAction) ||
        IsGamepadButtonDown(gConfig.gamepadIndex, gConfig.buttonAction);
    case VIRTUAL_BUTTON_CANCEL: return IsKeyDown(gConfig.keyCancel) ||
        IsGamepadButtonDown(gConfig.gamepadIndex, gConfig.buttonCancel);
    case VIRTUAL_BUTTON_MENU: return IsKeyDown(gConfig.keyMenu) ||
        IsGamepadButtonDown(gConfig.gamepadIndex, gConfig.buttonMenu);
    case VIRTUAL_BUTTON_CHALLENGE: return IsKeyDown(gConfig.keyChallenge) ||
        IsGamepadButtonDown(gConfig.gamepadIndex, gConfig.buttonChallenge);
    default: return false;
    }
}

bool IsAnyKeyboardKeyPressed(KeyboardKey* outKeyPtr)
{
    KeyboardKey key = (KeyboardKey)GetKeyPressed();
    if (outKeyPtr) /* Null check. */
        *outKeyPtr = key; /* Assign the output parameter with the key's value. */
    return key != KEY_NULL;
}

bool IsAnyGamepadButtonPressed(GamepadButton* outButtonPtr)
{
    /* raylib makes this difficult. GetGamepadButtonPressed() _should_ behave like GetKeyPressed() but it doesn't. */
    /* It returns the last gamepad button pressed even if it's no longer pressed. Somewhat thankfully, there aren't */
    /* many gamepad buttons so it's reasonable to just do IsGamepadButtonDown() calls on all of them. */

    GamepadButton button = GAMEPAD_BUTTON_UNKNOWN;
    if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_LEFT_FACE_UP))
        button = GAMEPAD_BUTTON_LEFT_FACE_UP;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_LEFT_FACE_RIGHT))
        button = GAMEPAD_BUTTON_LEFT_FACE_RIGHT;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_LEFT_FACE_DOWN))
        button = GAMEPAD_BUTTON_LEFT_FACE_DOWN;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_LEFT_FACE_LEFT))
        button = GAMEPAD_BUTTON_LEFT_FACE_LEFT;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_RIGHT_FACE_UP))
        button = GAMEPAD_BUTTON_RIGHT_FACE_UP;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT))
        button = GAMEPAD_BUTTON_RIGHT_FACE_RIGHT;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_RIGHT_FACE_DOWN))
        button = GAMEPAD_BUTTON_RIGHT_FACE_DOWN;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_RIGHT_FACE_LEFT))
        button = GAMEPAD_BUTTON_RIGHT_FACE_LEFT;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_LEFT_TRIGGER_1))
        button = GAMEPAD_BUTTON_LEFT_TRIGGER_1;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_LEFT_TRIGGER_2))
        button = GAMEPAD_BUTTON_LEFT_TRIGGER_2;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_RIGHT_TRIGGER_1))
        button = GAMEPAD_BUTTON_RIGHT_TRIGGER_1;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_RIGHT_TRIGGER_2))
        button = GAMEPAD_BUTTON_RIGHT_TRIGGER_2;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_MIDDLE_LEFT))
        button = GAMEPAD_BUTTON_MIDDLE_LEFT;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_MIDDLE))
        button = GAMEPAD_BUTTON_MIDDLE;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_MIDDLE_RIGHT))
        button = GAMEPAD_BUTTON_MIDDLE_RIGHT;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_LEFT_THUMB))
        button = GAMEPAD_BUTTON_LEFT_THUMB;
    else if (IsGamepadButtonDown(gConfig.gamepadIndex, GAMEPAD_BUTTON_RIGHT_THUMB))
        button = GAMEPAD_BUTTON_RIGHT_THUMB;

    if (outButtonPtr) /* Null check. */
        *outButtonPtr = button; /* Assign the output parameter with the button's value. */
    return button != GAMEPAD_BUTTON_UNKNOWN;
}

bool IsGamepadJoystickTilted(int gamepadIndex, int* outJoystickPtr)
{
    if (fabsf(GetGamepadAxisMovement(gamepadIndex, GAMEPAD_AXIS_LEFT_X)) >= JOYSTICK_THRESHOLD ||
        fabsf(GetGamepadAxisMovement(gamepadIndex, GAMEPAD_AXIS_LEFT_Y)) >= JOYSTICK_THRESHOLD)
    {
        if (outJoystickPtr) /* Null check. */
            *outJoystickPtr = JOYSTICK_LEFT; /* Assign the output parameter with the (left) joystick value. */
        return true;
    }
    else if (fabsf(GetGamepadAxisMovement(gConfig.gamepadIndex, GAMEPAD_AXIS_RIGHT_X)) >= JOYSTICK_THRESHOLD ||
        fabsf(GetGamepadAxisMovement(gConfig.gamepadIndex, GAMEPAD_AXIS_RIGHT_Y)) >= JOYSTICK_THRESHOLD)
    {
        if (outJoystickPtr) /* Null check. */
            *outJoystickPtr = JOYSTICK_RIGHT; /* Assign the output parameter with the (right) joystick value. */
        return true;
    }

    return false;
}

bool IsGamepadActuated(int gamepadIndex)
{
    if (!IsGamepadAvailable(gamepadIndex))
        return false;

    /* Check all gamepad buttons recognized by raylib for input. */
    bool isActuated = IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_LEFT_FACE_UP);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_LEFT_FACE_DOWN);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_LEFT_FACE_LEFT);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_RIGHT_FACE_UP);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_RIGHT_FACE_LEFT);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_LEFT_TRIGGER_1);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_LEFT_TRIGGER_2);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_RIGHT_TRIGGER_1);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_RIGHT_TRIGGER_2);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_MIDDLE_LEFT);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_MIDDLE);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_MIDDLE_RIGHT);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_LEFT_THUMB);
    isActuated = isActuated || IsGamepadButtonDown(gamepadIndex, GAMEPAD_BUTTON_RIGHT_THUMB);

    /* Check all gamepad axes for a minimal amount of actuation. */
    isActuated = isActuated || fabsf(GetGamepadAxisMovement(gamepadIndex, GAMEPAD_AXIS_LEFT_X))  >= JOYSTICK_THRESHOLD;
    isActuated = isActuated || fabsf(GetGamepadAxisMovement(gamepadIndex, GAMEPAD_AXIS_LEFT_Y))  >= JOYSTICK_THRESHOLD;
    isActuated = isActuated || fabsf(GetGamepadAxisMovement(gamepadIndex, GAMEPAD_AXIS_RIGHT_X)) >= JOYSTICK_THRESHOLD;
    isActuated = isActuated || fabsf(GetGamepadAxisMovement(gamepadIndex, GAMEPAD_AXIS_RIGHT_Y)) >= JOYSTICK_THRESHOLD;

    /* It looks like raylib intends to use these trigger axes for pressure-sensitive shoulder buttons (i.e. pressing */
    /* one further would return a larger value) but this doesn't appear to be implemented. Looking through the code, */
    /* it looks like these axes' values are hardcoded to -1.0f. */
    /* TODO: Uncomment this if raylib implements this in the future. It's useful for gamepad binding. */
    /* lisActuated = isActuated || */
    /*               fabsf(GetGamepadAxisMovement(gamepadIndex, GAMEPAD_AXIS_LEFT_TRIGGER)) >= JOYSTICK_THRESHOLD; */
    /* lisActuated = isActuated || */
    /*               fabsf(GetGamepadAxisMovement(gamepadIndex, GAMEPAD_AXIS_RIGHT_TRIGGER)) >= JOYSTICK_THRESHOLD; */

    return isActuated;
}

int GetLastInputDevice(void)
{
    return sMostRecentDevice;
}

int GetLastGamepadDirectionSource(void)
{
    return sMostRecentGamepadDirectional;
}

string KeyboardKeyToEnumString(KeyboardKey key)
{
    switch (key)
    {
    case KEY_APOSTROPHE: return TO_STRING(KEY_APOSTROPHE);
    case KEY_COMMA: return TO_STRING(KEY_COMMA);
    case KEY_MINUS: return TO_STRING(KEY_MINUS);
    case KEY_PERIOD: return TO_STRING(KEY_PERIOD);
    case KEY_SLASH: return TO_STRING(KEY_SLASH);
    case KEY_ZERO: return TO_STRING(KEY_ZERO);
    case KEY_ONE: return TO_STRING(KEY_ONE);
    case KEY_TWO: return TO_STRING(KEY_TWO);
    case KEY_THREE: return TO_STRING(KEY_THREE);
    case KEY_FOUR: return TO_STRING(KEY_FOUR);
    case KEY_FIVE: return TO_STRING(KEY_FIVE);
    case KEY_SIX: return TO_STRING(KEY_SIX);
    case KEY_SEVEN: return TO_STRING(KEY_SEVEN);
    case KEY_EIGHT: return TO_STRING(KEY_EIGHT);
    case KEY_NINE: return TO_STRING(KEY_NINE);
    case KEY_SEMICOLON: return TO_STRING(KEY_SEMICOLON);
    case KEY_EQUAL: return TO_STRING(KEY_EQUAL);
    case KEY_A: return TO_STRING(KEY_A);
    case KEY_B: return TO_STRING(KEY_B);
    case KEY_C: return TO_STRING(KEY_C);
    case KEY_D: return TO_STRING(KEY_D);
    case KEY_E: return TO_STRING(KEY_E);
    case KEY_F: return TO_STRING(KEY_F);
    case KEY_G: return TO_STRING(KEY_G);
    case KEY_H: return TO_STRING(KEY_H);
    case KEY_I: return TO_STRING(KEY_I);
    case KEY_J: return TO_STRING(KEY_J);
    case KEY_K: return TO_STRING(KEY_K);
    case KEY_L: return TO_STRING(KEY_L);
    case KEY_M: return TO_STRING(KEY_M);
    case KEY_N: return TO_STRING(KEY_N);
    case KEY_O: return TO_STRING(KEY_O);
    case KEY_P: return TO_STRING(KEY_P);
    case KEY_Q: return TO_STRING(KEY_Q);
    case KEY_R: return TO_STRING(KEY_R);
    case KEY_S: return TO_STRING(KEY_S);
    case KEY_T: return TO_STRING(KEY_T);
    case KEY_U: return TO_STRING(KEY_U);
    case KEY_V: return TO_STRING(KEY_V);
    case KEY_W: return TO_STRING(KEY_W);
    case KEY_X: return TO_STRING(KEY_X);
    case KEY_Y: return TO_STRING(KEY_Y);
    case KEY_Z: return TO_STRING(KEY_Z);
    case KEY_LEFT_BRACKET: return TO_STRING(KEY_LEFT_BRACKET);
    case KEY_BACKSLASH: return TO_STRING(KEY_BACKSLASH);
    case KEY_RIGHT_BRACKET: return TO_STRING(KEY_RIGHT_BRACKET);
    case KEY_GRAVE: return TO_STRING(KEY_GRAVE);
    case KEY_SPACE: return TO_STRING(KEY_SPACE);
    case KEY_ESCAPE: return TO_STRING(KEY_ESCAPE);
    case KEY_ENTER: return TO_STRING(KEY_ENTER);
    case KEY_TAB: return TO_STRING(KEY_TAB);
    case KEY_BACKSPACE: return TO_STRING(KEY_BACKSPACE);
    case KEY_INSERT: return TO_STRING(KEY_INSERT);
    case KEY_DELETE: return TO_STRING(KEY_DELETE);
    case KEY_RIGHT: return TO_STRING(KEY_RIGHT);
    case KEY_LEFT: return TO_STRING(KEY_LEFT);
    case KEY_DOWN: return TO_STRING(KEY_DOWN);
    case KEY_UP: return TO_STRING(KEY_UP);
    case KEY_PAGE_UP: return TO_STRING(KEY_PAGE_UP);
    case KEY_PAGE_DOWN: return TO_STRING(KEY_PAGE_DOWN);
    case KEY_HOME: return TO_STRING(KEY_HOME);
    case KEY_END: return TO_STRING(KEY_END);
    case KEY_CAPS_LOCK: return TO_STRING(KEY_CAPS_LOCK);
    case KEY_SCROLL_LOCK: return TO_STRING(KEY_SCROLL_LOCK);
    case KEY_NUM_LOCK: return TO_STRING(KEY_NUM_LOCK);
    case KEY_PRINT_SCREEN: return TO_STRING(KEY_PRINT_SCREEN);
    case KEY_PAUSE: return TO_STRING(KEY_PAUSE);
    case KEY_F1: return TO_STRING(KEY_F1);
    case KEY_F2: return TO_STRING(KEY_F2);
    case KEY_F3: return TO_STRING(KEY_F3);
    case KEY_F4: return TO_STRING(KEY_F4);
    case KEY_F5: return TO_STRING(KEY_F5);
    case KEY_F6: return TO_STRING(KEY_F6);
    case KEY_F7: return TO_STRING(KEY_F7);
    case KEY_F8: return TO_STRING(KEY_F8);
    case KEY_F9: return TO_STRING(KEY_F9);
    case KEY_F10: return TO_STRING(KEY_F10);
    case KEY_F11: return TO_STRING(KEY_F11);
    case KEY_F12: return TO_STRING(KEY_F12);
    case KEY_LEFT_SHIFT: return TO_STRING(KEY_LEFT_SHIFT);
    case KEY_LEFT_CONTROL: return TO_STRING(KEY_LEFT_CONTROL);
    case KEY_LEFT_ALT: return TO_STRING(KEY_LEFT_ALT);
    case KEY_LEFT_SUPER: return TO_STRING(KEY_LEFT_SUPER);
    case KEY_KB_MENU: return TO_STRING(KEY_KB_MENU);
    case KEY_RIGHT_SHIFT: return TO_STRING(KEY_RIGHT_SHIFT);
    case KEY_RIGHT_CONTROL: return TO_STRING(KEY_RIGHT_CONTROL);
    case KEY_RIGHT_ALT: return TO_STRING(KEY_RIGHT_ALT);
    case KEY_RIGHT_SUPER: return TO_STRING(KEY_RIGHT_SUPER);
    case KEY_KP_0: return TO_STRING(KEY_KP_0);
    case KEY_KP_1: return TO_STRING(KEY_KP_1);
    case KEY_KP_2: return TO_STRING(KEY_KP_2);
    case KEY_KP_3: return TO_STRING(KEY_KP_3);
    case KEY_KP_4: return TO_STRING(KEY_KP_4);
    case KEY_KP_5: return TO_STRING(KEY_KP_5);
    case KEY_KP_6: return TO_STRING(KEY_KP_6);
    case KEY_KP_7: return TO_STRING(KEY_KP_7);
    case KEY_KP_8: return TO_STRING(KEY_KP_8);
    case KEY_KP_9: return TO_STRING(KEY_KP_9);
    case KEY_KP_DECIMAL: return TO_STRING(KEY_KP_DECIMAL);
    case KEY_KP_DIVIDE: return TO_STRING(KEY_KP_DIVIDE);
    case KEY_KP_MULTIPLY: return TO_STRING(KEY_KP_MULTIPLY);
    case KEY_KP_SUBTRACT: return TO_STRING(KEY_KP_SUBTRACT);
    case KEY_KP_ADD: return TO_STRING(KEY_KP_ADD);
    case KEY_KP_ENTER: return TO_STRING(KEY_KP_ENTER);
    case KEY_KP_EQUAL: return TO_STRING(KEY_KP_EQUAL);

    /* These keys are specific to Android, which is not supported (yet?), so they are commented. Perhaps more */
    /* importantly, KEY_MENU and KEY_R have the same value, 82. They would results in duplicate cases. */
    /* case KEY_BACK: return TO_STRING(KEY_BACK); */
    /* case KEY_MENU: return TO_STRING(KEY_MENU); */
    /* case KEY_VOLUME_UP: return TO_STRING(KEY_VOLUME_UP); */
    /* case KEY_VOLUME_DOWN: return TO_STRING(KEY_VOLUME_DOWN); */

    case KEY_NULL:
    default:
        return "";
    }
}

extern string KeyboardKeyToReadableString(KeyboardKey key)
{
    if (key >= KEY_APOSTROPHE && key <= KEY_GRAVE) /* If one of the many keys between ' and `. */
        return string(1, (char)key); /* The enumeration values align with ASCII values so just cast to a char. */

    switch (key)
    {
    case KEY_SPACE: return "SPACE";
    case KEY_ESCAPE: return "ESCAPE";
    case KEY_ENTER: return "ENTER";
    case KEY_TAB: return "TAB";
    case KEY_BACKSPACE: return "BACKSPACE";
    case KEY_INSERT: return "INSERT";
    case KEY_DELETE: return "DELETE";
    case KEY_RIGHT: return "RIGHT ARROW";
    case KEY_LEFT: return "LEFT ARROW";
    case KEY_DOWN: return "DOWN ARROW";
    case KEY_UP: return "UP ARROW";
    case KEY_PAGE_UP: return "PAGE UP";
    case KEY_PAGE_DOWN: return "PAGE DOWN";
    case KEY_HOME: return "HOME";
    case KEY_END: return "END";
    case KEY_CAPS_LOCK: return "CAPS LOCK";
    case KEY_SCROLL_LOCK: return "SCROLL LOCK";
    case KEY_NUM_LOCK: return "NUM LOCK";
    case KEY_PRINT_SCREEN: return "PRINT SCREEN";
    case KEY_PAUSE: return "PAUSE";
    case KEY_F1: return "F1";
    case KEY_F2: return "F2";
    case KEY_F3: return "F3";
    case KEY_F4: return "F4";
    case KEY_F5: return "F5";
    case KEY_F6: return "F6";
    case KEY_F7: return "F7";
    case KEY_F8: return "F8";
    case KEY_F9: return "F9";
    case KEY_F10: return "F10";
    case KEY_F11: return "F11";
    case KEY_F12: return "F12";
    case KEY_LEFT_SHIFT: return "LEFT SHIFT";
    case KEY_LEFT_CONTROL: return "LEFT CONTROL";
    case KEY_LEFT_ALT: return "LEFT ALT";
    case KEY_LEFT_SUPER: return "LEFT SUPER";
    case KEY_RIGHT_SHIFT: return "RIGHT SHIFT";
    case KEY_RIGHT_CONTROL: return "RIGHT CONTROL";
    case KEY_RIGHT_ALT: return "RIGHT ALT";
    case KEY_RIGHT_SUPER: return "RIGHT SUPER";
    case KEY_KB_MENU: return "MENU";
    case KEY_KP_0: return "KEYPAD 0";
    case KEY_KP_1: return "KEYPAD 1";
    case KEY_KP_2: return "KEYPAD 2";
    case KEY_KP_3: return "KEYPAD 3";
    case KEY_KP_4: return "KEYPAD 4";
    case KEY_KP_5: return "KEYPAD 5";
    case KEY_KP_6: return "KEYPAD 6";
    case KEY_KP_7: return "KEYPAD 7";
    case KEY_KP_8: return "KEYPAD 8";
    case KEY_KP_9: return "KEYPAD 9";
    case KEY_KP_DECIMAL: return "KEYPAD .";
    case KEY_KP_DIVIDE: return "KEYPAD /";
    case KEY_KP_MULTIPLY: return "KEYPAD *";
    case KEY_KP_SUBTRACT: return "KEYPAD -";
    case KEY_KP_ADD: return "KEYPAD +";
    case KEY_KP_ENTER: return "KEYPAD ENTER";
    case KEY_KP_EQUAL: return "KEYPAD =";

    /* These keys are specific to Android, which is not supported (yet?), so they are commented. */
    /* case KEY_BACK: return "BACK"; */
    /* case KEY_MENU: return "MENU"; */
    /* case KEY_VOLUME_UP: return "VOLUME UP"; */
    /* case KEY_VOLUME_DOWN: return "VOLUME DOWN"; */

    case KEY_NULL:
    default:
        return "";
    }
}

string GamepadButtonToEnumString(GamepadButton button)
{
    switch (button)
    {
    case GAMEPAD_BUTTON_LEFT_FACE_UP: return TO_STRING(GAMEPAD_BUTTON_LEFT_FACE_UP);
    case GAMEPAD_BUTTON_LEFT_FACE_RIGHT: return TO_STRING(GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
    case GAMEPAD_BUTTON_LEFT_FACE_DOWN: return TO_STRING(GAMEPAD_BUTTON_LEFT_FACE_DOWN);
    case GAMEPAD_BUTTON_LEFT_FACE_LEFT: return TO_STRING(GAMEPAD_BUTTON_LEFT_FACE_LEFT);
    case GAMEPAD_BUTTON_RIGHT_FACE_UP: return TO_STRING(GAMEPAD_BUTTON_RIGHT_FACE_UP);
    case GAMEPAD_BUTTON_RIGHT_FACE_RIGHT: return TO_STRING(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
    case GAMEPAD_BUTTON_RIGHT_FACE_DOWN: return TO_STRING(GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
    case GAMEPAD_BUTTON_RIGHT_FACE_LEFT: return TO_STRING(GAMEPAD_BUTTON_RIGHT_FACE_LEFT);
    case GAMEPAD_BUTTON_LEFT_TRIGGER_1: return TO_STRING(GAMEPAD_BUTTON_LEFT_TRIGGER_1);
    case GAMEPAD_BUTTON_LEFT_TRIGGER_2: return TO_STRING(GAMEPAD_BUTTON_LEFT_TRIGGER_2);
    case GAMEPAD_BUTTON_RIGHT_TRIGGER_1: return TO_STRING(GAMEPAD_BUTTON_RIGHT_TRIGGER_1);
    case GAMEPAD_BUTTON_RIGHT_TRIGGER_2: return TO_STRING(GAMEPAD_BUTTON_RIGHT_TRIGGER_2);
    case GAMEPAD_BUTTON_MIDDLE_LEFT: return TO_STRING(GAMEPAD_BUTTON_MIDDLE_LEFT);
    case GAMEPAD_BUTTON_MIDDLE: return TO_STRING(GAMEPAD_BUTTON_MIDDLE);
    case GAMEPAD_BUTTON_MIDDLE_RIGHT: return TO_STRING(GAMEPAD_BUTTON_MIDDLE_RIGHT);
    case GAMEPAD_BUTTON_LEFT_THUMB: return TO_STRING(GAMEPAD_BUTTON_LEFT_THUMB);
    case GAMEPAD_BUTTON_RIGHT_THUMB: return TO_STRING(GAMEPAD_BUTTON_RIGHT_THUMB);

    case GAMEPAD_BUTTON_UNKNOWN:
    default:
        return "";
    }
}

extern string GamepadButtonToReadableString(GamepadButton button)
{
    switch (button)
    {
    case GAMEPAD_BUTTON_LEFT_FACE_UP: return "D-PAD UP";
    case GAMEPAD_BUTTON_LEFT_FACE_RIGHT: return "D-PAD RIGHT";
    case GAMEPAD_BUTTON_LEFT_FACE_DOWN: return "D-PAD DOWN";
    case GAMEPAD_BUTTON_LEFT_FACE_LEFT: return "D-PAD LEFT";
    case GAMEPAD_BUTTON_RIGHT_FACE_UP: return "TOP FACE BUTTON";
    case GAMEPAD_BUTTON_RIGHT_FACE_RIGHT: return "RIGHT FACE BUTTON";
    case GAMEPAD_BUTTON_RIGHT_FACE_DOWN: return "BOTTOM FACE BUTTON";
    case GAMEPAD_BUTTON_RIGHT_FACE_LEFT: return "LEFT FACE BUTTON";
    case GAMEPAD_BUTTON_LEFT_TRIGGER_1: return "LEFT SHOULDER";
    case GAMEPAD_BUTTON_LEFT_TRIGGER_2: return "LEFT TRIGGER";
    case GAMEPAD_BUTTON_RIGHT_TRIGGER_1: return "RIGHT SHOULDER";
    case GAMEPAD_BUTTON_RIGHT_TRIGGER_2: return "RIGHT TRIGGER";
    case GAMEPAD_BUTTON_MIDDLE_LEFT: return "SELECT";
    case GAMEPAD_BUTTON_MIDDLE: return "MIDDLE";
    case GAMEPAD_BUTTON_MIDDLE_RIGHT: return "START";
    case GAMEPAD_BUTTON_LEFT_THUMB: return "LEFT THUMB";
    case GAMEPAD_BUTTON_RIGHT_THUMB: return "RIGHT THUMB";

    case GAMEPAD_BUTTON_UNKNOWN:
    default:
        return "";
    }
}

KeyboardKey EnumStringToKeyboardKey(const string& str)
{
    if (str.empty())
        return KEY_NULL;
    else if (str == TO_STRING(KEY_APOSTROPHE))
        return KEY_APOSTROPHE;
    else if (str == TO_STRING(KEY_COMMA))
        return KEY_COMMA;
    else if (str == TO_STRING(KEY_MINUS))
        return KEY_MINUS;
    else if (str == TO_STRING(KEY_PERIOD))
        return KEY_PERIOD;
    else if (str == TO_STRING(KEY_SLASH))
        return KEY_SLASH;
    else if (str == TO_STRING(KEY_ZERO))
        return KEY_ZERO;
    else if (str == TO_STRING(KEY_ONE))
        return KEY_ONE;
    else if (str == TO_STRING(KEY_TWO))
        return KEY_TWO;
    else if (str == TO_STRING(KEY_THREE))
        return KEY_THREE;
    else if (str == TO_STRING(KEY_FOUR))
        return KEY_FOUR;
    else if (str == TO_STRING(KEY_FIVE))
        return KEY_FIVE;
    else if (str == TO_STRING(KEY_SIX))
        return KEY_SIX;
    else if (str == TO_STRING(KEY_SEVEN))
        return KEY_SEVEN;
    else if (str == TO_STRING(KEY_EIGHT))
        return KEY_EIGHT;
    else if (str == TO_STRING(KEY_NINE))
        return KEY_NINE;
    else if (str == TO_STRING(KEY_SEMICOLON))
        return KEY_SEMICOLON;
    else if (str == TO_STRING(KEY_EQUAL))
        return KEY_EQUAL;
    else if (str == TO_STRING(KEY_A))
        return KEY_A;
    else if (str == TO_STRING(KEY_B))
        return KEY_B;
    else if (str == TO_STRING(KEY_C))
        return KEY_C;
    else if (str == TO_STRING(KEY_D))
        return KEY_D;
    else if (str == TO_STRING(KEY_E))
        return KEY_E;
    else if (str == TO_STRING(KEY_F))
        return KEY_F;
    else if (str == TO_STRING(KEY_G))
        return KEY_G;
    else if (str == TO_STRING(KEY_H))
        return KEY_H;
    else if (str == TO_STRING(KEY_I))
        return KEY_I;
    else if (str == TO_STRING(KEY_J))
        return KEY_J;
    else if (str == TO_STRING(KEY_K))
        return KEY_K;
    else if (str == TO_STRING(KEY_L))
        return KEY_L;
    else if (str == TO_STRING(KEY_M))
        return KEY_M;
    else if (str == TO_STRING(KEY_N))
        return KEY_N;
    else if (str == TO_STRING(KEY_O))
        return KEY_O;
    else if (str == TO_STRING(KEY_P))
        return KEY_P;
    else if (str == TO_STRING(KEY_Q))
        return KEY_Q;
    else if (str == TO_STRING(KEY_R))
        return KEY_R;
    else if (str == TO_STRING(KEY_S))
        return KEY_S;
    else if (str == TO_STRING(KEY_T))
        return KEY_T;
    else if (str == TO_STRING(KEY_U))
        return KEY_U;
    else if (str == TO_STRING(KEY_V))
        return KEY_V;
    else if (str == TO_STRING(KEY_W))
        return KEY_W;
    else if (str == TO_STRING(KEY_X))
        return KEY_X;
    else if (str == TO_STRING(KEY_Y))
        return KEY_Y;
    else if (str == TO_STRING(KEY_Z))
        return KEY_Z;
    else if (str == TO_STRING(KEY_LEFT_BRACKET))
        return KEY_LEFT_BRACKET;
    else if (str == TO_STRING(KEY_BACKSLASH))
        return KEY_BACKSLASH;
    else if (str == TO_STRING(KEY_RIGHT_BRACKET))
        return KEY_RIGHT_BRACKET;
    else if (str == TO_STRING(KEY_GRAVE))
        return KEY_GRAVE;
    else if (str == TO_STRING(KEY_SPACE))
        return KEY_SPACE;
    else if (str == TO_STRING(KEY_ESCAPE))
        return KEY_ESCAPE;
    else if (str == TO_STRING(KEY_ENTER))
        return KEY_ENTER;
    else if (str == TO_STRING(KEY_TAB))
        return KEY_TAB;
    else if (str == TO_STRING(KEY_BACKSPACE))
        return KEY_BACKSPACE;
    else if (str == TO_STRING(KEY_INSERT))
        return KEY_INSERT;
    else if (str == TO_STRING(KEY_DELETE))
        return KEY_DELETE;
    else if (str == TO_STRING(KEY_RIGHT))
        return KEY_RIGHT;
    else if (str == TO_STRING(KEY_LEFT))
        return KEY_LEFT;
    else if (str == TO_STRING(KEY_DOWN))
        return KEY_DOWN;
    else if (str == TO_STRING(KEY_UP))
        return KEY_UP;
    else if (str == TO_STRING(KEY_PAGE_UP))
        return KEY_PAGE_UP;
    else if (str == TO_STRING(KEY_PAGE_DOWN))
        return KEY_PAGE_DOWN;
    else if (str == TO_STRING(KEY_HOME))
        return KEY_HOME;
    else if (str == TO_STRING(KEY_END))
        return KEY_END;
    else if (str == TO_STRING(KEY_CAPS_LOCK))
        return KEY_CAPS_LOCK;
    else if (str == TO_STRING(KEY_SCROLL_LOCK))
        return KEY_SCROLL_LOCK;
    else if (str == TO_STRING(KEY_NUM_LOCK))
        return KEY_NUM_LOCK;
    else if (str == TO_STRING(KEY_PRINT_SCREEN))
        return KEY_PRINT_SCREEN;
    else if (str == TO_STRING(KEY_PAUSE))
        return KEY_PAUSE;
    else if (str == TO_STRING(KEY_F1))
        return KEY_F1;
    else if (str == TO_STRING(KEY_F2))
        return KEY_F2;
    else if (str == TO_STRING(KEY_F3))
        return KEY_F3;
    else if (str == TO_STRING(KEY_F4))
        return KEY_F4;
    else if (str == TO_STRING(KEY_F5))
        return KEY_F5;
    else if (str == TO_STRING(KEY_F6))
        return KEY_F6;
    else if (str == TO_STRING(KEY_F7))
        return KEY_F7;
    else if (str == TO_STRING(KEY_F8))
        return KEY_F8;
    else if (str == TO_STRING(KEY_F9))
        return KEY_F9;
    else if (str == TO_STRING(KEY_F10))
        return KEY_F10;
    else if (str == TO_STRING(KEY_F11))
        return KEY_F11;
    else if (str == TO_STRING(KEY_F12))
        return KEY_F12;
    else if (str == TO_STRING(KEY_LEFT_SHIFT))
        return KEY_LEFT_SHIFT;
    else if (str == TO_STRING(KEY_LEFT_CONTROL))
        return KEY_LEFT_CONTROL;
    else if (str == TO_STRING(KEY_LEFT_ALT))
        return KEY_LEFT_ALT;
    else if (str == TO_STRING(KEY_LEFT_SUPER))
        return KEY_LEFT_SUPER;
    else if (str == TO_STRING(KEY_RIGHT_SHIFT))
        return KEY_RIGHT_SHIFT;
    else if (str == TO_STRING(KEY_RIGHT_CONTROL))
        return KEY_RIGHT_CONTROL;
    else if (str == TO_STRING(KEY_RIGHT_ALT))
        return KEY_RIGHT_ALT;
    else if (str == TO_STRING(KEY_RIGHT_SUPER))
        return KEY_RIGHT_SUPER;
    else if (str == TO_STRING(KEY_KB_MENU))
        return KEY_KB_MENU;
    else if (str == TO_STRING(KEY_KP_0))
        return KEY_KP_0;
    else if (str == TO_STRING(KEY_KP_1))
        return KEY_KP_1;
    else if (str == TO_STRING(KEY_KP_2))
        return KEY_KP_2;
    else if (str == TO_STRING(KEY_KP_3))
        return KEY_KP_3;
    else if (str == TO_STRING(KEY_KP_4))
        return KEY_KP_4;
    else if (str == TO_STRING(KEY_KP_5))
        return KEY_KP_5;
    else if (str == TO_STRING(KEY_KP_6))
        return KEY_KP_6;
    else if (str == TO_STRING(KEY_KP_7))
        return KEY_KP_7;
    else if (str == TO_STRING(KEY_KP_8))
        return KEY_KP_8;
    else if (str == TO_STRING(KEY_KP_9))
        return KEY_KP_9;
    else if (str == TO_STRING(KEY_KP_DECIMAL))
        return KEY_KP_DECIMAL;
    else if (str == TO_STRING(KEY_KP_DIVIDE))
        return KEY_KP_DIVIDE;
    else if (str == TO_STRING(KEY_KP_MULTIPLY))
        return KEY_KP_MULTIPLY;
    else if (str == TO_STRING(KEY_KP_SUBTRACT))
        return KEY_KP_SUBTRACT;
    else if (str == TO_STRING(KEY_KP_ADD))
        return KEY_KP_ADD;
    else if (str == TO_STRING(KEY_KP_ENTER))
        return KEY_KP_ENTER;
    else if (str == TO_STRING(KEY_KP_EQUAL))
        return KEY_KP_EQUAL;
    else if (str == TO_STRING(KEY_BACK))
        return KEY_BACK;
    else if (str == TO_STRING(KEY_MENU))
        return KEY_MENU;
    else if (str == TO_STRING(KEY_VOLUME_UP))
        return KEY_VOLUME_UP;
    else if (str == TO_STRING(KEY_VOLUME_DOWN))
        return KEY_VOLUME_DOWN;

    return KEY_NULL;
}

GamepadButton EnumStringToGamepadButton(const string& str)
{
    if (str.empty())
        return GAMEPAD_BUTTON_UNKNOWN;
    else if (str == TO_STRING(GAMEPAD_BUTTON_LEFT_FACE_UP))
        return GAMEPAD_BUTTON_LEFT_FACE_UP;
    else if (str == TO_STRING(GAMEPAD_BUTTON_LEFT_FACE_RIGHT))
        return GAMEPAD_BUTTON_LEFT_FACE_RIGHT;
    else if (str == TO_STRING(GAMEPAD_BUTTON_LEFT_FACE_DOWN))
        return GAMEPAD_BUTTON_LEFT_FACE_DOWN;
    else if (str == TO_STRING(GAMEPAD_BUTTON_LEFT_FACE_LEFT))
        return GAMEPAD_BUTTON_LEFT_FACE_LEFT;
    else if (str == TO_STRING(GAMEPAD_BUTTON_RIGHT_FACE_UP))
        return GAMEPAD_BUTTON_RIGHT_FACE_UP;
    else if (str == TO_STRING(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT))
        return GAMEPAD_BUTTON_RIGHT_FACE_RIGHT;
    else if (str == TO_STRING(GAMEPAD_BUTTON_RIGHT_FACE_DOWN))
        return GAMEPAD_BUTTON_RIGHT_FACE_DOWN;
    else if (str == TO_STRING(GAMEPAD_BUTTON_RIGHT_FACE_LEFT))
        return GAMEPAD_BUTTON_RIGHT_FACE_LEFT;
    else if (str == TO_STRING(GAMEPAD_BUTTON_LEFT_TRIGGER_1))
        return GAMEPAD_BUTTON_LEFT_TRIGGER_1;
    else if (str == TO_STRING(GAMEPAD_BUTTON_LEFT_TRIGGER_2))
        return GAMEPAD_BUTTON_LEFT_TRIGGER_2;
    else if (str == TO_STRING(GAMEPAD_BUTTON_RIGHT_TRIGGER_1))
        return GAMEPAD_BUTTON_RIGHT_TRIGGER_1;
    else if (str == TO_STRING(GAMEPAD_BUTTON_RIGHT_TRIGGER_2))
        return GAMEPAD_BUTTON_RIGHT_TRIGGER_2;
    else if (str == TO_STRING(GAMEPAD_BUTTON_MIDDLE_LEFT))
        return GAMEPAD_BUTTON_MIDDLE_LEFT;
    else if (str == TO_STRING(GAMEPAD_BUTTON_MIDDLE))
        return GAMEPAD_BUTTON_MIDDLE;
    else if (str == TO_STRING(GAMEPAD_BUTTON_MIDDLE_RIGHT))
        return GAMEPAD_BUTTON_MIDDLE_RIGHT;
    else if (str == TO_STRING(GAMEPAD_BUTTON_LEFT_THUMB))
        return GAMEPAD_BUTTON_LEFT_THUMB;
    else if (str == TO_STRING(GAMEPAD_BUTTON_RIGHT_THUMB))
        return GAMEPAD_BUTTON_RIGHT_THUMB;

    return GAMEPAD_BUTTON_UNKNOWN;
}
