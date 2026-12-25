/**
 * @file cards_screen.cpp
 * @brief Implmentation of the cards screen.
 */

#include "cards_screen.hpp"

#include <functional> /* std::function */
#include <vector> /* std::vector */

using std::function;
using std::vector;

#include "raylib.h"

#include "card.hpp"
#include "common.hpp"
#include "constants.hpp"
#include "globals.hpp"
#include "locale.hpp"
#include "ui.hpp"

/** @brief Discrete states of the (parent) cards screen. */
enum
{
    CARDS_STATE_SUBSCREEN = 0, /**< A subscreen is in control, consumes input, and determines state transitions. */
    CARDS_STATE_PAN_ANIMATION /**< Animation in which the camera is panning from one subscreen to another. */
};

/** @brief Codes identifying the possible controls, or consumers of input events, of the (parent) cards screen. */
enum
{
    CARDS_CONTROL_SUBSCREEN = 0, /**< Input is fed to the current subscreen. */
    CARDS_CONTROL_CUTSCENE, /**< Input is fed to a cutscene which, in turn, has partial control of this screen. */
    CARDS_CONTROL_DEV_MENU /**< Input is fed to a menu only meant for development/testing. */
};

CardsScreen::CardsScreen(void) : Screen()
{
    this->_state = CARDS_STATE_SUBSCREEN;
    this->_control = CARDS_CONTROL_SUBSCREEN;
    this->_subscreenId = SUBSCREEN_NONE;
    this->_camera = CAMERA2D_INIT;
    this->_cameraTargets[SUBSCREEN_PREGAME]  = VECTOR2_INIT;
    this->_cameraTargets[SUBSCREEN_INGAME]   = VECTOR2_INIT;
    this->_cameraTargets[SUBSCREEN_POSTGAME] = VECTOR2_INIT;
    this->_panTarget = VECTOR2_INIT;
    this->_panVelocity = VECTOR2_INIT;
    this->_onPanDone = nullptr;

    this->_devMenu.onExit = [this](void)
    {
        this->_control = CARDS_CONTROL_SUBSCREEN;
        this->_devMenu.SetFocus(false);
    };
}

void CardsScreen::Step(void)
{
    if (this->_control == CARDS_CONTROL_CUTSCENE)
        (void)this->_cutscene.Step();
    else if (this->_state == CARDS_STATE_SUBSCREEN)
    {
        switch (this->_subscreenId)
        {
        case SUBSCREEN_PREGAME:  this->_pregameSubscreen.Step();  break;
        case SUBSCREEN_INGAME:   this->_ingameSubscreen.Step();   break;
        case SUBSCREEN_POSTGAME: this->_postgameSubscreen.Step(); break;
        }
    }
}

void CardsScreen::Respond(const Input& input)
{
    switch (this->_control)
    {
    case CARDS_CONTROL_SUBSCREEN: /* If input is going to the current card game subscreen. */
        if (gCardParams.isDev && input.button == VIRTUAL_BUTTON_CHALLENGE)
        {
            /* If being used for development and the challenge button was pressed. */

            /* This button brings up the developer menu. (While the menu button would be more appropriate, it's used */
            /* for other things in the subscreens already.) */
            this->_control = CARDS_CONTROL_DEV_MENU;
            this->_devMenu.SetFocus(true);
        }
        else /* If passing the input to the current subscreen. */
        {
            switch (this->_subscreenId)
            {
            case SUBSCREEN_PREGAME:  this->_pregameSubscreen.Respond(input);  break;
            case SUBSCREEN_INGAME:   this->_ingameSubscreen.Respond(input);   break;
            case SUBSCREEN_POSTGAME: this->_postgameSubscreen.Respond(input); break;
            }
        }
    break;

    case CARDS_CONTROL_CUTSCENE: /* If a cutscene, rather than the user, is currently controlling this screen. */
        (void)this->_cutscene.Respond(input); /* Pass the input to the cutscene and let it do as it sees fit. */
    break;

    case CARDS_CONTROL_DEV_MENU: /* If the developer menu is currently open. */
        (void)this->_devMenu.Respond(input);
    break;
    }
}

void CardsScreen::DrawLoRes(void)
{
    /* If the camera is currently panning from one subscreen to another. */
    if (this->_state == CARDS_STATE_PAN_ANIMATION)
    {
        /* Remember where the camera was looking and then move it smoothly towards the next subscreen's target. */
        const Vector2 prevTarget = this->_camera.target;
        this->_camera.target.x  += this->_panVelocity.x * GetFrameTime();
        this->_camera.target.y  += this->_panVelocity.y * GetFrameTime();

        /* If the camera passed the target point on either axis. (The sign of the substraction will be different if */
        /* the value is now less than or greater than the previous.) */
        if ((Sign(this->_panTarget.x - this->_camera.target.x) != Sign(this->_panTarget.x - prevTarget.x)) ||
            (Sign(this->_panTarget.y - this->_camera.target.y) != Sign(this->_panTarget.y - prevTarget.y)))
        {
            /* Commit to the transition and clean up the pan animation variables. */
            this->_camera.target = this->_panTarget; /* Snap to the target to avoid any float inaccuracies. */
            this->_panTarget     = VECTOR2_INIT;
            this->_panVelocity   = VECTOR2_INIT;

            const function<void(void)> onPanDone = this->_onPanDone;
            this->_onPanDone = nullptr;
            if (onPanDone) /* If a delegate was assigned, to be called now. This should always be the case. */
                onPanDone(); /* Run the delegate. It will set the state and such. */
            else /* If there is no "on pan done" routine prepared. */
            {
                TraceLog(LOG_WARNING, "DD: The cards screen finished panning but no \"on pan done\" callback was set");
                this->_state = CARDS_STATE_SUBSCREEN; /* Something's wrong. Just fall back to the subscreen state. */
            }
        }
    }

    /* Draw the map, and things in it, with the use of a camera. */
    BeginMode2D(this->_camera);
    {
        /* For all states and subscreens, draw the cards room map. Each subscreen takes place in this map but in */
        /* different places. */
        this->_mapView.Draw();
    }
    EndMode2D();
}

void CardsScreen::DrawHiRes(void)
{
    bool isPaused = true;

    switch (this->_control)
    {
    case CARDS_CONTROL_SUBSCREEN:
        if (this->_state == CARDS_STATE_SUBSCREEN)
        {
            /* Draw the current subscreen. */
            switch (this->_subscreenId)
            {
            case SUBSCREEN_PREGAME:
                this->_pregameSubscreen.Draw();
                isPaused = this->_pregameSubscreen.isPaused;
            break;
            case SUBSCREEN_INGAME:
                this->_ingameSubscreen.Draw();
                isPaused = this->_ingameSubscreen.isPaused;
            break;
            case SUBSCREEN_POSTGAME:
                this->_postgameSubscreen.Draw();
                isPaused = this->_postgameSubscreen.isPaused;
            break;
            }

            /* If the subscreen isn't paused in order to ask the user "EXIT?", "FORFEIT?", or "SKIP?" AND input has */
            /* been idle long enough that we can suggest some keys or buttons. */
            if (!isPaused && ShouldShowInputPrompt())
                this->_inputPrompt.Draw(); /* Suggest keys or buttons. */
        }
        /* Note: If not in the subscreen state, and therefore in the panning state, we'll wait until the camera has */
        /* stopped moving before drawing the (next) subscreen. */
    break;

    case CARDS_CONTROL_CUTSCENE: /* If playing a cutscene that is controlling this screen. */
        /* Draw the current subscreen. */
        switch (this->_subscreenId)
        {
        case SUBSCREEN_PREGAME:  this->_pregameSubscreen.Draw();  break;
        case SUBSCREEN_INGAME:   this->_ingameSubscreen.Draw();   break;
        case SUBSCREEN_POSTGAME: this->_postgameSubscreen.Draw(); break;
        }
        /* Draw the cutscene itself. In practice, this draws a speech bubbles at most. */
        this->_cutscene.Draw();
    break;

    case CARDS_CONTROL_DEV_MENU: /* If the developer menu is currently open. */
        this->_devMenu.Draw();
    break;
    }
}

void CardsScreen::Load(void)
{
    this->_inputPrompt.Load();
    this->_devMenu.Load();

    /* When talking about the "cards room map," we're actually talking about two different maps. They have the same */
    /* canvases, targets, etc. but one is much wider than it is tall and one is much taller than it is wide. The idea */
    /* is to choose the wide, horizontal one when the screen is in landscape orientation and to choose the tall, */
    /* vertical one when in portrait orientation. */
    const string mapName = gRenderParams.isLandscape ? MAP_CARDS_ROOM_HORIZONTAL_NAME : MAP_CARDS_ROOM_VERTICAL_NAME;

    Vector2 pregameTarget, ingameTarget, postgameTarget; /* Output parameters. */
    if (Map::TryLoad(mapName, &(this->_map)) &&
        this->_map.TryGetTargetByName(TARGET_CARDS_PREGAME_NAME, &pregameTarget) &&
        this->_map.TryGetTargetByName(TARGET_CARDS_INGAME_NAME, &ingameTarget) &&
        this->_map.TryGetTargetByName(TARGET_CARDS_POSTGAME_NAME, &postgameTarget))
    {
        /* If the map was loaded and all three expected camera targets were found within it. */

        this->_mapView = MapView(this->_map);

        /* Remember the camera targets. These map-derived targets get priority over the estimated ones. */
        this->_cameraTargets[SUBSCREEN_PREGAME]  = pregameTarget;
        this->_cameraTargets[SUBSCREEN_INGAME]   = ingameTarget;
        this->_cameraTargets[SUBSCREEN_POSTGAME] = postgameTarget;

        /* Configure the camera and initially target the pre-game subscreen. */
        /* 'offset' is the difference between the target and what would normally be (0, 0). We want the target to be */
        /* in the center of the screen so we want it offset by half of its width on the x-axis and half of its height */
        /* on the y-axis.*/
        /* 'target' is what the camera will look at, or center on. */
        /* 'rotation' is exactly what it sounds like, We don't want any rotation so this is just set to 0.0f. */
        /* 'zoom' is the scaling factor meaning e.g. 3.0f would enlarge the map and player to three times their size. */
        this->_camera.offset =
        {
            /* x: */ gRenderParams.target.width  / 2.0f,
            /* y: */ gRenderParams.target.height / 2.0f
        };
        this->_camera.rotation = 0.0f; /* No rotation. */
        this->_camera.zoom     = 1.0f; /* This camera is just for movement. No need for zoom. */

        /* A camera will be passed to the subscreen while loading and it will be looking at that subscreen when it */
        /* is. This allows the subscreen to do world-to-screen coordinate conversion so they can use regions */
        /* defined in the map for UI stuff. */
        Camera2D camera = this->_camera;
        camera.target = this->_cameraTargets[SUBSCREEN_PREGAME];
        this->_pregameSubscreen.Load(this->_map, camera);
        camera.target = this->_cameraTargets[SUBSCREEN_INGAME];
        this->_ingameSubscreen.Load(this->_map, camera);
        camera.target = this->_cameraTargets[SUBSCREEN_POSTGAME];
        this->_postgameSubscreen.Load(this->_map, camera);

        if (gConfig.isDev)
        {
            /* Populate the developer menu and place it in the top-right. */
            this->_devMenu.AddButton("PRE-GAME", [this](void)
            {
                this->_SetSubscreen(SUBSCREEN_PREGAME, nullptr, false, true);
            });
            this->_devMenu.AddButton("IN-GAME", [this](void)
            {
                this->_SetSubscreen(SUBSCREEN_INGAME, nullptr, false, true);
            });
            this->_devMenu.AddButton("POST-GAME", [this](void)
            {
                this->_SetSubscreen(SUBSCREEN_POSTGAME, nullptr, false, true);
            });
            this->_devMenu.AddButton("RESET", [this](void)
            {
                this->_SetSubscreen(this->_subscreenId, nullptr, false, true);
            });
            this->_devMenu.AddButton("TOGGLE OPEN", [this](void) { this->_OnToggleOpenClicked(); });
            this->_devMenu.AddButton("TOGGLE SAME", [this](void) { this->_OnToggleSameClicked(); });
            this->_devMenu.AddButton("TOGGLE SAME WALL", [this](void) { this->_OnToggleSameWallClicked(); });
            this->_devMenu.AddButton("TOGGLE PLUS", [this](void) { this->_OnTogglePlusClicked(); });
            this->_devMenu.AddButton("TOGGLE COMBO", [this](void) { this->_OnToggleComboClicked(); });
            this->_devMenu.AddButton("TOGGLE ELEMENTAL", [this](void) { this->_OnToggleElementalClicked(); });
            this->_devMenu.AddButton("CYCLE DIFFICULTY", [this](void) { this->_OnCycleDifficultyClicked(); });
            this->_devMenu.AddButton("BACK", [this](void) { this->_control = CARDS_CONTROL_SUBSCREEN; });
            this->_devMenu.Autosize();
            this->_devMenu.Move(GetRectRightEdgeXi(gRenderParams.uiRect) - this->_devMenu.rect.width,
                GetRectTopEdgeYi(gRenderParams.uiRect));
        }
    }
    else /* If loading the cards room (map) failed and/or the camera targets expected in it are missing. */
    {
        /* The cards room map is the background visuals for a card game and contains regions that determine the */
        /* placement of views and the camera. Arguably, a card game could continue without it if we hard-code a */
        /* fallback layout for each subscreen and accept the lack of background visuals... but let's not. */
        TraceLog(LOG_ERROR, "DD: Failed to load the cards room map (\"%s\") and/or content expected in it",
            mapName.c_str());
        const int toScreenId = gCardParams.isDev ? SCREEN_DEV : SCREEN_OVERWORLD;
        Alert(GetString("FAILED TO LOAD INTO MAP: ") + mapName,
            [this, toScreenId](void) { this->_TransitionToScreen(toScreenId); });
    }
}

void CardsScreen::Unload(void)
{
    this->_pregameSubscreen.Unload();
    this->_ingameSubscreen.Unload();
    this->_postgameSubscreen.Unload();

    Map::Unload(&(this->_map));

    this->_inputPrompt.Clear();
    this->_devMenu.Clear();
}

void CardsScreen::Enter(int fromScreenId)
{
    const bool isRandom = IsRandomEnabled(gCardParams.ruleFlags);

    /* Assign the camera's target back to the pre-game or in-game subscreen. The pre-game one is first unless the */
    /* random rule is applied. The random rule means the user won't select cards so we can skip that whole thing. */
    this->_camera.target = this->_cameraTargets[isRandom ? SUBSCREEN_INGAME : SUBSCREEN_PREGAME];

    /* Depending on the random rule, either go to the pre-game subscreen where the user selects cards for the */
    /* game or jump straight to the in-game subscreen with the cards having been randomly selected earlier. */
    this->_SetSubscreen(isRandom ? SUBSCREEN_INGAME : SUBSCREEN_PREGAME, nullptr, false, gCardParams.isDev);

    CutsceneScript script; /* Output parameter. */
    if (!gCardParams.cutscene.empty() && TryGetCutsceneScript(gCardParams.cutscene, &script))
    {
        TraceLog(LOG_DEBUG, "DD: Playing cards cutscene \"%s\"", gCardParams.cutscene.c_str());
        this->_control = CARDS_CONTROL_CUTSCENE;

        /* Initialize the cutscene by passing it a pointer to this screen so it can be in control. */
        this->_cutscene.Init(script, this);

        /* Give the cutscene a function to call when it finishes. */
        const int toScreenId = fromScreenId == SCREEN_DEV ? SCREEN_DEV : SCREEN_OVERWORLD;
        this->_cutscene.onDone = [this, toScreenId](void)
        {
            TraceLog(LOG_DEBUG, "DD: Finished playing cutscene \"%s\"", this->_cutscene.GetName().c_str());
            this->_control = CARDS_CONTROL_SUBSCREEN; /* Return to the initial control now that the cutscene is done. */
            this->_TransitionToScreen(toScreenId);
        };
    }
    else
    {
        if (isRandom) /* If the random rule is enabled. */
        {
            /* Try to choose cards for the player's hand at random. If that somehow failed. */
            if (!this->_TryAssignPlayerHandAtRandom())
            {
                TraceLog(LOG_ERROR, "DD: Failed to assign the player's hand at random");
                const int toScreenId = gCardParams.isDev ? SCREEN_DEV : SCREEN_OVERWORLD;
                Alert(GetString("FAILED TO RANDOMLY SELECT CARDS."),
                    [this, toScreenId](void) { this->_TransitionToScreen(toScreenId); });
            }
        }
    }
}

void CardsScreen::Exit(int /* toScreenId */)
{
    /* Exit the current subscreen so it can wrap things up. */
    switch (this->_subscreenId)
    {
    case SUBSCREEN_PREGAME:  this->_pregameSubscreen.Exit();  break;
    case SUBSCREEN_INGAME:   this->_ingameSubscreen.Exit();   break;
    case SUBSCREEN_POSTGAME: this->_postgameSubscreen.Exit(); break;
    }
}

int CardsScreen::GetTransition(void)
{
    /* Get the code of the next top-level screen. This may transition away from this cards screen. */
    int nextScreenId = this->Screen::GetTransition();
    /* The code of the next subscreen. This may transition to another child subscreen while remaining in this parent */
    /* cards screen. */
    int nextSubscreenId = SUBSCREEN_NONE;

    /* Get the next subscreen from the current subscreen. */
    switch (this->_subscreenId)
    {
    case SUBSCREEN_PREGAME:  nextSubscreenId = this->_pregameSubscreen.GetTransition();  break;
    case SUBSCREEN_INGAME:   nextSubscreenId = this->_ingameSubscreen.GetTransition();   break;
    case SUBSCREEN_POSTGAME: nextSubscreenId = this->_postgameSubscreen.GetTransition(); break;
    }

    /* If the next subscreen code is anything other than the "there's no next subscreen" code. */
    if (nextSubscreenId != SUBSCREEN_NONE)
    {
        switch (nextSubscreenId)
        {
        case SUBSCREEN_PREGAME:  this->_SetSubscreen(SUBSCREEN_PREGAME);  break;
        case SUBSCREEN_INGAME:   this->_SetSubscreen(SUBSCREEN_INGAME);   break;
        case SUBSCREEN_POSTGAME: this->_SetSubscreen(SUBSCREEN_POSTGAME); break;
        case SUBSCREEN_EXIT: nextScreenId = gCardParams.isDev ? SCREEN_DEV : SCREEN_OVERWORLD; break;
        }
    }

    return nextScreenId;
}

void CardsScreen::SetSubscreen(int id, function<void(void)> onDone)
{
    this->_SetSubscreen(id, onDone, true);
}

void CardsScreen::SelectCard(int id)
{
    if (this->_subscreenId == SUBSCREEN_PREGAME)
        this->_pregameSubscreen.SelectCard(id);
    else
    {
        TraceLog(LOG_WARNING, "DD: Unable to select card ID %d via cutscene interface because the current subscreen "
            "(%d) is not the pre-game subscreen (%d)", id, this->_subscreenId, SUBSCREEN_PREGAME);
    }
}

void CardsScreen::ResetGame(void)
{
    if (this->_subscreenId == SUBSCREEN_INGAME)
        this->_ingameSubscreen.Reset();
    else
    {
        TraceLog(LOG_WARNING, "DD: Unable to reset the card game via cutscene interface because the current subscreen "
            "(%d) is not the in-game subscreen (%d)", this->_subscreenId, SUBSCREEN_INGAME);
    }
}

void CardsScreen::AnimateAvatar(int participant)
{
    if (this->_subscreenId == SUBSCREEN_INGAME)
        this->_ingameSubscreen.AnimateAvatar(participant);
    else
    {
        TraceLog(LOG_WARNING, "DD: Unable to animate %s avatar via cutscene interface because the current subscreen "
            "(%d) is not the in-game subscreen (%d)", ParticipantToString(participant).c_str(), this->_subscreenId,
            SUBSCREEN_INGAME);
    }
}

void CardsScreen::PlayCard(int index, int participant, const Vector2i& slot, function<void(void)> onDone)
{
    if (this->_subscreenId == SUBSCREEN_INGAME)
        this->_ingameSubscreen.PlayCard(index, participant, slot, onDone);
    else
    {
        TraceLog(LOG_WARNING, "DD: Unable to play %s card at index %d to slot %s via cutscene interface because the "
            "current subscreen (%d) is not the in-game subscreen (%d)", ParticipantToString(participant).c_str(), index,
            Vector2iToString(slot).c_str(), this->_subscreenId, SUBSCREEN_INGAME);
        if (onDone)
            onDone();
    }
}

void CardsScreen::TakeCard(int index, int participant, function<void(void)> onDone)
{
    if (this->_subscreenId == SUBSCREEN_POSTGAME)
        this->_postgameSubscreen.TakeCard(index, participant, onDone);
    else
    {
        TraceLog(LOG_WARNING, "DD: Unable to take %s at index %d via cutscene interface because the current subscreen "
            "(%d) is not the post-game subscreen (%d)", ParticipantToString(participant).c_str(), index,
            this->_subscreenId, SUBSCREEN_POSTGAME);
        if (onDone)
            onDone();
    }
}

void CardsScreen::_SetSubscreen(int subscreenId, function<void(void)> onDone /* = nullptr */, bool isDemo /* = false */,
    bool isDev /* = false */)
{
    if (subscreenId < SUBSCREEN_PREGAME || subscreenId > SUBSCREEN_POSTGAME) /* Bounds check. */
    {
        TraceLog(LOG_WARNING, "DD: CardsScreen::_SetSubscreen() called with an invalid subscreen ID (%d)", subscreenId);
        if (onDone) /* If there's an "on done" callback. */
            onDone();
        return; /* Stop here. */
    }

    /* Exit the previous subscreen. It may have some form of clean up it wants to do. */
    switch (this->_subscreenId)
    {
    case SUBSCREEN_PREGAME:  this->_pregameSubscreen.Exit();  break;
    case SUBSCREEN_INGAME:   this->_ingameSubscreen.Exit();   break;
    case SUBSCREEN_POSTGAME: this->_postgameSubscreen.Exit(); break;
    }

    if (isDev) /* If being used for development, testing, etc. */
    {
        /* Make up some data appropriate for the subscreen being set. This allows a developer to jump from one */
        /* subscreen to another, in either direction, without having to prepare things by e.g. winning a game in */
        /* order to test the post-game subscreen. */

        /* Assign some values to the global card parameters to guarantee there's something to test with. */
        gCardParams       = CardParameters();
        gCardParams.isDev = true;
        for (int cardId = 0; cardId < 7 * NUM_CARDS_PER_LEVEL; cardId++) /* For the first seven card levels. */
        {
            if (!IsUniqueCardId(cardId)) /* If this isn't a unique, one-of-a-kind card. */
                gCardParams.deck[cardId] = 5; /* Add copies to the deck. */
            /* Note: Unique cards are omitted because they relate to some cutscenes and stuff that need to be tested. */
        }
        /* Enable most card rules. Gotta test 'em all. */
        gCardParams.ruleFlags = CARD_RULE_BIT_FLAG_OPEN | CARD_RULE_BIT_FLAG_SAME | CARD_RULE_BIT_FLAG_SAME_WALL |
                                CARD_RULE_BIT_FLAG_SUDDEN_DEATH | CARD_RULE_BIT_FLAG_PLUS | CARD_RULE_BIT_FLAG_COMBO |
                                CARD_RULE_BIT_FLAG_ELEMENTAL;
        /* Assign random card IDs for the opponent's and player's hands. */
        for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
        {
            gCardParams.playerCardIds[i]   = GetRandomValue(0, NUM_CARDS - 1);
            gCardParams.opponentCardIds[i] = GetRandomValue(0, NUM_CARDS - 1);
        }
        gCardParams.opponentName       = "dev";
        gCardParams.opponentDifficulty = CARD_DIFFICULTY_TESLA;

        if (subscreenId == SUBSCREEN_POSTGAME) /* If transitioning to the post-game subscreen. */
        {
            /* Randomly decide which party won the game and assign fitting scores randomly. */
            bool isPlayerWin          = GetRandomValue(0, 1) == 1;
            gCardParams.playerScore   = GetRandomValue(isPlayerWin ? 6 : 1, isPlayerWin ? 9 : 4);
            gCardParams.opponentScore = 10 - gCardParams.playerScore;
        }
        else /* If transitioning to the pre-game or in-game subscreen. */
        {
            gCardParams.playerScore   = 5;
            gCardParams.opponentScore = 5;
        }
    }

    /* Configure the input prompt for the new subscreen. */
    this->_inputPrompt.Clear();
    switch (subscreenId)
    {
    case SUBSCREEN_PREGAME:  this->_inputPrompt.Add(INPUT_PROMPT_FLAG_MENU, GetString("EXIT"));    break;
    case SUBSCREEN_INGAME:   this->_inputPrompt.Add(INPUT_PROMPT_FLAG_MENU, GetString("FORFEIT")); break;
    case SUBSCREEN_POSTGAME: this->_inputPrompt.Add(INPUT_PROMPT_FLAG_CANCEL, GetString("SKIP"));  break;
    }
    if (isDev) /* If developer features should be accessible. */
    {
        /* Add a prompt to show "〇 DEV MENU". The menu button would be perfect for this but is already used to bring */
        /* up "EXIT?" and "FORFEIT?" options in subscreens so it's actually the challenge button that opens the */
        /* developer manu. It's been easy to forget, hence this input prompt. */
        this->_inputPrompt.Add(INPUT_PROMPT_FLAG_CHALLENGE, "DEV MENU");
    }
    this->_inputPrompt.Autosize();

    switch (subscreenId)
    {
    case SUBSCREEN_PREGAME:
        /* Place the input prompt in the top-left corner of the screen. */
        this->_inputPrompt.Move(GetRectLeftEdgeXi(gRenderParams.screenRect) + PADDING_IN_PIXELS,
            GetRectTopEdgeYi(gRenderParams.screenRect) + PADDING_IN_PIXELS);
    break;
    case SUBSCREEN_INGAME:
        /* Placing the input prompt in a corner is less than ideal because it overlaps with one of the hands and, */
        /* therefore, hides information the user may want. So, instead, horizontally center it. */
        this->_inputPrompt.Move(GetRectCenterXi(gRenderParams.screenRect) - (this->_inputPrompt.rect.width / 2),
            GetRectTopEdgeYi(gRenderParams.screenRect) + PADDING_IN_PIXELS);
    break;
    case SUBSCREEN_POSTGAME:
        /* Place the input prompt in the bottom-left corner of the screen. */
        this->_inputPrompt.Move(GetRectLeftEdgeXi(gRenderParams.screenRect) + PADDING_IN_PIXELS,
            GetRectBottomEdgeYi(gRenderParams.screenRect) - this->_inputPrompt.rect.height - PADDING_IN_PIXELS);
    break;
    }

    /* Prepare a delegate to run once we've finished the pan animation. Or now, if animations are disabled. */
    const Vector2 cameraTarget = this->_cameraTargets[subscreenId];
    this->_onPanDone = [this, subscreenId, cameraTarget, isDemo, onDone]
    {
        this->_state = CARDS_STATE_SUBSCREEN;
        this->_subscreenId = subscreenId;
        this->_camera.target = cameraTarget;
        switch (subscreenId)
        {
        case SUBSCREEN_PREGAME:  this->_pregameSubscreen.Enter(isDemo);  break;
        case SUBSCREEN_INGAME:   this->_ingameSubscreen.Enter(isDemo);   break;
        case SUBSCREEN_POSTGAME: this->_postgameSubscreen.Enter(isDemo); break;
        }

        if (onDone) /* If the caller passed a function to call once the subscreen has been set. */
            onDone(); /* Call it. */
    };

    if (gConfig.areAnimationsEnabled && this->_camera.target != this->_cameraTargets[subscreenId])
    {
        /* If animations are enabled and the camera isn't already looking at the point it would pan to. */

        /* Transition to the pan animation state and temporarily disable the subscreen. */
        this->_state = CARDS_STATE_PAN_ANIMATION;
        this->_subscreenId = SUBSCREEN_NONE;
        /* Set up the panning by assign a target to pan to and velocity to pan at. */
        this->_panTarget = this->_cameraTargets[subscreenId];
        this->_panVelocity =
        {
            /* x: */ (this->_panTarget.x - this->_camera.target.x) / CARD_CAMERA_PAN_DURATION_IN_SECONDS,
            /* y: */ (this->_panTarget.y - this->_camera.target.y) / CARD_CAMERA_PAN_DURATION_IN_SECONDS
        };
    }
    else /* If animations are disabled or the camera happens to already be looking at its next target. */
    {
        /* Skip the panning animation and immediately set variables to their post-pan values. */
        this->_state = CARDS_STATE_SUBSCREEN;
        this->_panTarget = VECTOR2_INIT;
        this->_panVelocity = VECTOR2_INIT;
        const function<void(void)> onPanDone = this->_onPanDone; /* Temporary variable. */
        this->_onPanDone = nullptr; /* Nullify the member variable. */
        onPanDone(); /* Immediately run the "on done" function. */
    }
}

bool CardsScreen::_TryAssignPlayerHandAtRandom(void)
{
    int numCards = 0;
    for (int i = 0; i < NUM_CARDS; i++)
        numCards += gCardParams.deck[i];
    if (numCards < 5)
    {
        TraceLog(LOG_WARNING, "DD: Tried to assign cards for the player at random but the player has less than five "
            "cards (%d)", numCards);
        return false;
    }

    vector<int> availableCardIds;
    for (int id = 0; id < NUM_CARDS; id++)
    {
        for (int count = 0; count < gCardParams.deck[id]; count++)
            availableCardIds.push_back(id);
    }

    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
    {
        const int randomIndex = GetRandomValue(0, availableCardIds.size() - 1);
        vector<int>::iterator it = availableCardIds.begin() + randomIndex;
        gCardParams.playerCardIds[i] = *it;
        (void)availableCardIds.erase(it);
    }

    return true;
}

void CardsScreen::_OnToggleOpenClicked(void)
{
    gCardParams.ruleFlags ^= CARD_RULE_BIT_FLAG_OPEN;
    this->_SetSubscreen(this->_subscreenId, nullptr, true);
}

void CardsScreen::_OnToggleSameClicked(void)
{
    gCardParams.ruleFlags ^= CARD_RULE_BIT_FLAG_SAME;
    this->_SetSubscreen(this->_subscreenId, nullptr, true);
}

void CardsScreen::_OnToggleSameWallClicked(void)
{
    gCardParams.ruleFlags ^= CARD_RULE_BIT_FLAG_SAME_WALL;
    this->_SetSubscreen(this->_subscreenId, nullptr, true);
}

void CardsScreen::_OnTogglePlusClicked(void)
{
    gCardParams.ruleFlags ^= CARD_RULE_BIT_FLAG_PLUS;
    this->_SetSubscreen(this->_subscreenId, nullptr, true);
}

void CardsScreen::_OnToggleComboClicked(void)
{
    gCardParams.ruleFlags ^= CARD_RULE_BIT_FLAG_COMBO;
    this->_SetSubscreen(this->_subscreenId, nullptr, true);
}

void CardsScreen::_OnToggleElementalClicked(void)
{
    gCardParams.ruleFlags ^= CARD_RULE_BIT_FLAG_ELEMENTAL;
    this->_SetSubscreen(this->_subscreenId, nullptr, true);
}

void CardsScreen::_OnCycleDifficultyClicked(void)
{
    /* Increment to the next difficulty. */
    gCardParams.opponentDifficulty += 1;

    /* If the increment surpassed the highest value, or if something led to the value being below the lowest. */
    if (gCardParams.opponentDifficulty > CARD_DIFFICULTY_EULER ||
        gCardParams.opponentDifficulty < CARD_DIFFICULTY_VIZZINI)
    {
        /* Wrap around to the lowest difficulty. */
        gCardParams.opponentDifficulty = CARD_DIFFICULTY_VIZZINI;
    }
}
