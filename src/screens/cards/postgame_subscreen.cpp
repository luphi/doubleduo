/**
 * @file postgame_subscreen.cpp
 * @brief Implementation of the post-game subscreen.
 */

 #include "postgame_subscreen.hpp"

#include "raylib.h"

#include "audio.hpp"
#include "card.hpp"
#include "common.hpp"
#include "constants.hpp"
#include "globals.hpp"
#include "input.hpp"
#include "locale.hpp"
#include "map.hpp"
#include "screen.hpp"
#include "subscreen.hpp"

/** @brief Discrete states of the post-game subscreen. */
enum
{
    /** Lack of a state. Should only be used for initialization and error handling. */
    CARDS_POSTGAME_STATE_NONE = 0,
    /** The user is in control and input is passed to the opponent's hand. The user will select a card from the hand. */
    CARDS_POSTGAME_STATE_PLAYER,
    /** The card won or lost is displayed in the center of the screen at an increased size. While this is purely visual
     *  and has a delay, it isn't considered an animation. That's because 1) it can be skipped with most input and 2)
     *  it's information a user would probably like to know. */
    CARDS_POSTGAME_STATE_SHOW_CARD,
    /** A "SKIP?" question is posed to the user and input is directed to the speech bubble. */
    CARDS_POSTGAME_STATE_SKIP,
    /** The highlighted card in the player's hand changes as the opponent selects a card to take. */
    CARDS_POSTGAME_STATE_OPPONENT_SELECT_ANIMATION,
    /** The card won or lost is shown changing ownership (flipping). */
    CARDS_POSTGAME_STATE_FLIP_ANIMATION,
    /** The card won or lost leaves the hand, flying/sliding into the center of the screen. */
    CARDS_POSTGAME_STATE_FLY_OUT_ANIMATION
};

/** @brief Discrete states of the card fly out animation performed in the post-game subscreen. */
enum
{
    /** Fly from the original position in the hand to some position off-screen. */
    CARDS_POSTGAME_FLY_OUT_STATE_FROM_HAND = 0,
    /** Pause before moving to the next state (implies movement off-screen). */
    CARDS_POSTGAME_FLY_OUT_STATE_PAUSE,
    /** Fly from off-screen to the center of the screen. */
    CARDS_POSTGAME_FLY_OUT_STATE_TO_CENTER
};

PostgameSubscreen::PostgameSubscreen(void) : Subscreen()
{
    this->_state = CARDS_POSTGAME_STATE_NONE;
    this->_isBillboardDrawn = false;
    this->_drawTimeInSeconds = 0.0f;
    this->_selectionDelayPerIndexInSeconds = 0.0f;
    this->_drawTimeInSeconds = 0.0f;
    this->_opponentSelectedIndex = -1;
    this->_flyOutState = CARDS_POSTGAME_FLY_OUT_STATE_FROM_HAND;
    this->_flyDestPoint = VECTOR2_INIT;
    this->_flyVelocity = 0.0f;
    this->_onTakeDone = nullptr;

    this->_opponentHand.onExit = [this](void) { this->_SetState(CARDS_POSTGAME_STATE_SKIP); };
    this->_opponentHand.onHover = [this](int index) { this->_OnHovered(index); };
    this->_opponentHand.onSelect = [this](int index) { this->TakeCard(index, PARTICIPANT_OPPONENT, nullptr); };
    this->_playerHand.isInputPromptEnabled = false; /* Don't suggest input for a control the user can't control. */
}

void PostgameSubscreen::Respond(const Input& input)
{
    switch (this->_state)
    {
    case CARDS_POSTGAME_STATE_PLAYER: /* The player won and the user is picking a card from the opponent's hand. */
        (void)this->_opponentHand.Respond(input);
    break;

    case CARDS_POSTGAME_STATE_SHOW_CARD: /* The card taken (by the player or opponent) is being shown. */
        /* If any substantial input happens. */
        if ((input.action == INPUT_BUTTON_DOWN && (input.button == VIRTUAL_BUTTON_ACTION      ||
                                                   input.button == VIRTUAL_BUTTON_CANCEL      ||
                                                   input.button == VIRTUAL_BUTTON_MENU        ||
                                                   input.button == VIRTUAL_BUTTON_CHALLENGE)) ||
            input.action == INPUT_MOUSE_LEFT_DOWN || input.action == INPUT_MOUSE_RIGHT_DOWN)
        {
            /* The user almost certainly wants to simply skip this so immediately finish this state. */
            this->_EndTake(this->_cardView.id);
        }
    break;

    case CARDS_POSTGAME_STATE_SKIP: /* If the sort-of menu is currently open. */
        (void)this->_speechBubble.Respond(input);
    break;
    }
}

void PostgameSubscreen::Draw(void)
{
    /* The player's and opponent's hands are drawn in every state. */
    this->_playerHand.Draw(); /* Draw this first. The opponent hand's input prompt may need to be drawn over this. */
    this->_opponentHand.Draw();

    switch (this->_state)
    {
    case CARDS_POSTGAME_STATE_PLAYER: /* The player is selecting a card from the opponent's hand to take. */
        this->_speechBubble.Draw(); /* Show "CHOOSE A CARD YOU WANT" to give the user instructions. */
        if (this->_isBillboardDrawn) /* If the "ONE-OF-A-KIND" billboard should be shown. */
            this->_billboard.Draw(); /* Show it. */
    break;

    case CARDS_POSTGAME_STATE_SHOW_CARD: /* Showing the card that was taken, by the player or the opponent. */
        this->_speechBubble.Draw(); /* Show "CARD WON" or "CARD LOST" depending on who won. */
        this->_cardView.Draw(); /* Draw the card that was won or lost. */

        this->_drawTimeInSeconds += GetFrameTime(); /* Continue counting how long the card has been shown. */
        if (this->_drawTimeInSeconds > CARD_TAKEN_SHOW_DURATION_IN_SECONDS) /* If shown long enough. */
            this->_EndTake(this->_cardView.id);
    break;

    case CARDS_POSTGAME_STATE_SKIP: /* Ask the user to confirm he or she wants to skip the whole post-game. */
        this->_speechBubble.Draw(); /* Show "SKIP?" with "YES" and "NO" options. */
    break;

    case CARDS_POSTGAME_STATE_OPPONENT_SELECT_ANIMATION:
        /* Continue counting how long the opponent has been "thinking" about which card to choose. */
        this->_drawTimeInSeconds += GetFrameTime();
        /* If it's time for the opponent to hover over the next index. */
        if (this->_drawTimeInSeconds >= this->_selectionDelayPerIndexInSeconds)
        {
            if (this->_playerHand.GetHoveredIndex() == this->_opponentSelectedIndex)
            {
                /* If the cursor in the player's hand is hovering over the index the opponent selected. */

                this->TakeCard(this->_opponentSelectedIndex, PARTICIPANT_PLAYER, nullptr);
            }
            else /* If we still need to hover over one or more cards until the selected one is hovered. */
            {
                /* Hover over the next index. */
                this->_playerHand.SetHoveredIndex(this->_playerHand.GetHoveredIndex() + 1);
                /* Reset the stopwatch so the cursor hover over this index for a brief time. */
                this->_drawTimeInSeconds -= this->_selectionDelayPerIndexInSeconds;
            }
        }
    break;

    case CARDS_POSTGAME_STATE_FLIP_ANIMATION: /* A card was just selected and its change in ownership is animating. */
        this->_cardView.Draw(); /* Draw the card in question. */

        /* Track how long the animation has been happening. This is just a precaution to avoid waiting forever. */
        this->_drawTimeInSeconds += GetFrameTime();

        /* If the animation has finished or it has taken too long.*/
        if (!this->_cardView.isAnimating || this->_drawTimeInSeconds > 1.5f * CARD_FLIP_ANIMATION_DURATION_IN_SECONDS)
        {
            /* Show the card fly away from the hand, ending with it being enlarged and centered. */
            this->_BeginFlyoutAnimation(this->_cardView);
        }
    break;

    case CARDS_POSTGAME_STATE_FLY_OUT_ANIMATION: /* A card is flying from a hand to off-screen to the screen center. */
    {
        this->_drawTimeInSeconds += GetFrameTime(); /* Track how long this phase of the fly out has been going. */

        bool isDone = false;
        /* If in one of the fly-out states in which the card is actually visible. */
        if (this->_flyOutState == CARDS_POSTGAME_FLY_OUT_STATE_FROM_HAND ||
            this->_flyOutState == CARDS_POSTGAME_FLY_OUT_STATE_TO_CENTER)
        {
            /* Remember where the card was before this frame. It will be needed for comparison. */
            Vector2 prevPoint = {/* x: */ this->_cardView.rect.x, /* y: */ this->_cardView.rect.y};
            /* Smoothly move the card and draw it. */
            this->_cardView.Translate(0.0f, this->_flyVelocity * GetFrameTime());

            /* If the card passed the destination point on either axis. (The sign of the substraction will differ if */
            /* value is now less than or greater than the previous.) */
            if (Sign(this->_flyDestPoint.x - this->_cardView.rect.x) != Sign(this->_flyDestPoint.x - prevPoint.x) ||
                Sign(this->_flyDestPoint.y - this->_cardView.rect.y) != Sign(this->_flyDestPoint.y - prevPoint.y))
            {
                isDone = true;
            }
        }

        /* If the card finished flying to its destination or this state of the animation has taken long enough. */
        /* Note: For the second fly out state, CARDS_POSTGAME_FLY_OUT_STATE_PAUSE, the card doesn't move and the */
        /* timeout is how we know that state is done. */
        if (isDone || this->_drawTimeInSeconds >= 2.0f * CARD_FLY_IN_OUT_DURATION_IN_SECONDS)
        {
            /* Snap the card to its exact destination position. */
            this->_cardView.Move(this->_flyDestPoint.x, this->_flyDestPoint.y);

            switch (this->_flyOutState)
            {
            case CARDS_POSTGAME_FLY_OUT_STATE_FROM_HAND: /* The card finished flying from a hand to off-screen. */
                /* Transition to the "briefly pause while the card is off-screen" state. */
                this->_flyOutState = CARDS_POSTGAME_FLY_OUT_STATE_PAUSE;
            break;

            case CARDS_POSTGAME_FLY_OUT_STATE_PAUSE: /* The card has been off-screen long enough. */
            {
                /* Transition to the "fly from off-screen to the screen center" state */
                this->_flyOutState = CARDS_POSTGAME_FLY_OUT_STATE_TO_CENTER;
                /* Enlarge the card. Use the full screen width and height remaining below the speech bubble. The view */
                /* maintains an inner, integer-scaled graphic so there's no need to worry about it here. */
                this->_cardView.Resize((float)gRenderParams.screenRect.width,
                    (float)gRenderParams.screenRect.height - this->_speechBubble.rect.height);
                /* Move the card off-screen but directly above its final position. */
                this->_cardView.Move((float)GetRectLeftEdgeXi(gRenderParams.screenRect),
                    (float)GetRectBottomEdgeYi(this->_speechBubble.rect) - this->_cardView.rect.height);
                /* Calculate the final resting position the card will be going to. */
                this->_flyDestPoint =
                {
                    /* x: */ this->_cardView.rect.x,
                    /* y: */ (float)GetRectBottomEdgeYi(this->_speechBubble.rect)
                };
                /* Calculate the velocity needed to finish the animation within the constant duration. */
                this->_flyVelocity = Subscreen::_GetFlyVelocity( this->_cardView.rect.y, this->_flyDestPoint.y);
            }
            break;

            case CARDS_POSTGAME_FLY_OUT_STATE_TO_CENTER: /* The card reached its destination in the screen center. */
            default: /* Just in case a bug led to an out-of-range fly out substate. */
                this->_BeginCardDisplay(this->_cardView); /* Display the card for a short time. */
            break;
            }

            this->_drawTimeInSeconds = 0.0f; /* Reset the time counter for use in the next fly out sate. */
        }

        this->_cardView.Draw(); /* Draw the card that is flying across the screen. */
    }
    break;
    }
}

void PostgameSubscreen::Load(const Map& map, const Camera2D& camera)
{
    this->_opponentHand.Load();
    this->_playerHand.Load();
    this->_speechBubble.Load();
    this->_billboard.Load();

    /* Create regions for the opponent's and player's hand to be displayed in. Cards will be lined up horizontally. */
    /* The winner of the game will select a card from the other's hand to take. As with other card game subscreens, */
    /* these regions are defined in the cards room map and should be copied if loading it succeeded. */
    Rectanglei opponentRect, playerRect; /* Output parameters. */
    if (map.TryGetCanvasByName(CANVAS_CARDS_OPPONENT_TABLE, &opponentRect) &&
        map.TryGetCanvasByName(CANVAS_CARDS_PLAYER_TABLE, &playerRect))
    {
        /* If the post-game opponent and player table canvases were found in the map. */

        /* Map the canvases from world coordinates to screen coordinates. This accounts for the camera. */
        opponentRect = GetWorldToScreen2DReci(opponentRect, camera);
        playerRect   = GetWorldToScreen2DReci(playerRect, camera);

        this->_opponentHand.Move(opponentRect.x, opponentRect.y);
        this->_opponentHand.Resize(opponentRect.width, opponentRect.height);
        this->_playerHand.Move(playerRect.x, playerRect.y);
        this->_playerHand.Resize(playerRect.width, playerRect.height);

        this->_speechBubble.onExit = nullptr; /* The speech bubble is purely visual here. No need for this callback. */
        this->_speechBubble.Orient(true); /* Place on the top of the screen. */
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue(GetString("CHOOSE A CARD YOU WANT"));

        this->_billboard.Set(GetString("ONE-OF-A-KIND"), false); /* Place on the bottom of the screen. */
    }
    else /* If the post-game opponent table canvas could not be found in the map. */
    {
        /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
        this->_SetState(CARDS_POSTGAME_STATE_NONE);
        TraceLog(LOG_ERROR, "DD: The \"%s\" and/or \"%s\" canvases was/were not found in the cards room map (\"%s\")",
            CANVAS_CARDS_OPPONENT_TABLE, CANVAS_CARDS_PLAYER_TABLE, map.name.c_str());
        Alert(GetString("FAILED TO LOAD NECESSARY RESOURCES FROM MAP: ") + map.name,
            [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
    }
}

void PostgameSubscreen::Enter(bool isDemo)
{
    this->Subscreen::Enter(isDemo);

    this->_Reset();

    if (isDemo) /* If entering demonstration (tutorial) mode. */
    {
        /* Unfocus controls. They will not be receiving input and we don't want them drawing input prompts. */
        this->_opponentHand.SetFocus(false);
        this->_playerHand.SetFocus(false);
        this->_speechBubble.SetFocus(false);
    }
    else /* If entering this subscreen in order to play a game. */
        this->_BeginCardSelection();
}

void PostgameSubscreen::Exit(void)
{
    this->_SetState(CARDS_POSTGAME_STATE_NONE); /* Return the subscreen to a do-nothing state. */

    this->Subscreen::Exit();
}

void PostgameSubscreen::TakeCard(int index, int participant, function<void(void)> onDone)
{
    CardView cardView; /* Output parameter. */
    if ((participant == PARTICIPANT_PLAYER   && this->_playerHand.TryRemoveAt(index, &cardView)) ||
        (participant == PARTICIPANT_OPPONENT && this->_opponentHand.TryRemoveAt(index, &cardView)))
    {
        /* If we successfully removed the card (view) from the appropriate hand. */

        TraceLog(LOG_DEBUG, "DD: Took card at index %d from %s hand with ID %d", index,
            ParticipantToString(participant).c_str(), cardView.id);
        this->_cardView = cardView;

        /* Prepare a delegate to run once the animations finish. Or run now, if animations are disabled. */
        this->_onTakeDone = onDone;

        if (gConfig.areAnimationsEnabled) /* If animations are enabled. */
            this->_BeginFlipAnimation(cardView);
        else /* If animations are NOT enabled. */
        {
            /* Immediately change the card's ownership and dispaly it front and center. */
            cardView.isPlayerOwned = participant == PARTICIPANT_PLAYER;
            this->_BeginCardDisplay(cardView);
        }
    }
    else
    {
        /* If the participant was neither the player nor opponent OR the card at the given index in the appropriate */
        /* hand could not be removed. */

        /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
        this->_SetState(CARDS_POSTGAME_STATE_NONE);
        TraceLog(LOG_ERROR, "DD: Failed to remove the card at index %d from %s hand", index,
            ParticipantToString(participant).c_str());
        Alert(GetString("FAILED TO REMOVE CARD. CANNOT RECOVER."),
            [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
    }
}

void PostgameSubscreen::_SetState(int state)
{
    if (state < CARDS_POSTGAME_STATE_NONE || state > CARDS_POSTGAME_STATE_FLY_OUT_ANIMATION)
    {
        TraceLog(LOG_WARNING, "DD: Tried to enter non-existent post-game state %d", state);
        return;
    }

    switch (state)
    {
    case CARDS_POSTGAME_STATE_NONE:
        this->isPaused = true;
        this->_opponentHand.SetFocus(false);
        this->_playerHand.SetFocus(false);
        this->_speechBubble.SetFocus(false);
    break;

    case CARDS_POSTGAME_STATE_PLAYER:
        this->isPaused = false;
        /* Focus on the opponent's hand. It may seem counterintuitive but the winner, the player, will be controlling */
        /* the opponent's hand in order to select a card from it. */
        this->_opponentHand.SetFocus(true); /* Focused. */
        this->_playerHand.SetFocus(false);
        this->_speechBubble.SetFocus(false);
        this->_speechBubble.onExit = nullptr; /* The speech bubble is purely visual here. No need for this callback. */
        this->_speechBubble.Orient(true);
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue(GetString("CHOOSE A CARD YOU WANT"));
    break;

    case CARDS_POSTGAME_STATE_SHOW_CARD:
    case CARDS_POSTGAME_STATE_FLIP_ANIMATION:
        this->isPaused = true;
        this->_playerHand.SetFocus(false);
        this->_opponentHand.SetFocus(false);
        this->_speechBubble.SetFocus(false);
        this->_drawTimeInSeconds = 0.0f;
    break;

    case CARDS_POSTGAME_STATE_SKIP:
        this->isPaused = true;
        this->_opponentHand.SetFocus(false);
        this->_playerHand.SetFocus(false);
        this->_speechBubble.SetFocus(true); /* Focused. */
        /* Show a speech bubble with a question. The user will be asked "SKIP?" while the rest of this subscreen */
        /* remains unchanged in the background. */
        this->_speechBubble.onExit = [this](void)
        {
            /* Return to the previous state in which the player chooses a card to take from the opponent. */
            this->_SetState(CARDS_POSTGAME_STATE_PLAYER);
        };
        this->_speechBubble.Orient(true);
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue(GetString("SKIP?"));
        this->_speechBubble.AddOption(GetString("YES"), [this](void)
        {
            /* Immediately transition out of the cards screen without taking a card. */
            this->_TransitionToSubscreen(SUBSCREEN_EXIT);
        });
        this->_speechBubble.AddOption(GetString("NO"), [this](void)
        {
            if (this->_speechBubble.onExit) /* Null check. */
                this->_speechBubble.onExit();
        });
        PlayFocusSound();
    break;

    case CARDS_POSTGAME_STATE_OPPONENT_SELECT_ANIMATION:
        this->isPaused = true;
        this->_opponentHand.SetFocus(false);
        this->_playerHand.SetFocus(true); /* Focused. */
        this->_speechBubble.SetFocus(false);
        this->_playerHand.HoverFirst(); /* Initially hover over the first (left-most) card. */
        this->_drawTimeInSeconds = 0.0f;
    break;

    case CARDS_POSTGAME_STATE_FLY_OUT_ANIMATION:
        this->isPaused = true;
        this->_flyOutState = CARDS_POSTGAME_FLY_OUT_STATE_FROM_HAND;
        this->_playerHand.SetFocus(false);
        this->_opponentHand.SetFocus(false);
        this->_speechBubble.SetFocus(false);
        this->_drawTimeInSeconds = 0.0f;
    break;
    }

    this->_state = state;
    ResetInputTimer(); /* Make sure input prompts disappear immediately. */
}

void PostgameSubscreen::_Reset(void)
{
    this->_opponentHand.Reset(false, gCardParams.opponentCardIds[0], gCardParams.opponentCardIds[1],
        gCardParams.opponentCardIds[2], gCardParams.opponentCardIds[3], gCardParams.opponentCardIds[4]);
    this->_playerHand.Reset(true, gCardParams.playerCardIds[0], gCardParams.playerCardIds[1],
        gCardParams.playerCardIds[2], gCardParams.playerCardIds[3], gCardParams.playerCardIds[4]);
}

void PostgameSubscreen::_BeginCardSelection(void)
{
    if (gCardParams.playerScore > 5) /* If the player won the card game. */
        this->_SetState(CARDS_POSTGAME_STATE_PLAYER);
    else if (gCardParams.opponentScore > 5) /* If the opponent won the card game. */
    {
        /* Focus on the player's hand and hover over the first card in it. Because the opponent won, it will be */
        /* selecting a card from the player's hand. */
        this->_playerHand.SetFocus(true);
        this->_playerHand.HoverFirst();
        this->_opponentHand.SetFocus(false); /* Unfocus the opponent's hand. It's not active. */

        /* Select the card within the player's hand with the highest ID. (The higher the ID, the better the card, */
        /* generally speaking.) */
        int highestId      = -1;
        int highestIdIndex = -1;
        for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
        {
            if (highestId < this->_playerHand.cards[i].id)
            {
                highestId = this->_playerHand.cards[i].id;
                highestIdIndex = i;
            }
        }
        TraceLog(LOG_DEBUG, "DD: The opponent selected index %d of the player's hand with ID %d", highestIdIndex,
            highestId);

        if (gConfig.areAnimationsEnabled) /* If animations are enabled. */
            this->_BeginOpponentCardSelectionAnimation(highestIdIndex);
        else /* If animations are NOT enabled. */
        {
            /* Immediately remove the card, change its ownership, and and display it. */
            CardView cardView; /* Output parameter. */
            if (this->_playerHand.TryRemoveAt(highestIdIndex, &cardView))
            {
                /* If we successfully removed the card (view) from the player's hand. */

                this->_cardView.isPlayerOwned = false;
                this->_BeginCardDisplay(cardView);
            }
            else /* If the card selected by the opponent could not be removed from the player's hand. */
            {
                this->_SetState(CARDS_POSTGAME_STATE_NONE);
                TraceLog(LOG_ERROR, "DD: The opponent failed to remove the card at index %d from the player's hand",
                    this->_opponentSelectedIndex);
                Alert(GetString("FAILED TO REMOVE CARD. CANNOT RECOVER."),
                    [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
            }
        }
    }
    else /* If this subscreen was reached despite there being no winner. */
    {
        /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
        this->_SetState(CARDS_POSTGAME_STATE_NONE);
        TraceLog(LOG_ERROR, "DD: Tried to begin card selection in the post-game subscreen despite the card game ending "
            "in a draw");
        Alert(GetString("CANNOT CONTINUE WITH THE POST-GAME DUE TO A DRAW."),
            [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
    }
}

void PostgameSubscreen::_BeginOpponentCardSelectionAnimation(int index)
{
    /* Show the opponent "think" about which card to take by hovering over cards leading up to, and including, the */
    /* one it will eventually take. */
    this->_SetState(CARDS_POSTGAME_STATE_OPPONENT_SELECT_ANIMATION);
    this->_opponentSelectedIndex = index;
    const float denominator = index >= 0 ? (float)(index + 1) : OPPONENT_THINKING_DELAY_IN_SECONDS;
    this->_selectionDelayPerIndexInSeconds = OPPONENT_THINKING_DELAY_IN_SECONDS / denominator;
}

void PostgameSubscreen::_BeginFlipAnimation(const CardView& cardView)
{
    /* Show a quick animation in which the card's ownership changes. Draw() will take it from here. */
    this->_SetState(CARDS_POSTGAME_STATE_FLIP_ANIMATION);
    this->_cardView = cardView;
    this->_cardView.AnimateFlip();
}

void PostgameSubscreen::_BeginFlyoutAnimation(const CardView& cardView)
{
    this->_SetState(CARDS_POSTGAME_STATE_FLY_OUT_ANIMATION);
    this->_cardView = cardView;

    /* Calculate the off-screen position the card will be smoothly moving to. */
    this->_flyDestPoint =
    {
        /* x: */ cardView.rect.x,
        /* y: */ (float)GetRectTopEdgeYi(gRenderParams.screenRect) - cardView.rect.height
    };
    /* Calculate the velocity needed to finish the animation within the constant duration. */
    this->_flyVelocity = Subscreen::_GetFlyVelocity(cardView.rect.y, this->_flyDestPoint.y);
    this->_drawTimeInSeconds = 0.0f; /* Reset the animation stopwatch. It will ensure the animation ends. */
}

void PostgameSubscreen::_BeginCardDisplay(const CardView& cardView)
{
    this->_SetState(CARDS_POSTGAME_STATE_SHOW_CARD); /* Enter the "show a big card" state. */
    this->_cardView = cardView;

    /* Have the speech bubble say "CARD WON" if the player won the card game and just selected a card, or "CARD LOST" */
    /* if the opponent won. */
    this->_speechBubble.onExit = nullptr; /* The speech bubble is purely visual here. No need for this callback. */
    this->_speechBubble.Clear();
    if (gCardParams.playerScore > 5) /* If the player won. */
        this->_speechBubble.AddDialogue(GetString("CARD WON"));
    else /* If the opponent won. */
        this->_speechBubble.AddDialogue(GetString("CARD LOST"));

    /* Enlarge the card. Use the full screen width and height remaining below the speech bubble. The view maintains */
    /* an inner, integer-scaled graphic so there's no need to worry about it here. */
    this->_cardView.Resize((float)gRenderParams.screenRect.width,
        (float)(gRenderParams.screenRect.height - this->_speechBubble.rect.height));
    this->_cardView.Move((float)GetRectLeftEdgeXi(gRenderParams.screenRect),
        (float)GetRectBottomEdgeYi(this->_speechBubble.rect));
}

void PostgameSubscreen::_EndTake(int id)
{
    const function<void(void)> onTakeDone = this->_onTakeDone;
    this->_onTakeDone = nullptr;
    if (onTakeDone) /* If a delegate was assigned, to be called now. This should always be the case. */
        onTakeDone(); /* Run the delegate. It will hand the card to the board. */

    if (!this->_isDemo) /* If not in demonstration (tutorial) mode. */
    {
        string alert = ""; /* If an error occurs, this will be reassigned with something non-empty. */

        if (gCardParams.opponentScore > 5) /* If the player lost a card. */
        {
            if (IsValidCardId(id)) /* If the card exists. Also effectively a bounds check. */
            {
                if (gSave.deck[id] > 0) /* If the player has at least one copy of this card. */
                {
                    /* Decrement the number of copies of this card in the player's deck by one. */
                    gSave.deck[id] -= 1;
                    TraceLog(LOG_DEBUG, "DD: Removed a copy of card ID %d, %d remaining", id, gSave.deck[id]);
                }
                else if (!gCardParams.isDev)
                {
                    /* If the player somehow does not have a copy of this card despite just using it in a game and */
                    /* this card game wasn't initiated by the dev screen. (When doing development testing, the */
                    /* player's deck is decided regardless of what's in the player's deck.) */

                    TraceLog(LOG_ERROR, "DD: Cannot remove a copy of card ID %d due to the player not possessing "
                        "enough (%d)", id, gSave.deck[id]);
                    alert = "FAILED TO REMOVE A CARD FROM THE PLAYER'S DECK BECAUSE NO COPIES EXIST.";
                }
            }
            else /* If the card, as determined by the ID, does not exist. */
            {
                /* This shouldn't be possible. Log it. */
                TraceLog(LOG_ERROR, "DD: Tried to remove an invalid card ID (%d) from the deck", id);
                alert = "FAILED TO REMOVE A CARD FROM THE PLAYER'S DECK BECAUSE THE CARD ID IS INVALID.";
            }
        }
        else if (gCardParams.playerScore > 5) /* If the player won a card. */
        {
            if (IsValidCardId(id)) /* If the card exists. Also effectively a bounds check. */
            {
                if (gSave.deck[id] < NUM_CARD_COUNT_MAX) /* If there's room in the deck for at least one more. */
                {
                    /* Increment the number of copies of this card in the player's deck by one. */
                    gSave.deck[id] += 1;
                    TraceLog(LOG_DEBUG, "DD: Added a copy of card ID %d resulting in %d remaining", id, gSave.deck[id]);
                }
                else /* If the player has, by obsession or messing with a save file, maxed out this card. */
                {
                    /* Log this but otherwise do nothing. */
                    TraceLog(LOG_INFO, "DD: Declined to add an addition copy of card ID %d because the deck already "
                        "contains the maximum count (%d)", id, NUM_CARD_COUNT_MAX);
                }
            }
            else /* If the card, as determined by the ID, does not exist. */
            {
                /* This shouldn't be possible. Log it. */
                TraceLog(LOG_ERROR, "DD: Tried to add an invalid card ID (%d) to the deck", id);
                alert = "FAILED TO ADD A CARD TO THE PLAYER'S DECK BECAUSE THE CARD ID IS INVALID.";
            }
        }
        else /* If the game was a draw. */
        {
            /* We shouldn't even be in this subscreen let alone taking a card. */
            TraceLog(LOG_ERROR, "DD: Tried to take card ID %d from an indeterminable participant in the post-game "
                "subscreen due to the card game ending in a draw", id);
            alert = GetString("CANNOT CONTINUE WITH THE POST-GAME DUE TO A DRAW.");
        }

        /* This screen, and the card game as a whole, is over so return to the overworld from whence we came. */
        if (!alert.empty()) /* If something failed and an alert should be shown to the user. */
        {
            /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
            this->_SetState(CARDS_POSTGAME_STATE_NONE);
            Alert(GetString(alert), [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
        }
        else /* If everything succeeded and there is no alert to display. */
        {
            /* Immediately transition out of the cards screen, probably back to the overworld screen. */
            this->_TransitionToSubscreen(SUBSCREEN_EXIT);
        }
    }
}

void PostgameSubscreen::_OnHovered(int index)
{
    /* Set the "draw the ONE-OF-A-KIND billboard" flag if the now-hovered index in the opponent's hand has a */
    /* one-of-a-kind card in it. */
    Card card; /* Output parameter. */
    this->_isBillboardDrawn = this->_opponentHand.TryGetAt(index, &card) && IsUniqueCardId(card.id);
}
