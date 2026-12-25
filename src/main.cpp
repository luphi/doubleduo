/**
 * @file main.cpp
 * @brief Contains the entry point of the program, thread management, and definitions of global variables and functions.
 */

#include <atomic> /* std::atomic */
#include <condition_variable> /* std::condition_variable */
#include <cstdio> /* FILE, fprintf(), printf(), snprintf(), vsnprintf() */
#include <ctime> /* localtime(), strftime(), time(), time_t, tm */
#include <functional> /* std::function */
#include <mutex> /* std::mutex, std::unique_lock */
#include <queue> /* std::queue */
#include <string> /* std::string */
#include <thread> /* std::thread */
#include <utility> /* std::make_pair(), std::pair */

using std::atomic;
using std::condition_variable;
using std::function;
using std::make_pair;
using std::mutex;
using std::pair;
using std::queue;
using std::string;
using std::thread;
using std::unique_lock;

#include "raylib.h"

/* Define implementations for the header-only libraries. They need to be defined in only one source file and main */
/* seems as good as any. */
#ifndef HOJSON_IMPLEMENTATION
    #define HOJSON_IMPLEMENTATION
#endif
#include "hojson.h"
#ifndef HOXML_IMPLEMENTATION
    #define HOXML_IMPLEMENTATION
#endif
#include "hoxml.h"
#ifndef RAYTMX_IMPLEMENTATION
    #define RAYTMX_IMPLEMENTATION
#endif
#include "raytmx.h"

#include "audio.hpp"
#include "card.hpp"
#include "cards_screen.hpp"
#include "character.hpp"
#include "config.hpp"
#include "constants.hpp"
#include "cutscene.hpp"
#include "dev_screen.hpp"
#include "fast_travel.hpp"
#include "filesystem.hpp"
#include "gamepad_settings_screen.hpp"
#include "globals.hpp"
#include "input.hpp"
#include "keyboard_settings_screen.hpp"
#include "locale.hpp"
#include "main_menu_screen.hpp"
#include "map.hpp"
#include "overworld_screen.hpp"
#include "program_settings_screen.hpp"
#include "save.hpp"
#include "screen.hpp"
#include "ui.hpp"

/* ------------------------------------------------------------------------------------------------------------------ */
/* Program-wide global variables. These are declared in the globals header but defined here.                          */

RenderTexture2D gRenderTexture = RENDERTEXTURE2D_INIT;
RenderParameters gRenderParams;
Camera2D gScreenCamera = CAMERA2D_INIT;
OverworldParameters gOverworldParams;
CardParameters gCardParams;
Config gConfig;
Save gSave;
Font gFont = FONT_INIT;
string gLogFilePath = "";
float gTextSpacing = 0.0f;
unsigned int gFrameNumber = 0;

/* ------------------------------------------------------------------------------------------------------------------ */
/* Alert-related variables and functions. Alert() is defined in the global header.                                    */

/** Messages (notifications, errors, whatever) to show the user and associated delegates to invoke when done. */
static queue<pair<string, function<void(void)>>> sAlertMessageCallbackPairs;
static AlertDialog sAlertDialog; /**< Shows alerts/errors on top of everything. Hopefully never seen. */
static bool sIsAlerting = false; /**< `true` when showing the alert dialog on top of the current screen. */

/** @brief Show the next enqueued alert message or hide the alert dialog if there are no more messages. */
static void NextAlert(void)
{
    if (!sAlertMessageCallbackPairs.empty()) /* If there's at least one message to shown. */
    {
        /* Set the "there's an alert to show" flag so the alert dialog is darwn and input is passed to it. */
        sIsAlerting = true;

        /* Make copies of the message and (potential) callback, then remove this pair from the queue. */
        const string message = sAlertMessageCallbackPairs.front().first;
        const function<void(void)> delegate = sAlertMessageCallbackPairs.front().second;
        sAlertMessageCallbackPairs.pop();

        /* Set the message as the dialog's text. */
        sAlertDialog.Set(message);

        /* Configure one or two delegates to run when the alert has been acknowledged by the user. */
        sAlertDialog.onExit = [delegate](void)
        {
            NextAlert(); /* Show the next alert if there is one. If not, stop showing alerts. */

            if (delegate) /* If something should happen after the user has finished reading the message. */
                QueueForMainThread(delegate); /* Make it happen. */
        };
    }
    else /* If there are no more messages to show. */
        sIsAlerting = false; /* Unset the flag, allowing the draw thread to ignore alerts */
}

void Alert(const string& message, function<void(void)> onExit /* = nullptr */)
{
    QueueForMainThread([message, onExit](void)
    {
        if (sAlertMessageCallbackPairs.size() < MAX_QUEUED_ALERTS)
        {
            sAlertMessageCallbackPairs.push(make_pair(message, onExit));
            if (!sIsAlerting) /* If not currently showing an alert. */
                NextAlert(); /* Show this one immediately. */
        }
        else
        {
            TraceLog(LOG_WARNING, "DD: Tried to show alert message \"%s\" but the maximum number of messages (%d) are "
                "already queued", message.c_str(), MAX_QUEUED_ALERTS);
        }
    });
}

/* ------------------------------------------------------------------------------------------------------------------ */
/* Delegate-related variables and functions. These are defined in the global header.                                  */

/** @brief Enumeration used in a similar manner to a #define that defines indices for the array of threads. */
enum
{
    THREAD_INDEX_BACKGROUND = 0, /**< Index of the background, worker thread. */
    THREAD_INDEX_MAIN = 1 /**< Index of the main, draw thread. */
};

static queue<function<void(void)>> sDelegateQueues[2]; /**< Delegates to be run on a specific thread. */
static mutex sDelegateMutexes[2]; /**< Mutual exclusion locks for enqueuing and dequeuing delegates. */
static condition_variable sBackgroundThreadSignal; /**< Used to wake up the background thread. */

void QueueForBackgroundThread(function<void(void)> delegate)
{
    sDelegateMutexes[THREAD_INDEX_BACKGROUND].lock();
    {
        sDelegateQueues[THREAD_INDEX_BACKGROUND].push(delegate);
    }
    sDelegateMutexes[THREAD_INDEX_BACKGROUND].unlock();

    /* Wake up the background thread. If it isn't currently busy with a delegate, this one will run immediately. */
    sBackgroundThreadSignal.notify_one();
}

void QueueForMainThread(function<void(void)> delegate)
{
    sDelegateMutexes[THREAD_INDEX_MAIN].lock();
    {
        sDelegateQueues[THREAD_INDEX_MAIN].push(delegate);
    }
    sDelegateMutexes[THREAD_INDEX_MAIN].unlock();
}

/**
 * @brief Executes the delegates enqueued in the delegate queue with the given index.
 * @param index Index of the queue to execute. 0 = background (worker) thread, 1 = main (draw) thread.
 */
static void ExecuteDelegateQueue(int index)
{
    if (index != THREAD_INDEX_BACKGROUND && index != THREAD_INDEX_MAIN)
    {
        TraceLog(LOG_WARNING, "DD: Tried to execute a delegate queue with an unrecognized index (%d)", index);
        return;
    }

    sDelegateMutexes[index].lock();
    {
        while (!sDelegateQueues[index].empty()) /* While the queues of callbacks is not empty. */
        {
            /* Copy the callback handle at the head/front. */
            const function<void(void)> delegate = sDelegateQueues[index].front();
            /* Remove the head/front callback. */
            sDelegateQueues[index].pop();
    
            /* Invoke the callback (while the lock is released). */
            sDelegateMutexes[index].unlock();
            {
                if (delegate) /* Null check. (Could also be read "if the there is a delegate to run.") */
                    delegate();
            }
            sDelegateMutexes[index].lock();
        }
    }
    sDelegateMutexes[index].unlock();
}

/* ------------------------------------------------------------------------------------------------------------------ */
/* Screen and render management.                                                                                      */

static Screen* sScreenPtrs[SCREEN_LENGTH] = {}; /**< Array of all screens available. Last index may be null. */
static bool sMustLoad[SCREEN_LENGTH] = {}; /**< Flags indicating, if `true`, that a screen must be reloaded. */
static Screen* sCurrentScreenPtr = nullptr; /**< Pointer to the current Screen instance. */
static int sCurrentScreenId = SCREEN_NONE; /**< Integer ID of the current screen. */
static atomic<bool> sIsProgramExiting(false); /**< Flag assigned to `true` when this program is exiting. */

static MainMenuScreen sMainMenuScreen; /**< Instance of the main/root menu screen. */
static ProgramSettingsScreen sProgramSettingsScreen; /**< Instance of the "edit the configuration" screen. */
static GamepadSettingsScreen sGamepadSettingsScreen; /**< Instance of the "rebind controller buttons" screen. */
static KeyboardSettingsScreen sKeyboardSettingsScreen; /**< Instance of the "rebind keyboard keys" screen. */
static OverworldScreen sOverworldScreen; /**< Instance of the "walking around maps" screen. */
static CardsScreen sCardsScreen; /**< Instance of the "playing a card game" screen. */
static DevScreen sDevScreen; /**< Instance of the screen with features meant for development. */

/**
 * @brief Calculate the render parameters from the current screen dimensions.
 * @return Values appropriate for configuring and performing low-resolution drawing.
 */
static RenderParameters CalculateRenderParameters(void)
{
    RenderParameters params;

    int hiResWidth  = SCREEN_WIDTH_DEFAULT;
    int hiResHeight = SCREEN_HEIGHT_DEFAULT;
    if (gConfig.isFullscreen)
    {
        /* Ask the system for the current dimensions of the monitor. */
        const int monitorWidth  = GetMonitorWidth(GetCurrentMonitor());
        const int monitorHeight = GetMonitorHeight(GetCurrentMonitor());

        if (monitorWidth >= SCREEN_WIDTH_MINIMUM && monitorHeight >= SCREEN_HEIGHT_MINIMUM) /* If acceptable. */
        {
            hiResWidth  = monitorWidth;
            hiResHeight = monitorHeight;
            TraceLog(LOG_DEBUG, "DD: Using monitor dimensions (%dx%d) for render parameters", hiResWidth, hiResHeight);
        }
        else /* If the monitor's dimensions couldn't be fetched, or are somehow absurdly small. */
            TraceLog(LOG_WARNING, "DD: Failed to get monitor dimensions for render parameters - defaults will be used");
    }
    else
    {
        /* Ask raylib to tell us the dimensions we initialized the window with. */
        const int screenWidth  = GetScreenWidth();
        const int screenHeight = GetScreenHeight();

        if (screenWidth >= SCREEN_WIDTH_MINIMUM && screenHeight >= SCREEN_HEIGHT_MINIMUM) /* If acceptable. */
        {
            hiResWidth  = screenWidth;
            hiResHeight = screenHeight;
            TraceLog(LOG_DEBUG, "DD: Using screen dimensions (%dx%d) for render parameters", hiResWidth, hiResHeight);
        }
        else /* If the screen's dimensions couldn't be fetched. (Logically impossible but just in case.) */
            TraceLog(LOG_WARNING, "DD: Failed to get screen dimensions for render parameters - defaults will be used");
    }

    /* The render resolution will be limited by height and the width will be appropriate for the aspect ratio. */
    const float hiResWidthf       = (float)hiResWidth;
    const float hiResHeightf      = (float)hiResHeight;
    const float screenAspectRatio = hiResWidthf / hiResHeightf;

    /* Depending on the screen's aspect ratio, calculate the internal, low resolution to use along with the camera */
    /* zoom needed to scale that low resolution to the screen's resolution. */
    int loResWidth     = LO_RES_WIDTH_IN_PIXELS;
    int loResHeight    = LO_RES_HEIGHT_IN_PIXELS;
    params.isLandscape = screenAspectRatio >= LO_RES_ASPECT_RATIO;
    if (params.isLandscape) /* If the screen is wider than the ideal low resolution. */
    {
        /* This can be seen as landscape mode. Here, the height is the limiting factor. */
        loResWidth  = (int)((float)LO_RES_HEIGHT_IN_PIXELS * screenAspectRatio);
        if (loResWidth % 2 != 0) /* If not a multiple of two. */
            loResWidth += 1; /* Round up to a multiple of two. Some systems would produce artifacts otherwise. */
        params.zoom = hiResHeightf / (float)LO_RES_HEIGHT_IN_PIXELS;
    }
    else /* If the screen is taller than the ideal low resolution. */
    {
        /* This can be seen as portrait mode. here, the width is the limiting factor. */
        loResHeight = (int)((float)LO_RES_WIDTH_IN_PIXELS / screenAspectRatio);
        if (loResHeight % 2 != 0) /* If not a multiple of two. */
            loResHeight += 1; /* Round up to a multiple of two. Some systems would produce artifacts otherwise. */
        params.zoom = hiResWidthf / (float)LO_RES_WIDTH_IN_PIXELS;
    }

    /* Get a low-resolution equivalent of the screen. Same aspect ratio as the screen but far less pixels. */
    params.screenRect = {/* x: */ 0, /* y: */ 0, /* width: */ loResWidth, /* height: */ loResHeight};

    /* Get a low-resolution rectangle that user interface stuff will fit in. This has a fixed aspect ratio */
    /* independent of the screen and is centered inside the screen. */
    params.uiRect = GetPaddedRecti(GetInnerRecti(params.screenRect, LO_RES_ASPECT_RATIO));

    /* Get the the destination rectangle used when drawing to the render texture. We want this to be the exact bounds */
    /* of said texture. Remember, the render texture is low-res. */
    params.target = RectangleiToRectangle(params.screenRect);

    /* Get the source rectangle used to select the region within the render texture to be drawn at the full screen */
    /* resolution. We want this to be the whole texture so the whole thing can be drawn to fill the screen. */
    params.source = params.target;
    params.source.height *= -1.0f;
    /* Note: The negative height is intentional. Without it, the texture would be vertically mirrored. The "mouse */
    /* painting" example mentions the "render texture must be y-flipped due to default OpenGL coordinates." */

    return params;
}

void ReloadScreens(void)
{
    /* Set flags indicating screens must be Load()'d the next time they are transitioned to. */
    for (int i = 0; i < SCREEN_LENGTH; i++)
    {
        /* The program settings screen is an exception here because this function is only ever called at boot or by */
        /* this screen. However, the screen immediately reloads itself so loading it again is unnecessary. */
        /* The null check isn't just for safety; the index of the developer screen may intentionally be null. */
        if (i != SCREEN_PROGRAM_SETTINGS && sScreenPtrs[i])
        {
            sScreenPtrs[i]->Unload();
            sMustLoad[i] = true;
        }
    }
}

void ReloadRenderTarget(void)
{
    gRenderParams = CalculateRenderParameters();

    if (IsTextureValid(gRenderTexture.texture)) /* If REloading the render texture. */
        UnloadRenderTexture(gRenderTexture); /* Free the previous one before allocating a new one. */

    gRenderTexture = LoadRenderTexture(gRenderParams.screenRect.width, gRenderParams.screenRect.height);

    gScreenCamera =
    {
        /* Offset from (0, 0). Basically, if we want the camera's focus/target to be in the center of the screen, */
        /* this offset should be the offset from the center, in screen coordinates. */
        /* offset: */ {/* x: */ (float)GetScreenWidth() / 2.0f, /* y: */ (float)GetScreenHeight() / 2.0f},
        /* Where the camera is looking. This is the center of the render texture. */
        /* target: */ {/* x: */ gRenderParams.target.width / 2.0f, /* y: */ gRenderParams.target.height / 2.0f},
        /* rotation: */ 0.0f, /* Rotation is exactly what it sounds like. And we don't want it so it's zero. */
        /* zoom: */ gRenderParams.zoom /* Zoom (2X, 3X, etc.). Just enough to fit the render texture to the screen. */
    };

    /* Changing the render parameters also means screens that were loaded with the previous ones are now messed up. */
    ReloadScreens(); /* Tell the previously-loaded screens to fix themselves. */
}

/**
 * @brief Replace the active screen with another.
 *
 * @details Switch out the current screen for another screen identified by the given ID. The current screen will be
 * unloaded and the screen being transitioned to will be loaded. As a result, this must be run on the draw thread.
 *
 * @param toScreenId ID of the screen to transition to from the enumeration defined adjacent to the Screen class.
 */
static void TransitionToScreen(int toScreenId)
{
    if (toScreenId == SCREEN_EXIT) /* If the next screen is no screen. */
    {
        sIsProgramExiting.store(true); /* Set the flag telling the main and background threads to exit. */
        return;
    }
    else if (toScreenId < SCREEN_MAIN_MENU || toScreenId >= SCREEN_LENGTH) /* Bounds check. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to transition to an out-of-bounds screen ID (%d)", toScreenId);
        return;
    }
    else if (toScreenId == sCurrentScreenId) /* If not actually transitioning. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to transition from a screen to itself (ID %d)", toScreenId);
        return;
    }

    const int fromScreenId = sCurrentScreenId; /* Remember the screen we're transitioning from. */
    /* The overworld and cards screens often transition to one another. These transitions are treated differently. */
    /* These screens are not unloaded when switching between one another so that they retain their states. */
    const bool mustUnload = (fromScreenId == SCREEN_OVERWORLD && toScreenId != SCREEN_CARDS) ||
                            (fromScreenId == SCREEN_CARDS && toScreenId != SCREEN_OVERWORLD);

    if (sCurrentScreenPtr) /* Null check. */
    {
        sCurrentScreenPtr->Exit(toScreenId); /* Tell the screen it will no longer be the center of attention. */

        if (mustUnload)
        {
            sCurrentScreenPtr->Unload();
            sMustLoad[fromScreenId] = true;

            if (fromScreenId == SCREEN_OVERWORLD && sScreenPtrs[SCREEN_CARDS]) /* From overworld screen. Null check. */
            {
                sScreenPtrs[SCREEN_CARDS]->Unload();
                sMustLoad[SCREEN_CARDS] = true;
            }
            else if (fromScreenId == SCREEN_CARDS && sScreenPtrs[SCREEN_OVERWORLD]) /* From cards screen. Null check. */
            {
                sScreenPtrs[SCREEN_OVERWORLD]->Unload();
                sMustLoad[SCREEN_OVERWORLD] = true;
            }
        }
    }

    sCurrentScreenPtr = sScreenPtrs[toScreenId]; /* Point to the screen being transitioned to. */
    sCurrentScreenId  = toScreenId; /* Update the ID of the current screen to match the one now pointed to. */

    if (sMustLoad[toScreenId]) /* If the transitioned-to screen needs to be loaded. */
    {
        if (sCurrentScreenPtr) /* Null check. */
            sCurrentScreenPtr->Load();
        sMustLoad[toScreenId] = false;
    }

    if (sCurrentScreenPtr) /* Null check. */
        sCurrentScreenPtr->Enter(fromScreenId); /* Tell the screen it just became the center of attention. */

    ResetInputTimer(); /* Prevent the input, or lack thereof, from affecting the screen being transitioned to. */
}

/* ------------------------------------------------------------------------------------------------------------------ */
/* Main logic. This includes starting up, shutting down, and looping.                                                 */

static FILE* sLogPtr = nullptr; /**< Log file handle. */
static mutex sLogMutex; /**< Mutual exclusion lock for logging. */

/**
 * @brief Custom logging function that overrides raylib's TraceLog().
 * @param logLevel Level or severity of the message. Messages of certain levels may be ignored.
 * @param message C string that contains the text to be logged. Uses printf()-like formatting.
 * @param args A sequence of additional arguments to be formatted in the text. If 'message' is formatted for them.
 */
static void DdTraceLog(int logLevel, const char* message, va_list args)
{
    static char sFormattedMessage[1024] = {'\0'};
    static char sLine[1024] = {'\0'};

    if (!message) /* Null check. */
        return;

    sLogMutex.lock();
    {
        const time_t now       = time(nullptr);
        const struct tm* tmPtr = localtime(&now);
        char timeString[64]    = {'\0'};
        if (tmPtr) /* Null check. */
            (void)strftime(timeString, sizeof(timeString), "%H:%M:%S", tmPtr);
        switch (logLevel)
        {
        case LOG_INFO:    (void)snprintf(sFormattedMessage, 1024, "[%s] [INFO]:  %s", timeString, message); break;
        case LOG_ERROR:   (void)snprintf(sFormattedMessage, 1024, "[%s] [ERROR]: %s", timeString, message); break;
        case LOG_WARNING: (void)snprintf(sFormattedMessage, 1024, "[%s] [WARN]:  %s", timeString, message); break;
        case LOG_DEBUG:   (void)snprintf(sFormattedMessage, 1024, "[%s] [DEBUG]: %s", timeString, message); break;
        default: break;
        }
        (void)vsnprintf(sLine, 1024, sFormattedMessage, args);
        (void)printf("%s\n", sLine); /* Why cast to void? Because printf() has a return value. Who knew? */

        if (sLogPtr) /* Null check. */
            (void)fprintf(sLogPtr, "%s\n", sLine);
    }
    sLogMutex.unlock();
}

/**
 * @brief Background thread's main loop.
 *
 * @details Routine run in the background on a separate thread. This wakes up in order to run the occasional delegates
 * and goes back to sleep when they finish.
 */
static void BackgroundRun(void)
{
    while (true) /* Exited with the "is program exiting" flag. */
    {
        {
            /* This block, meaning the lines between the { and } brackets, exists to wait for a signal. A unique_lock */
            /* locks and unlocks a mutex in a scoped manner. Basically, it will unlock the mutex when its destructed */
            /* at the end of the scope where the '}' is. The signal, a condition_variable, pauses this thread until */
            /* it's notified and does so in a thread-safe way using the unique_lock. */
            /* With this, we can "sBackgroundThreadSignal.notify_one()" to immediately wake this thread up. It will */
            /* either exit when the "is program exiting" flag is set or run delegates from a queue. */
            unique_lock<mutex> lock(sDelegateMutexes[THREAD_INDEX_BACKGROUND]);
            sBackgroundThreadSignal.wait(lock);
        }

        if (sIsProgramExiting.load()) /* If the "is program exiting" flag is set. */
            return; /* Exit this loop and thread by extension. */

        /* Execute however many delegates were queued for this thread. There's probably just one though. */
        ExecuteDelegateQueue(THREAD_INDEX_BACKGROUND);
    }
}

/**
 * @brief Main thread's main loop.
 *
 * @details Routine run on the main/draw thread that executes everything that isn't explicitly enqueued for the
 * background/worker thread. In other words, this is the program's main loop.
 */
static void MainRun(void)
{
    double lastTimeInSeconds = GetTime();
    double accumulatedTimeInSeconds = 0.0;

    while (sCurrentScreenPtr && !WindowShouldClose() && !sIsProgramExiting.load())
    {
        /* ----------------------------------------------------- */
        /* Do temporal updates separate from drawing.            */

        const double currentTimeInSeconds = GetTime();
        accumulatedTimeInSeconds += currentTimeInSeconds - lastTimeInSeconds;
        lastTimeInSeconds = currentTimeInSeconds;

        /* Continue looping until the simulation time has caught up with the actual elapsed time. The simulated time */
        /* is a series of steps of a fixed time like, for example, 0.02 seconds if the goal is to update at 50 Hz. */
        while (accumulatedTimeInSeconds >= GAME_LOOP_TIME_STEP_IN_SECONDS)
        {
            accumulatedTimeInSeconds -= GAME_LOOP_TIME_STEP_IN_SECONDS;

            if (IsWindowFocused()) /* If this program's window is focused. (The function name is very apt, huh?) */
            {
                /* If current on one of the screens that counts as "in game." */
                if (sCurrentScreenId == SCREEN_OVERWORLD || sCurrentScreenId == SCREEN_CARDS)
                    gSave.playTimeInSeconds += GAME_LOOP_TIME_STEP_IN_SECONDS; /* Increment the play time counter. */

                sCurrentScreenPtr->Step(); /* Progress the current screen by a fixed amount of time. */
            }
        }

        /* ----------------------------------------------------- */
        /* Update audio buffers. No-op if nothing is playing.    */

        UpdateAudio();

        /* ----------------------------------------------------- */
        /* Run delegates enqueued for this thread.               */

        ExecuteDelegateQueue(THREAD_INDEX_MAIN);

        /* ----------------------------------------------------- */
        /* Get and respond to input.                             */

        PollInput(); /* Check for new user input from a keyboard, mouse, or gamepad. */

        Input input; /* Output parameter.*/
        while (PopInput(&input)) /* Respond to each input event, if any. */
        {
            if (sIsAlerting) /* If showing an alert on top of the screen. Plus a null check. */
                (void)sAlertDialog.Respond(input); /* Pass input to it allowing the user to dismiss it. */
            else /* If there's no high-priority alert to shove in the player's face. */
                sCurrentScreenPtr->Respond(input); /* Pass this input event to the current screen. */
        }

        if (sIsAlerting) /* If an alert is being displayed. */
            ResetInputTimer(); /* Prevent input prompts from popping up behind it. They're distracting. */

        /* ----------------------------------------------------- */
        /* Draw a single frame. Both low-res and high-res.       */

        gFrameNumber += 1; /* Increment the frame counter. The lo-res and hi-res draws combined are one frame. */

        BeginDrawing();
        {
            BeginTextureMode(gRenderTexture);
            {
                ClearBackground(BLANK); /* Clear the render texture by making every pixel fully transparent. */
                sCurrentScreenPtr->DrawLoRes(); /* Instruct the screen to draw its low-resolution stuff (e.g. maps). */
            }
            EndTextureMode();

            if (sCurrentScreenId == SCREEN_OVERWORLD || sCurrentScreenId == SCREEN_CARDS) /* If displaying a map. */
                ClearBackground(COLOR_GB_BLACK); /* Independent of theme, everything off-map should be black-ish. */
            else /* If on a screen that does not primarily display a map. */
            {
                if (gConfig.isLightTheme)
                    ClearBackground(WHITE);
                else
                    ClearBackground(COLOR_GB_BLACK);
            }

            BeginMode2D(gScreenCamera);
            {
                DrawTexturePro(gRenderTexture.texture, gRenderParams.source, gRenderParams.target, VECTOR2_INIT, 0.0f,
                    WHITE); /* Draw the low resolution render texture that was drawn to above. */
                sCurrentScreenPtr->DrawHiRes(); /* Instruct the screen to draw its high-resolution stuff. */

                if (sIsAlerting)
                {
                    /* Dim the screen and draw an alert on top of it. */
                    const Color fade = gConfig.isLightTheme ? Fade(BLACK, 2.0f / 3.0f) :
                                                              Fade(COLOR_DARKDARKGRAY, 2.0f / 3.0f);
                    DrawRectangle(gRenderParams.screenRect.x, gRenderParams.screenRect.y,
                        gRenderParams.screenRect.width, gRenderParams.screenRect.height, fade);
                    sAlertDialog.Draw();
                }
            }
            EndMode2D();

#ifdef DEBUG
            DrawFPS(GetScreenWidth() - 100, GetScreenHeight() - 25); /* Draw the FPS in the bottom-right corner. */
#endif
        }
        EndDrawing();

        /* ----------------------------------------------------- */
        /* Possibly transition from one screen to another.       */

        const int nextScreenId = sCurrentScreenPtr->GetTransition(); /* Ask the screen if we should transition. */

        if (nextScreenId != SCREEN_NONE) /* If there should be a screen transition. */
        {
            /* Draw a solid color while transitioining screens. */
            if (gConfig.isLightTheme)
                ClearBackground(WHITE);
            else
                ClearBackground(COLOR_GB_BLACK);
            /* Unload the current screen, load the next one, and reassign the screen pointer. */
            TransitionToScreen(nextScreenId);
        }
    }
}

/**
 * @brief Performs non-graphical parts of starting up.
 *
 * @details Non-graphical initialization routine. This includes things like setting up the environment/context and
 * spawning any other thread(s).
 */
static void Init(void)
{
#ifdef DEBUG
    SetTraceLogLevel(LOG_DEBUG); /* Allow debug-level messages. These would be ignored otherwise. */
#endif
    SetTraceLogCallback(DdTraceLog); /* Override TraceLog() calls. */
    const string logsDirectory = GetLogsDirectory();
    if (!logsDirectory.empty()) /* If the logs directory string exists. */
    {
        if (DirectoryExists(logsDirectory.c_str()) || MakeDirectory(logsDirectory.c_str()) == 0)
        {
            /* If the logs directory already exists or, if not, creating it succeeded. */

            char logBaseName[128] = {'\0'};
            time_t now = time(nullptr);
            struct tm* tmPtr = localtime(&now);

            /* Format a unique-ish file name for the log from the timestamp (e.g. "doubleduo_19691231_145502.log"). */
            strftime(logBaseName, sizeof(logBaseName), "doubleduo_%Y%m%d_%H%M%S.log", tmPtr);
            gLogFilePath = PathAppend(GetLogsDirectory(), logBaseName);

            sLogPtr = fopen(gLogFilePath.c_str(), "w");
            if (sLogPtr)
                TraceLog(LOG_INFO, "DD: Opened log file \"%s\"", gLogFilePath.c_str());
            else
                TraceLog(LOG_WARNING, "DD: Failed to create log file \"%s\"", gLogFilePath.c_str());
        }
        else /* If the logs directory does not exist and creating it failed. */
        {
            TraceLog(LOG_WARNING, "DD: Unable to create logs directory (\"%s\") - cannot log to a file",
                GetLogsDirectory().c_str());
        }
    }
    else
    {
        /* The logs directory is derived from an environment variable so it's possible for it be unknown. */
        TraceLog(LOG_WARNING, "DD: Unable to determine logs directory (are you missing an environment variable?) - "
            "cannot log to a file");
    }

    TraceLog(LOG_INFO, "DD: Initializing...");
    TraceLog(LOG_INFO, "DD: audio directory ->      \"%s\"", GetAudioDirectory().c_str());
    TraceLog(LOG_INFO, "DD: cards directory ->      \"%s\"", GetCardsDirectory().c_str());
    TraceLog(LOG_INFO, "DD: characters directory -> \"%s\"", GetCharactersDirectory().c_str());
    TraceLog(LOG_INFO, "DD: config directory ->     \"%s\"", GetConfigDirectory().c_str());
    TraceLog(LOG_INFO, "DD: fonts directory ->      \"%s\"", GetFontsDirectory().c_str());
    TraceLog(LOG_INFO, "DD: locale directory ->     \"%s\"", GetLocaleDirectory().c_str());
    TraceLog(LOG_INFO, "DD: logs directory ->       \"%s\"", GetLogsDirectory().c_str());
    TraceLog(LOG_INFO, "DD: maps directory ->       \"%s\"", GetMapsDirectory().c_str());
    TraceLog(LOG_INFO, "DD: saves directory ->      \"%s\"", GetSavesDirectory().c_str());
    TraceLog(LOG_INFO, "DD: UI directory ->         \"%s\"", GetUiDirectory().c_str());

    /* Attempt to read a configuration file, falling back to defaults where needed. */
    TraceLog(LOG_DEBUG, "DD: Reading or creating a configuration...");
    gConfig = Config::Read();
    /* Derive text spacing from the font size. This is just a basic ratio, like <text spacing> = 10% of <font size>. */
    if (gConfig.fontSize >= FONT_SIZE_MINIMUM && gConfig.fontSize <= FONT_SIZE_MAXIMUM) /* Just in case. */
        gTextSpacing = (float)gConfig.fontSize * TEXT_SPACING_FROM_FONT_SIZE_RATIO;

    TraceLog(LOG_DEBUG, "DD: Initializing saves...");
    InitSaves();

    TraceLog(LOG_DEBUG, "DD: Initializing localizations and fonts...");
    InitLocale(); /* Although this could fail to some degree, there are fallbacks that allow the program to run. */

    TraceLog(LOG_DEBUG, "DD: Initializing input...");
    InitInput();

    TraceLog(LOG_DEBUG, "DD: Initializing maps...");
    InitMaps();

    TraceLog(LOG_DEBUG, "DD: Initializing characters...");
    InitCharacters();

    TraceLog(LOG_DEBUG, "DD: Initializing cutscenes...");
    InitCutscenes();

    TraceLog(LOG_DEBUG, "DD: Initializing screens...");
    /* Point each index of the array of screen pointers to its appropriate static instance. */
    sScreenPtrs[SCREEN_MAIN_MENU]         = &sMainMenuScreen;
    sScreenPtrs[SCREEN_PROGRAM_SETTINGS]  = &sProgramSettingsScreen;
    sScreenPtrs[SCREEN_GAMEPAD_SETTINGS]  = &sGamepadSettingsScreen;
    sScreenPtrs[SCREEN_KEYBOARD_SETTINGS] = &sKeyboardSettingsScreen;
    sScreenPtrs[SCREEN_OVERWORLD]         = &sOverworldScreen;
    sScreenPtrs[SCREEN_CARDS]             = &sCardsScreen;
    sScreenPtrs[SCREEN_DEV]               = &sDevScreen;
    /* Set flags, one per screen ID, indicating that each screen must be loaded when transitioned to. */
    for (int i = 0; i < SCREEN_LENGTH; i++)
        sMustLoad[i] = true;

    TraceLog(LOG_DEBUG, "DD: ...done initializing");
}

/** @brief Performs non-graphical parts of shutting down. */
static void Destroy(void)
{
    TraceLog(LOG_INFO, "DD: Destroying...");

    TraceLog(LOG_DEBUG, "DD: Destroying screens...");
    for (int i = 0; i < SCREEN_LENGTH; i++)
        sScreenPtrs[i] = nullptr;

    TraceLog(LOG_DEBUG, "DD: Destroying input...");
    DestroyInput();

#ifndef DEBUG
    TraceLog(LOG_DEBUG, "DD: Writing configuration...");
    Config::TryWrite(gConfig);
#endif

    TraceLog(LOG_DEBUG, "DD: ...done destroying");

    if (sLogPtr) /* Null check. */
    {
        TraceLog(LOG_INFO, "----- Log ended -----");
        fclose(sLogPtr);
        sLogPtr = nullptr;
    }
}

/**
 * @brief Performs graphical parts of starting up.
 *
 * @details Actions to be done after InitWindow() is called. That is, this is when content is loaded where loading that
 * content requires an OpenGL context.
 */
static void Load(void)
{
    TraceLog(LOG_DEBUG, "DD: Loading...");

    TraceLog(LOG_DEBUG, "DD: Loading primary render texture...");
    ReloadRenderTarget();

    TraceLog(LOG_DEBUG, "DD: Loading localizations and fonts...");
    gFont = GetFont(gConfig.language);

    TraceLog(LOG_DEBUG, "DD: Loading audio...");
    LoadAudio();
    SetSoundVolumePercent(gConfig.soundVolumeAsPercent);
    SetMusicVolumePercent(gConfig.musicVolumeAsPercent);

    TraceLog(LOG_DEBUG, "DD: Loading characters...");
    LoadCharacters();

    TraceLog(LOG_DEBUG, "DD: Loading maps...");
    LoadMaps();

    TraceLog(LOG_DEBUG, "DD: Loading cards...");
    LoadCards();

    TraceLog(LOG_DEBUG, "DD: Loading UI...");
    LoadUi();

    TraceLog(LOG_DEBUG, "DD: Loading fast travel grahpics...");
    LoadFastTravel();

    TraceLog(LOG_DEBUG, "DD: Loading screen...");
    TransitionToScreen(SCREEN_MAIN_MENU);

    TraceLog(LOG_DEBUG, "DD: ...done loading");
}

/**
 * @brief Perform graphical parts of shutting down.
 *
 * @details Actions to be done prior to calling CloseWindow(). That is, this is when content is unloaded where unloading
 * that content requires an OpenGL context (e.g. freeing VRAM).
 */
static void Unload(void)
{
    TraceLog(LOG_DEBUG, "DD: Unloading...");

    TraceLog(LOG_DEBUG, "DD: Unloading fast travel graphics...");
    UnloadFastTravel();

    TraceLog(LOG_DEBUG, "DD: Unloading UI...");
    UnloadUi();

    TraceLog(LOG_DEBUG, "DD: Unloading cards...");
    UnloadCards();

    TraceLog(LOG_DEBUG, "DD: Unloading maps...");
    UnloadMaps();

    TraceLog(LOG_DEBUG, "DD: Unloading characters...");
    UnloadCharacters();

    TraceLog(LOG_DEBUG, "DD: Unloading audio...");
    UnloadAudio();

    TraceLog(LOG_DEBUG, "DD: Unloading fonts...");
    UnloadFonts();

    TraceLog(LOG_DEBUG, "DD: ...done unloading");
}

/**
 * @brief Program entry point.
 * @return Exit status code.
 */
int main(void)
{
    Init(); /* Initialize non-graphical things like logging, input, etc. and read the configuration. */

    /* Initialize raylib and its subsystems. This opens the window, gets an OpenGL context, and many other annoying */
    /* cross-platform things that raylib implements so we don't have to. */
    InitWindow(gConfig.screenWidth, gConfig.screenHeight, "Double Duo");
    SetExitKey(KEY_NULL); /* Disable the exit key so pressing the escape key won't close the window. */
    SetTargetFPS(gConfig.targetFps); /* Set a target FPS. Zero uncaps the FPS but isn't recommended. */
    if (gConfig.isFullscreen) /* If configured for fullscreen. */
        ToggleBorderlessWindowed(); /* Switch to a borderless window whose surface matches the monitor's resolution. */
    if (gConfig.isCursorHidden) /* If the cursor should not be visible while within the window, fullscreen or not. */
        HideCursor();

    Load(); /* Initialize graphical things like loading some textures, loading the font, and starting audio. */

    /* Spawn the background thread. It spends most of its time asleep but occasionally wakes up to process things */
    /* that are better done off the draw thread. */
    TraceLog(LOG_DEBUG, "DD: Spawning background thread...");
    thread backgroundThread(BackgroundRun);
    sBackgroundThreadSignal.notify_one(); /* Wake the thread in case something was enqueued before it was spawned. */

    MainRun(); /* Enter the main loop. This function call blocks until this program should exit. */

    TraceLog(LOG_DEBUG, "DD: Joining background thread...");
    sIsProgramExiting.store(true);
    sBackgroundThreadSignal.notify_one(); /* Signal the background thread to exit. */
    backgroundThread.join(); /* Wait for the background thread to exit. */

    Unload(); /* Free anything that interacted with the GPU. */
    CloseWindow(); /* Close the window and OpenGL context as a result. */
    Destroy(); /* Free everything that wasn't covered by Unload(). */

    return EXIT_SUCCESS;
}
