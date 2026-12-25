/**
 * @file ingame_subscreen.cpp
 * @brief Implementation of the in-game subscreen.
 */

#include "ingame_subscreen.hpp"

#include <algorithm> /* std::max(), std::min() */
#include <cmath> /* sinf() */
#include <functional> /* std::function */
#include <string> /* std::to_string() */

using std::function;
using std::max;
using std::min;
using std::to_string;

#include "raylib.h"

#include "audio.hpp"
#include "card.hpp"
#include "common.hpp"
#include "constants.hpp"
#include "globals.hpp"
#include "locale.hpp"
#include "map.hpp"
#include "screen.hpp"
#include "subscreen.hpp"
#include "ui.hpp"

/** @brief Discrete states of the in-game subscreen. */
enum
{
    /** Lack of a state. Should only be used for initialization and error handling. */
    CARDS_INGAME_STATE_NONE = 0,
    /** An anticipation-building (or anxiety-building?) animation is shown in which a cursor flips back and forth
     *  between pointing at the opponent and at the player. */
    CARDS_INGAME_STATE_COIN_FLIP_ANIMATION,
    /** Player has control to select a card from his or her hand. */
    CARDS_INGAME_STATE_PLAYER,
    /** Player has control to select a slot on the board at which to play a card. */
    CARDS_INGAME_STATE_BOARD,
    /** Opponent chooses a card from its hand and a board slot at which to play it. */
    CARDS_INGAME_STATE_OPPONENT,
    /** The selected card leaves the hand, flying/sliding into place on the board. */
    CARDS_INGAME_STATE_FLY_OUT_ANIMATION,
    /** The cards that changed ownership after a card was played are shown changing on the board. */
    CARDS_INGAME_STATE_BOARD_FLIP_ANIMATION,
    /** A "YOU WIN" or "YOU LOSE" or "DRAW" message is briefly displayed. Not really an animation but it's skipped if
     *  animations are disabled. */
    CARDS_INGAME_STATE_WIN_LOSE_DRAW_ANIMATION
};

/** @brief Discrete states within the fly out animation cards do. */
enum
{
    /** Slide from the original position in the hand to some position off-screen. */
    CARDS_INGAME_FLY_OUT_STATE_FROM_HAND = 0,
    /** Pause before moving to the next state (implies movement off-screen). */
    CARDS_INGAME_FLY_OUT_STATE_PAUSE,
    /** Slide from off-screen to the selected slot on the board. */
    CARDS_INGAME_FLY_OUT_STATE_TO_BOARD
};

/** @brief Enumeration used like a #define that defines indices for the "FORFEIT?" speech bubble options. */
enum
{
    CARDS_INGAME_FORFEIT_YES = 0, /**< Index of the "YES" option. The user wants to quit by losing. */
    CARDS_INGAME_FORFEIT_NO /**< Index of the "NO" option. The card game will continue unchanged. */
};

IngameSubscreen::IngameSubscreen(void) : Subscreen()
{
    this->_state = CARDS_INGAME_STATE_NONE;
    this->_turn = PARTICIPANT_NEITHER;
    this->_opponentThinkingTimeInSeconds = 0.0f;
    this->_isForfeitBubbleShown = false;
    this->_playerHandIndex = -1;
    this->_opponentHandIndex = -1;
    this->_opponentBoardSlot = {/* x: */ -1, /* y: */ -1};
    this->_flyOutState = CARDS_INGAME_FLY_OUT_STATE_FROM_HAND;
    this->_animationTimeInSeconds = 0.0f;
    this->_coinOriginY = 0.0f;
    this->_coinWaveOmega = 0.0f;
    this->_flyBoardSlot = VECTOR2I_INIT;
    this->_flyDestPoint = VECTOR2_INIT;
    this->_flyVelocity = 0.0f;
    this->_turnResult = CARDRESULT_INIT;
    this->_onPlayDone = nullptr;

    this->_board.onExit = [this](void) { this->_SetState(CARDS_INGAME_STATE_PLAYER); };
    this->_board.onSelect = [this](const Vector2i& slot) { this->_OnBoardSelect(slot); };
    this->_opponentHand.isInputPromptEnabled = false; /* Disable input suggestions. The user won't control it. */
    this->_opponentHand.isMirrored = true; /* Cursor on the right, pointing left. */
    this->_playerHand.onExit = [this](void) { this->_ShowForfeitBubble(); };
    this->_playerHand.onSelect = [this](int index) { this->_BeginBoardState(index); };
    this->_playerHand.isMirrored = false; /* Cursor on the left, pointing right. */
    this->_playerAvatar.textureIndex = PLAYER_CHARACTER_TEXTURE_INDEX;
    this->_opponentScoreLabel.Set("5");
    this->_playerScoreLabel.Set("5");
    this->_rules.useSeparateLines = false;
}

void IngameSubscreen::Step(void)
{
    if (this->_state == CARDS_INGAME_STATE_OPPONENT)
    {
        this->_opponentThinkingTimeInSeconds += GAME_LOOP_TIME_STEP_IN_SECONDS;

        /* In this state, the opponent is selecting a card and where to play it. The actual reasoning used to make */
        /* those selections will depend on the opponent's difficulty. */
        /* The medium (Tesla) difficulty is simple randomization: select a card from the hand at random and select */
        /* where to play it on the board at random. */
        /* The easy (Vizzini) and hard (Euler) difficulties simulate all possible plays and choose the worst or best */
        /* ones, respectively. These simulations are performed in a background job. */

        if (this->_opponentThinkingTimeInSeconds >= OPPONENT_THINKING_DELAY_IN_SECONDS &&
            this->_opponentHand.IsIndexOccupied(this->_opponentHandIndex) &&
            this->_board.IsSlotEmpty(this->_opponentBoardSlot))
        {
            /* If the opponent has spent enough time thinking, the selected index in the hand contains a card, and */
            /* the selected board slot does not contain a card. */
            /* Note: The hand index and board slot are chosen one of two ways. See _BeginOpponentState(). */

            this->PlayCard(this->_opponentHandIndex, PARTICIPANT_OPPONENT, this->_opponentBoardSlot, nullptr);
        }
        else if (this->_opponentThinkingTimeInSeconds >= 2.0f * OPPONENT_THINKING_DELAY_IN_SECONDS)
        {
            /* If the opponent's turn has taken twice as long as it should. */

            /* Realistically, this could only happen with an easy or hard difficulty where the simulations took too */
            /* long. Maybe a bug in the simulation logic. Maybe the user's CPU is extraodinarily underpowered. */
            /* Whatever the actual cause, it's time to assume we'll never have a move for the opponent. */
            /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
            this->_SetState(CARDS_INGAME_STATE_NONE);
            TraceLog(LOG_ERROR, "DD: The opponent failed to choose a play after %g seconds",
                2.0f * OPPONENT_THINKING_DELAY_IN_SECONDS);
            Alert(GetString("TIMED OUT WHILE CHOOSING THE OPPONENT'S MOVE."),
                [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
        }
    }
}

void IngameSubscreen::Respond(const Input& input)
{
    if (this->_isForfeitBubbleShown) /* If the user is being asked if he or she wants to forfeit the game. */
        (void)this->_speechBubble.Respond(input);
    else if (input.action == INPUT_BUTTON_DOWN && input.button == VIRTUAL_BUTTON_MENU)
    {
        /* If the menu button was pressed. */

        /* Ask the user if he or she wants to forfeit. The ongoing card game will remain as it is. */
        this->_ShowForfeitBubble();
    }
    else /* If the input is neither diverted to the "FORFEIT?" speech bubble nor one that would open it. */
    {
        /* Pass the input to the appropriate control based on the current state. */
        switch (this->_state)
        {
        case CARDS_INGAME_STATE_BOARD: /* The user is selecting a slot in the board at which to play a card. */
            (void)this->_board.Respond(input);
        break;

        case CARDS_INGAME_STATE_PLAYER: /* The user is selecting a card form the player's hand. */
            (void)this->_playerHand.Respond(input);
        break;

        case CARDS_INGAME_STATE_OPPONENT: /* The opponent is "thinking" about which play to make. */
        default:
            /* Ignore input for now. Control will return to the user after a short delay. */
        break;
        }
    }
}

void IngameSubscreen::Draw(void)
{
    /* Draw the avatars first. With this, they'll be drawn below things that may overlap like input prompts. */
    this->_opponentAvatarView.Draw();
    this->_playerAvatarView.Draw();
    /* Draw the score labels second. This ensures they are below any input prompts. */
    this->_opponentScoreLabel.Draw();
    this->_playerScoreLabel.Draw();
    /* The board, card hands, avatars, and score labels are drawn in every state. */
    this->_board.Draw();
    this->_opponentHand.Draw();
    this->_playerHand.Draw();

    switch (this->_state)
    {
    case CARDS_INGAME_STATE_COIN_FLIP_ANIMATION:
    {
        this->_animationTimeInSeconds += GetFrameTime();/* Track how long the animation has been going. */

        const float y = this->_coinOriginY - ((float)gRenderParams.screenRect.height / 3.0f *
            sinf(this->_coinWaveOmega * this->_animationTimeInSeconds));
        this->_coinView.Move(this->_coinView.rect.x, y); /* Slightly move the coin up or down. */
        this->_coinView.Draw(); /* Draw the coin */

        /* If the coin flip animation has finished. */
        if (this->_animationTimeInSeconds >= CARD_COIN_FLIP_ANIMATION_DURATION_IN_SECONDS)
            this->_BeginFirstTurn();
    }
    break;

    case CARDS_INGAME_STATE_FLY_OUT_ANIMATION:
    {
        this->_animationTimeInSeconds += GetFrameTime(); /* Track how long the animation has been going. */

        bool isDone = false;
        /* If in one of the states in which the card is actually visible. */
        if (this->_flyOutState == CARDS_INGAME_FLY_OUT_STATE_FROM_HAND ||
            this->_flyOutState == CARDS_INGAME_FLY_OUT_STATE_TO_BOARD)
        {
            /* Remember where the card was before this frame. It will be needed for comparison. */
            const Vector2 prevPoint = {/* x: */ this->_flyCardView.rect.x, /* y: */ this->_flyCardView.rect.y };

            /* Smoothly move the card and draw it. */
            this->_flyCardView.Translate(0.0f, this->_flyVelocity * GetFrameTime());

            /* If the card passed the destination point on either axis. (The sign of the substraction will differ if */
            /* value is now less than or greater than the previous.) */
            if (Sign(this->_flyDestPoint.x - this->_flyCardView.rect.x) != Sign(this->_flyDestPoint.x - prevPoint.x) ||
                Sign(this->_flyDestPoint.y - this->_flyCardView.rect.y) != Sign(this->_flyDestPoint.y - prevPoint.y))
            {
                isDone = true;
            }
        }

        /* If the card finished flying to its destination or this state of the animation has taken long enough. */
        /* Note: For the second fly out state, CARDS_POSTGAME_FLY_OUT_STATE_PAUSE, the card doesn't move and the */
        /* timeout is how we know that state is done. */
        if (isDone || this->_animationTimeInSeconds >= 2.0f * CARD_FLY_IN_OUT_DURATION_IN_SECONDS)
        {
            /* Snap the card to its exact destination position. */
            this->_flyCardView.Move(this->_flyDestPoint.x, this->_flyDestPoint.y);

            switch (this->_flyOutState)
            {
            /* The card just finished flying from the hand to a position off-screen. */
            case CARDS_INGAME_FLY_OUT_STATE_FROM_HAND:
                /* Transition to the "briefly pause while the card is off-screen" state. */
                this->_flyOutState = CARDS_INGAME_FLY_OUT_STATE_PAUSE;
                /* Explicitly display the card face-up. (If the open rule is disabled, it was face-down.) */
                this->_flyCardView.isFaceUp = true;
            break;

            /* The card has been off-screen for a brief time (implying its continuing to fly unseen). */
            case CARDS_INGAME_FLY_OUT_STATE_PAUSE:
            {
                /* Transition to the "fly from off-screen to the board slot" state. */
                this->_flyOutState = CARDS_INGAME_FLY_OUT_STATE_TO_BOARD;
                /* Calculate the final resting position the card will be going to. */
                Rectangle slotRect; /* Output parameter. */
                if (this->_board.TryGetSlotRect(this->_flyBoardSlot, &slotRect))
                {
                    /* Move the card off-screen but directly above the board slot. */
                    this->_flyCardView.Move(slotRect.x, this->_flyCardView.rect.y);
                    /* Resize the card so it matches the board's slot rather than the hand's. */
                    this->_flyCardView.Resize(slotRect.width, slotRect.height);
                    /* Calculate the card's final position. */
                    this->_flyDestPoint = {/* x: */ this->_flyCardView.rect.x, /* y: */ slotRect.y};
                }
                else
                {
                    TraceLog(LOG_WARNING, "DD: Failed to get the destination rectangle for a card fly-out for "
                        "board slot %s", Vector2iToString(this->_flyBoardSlot).c_str());
                }
                /* Calculate the velocity needed to finish the animation within the constant duration. */
                this->_flyVelocity = Subscreen::_GetFlyVelocity( this->_flyCardView.rect.y, this->_flyDestPoint.y);
            }
            break;

            /* The card just finished flying into its final resting place on the board. */
            case CARDS_INGAME_FLY_OUT_STATE_TO_BOARD:
            default:
                const function<void(void)> onPlayDone = this->_onPlayDone;
                this->_onPlayDone = nullptr;
                if (onPlayDone) /* If a delegate was assigned, to be called now. This should always be the case. */
                    onPlayDone(); /* Run the delegate. It will hand the card to the board. */
                else /* If there is no "on play done" routine prepared. */
                {
                    TraceLog(LOG_WARNING, "DD: The cards in-game screen finished a fly-out animation but no \"on play "
                        "done\" callback was set");
                }
            break;
            }

            this->_animationTimeInSeconds = 0.0f; /* Reset the time counter for use in the next fly out sate. */
        }

        this->_flyCardView.Draw(); /* Draw the card as it smoothly moves towards its destination. */
    }
    break;

    case CARDS_INGAME_STATE_BOARD_FLIP_ANIMATION:
        this->_animationTimeInSeconds += GetFrameTime(); /* Track how long the animation has been going. */

        /* If all card flip animations have finished or it has taken too long. (This is several times a single flip */
        /* animation due to the board potentially animating a series of flips due to the Combo rule.) */
        if (!this->_board.isAnimating || this->_animationTimeInSeconds > 4.0f * CARD_FLIP_ANIMATION_DURATION_IN_SECONDS)
        {
            const function<void(void)> onPlayDone = this->_onPlayDone;
            this->_onPlayDone = nullptr;
            if (onPlayDone) /* If a delegate was assigned, to be called now. This should always be the case. */
                onPlayDone(); /* Run the delegate. It will hand the card to the board. */
            else /* If there is no "on play done" routine prepared. */
            {
                TraceLog(LOG_WARNING, "DD: The cards in-game screen finished a board flip animation but no \"on play "
                    "done\" callback was set");
            }
        }
    break;

    case CARDS_INGAME_STATE_WIN_LOSE_DRAW_ANIMATION:
        this->_winLoseDrawBillboard.Draw(); /* Show "YOU WIN" or "YOU LOSE" or "DRAW" depending on the final score. */

        this->_animationTimeInSeconds += GetFrameTime(); /* Track how long the animation has been going. */

        /* If the message has been shown long enough. */
        if (this->_animationTimeInSeconds >= CARD_WIN_LOSE_DRAW_ANIMATION_DURATION_IN_SECONDS)
        {
            if (gCardParams.playerScore != gCardParams.opponentScore) /* If there was a winner and a loser. */
            {
                /* Continue to the next subscreen where the winner will choose a card to take from the loser. */
                this->_TransitionToSubscreen(SUBSCREEN_POSTGAME);
            }
            else /* If the game ended in a draw. */
            {
                if (IsSuddenDeathEnabled(gCardParams.ruleFlags)) /* If the Sudden Death rule is in effect. */
                {
                    /* Read the parameters again and begin another game (as required by the sudden death rule). */
                    this->Reset();
                    this->_BeginGame();
                }
                else /* If this was a draw and the Sudden Death rule is NOT enabled. */
                {
                    /* Exit the parent cards screen without either party taking a card. */
                    this->_TransitionToSubscreen(SUBSCREEN_EXIT);
                }
            }
        }
    break;

    case CARDS_INGAME_STATE_PLAYER:
    case CARDS_INGAME_STATE_BOARD:
    case CARDS_INGAME_STATE_OPPONENT:
        /* The board, hands, and characters are drawn for every state. Nothing else to do specifically for these. */
    break;
    }

    if (this->_isForfeitBubbleShown) /* If the "FORFEIT?" bubble and card rules are shown. */
    {
        this->_speechBubble.Draw();
        this->_rules.Draw();
    }
}

void IngameSubscreen::Load(const Map& map, const Camera2D& camera)
{
    this->_board.Load();
    this->_opponentHand.Load();
    this->_playerHand.Load();
    this->_opponentScoreLabel.Load();
    this->_playerScoreLabel.Load();
    this->_speechBubble.Load();
    this->_rules.Load();
    this->_coinView.Load();
    this->_winLoseDrawBillboard.Load();

    Rectanglei boardRect, opponentScoreRect, playerScoreRect, opponentHandRect, playerHandRect, opponentAvatarRect,
        playerAvatarRect, coinRect; /* Output parameters. */
    if (map.TryGetCanvasByName(CANVAS_CARDS_INGAME_BOARD, &boardRect) &&
        map.TryGetCanvasByName(CANVAS_CARDS_OPPONENT_SCORE, &opponentScoreRect) &&
        map.TryGetCanvasByName(CANVAS_CARDS_PLAYER_SCORE, &playerScoreRect) &&
        map.TryGetCanvasByName(CANVAS_CARDS_OPPONENT_HAND, &opponentHandRect) &&
        map.TryGetCanvasByName(CANVAS_CARDS_PLAYER_HAND, &playerHandRect) &&
        map.TryGetCanvasByName(CANVAS_CARDS_OPPONENT_AVATAR, &opponentAvatarRect) &&
        map.TryGetCanvasByName(CANVAS_CARDS_PLAYER_AVATAR, &playerAvatarRect) &&
        map.TryGetCanvasByName(CANVAS_CARDS_COIN_FLIP_ORIGIN, &coinRect))
    {
        /* If the the in-game board, score, and hand canvases were successefully found in the map. */

        /* The in-game subscreen is dividided into seven regions with this general layout: */
        /*   |-----------------------------------------------------|   */
        /*   |     -------     -------     -------     -------     |   */
        /*   |     |     |     |  1  |     |  2  |     |     |     |   */
        /*   |     |     |     -------------------     |     |     |   */
        /*   |     |     |     |                 |     |     |     |   */
        /*   |     |  3  |     |        4        |     |  5  |     |   */
        /*   |     |     |     |                 |     |     |     |   */
        /*   |     |     |     -------------------     |     |     |   */
        /*   |     |     |     -------     -------     |     |     |   */
        /*   |     |     |     |  6  |     |  7  |     |     |     |   */
        /*   |     -------     -------     -------     -------     |   */
        /*   |-----------------------------------------------------|   */
        /* Where the regions are: */
        /* 1 - The opponent's avatar (an overworld character) */
        /* 2 - The opponent's hand of cards */
        /* 3 - The 3x3 board where cards are played */
        /* 4 - The player's avatar (an overworld character) */
        /* 5 - The player's hand of cards */
        /* 6 - The opponent's score */
        /* 7 - The player's score */
        boardRect          = GetWorldToScreen2DReci(boardRect, camera);
        opponentScoreRect  = GetWorldToScreen2DReci(opponentScoreRect, camera);
        playerScoreRect    = GetWorldToScreen2DReci(playerScoreRect, camera);
        opponentHandRect   = GetWorldToScreen2DReci(opponentHandRect, camera);
        playerHandRect     = GetWorldToScreen2DReci(playerHandRect, camera);
        opponentAvatarRect = GetWorldToScreen2DReci(opponentAvatarRect, camera);
        playerAvatarRect   = GetWorldToScreen2DReci(playerAvatarRect, camera);
        coinRect           = GetWorldToScreen2DReci(coinRect, camera);

        /* Move the UI elements to match the regions calculated above. */
        this->_opponentHand.Move(opponentHandRect.x, opponentHandRect.y);
        this->_opponentHand.Resize(opponentHandRect.width, opponentHandRect.height);
        this->_board.Move(boardRect.x, boardRect.y);
        this->_board.Resize(boardRect.width, boardRect.height);
        this->_playerHand.Move(playerHandRect.x, playerHandRect.y);
        this->_playerHand.Resize(playerHandRect.width, playerHandRect.height);

        this->_opponentScoreLabel.Move(opponentScoreRect.x, opponentScoreRect.y);
        this->_opponentScoreLabel.Resize(opponentScoreRect.width, opponentScoreRect.height);
        if (gConfig.isLightTheme)
            this->_opponentScoreLabel.color = COLOR_GB_BLACK;
        else
            this->_opponentScoreLabel.color = WHITE;

        this->_playerScoreLabel.Move(playerScoreRect.x, playerScoreRect.y);
        this->_playerScoreLabel.Resize(playerScoreRect.width, playerScoreRect.height);
        if (gConfig.isLightTheme)
            this->_playerScoreLabel.color = COLOR_GB_BLACK;
        else
            this->_playerScoreLabel.color = WHITE;

        this->_opponentAvatar.rect = RectangleiToRectangle(opponentAvatarRect); /* Characters have float precision. */
        this->_playerAvatar.rect   = RectangleiToRectangle(playerAvatarRect);
        this->_opponentAvatarView.Sync(this->_opponentAvatar);
        this->_playerAvatarView.Sync(this->_playerAvatar);

        this->_coinView.Resize((float)coinRect.width, (float)coinRect.height);
        this->_coinView.Move((float)(GetRectCenterXi(coinRect) - (coinRect.width / 2)),
            (float)(GetRectCenterYi(coinRect) - (coinRect.height / 2)));
        this->_coinOriginY = this->_coinView.rect.y;
    }
    else /* If any of the expected canvases are missing from the map. */
    {
        /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
        this->_SetState(CARDS_INGAME_STATE_NONE);
        TraceLog(LOG_ERROR, "DD: The \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", and/or \"%s\" canvases "
            "was/were not found in the cards room map (\"%s\")", CANVAS_CARDS_INGAME_BOARD, CANVAS_CARDS_OPPONENT_SCORE,
            CANVAS_CARDS_PLAYER_SCORE, CANVAS_CARDS_OPPONENT_HAND, CANVAS_CARDS_PLAYER_HAND,
            CANVAS_CARDS_OPPONENT_AVATAR, CANVAS_CARDS_PLAYER_AVATAR, CANVAS_CARDS_COIN_FLIP_ORIGIN, map.name.c_str());
        Alert(GetString("FAILED TO LOAD NECESSARY RESOURCES FROM MAP: ") + map.name,
            [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
    }
}

void IngameSubscreen::Enter(bool isDemo)
{
    this->Subscreen::Enter(isDemo);

    this->Reset();

    if (isDemo) /* If entering demonstration (tutorial) mode. */
    {
        /* Unfocus controls. They will not be receiving input and we don't want them drawing input prompts. */
        this->_board.SetFocus(false);
        this->_opponentHand.SetFocus(false);
        this->_playerHand.SetFocus(false);
        this->_speechBubble.SetFocus(false);
    }
    else /* If entering this subscreen in order to play a game. */
        this->_BeginGame(); /* Begin the coin flip animation, if enabled, and choose the first turn at random. */
}

void IngameSubscreen::Exit(void)
{
    this->_SetState(CARDS_INGAME_STATE_NONE); /* Return the subscreen to a do-nothing state. */

    /* The characters' walking animation is used to indicate the current turn. Disable both. */
    this->AnimateAvatar(PARTICIPANT_NEITHER);

    this->Subscreen::Exit();
}

void IngameSubscreen::PlayCard(int index, int participant, const Vector2i& slot, function<void(void)> onDone)
{
    bool isSuccess = true;

    /* Try to remove the card from a hand. The hand will output a card view. */
    CardView cardView; /* Output parameter. */
    if ((participant == PARTICIPANT_PLAYER    && this->_playerHand.TryRemoveAt(index, &cardView)) ||
        ((participant == PARTICIPANT_OPPONENT && this->_opponentHand.TryRemoveAt(index, &cardView))))
    {
        /* If the participant was either the player or opponent and the card at the given index in the appropriate */
        /* could be removed (and assigned to the card view). */

        /* Prepare a delegate to run once the fly-out animation finishes. Or run now, if animations are disabled. */
        this->_onPlayDone = [this, cardView, slot, participant, onDone](void)
        {
            /* Play the card in the given slot and get the results (i.e. points gained or lost). */
            CardResult result; /* Output parameter. */
            if (this->_board.TryPlayCard(cardView, slot, &result))
            {
                /* Prepare a delegate to run once the flip animations finish. Or run now, if animations are disabled. */
                this->_onPlayDone = [this, result, participant, onDone](void)
                {
                    /* Update the scores and proceed to the next turn, or the end of the game. */
                    this->_EndTurn(result, participant == PARTICIPANT_PLAYER);

                    if (onDone) /* If the caller passed a function to call once the play has finished. */
                        onDone(); /* Call it. */
                };

                if (this->_board.isAnimating) /* If the board is currently animating card flips. */
                    this->_SetState(CARDS_INGAME_STATE_BOARD_FLIP_ANIMATION); /* Wait for it to finish. */
                else /* If animations are disabled or the board had no flips to animate. */
                {
                    const function<void(void)> onPlayDone = this->_onPlayDone;
                    this->_onPlayDone = nullptr;
                    onPlayDone();
                }
            }
            else /* If the card could not be played at the selected slot. */
            {
                /* Assuming everything else is working as intended, this should be impossible. Regardless of how this */
                /* happened, the flow from one state to another is now messed up and can't be recovered. */
                /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
                this->_SetState(CARDS_INGAME_STATE_NONE);
                TraceLog(LOG_ERROR, "DD: Failed to play %s card ID %d in slot %s",
                    ParticipantToString(participant).c_str(), cardView.id, Vector2iToString(slot).c_str());
                Alert(GetString("FAILED TO PLAY A CARD ON THE BOARD. SEE LOG FOR DETAILS."),
                    [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
            }
        };

        if (gConfig.areAnimationsEnabled) /* If animations are enabled. */
        {
            /* Show the card leave the hand, fly upward, and then fly down to the selected board slot. */
            this->_BeginFlyoutAnimation(cardView, slot);
        }
        else /* If animations are disabled. */
        {
            /* Immediately place the card on the board. */
            const function<void(void)> onPlayDone = this->_onPlayDone;
            this->_onPlayDone = nullptr;
            onPlayDone();
        }
    }
    else if (participant != PARTICIPANT_PLAYER && participant != PARTICIPANT_OPPONENT)
    {
        /* If the participant was neither the player nor the opponent. */

        isSuccess = false;
        TraceLog(LOG_ERROR, "DD: Unable to play a card at index %d from either hand because the participant (%d) is "
            "unrecognized", index, participant);
    }
    else
    {
        /* If the participant was either the player or opponent BUT the card at the given index in the appropriate */
        /* hand could not be removed. */

        isSuccess = false;
        TraceLog(LOG_ERROR, "DD: Failed to remove the card at index %d from the %s's hand", index,
            ParticipantToString(participant).c_str());
    }

    if (!isSuccess) /* If removing a card from a hand failed. */
    {
        /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
        this->_SetState(CARDS_INGAME_STATE_NONE);
        Alert(GetString("FAILED TO PLAY A CARD ON THE BOARD. SEE LOG FOR DETAILS."),
            [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
    }
}

void IngameSubscreen::_SetState(int state)
{
    if (state < CARDS_INGAME_STATE_NONE || state > CARDS_INGAME_STATE_WIN_LOSE_DRAW_ANIMATION)
    {
        TraceLog(LOG_WARNING, "DD: Tried to enter non-existent in-game state %d", state);
        return;
    }

    switch (state)
    {
    case CARDS_INGAME_STATE_NONE:
        this->isPaused = true;
        this->_board.SetFocus(false);
        this->_opponentHand.SetFocus(false);
        this->_playerHand.SetFocus(false);
    break;

    case CARDS_INGAME_STATE_COIN_FLIP_ANIMATION:
        this->isPaused = true;
        this->_board.SetFocus(false);
        this->_opponentHand.SetFocus(false);
        this->_playerHand.SetFocus(false);
        this->AnimateAvatar(this->_turn);
        this->_animationTimeInSeconds = 0.0f;
        /* Note: The turn variable is intentionally unchanged. The first turn was chosen before this. */
    break;

    case CARDS_INGAME_STATE_PLAYER:
        this->isPaused = false;
        this->_board.SetFocus(false);
        this->_opponentHand.SetFocus(false);
        this->_playerHand.SetFocus(true); /* Focused. */
        this->_turn = PARTICIPANT_PLAYER;
        this->AnimateAvatar(this->_turn);
        if (this->_state == CARDS_INGAME_STATE_BOARD) /* If returning from the board to select a different card. */
        {
            /* Begin with the cursor hovering over the previously-selected card. */
            this->_playerHand.SetHoveredIndex(this->_playerHandIndex);
        }
        else /* If entering the player state in the normal order. */
            this->_playerHand.HoverFirst(); /* Begin with the cursor hovering over first (top) card. */
    break;

    case CARDS_INGAME_STATE_BOARD:
        this->isPaused = false;
        this->_board.SetFocus(true); /* Focused. */
        this->_opponentHand.SetFocus(false);
        this->_playerHand.SetFocus(false);
        this->_board.HoverCenter();
        /* Note: The turn variable and avatars are intentionally unchanged. We want them to carry over as-is. */
    break;

    case CARDS_INGAME_STATE_OPPONENT:
        this->isPaused = true;
        this->_board.SetFocus(false);
        this->_opponentHand.SetFocus(true); /* Focused. */
        this->_playerHand.SetFocus(false);
        this->_opponentHand.HoverFirst();
        this->_turn = PARTICIPANT_OPPONENT;
        this->AnimateAvatar(this->_turn);
        this->_opponentThinkingTimeInSeconds = 0.0f;
        this->_opponentHandIndex = -1;
        this->_opponentBoardSlot = {/* x: */ -1, /* y: */ -1};
    break;

    case CARDS_INGAME_STATE_FLY_OUT_ANIMATION:
        this->isPaused = true;
        this->_board.SetFocus(false);
        this->_opponentHand.SetFocus(false);
        this->_playerHand.SetFocus(false);
        this->_flyOutState = CARDS_INGAME_FLY_OUT_STATE_FROM_HAND;
        this->_animationTimeInSeconds = 0.0f;
    break;

    case CARDS_INGAME_STATE_BOARD_FLIP_ANIMATION:
    case CARDS_INGAME_STATE_WIN_LOSE_DRAW_ANIMATION:
        this->isPaused = true;
        this->_board.SetFocus(false);
        this->_opponentHand.SetFocus(false);
        this->_playerHand.SetFocus(false);
        this->_animationTimeInSeconds = 0.0f; 
    break;
    }

    this->_state = state;
    ResetInputTimer(); /* Make sure input prompts disappear immediately. */

}

void IngameSubscreen::_OnBoardSelect(const Vector2i& slot)
{
    if (this->_board.hasSelected) /* If the board has a selected slot. (It should if this callback is invoked.) */
    {
        /* The player' hand should have a selected card (index). Get it. */
        int index; /* Output parameter. */
        if (this->_playerHand.TryGetSelectedIndex(&index)) /* If we could get the index of the selected card. */
        {
            /* Everything checks out so far. Remove the card from the appropriate hand and proceed from there. */
            this->PlayCard(index, PARTICIPANT_PLAYER, slot, nullptr);
            this->_playerHandIndex = -1;
        }
        else /* If the player's hand does not have a selected index. */
        {
            TraceLog(LOG_ERROR, "DD: Failed to get the selected card from the player's hand");
            /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
            this->_SetState(CARDS_INGAME_STATE_NONE);
            Alert(GetString("FAILED TO PLAY A CARD ON THE BOARD. SEE LOG FOR DETAILS."),
                [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
        }
    }
    else /* If there's a bug that caused the board to invoke this callback without a selection. */
    {
        TraceLog(LOG_WARNING, "DD: IngameSubscreen::_OnBoardSelect() called despite the board not having a "
            "selected slot");
    }
}

void IngameSubscreen::AnimateAvatar(int participant)
{
    this->_playerAvatar.state   = participant == PARTICIPANT_PLAYER   ? CHARACTER_STATE_WALK : CHARACTER_STATE_IDLE;
    this->_opponentAvatar.state = participant == PARTICIPANT_OPPONENT ? CHARACTER_STATE_WALK : CHARACTER_STATE_IDLE;
    this->_playerAvatarView.Sync(this->_playerAvatar);
    this->_opponentAvatarView.Sync(this->_opponentAvatar);
}

void IngameSubscreen::Reset(void)
{
    /* Begin with some checks on the (global) card parameters just in case. We'll skip a check on the opponent's name */
    /* simply because it's only used to create a visible representation of the opponent and falling back to a dummy */
    /* still allows the game to be played. */
    bool isValid = true; /* Reassigned to `false` if a check fails. */
    /* Verify the opponent's difficulty is one of the three possible. */
    isValid = gCardParams.opponentDifficulty == CARD_DIFFICULTY_VIZZINI ||
              gCardParams.opponentDifficulty == CARD_DIFFICULTY_TESLA   ||
              gCardParams.opponentDifficulty == CARD_DIFFICULTY_EULER;
    /* Verify the rule flags only include the expected ones. */
    isValid = isValid && (gCardParams.ruleFlags & ~(CARD_RULE_BIT_FLAG_OPEN         |
                                                    CARD_RULE_BIT_FLAG_SAME         |
                                                    CARD_RULE_BIT_FLAG_SAME_WALL    |
                                                    CARD_RULE_BIT_FLAG_SUDDEN_DEATH |
                                                    CARD_RULE_BIT_FLAG_RANDOM       |
                                                    CARD_RULE_BIT_FLAG_PLUS         |
                                                    CARD_RULE_BIT_FLAG_COMBO        |
                                                    CARD_RULE_BIT_FLAG_ELEMENTAL)) == CARD_RULE_BIT_FLAG_NONE;
    /* Verify the card IDs to use for the opponent's and player's hands are valid. */
    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
    {
        isValid = isValid && IsValidCardId(gCardParams.opponentCardIds[i]);
        isValid = isValid && IsValidCardId(gCardParams.playerCardIds[i]);
    }

    if (isValid) /* If the card parameters (used by this subscreen) are valid. */
    {
        const Rectangle opponentAvatarRect = this->_opponentAvatar.rect; /* Remember the avatar's current rectangle. */
        /* Try to get a copy of the NPC model identified by the NPC name in the card parameters. */
        NonPlayerCharacter opponentNpc; /* Output paramter. */
        if (!TryGetNpc(gCardParams.opponentName, &opponentNpc)) /* If the get failed. */
            opponentNpc = NonPlayerCharacter::Dummy(); /* Fallback to the dummy NPC. */
        this->_opponentAvatar = opponentNpc;
        this->_opponentAvatar.rect = opponentAvatarRect; /* Return the original rectangle to the avatar. */
        this->_opponentAvatarView.Sync(this->_opponentAvatar);

        this->_opponentHand.Reset(false, gCardParams.opponentCardIds[0], gCardParams.opponentCardIds[1],
            gCardParams.opponentCardIds[2], gCardParams.opponentCardIds[3], gCardParams.opponentCardIds[4]);
        this->_opponentHand.isFaceUp = IsOpenEnabled(gCardParams.ruleFlags);

        this->_playerHand.Reset(true, gCardParams.playerCardIds[0], gCardParams.playerCardIds[1],
            gCardParams.playerCardIds[2], gCardParams.playerCardIds[3], gCardParams.playerCardIds[4]);

        /* Reset the board by removing cards from it and assigning elements to its 3x3 slots. */
        bool shouldRandElems = IsElementalEnabled(gCardParams.ruleFlags);
        /* Elements are chosen at random if the Elemental rule is enabled AND the card parameters don't provide them. */
        for (int column = 0; shouldRandElems && column < 3; column++)
        {
            for (int row = 0; shouldRandElems && row < 3; row++)
            {
                /* 'shouldRandElems' will be `true` as long as every element in the parameters is "none." */
                shouldRandElems = shouldRandElems && gCardParams.elements[column][row] == CARD_ELEMENT_NONE;
            }
        }
        int elements[3][3] = /* Elements to pass to the board. All indices are initialized to "none" for now. */
        {
            { CARD_ELEMENT_NONE, CARD_ELEMENT_NONE, CARD_ELEMENT_NONE },
            { CARD_ELEMENT_NONE, CARD_ELEMENT_NONE, CARD_ELEMENT_NONE },
            { CARD_ELEMENT_NONE, CARD_ELEMENT_NONE, CARD_ELEMENT_NONE }
        };
        for (int column = 0; column < 3; column++)
        {
            for (int row = 0; row < 3; row++)
            {
                if (shouldRandElems && GetRandomValue(1, CARD_BOARD_SLOT_ELEMENT_PROBABILITY_DENOMINATOR) == 1)
                {
                    /* If the Elemental rule is enabled and this slot was randomly chosen to have an element. */

                    /* Choose an element at random. */
                    elements[column][row] = GetRandomValue(CARD_ELEMENT_EARTH, CARD_ELEMENT_ICE);
                }
                else /* If the Elemental rule is disabled or this slot wasn't chosen to have an element. */
                    elements[column][row] = gCardParams.elements[column][row];
            }
        }
        /* Now that elements are known, actually reset the board. */
        this->_board.Reset(elements[0][0], elements[1][0], elements[2][0],
                           elements[0][1], elements[1][1], elements[2][1],
                           elements[0][2], elements[1][2], elements[2][2]);

        /* Clear and populate the key-value pair dialog dedicated to the rules with said rules to show which are */
        /* on and which are off. */
        this->_rules.Set(Subscreen::_GetRulesPairs(gCardParams));
        this->_rules.Autosize();
        /* Place the rules (key-value pair dialog) in the bottom-left. */
        this->_rules.Move(GetRectLeftEdgeXi(gRenderParams.uiRect),
            GetRectBottomEdgeYi(gRenderParams.uiRect) - this->_rules.rect.height);

        gCardParams.playerScore   = 5;
        gCardParams.opponentScore = 5;
        this->_playerScoreLabel.Set(to_string(gCardParams.playerScore));
        this->_opponentScoreLabel.Set(to_string(gCardParams.opponentScore));
    }
    else /* If any of the card parameters are invalid. */
    {
        /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
        this->_SetState(CARDS_INGAME_STATE_NONE);
        TraceLog(LOG_ERROR, "DD: One or more of the parameters passed to the in-game cards subscreen were invalid");
        Alert(GetString("FAILED TO APPLY CARD PARAMETERS."),
            [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
    }
}

void IngameSubscreen::_ShowForfeitBubble(void)
{
    /* This is similar to a state transition but separate. The state will remain as-is and this "Is the forfeit */
    /* bubble shown?" flag will be lowered if the user wants to stay in this game. */
    this->isPaused = true;
    this->_isForfeitBubbleShown = true;
    this->_board.SetFocus(false);
    this->_opponentHand.SetFocus(false);
    this->_playerHand.SetFocus(false);
    this->_speechBubble.SetFocus(true);

    this->_speechBubble.onExit = [this](void)
    {
        this->isPaused = false;
        this->_isForfeitBubbleShown = false; /* Hide the speech bubble. We're done with it. */
        /* Return focus to the appropriate card hand. */
        switch (this->_state)
        {
        case CARDS_INGAME_STATE_PLAYER: this->_playerHand.SetFocus(true); break;
        case CARDS_INGAME_STATE_BOARD:  this->_board.SetFocus(true);      break;
        }
    };
    this->_speechBubble.Orient(true);
    this->_speechBubble.Clear();
    this->_speechBubble.AddDialogue(GetString("FORFEIT?"));
    this->_speechBubble.AddOption(GetString("YES"), [this](void)
    {
        this->isPaused = false;
        this->_isForfeitBubbleShown = false; /* Hide the speech bubble. We're done with it. */
        /* Assign scores to the global card parameters for the post-game subscreen. The numbers don't matter as long */
        /* as the player's score is lower. */
        gCardParams.playerScore   = min(gCardParams.playerScore,   4);
        gCardParams.opponentScore = max(gCardParams.opponentScore, 6);

        if (gConfig.areAnimationsEnabled)
            this->_BeginWinLoseDrawPause(); /* Briefly display "YOU LOSE". */
        else
        {
            /* Immediately transition to the post-game subscreen where a card will be taken. */
            this->_TransitionToSubscreen(SUBSCREEN_POSTGAME);
        }
    });
    this->_speechBubble.AddOption(GetString("NO"), [this](void)
    {
        if (this->_speechBubble.onExit) /* Null check. */
            this->_speechBubble.onExit();
    });

    PlayFocusSound();
}

void IngameSubscreen::_BeginCoinFlipAnimation(void)
{
    this->_SetState(CARDS_INGAME_STATE_COIN_FLIP_ANIMATION);

    /* Calculate an ω (angular frequency) value for the sine wave used during the animation. We want the coin to rise */
    /* and fall to its original position over the course of the animation meaning we want this ω to have a period */
    /* that is twice the coin flip animation's duration where ω = 2 * π / T. */
    this->_coinWaveOmega = 2.0f * PI / (2.0f * CARD_COIN_FLIP_ANIMATION_DURATION_IN_SECONDS);
}

void IngameSubscreen::_BeginFlyoutAnimation(const CardView& cardView, const Vector2i& boardSlot)
{
    this->_SetState(CARDS_INGAME_STATE_FLY_OUT_ANIMATION);
    this->_flyCardView = cardView;
    this->_flyBoardSlot = boardSlot;

    /* Calculate the off-screen position the card will be going. */
    this->_flyDestPoint =
    {
        /* x: */ this->_flyCardView.rect.x,
        /* y: */ (float)GetRectTopEdgeYi(gRenderParams.screenRect) - this->_flyCardView.rect.height
    };
    /* Calculate the velocity needed to finish the animation within the constant duration. */
    this->_flyVelocity = Subscreen::_GetFlyVelocity( this->_flyCardView.rect.y, this->_flyDestPoint.y);
    /* Reset the timer for this index. It will be used to ensure the fly-out animation ends. */
    this->_animationTimeInSeconds = 0.0f;
}

void IngameSubscreen::_BeginWinLoseDrawPause(void)
{
    this->_SetState(CARDS_INGAME_STATE_WIN_LOSE_DRAW_ANIMATION);

    if (gCardParams.playerScore > gCardParams.opponentScore) /* If the player won. */
        this->_winLoseDrawBillboard.Set(GetString("YOU WIN"));
    else if (gCardParams.playerScore < gCardParams.opponentScore) /* If the opponent won. */
        this->_winLoseDrawBillboard.Set(GetString("YOU LOSE"));
    else /* If neither participant won and this round, and possibly whole game, ended in a draw. */
        this->_winLoseDrawBillboard.Set(GetString("DRAW"));
}

void IngameSubscreen::_BeginBoardState(int index)
{
    this->_playerHandIndex = index; /* Remember this index in case the user wants to choose a different card. */

    if (this->_board.numCards < 9) /* If there's at least one empty slot in the board. */
        this->_SetState(CARDS_INGAME_STATE_BOARD);
    else /* If the board's 3x3 slots are fully occupied, something that should have triggered the end of the game. */
    {
        /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
        this->_SetState(CARDS_INGAME_STATE_NONE);
        TraceLog(LOG_ERROR, "DD: Cannot continue with the board state due to the board being full");
        Alert(GetString("FAILED TO BEGIN BOARD SLOT SELECTION BECAUSE THE BOARD IS FULL."),
            [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
    }
}

void IngameSubscreen::_BeginOpponentState(void)
{
    if (this->_opponentHand.numCards == 0 || this->_board.numCards >= 9)
    {
        /* If there are no cards in the opponent's hand for it to select from and/or the board is full. */

        /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
        this->_SetState(CARDS_INGAME_STATE_NONE);
        if (this->_opponentHand.numCards == 0)
            TraceLog(LOG_ERROR, "DD: Cannot begin the opponent's turn because its hand is empty");
        if (this->_board.numCards >= 9)
            TraceLog(LOG_ERROR, "DD: Cannot begin the opponent's turn because the board is full");
        Alert(GetString("FAILED TO BEGIN THE OPPONENT'S TURN."),
            [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
        return;
    }

    this->_SetState(CARDS_INGAME_STATE_OPPONENT);

    if (gCardParams.opponentDifficulty == CARD_DIFFICULTY_TESLA) /* If the opponent's difficulty is medium . */
    {
        /* The medium difficulty is random. No plays are simulated. A play is just chosen from possible ones. */
        int handIndex; /* Output parameter. */
        Vector2i slot; /* Output parmaeter. */
        if (TryGetRandomPlay(this->_opponentHand, this->_board, &handIndex, &slot))
        {
            /* If a play was successfully chosen at random. */

            this->_opponentHand.SetHoveredIndex(handIndex);
            this->_opponentHandIndex = handIndex;
            this->_opponentBoardSlot = slot;
        }
        else /* If it is somehow impossible to even perform a random play. */
        {
            /* Bug? Bad RAM? Solar flare causing a bit flip? Whatever the cause, this isn't recoverable. */
            TraceLog(LOG_ERROR, "DD: The opponent's turn cannot be performed (failed randomization)");
            Alert(GetString("FAILED TO PERFORM OPPONENT TURN. SEE LOG FOR DETAILS."),
                [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
        }
    }
    else if (gCardParams.opponentDifficulty == CARD_DIFFICULTY_VIZZINI ||
             gCardParams.opponentDifficulty == CARD_DIFFICULTY_EULER)
    {
        /* If the opponent's difficulty is easy or hard. */

        /* Easy and hard difficulties involve simulating all plays the opponent can make and picking one. */
        /* Simulate the opponent's possible plays in the background. Results are passed to _OnSimulatePlaysDone(). */
        SimulatePlays(this->_opponentHand, this->_board, gCardParams.opponentDifficulty,
            [this](int handIndex, Vector2i slot) { this->_OnSimulatePlaysDone(handIndex, slot); });
    }
    else /* If the opponent's difficulty is not one of the three acceptable ones. */
    {
        TraceLog(LOG_ERROR, "DD: The opponent's difficulty level is set to an unknown value (%d)",
            gCardParams.opponentDifficulty);
        Alert(GetString("FAILED TO PERFORM OPPONENT TURN. SEE LOG FOR DETAILS."),
            [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
    }
}

void IngameSubscreen::_BeginFirstTurn(void)
{
    if (this->_turn == PARTICIPANT_PLAYER) /* If the player was randomly chosen to go first. */
        this->_SetState(CARDS_INGAME_STATE_PLAYER);
    else if (this->_turn == PARTICIPANT_OPPONENT) /* If the opponent was randomly chosen to go first. */
        this->_BeginOpponentState();
    else /* If neither player has been chosen to take the first turn. */
    {
        /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
        this->_SetState(CARDS_INGAME_STATE_NONE);
        TraceLog(LOG_ERROR, "DD: No turn was chosen (%d) at the time the first turn was begun", this->_turn);
        Alert(GetString("FAILED TO CHOOSE A FIRST TURN."),
            [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
    }
}

void IngameSubscreen::_EndTurn(const CardResult& result, bool wasPlayerTurn)
{
    gCardParams.playerScore   += result.playerScoreDelta;
    gCardParams.opponentScore += result.opponentScoreDelta;
    this->_playerScoreLabel.Set(to_string(gCardParams.playerScore));
    this->_opponentScoreLabel.Set(to_string(gCardParams.opponentScore));

    if (this->_isDemo) /* If in demonstration (tutorial) mode. */
    {
        /* This screen is being controlled by a cutscene. It will tell this screen what to do next. Idle for now. */
        this->_SetState(CARDS_INGAME_STATE_NONE);
    }
    else /* If NOT in demonstration (tutorial) mode. */
    {
        if (this->_board.numCards >= 9) /* If the board is full and the game is over. */
            this->_EndRound(); /* Formally end the round. The game may be over or sudden death my apply. */
        else if (wasPlayerTurn) /* If this card play is ending the player's turn. */
            this->_BeginOpponentState(); /* Begin the opponent's turn. */
        else /* If this card play is ending the oppponent's turn. */
            this->_SetState(CARDS_INGAME_STATE_PLAYER); /* Begin the player's turn. */
    }
}

void IngameSubscreen::_BeginGame(void)
{
    /* Choose the first turn at random. */
    this->_turn = GetRandomValue(0, 1) == 1 ? PARTICIPANT_PLAYER : PARTICIPANT_OPPONENT;

    if (gConfig.areAnimationsEnabled) /* If animations are enabled. */
        this->_BeginCoinFlipAnimation();
    else /* If animations are NOT enabled. */
        this->_BeginFirstTurn();
}

void IngameSubscreen::_EndRound(void)
{
    if (gCardParams.playerScore == gCardParams.opponentScore) /* If the game was a draw. */
    {
        TraceLog(LOG_INFO, "DD: The game ended in a draw");

        if (IsSuddenDeathEnabled(gCardParams.ruleFlags)) /* If the sudden death rule is enabled. */
        {
            /* The Sudden Death rule causes the game to continue until there is a winner with one catch: the 10 cards */
            /* in the game are redistributed based on the ownership at the end of the game. Of those 10 cards, nine */
            /* are currently on the board while one is remaining in one of the hands. */
            /* The goal in this block is to redistribute the cards by assigning them to the global card parameters in */
            /* preparation for beginning the game again. */

            /* Iterate through both hands' cards to look for the one unplayed card. */
            int opponentIndex = 0;
            int playerIndex   = 0;
            for (int i = 0; i < 5 && opponentIndex < 1 && playerIndex < 1; i++)
            {
                if (IsValidCardId(this->_opponentHand.cards[i].id))
                    gCardParams.opponentCardIds[opponentIndex++] = this->_opponentHand.cards[i].id;
                else if (IsValidCardId(this->_playerHand.cards[i].id))
                    gCardParams.playerCardIds[playerIndex++] = this->_playerHand.cards[i].id;
            }

            if (opponentIndex >= 5 || playerIndex >= 5) /* If the one unplayed card was not found. */
            {
                /* We can't continue with the followup round so we'll immediately return to the overworld. */
                TraceLog(LOG_WARNING, "DD: Following a card game draw, the ownership of the cards was not evenly "
                    "distributed resulting in opponent index %d and player index %d", opponentIndex, playerIndex);
                this->_TransitionToSubscreen(SUBSCREEN_EXIT);
                return;
            }

            /* Iterate through the board's cards to get the remaining nine. */
            for (int column = 0; column < 3; column++)
            {
                for (int row = 0; row < 3 && opponentIndex < 5 && playerIndex < 5; row++)
                {
                    /* If this slot on the board is empty (as indicated by an invalid card ID) */
                    if (!IsValidCardId(this->_board.cards[column][row].id))
                    {
                        /* The game shouldn't have ended until the board was full. We can't continue with the */
                        /* followup round so we'll immediately return to the overworld. */
                        TraceLog(LOG_WARNING, "DD: An empty slot was found on the board following a draw");
                        this->_TransitionToSubscreen(SUBSCREEN_EXIT);
                        return;
                    }

                    if (this->_board.cards[column][row].isPlayerOwned)
                        gCardParams.playerCardIds[playerIndex++] = this->_board.cards[column][row].id;
                    else
                        gCardParams.opponentCardIds[opponentIndex++] = this->_board.cards[column][row].id;
                }
            }

            if (gConfig.areAnimationsEnabled) /* If animations are enabled. */
                this->_BeginWinLoseDrawPause(); /* Briefly display "DRAW" before beginning the game again. */
            else /* If animations are NOT enabled. */
                this->Reset(); /* Immediately begin the game again. */
        }
        else /* If the sudden death rule is NOT enabled. */
        {
            if (gConfig.areAnimationsEnabled) /* If animations are enabled. */
                this->_BeginWinLoseDrawPause(); /* Briefly display "DRAW" before leaving the cards screen. */
            else /* If animations are NOT enabled. */
            {
                /* Transition to back the overworld screen, skipping the post-game subscreen. */
                this->_TransitionToSubscreen(SUBSCREEN_EXIT);
            }
        }
    }
    else /* If there was a winner. */
    {
        TraceLog(LOG_INFO, "DD: Ending the card game with player score %d and opponent score %d",
            gCardParams.playerScore, gCardParams.opponentScore);

        /* Briefly display "YOU WIN" or "YOU LOSE" to the player before transitioning to the post-game. */
        this->_BeginWinLoseDrawPause();
    }
}

void IngameSubscreen::_OnSimulatePlaysDone(int handIndex, const Vector2i& slot)
{
    if (this->_state == CARDS_INGAME_STATE_OPPONENT) /* If in the expected state. */
    {
        TraceLog(LOG_DEBUG, "DD: Simulated an opponent play in %g second(s) with selected hand index %d and selected "
            "board slot %s", this->_opponentThinkingTimeInSeconds, handIndex, Vector2iToString(slot).c_str());
        this->_opponentHand.SetHoveredIndex(handIndex);
        this->_opponentHandIndex = handIndex;
        this->_opponentBoardSlot = slot;
    }
    else /* If in some state other than the one dedicated to performing the opponent's turn. */
    {
        /* Realistically, this means the opponent's play simulations timed out but ultimately called this function. */
        TraceLog(LOG_WARNING, "DD: Unable to finish a play simulation because the in-game subscreen state (%d) is not "
            "the expected \"opponent\" state (%d)", this->_state, CARDS_INGAME_STATE_OPPONENT);
    }
}
