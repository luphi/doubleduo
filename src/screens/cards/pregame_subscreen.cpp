/**
 * @file pregame_subscreen.cpp
 * @brief Implementation of the pre-game subscreen.
 */

#include "pregame_subscreen.hpp"

#include <cmath> /* fabsf() */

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

/** @brief Discrete states of the pre-game subscreen. */
enum
{
    /** Lack of a state. Should only be used for initialization and error handling. */
    CARDS_PREGAME_STATE_NONE = 0,
    /** Input is directed to the deck widget so the user can select five cards. */
    CARDS_PREGAME_STATE_SELECTION,
    /** A speech bubble with "ARE YOU SURE?" is shown to the user and input is directed to it. */
    CARDS_PREGAME_STATE_CONFIRMATION,
    /** A speech bubble with "EXIT?" is shown to the user and input is directed to it. The card rules are also shown. */
    CARDS_PREGAME_STATE_EXIT
};

PregameSubscreen::PregameSubscreen(void) : Subscreen()
{
    this->_state = CARDS_PREGAME_STATE_NONE;
    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
        this->_cardDests[i] = VECTOR2_INIT;
    this->_numSelected = 0;
    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
    {
        this->_flyDestPoints[i] = VECTOR2_INIT;
        this->_flyVelocities[i] = 0.0f;
        this->_animationTimesInSeconds[i] = 0.0f;
    }

    this->_deck.onExit = [this](void) { this->_OnDeckExit(); };
    this->_deck.onSelect = [this](int id) { this->_OnDeckSelect(id); };
    this->_rules.useSeparateLines = false;
}

void PregameSubscreen::Respond(const Input& input)
{
    switch (this->_state)
    {
    case CARDS_PREGAME_STATE_SELECTION:
        if (input.action == INPUT_BUTTON_DOWN && input.button == VIRTUAL_BUTTON_MENU)
        {
            /* If the menu button was pressed. */

            /* Open the menu. Or, rather, something similar to a menu. The user will be asked "EXIT?" while the card */
            /* rules are shown. */
            this->_SetState(CARDS_PREGAME_STATE_EXIT);
        }
        else /* If the input was anything other than a menu button press. */
        {
            /* Pass the input to the deck. This may invoke one of two callbacks which, in turn, may exit this screen */
            /* or transition to the next subscreen. It depends. */
            (void)this->_deck.Respond(input);
        }
    break;

    case CARDS_PREGAME_STATE_CONFIRMATION:
        (void)this->_speechBubble.Respond(input);
    break;

    case CARDS_PREGAME_STATE_EXIT:
        (void)this->_speechBubble.Respond(input);
    break;
    }
}

void PregameSubscreen::Draw(void)
{
    /* Draw up to five cards. The cards may or may not be stationary. */
    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
    {
        /* If the card view is not currently at the point it is configured to fly to. */
        if (fabsf(this->_cardViews[i].rect.x - this->_flyDestPoints[i].x) > FLOAT_EPSILON ||
            fabsf(this->_cardViews[i].rect.y - this->_flyDestPoints[i].y) > FLOAT_EPSILON)
        {
            this->_animationTimesInSeconds[i] += GetFrameTime(); /* Track how long the animation has been going. */

            /* Remember where the card was before this frame. It's needed for comparison. */
            const Vector2 prevPosition = { /* x: */ this->_cardViews[i].rect.x, /* y: */ this->_cardViews[i].rect.y };

            /* Smoothly move the card towards its destination. */
            this->_cardViews[i].Translate(this->_flyVelocities[i] * GetFrameTime(), 0.0f);

            /* If the card passed the destination point on either axis or the animation has taken too long. */
            /* (The sign of the substraction will differ if value is now less than or greater than the previous.) */
            if (Sign(this->_flyDestPoints[i].x - this->_cardViews[i].rect.x) !=
                     Sign(this->_flyDestPoints[i].x - prevPosition.x) ||
                Sign(this->_flyDestPoints[i].y - this->_cardViews[i].rect.y) !=
                     Sign(this->_flyDestPoints[i].y - prevPosition.y) ||
                this->_animationTimesInSeconds[i] >= 2.0f * CARD_FLY_IN_OUT_DURATION_IN_SECONDS)
            {
                this->_cardViews[i].Move(this->_flyDestPoints[i].x, this->_flyDestPoints[i].y);

                /* If the card flew off-screen. In other words, if it was deselected. */
                if (!CheckCollisionRecs(RectangleiToRectangle(gRenderParams.screenRect), this->_cardViews[i].rect))
                    this->_cardViews[i].SetId(-1); /* Invalidate this card. */

                if (this->_numSelected >= 5) /* If the card that just flew in was the fifth of five. */
                {
                    /* Move to the confirmation state where we ask the user "ARE YOU SURE?". */
                    this->_SetState(CARDS_PREGAME_STATE_CONFIRMATION);
                }
            }
        }

        if (IsValidCardId(this->_cardViews[i].id))
            this->_cardViews[i].Draw();
    }

    switch (this->_state)
    {
    case CARDS_PREGAME_STATE_SELECTION: /* The user is selecting five cards from the player's deck. */
        this->_deck.Draw();
        if (!this->_isDemo && /* If not in demonstration (tutorial) mode. */
            this->_numSelected == 0) /* If no cards have been selected yet, or all cards have been deselected. */
        {
            this->_speechBubble.Draw(); /* "SELECT CARDS" to give the user instructions. */
        }
    break;

    case CARDS_PREGAME_STATE_CONFIRMATION: /* Confirm the user is sure about the selected cards. */
        if (!this->_isDemo) /* If not in demonstration (tutorial) mode. */
        {
            this->_rules.Draw(); /* Draw the current rules as a reminder of what will apply in-game. */
            this->_speechBubble.Draw(); /* "ARE YOU SURE?" is shown. */
        }
    break;

    case CARDS_PREGAME_STATE_EXIT: /* The user is being asked to quit now before beginning the card game. */
        if (!this->_isDemo) /* If not in demonstration (tutorial) mode. */
        {
            this->_rules.Draw(); /* Draw the current rules for the would-be game. It's helpful context. */
            this->_speechBubble.Draw(); /* "EXIT?" is shown. */
        }
    break;

    default: break;
    }
}

void PregameSubscreen::Load(const Map& map, const Camera2D& camera)
{
    this->_deck.Load();
    this->_speechBubble.Load();
    this->_rules.Load();

    /* Create a region for the selected cards to be displayed in. Cards will be added to this region as the player */
    /* selects them, lined up horizontally with some spacing between them. As with other card game subscreens, this */
    /* region is defined in the cards room map and should be copied if loading it succeeded (it always should). */
    Rectanglei cardsRect, deckRect; /* Output parameters. */
    if (map.TryGetCanvasByName(CANVAS_CARDS_PREGAME_TABLE, &cardsRect) &&
        map.TryGetCanvasByName(CANVAS_CARDS_DECK, &deckRect))
    {
        /* If the pre-game table canvas was successefully found in the map. */

        /* Map the canvases from world coordinates to screen coordinates. Without this, they would be very small. */
        cardsRect = GetWorldToScreen2DReci(cardsRect, camera);
        deckRect  = GetWorldToScreen2DReci(deckRect,  camera);

        /* Position and size the decks of cards. */
        this->_deck.Move(deckRect.x, deckRect.y);
        this->_deck.Resize(deckRect.width, deckRect.height);

        const float y = (float)GetRectTopEdgeYi(cardsRect);
        float x       = (float)GetRectLeftEdgeXi(cardsRect);
        for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
        {
            /* Calculate the destination point (position) the card view of this index would be placed at if selected. */
            this->_cardDests[i] = {/* x: */ x, /* y: */ y};
            /* Resize the card view that will eventually be moved to the above point. */
            this->_cardViews[i].Resize((float)cardsRect.width / 5.0f, (float)cardsRect.height);
            x += this->_cardViews[i].rect.width; /* Increment 'x' so it's at the next card's position. */
        }
    }
    else /* If either of the pre-game canvases could not be found in the map. */
    {
        /* Force the screen to idle. We'll transition out of this screen once the alert is dismissed. */
        this->_SetState(CARDS_PREGAME_STATE_NONE);
        TraceLog(LOG_ERROR, "DD: The \"%s\" and/or \"%s\" canvases was/were not found in the cards room map (\"%s\")",
            CANVAS_CARDS_PREGAME_TABLE, CANVAS_CARDS_DECK, map.name.c_str());
        Alert(GetString("FAILED TO LOAD NECESSARY RESOURCES FROM MAP: ") + map.name,
            [this](void) { this->_TransitionToSubscreen(SUBSCREEN_EXIT); });
    }
}

void PregameSubscreen::Enter(bool isDemo)
{
    this->Subscreen::Enter(isDemo);

    /* Populate the deck with cards, deselect and selected cards, and update the rules. */
    this->_Reset(gCardParams.deck);
    /* Change to the card selection state, allowing the user to choose cards from the deck. */
    this->_SetState(CARDS_PREGAME_STATE_SELECTION);


    if (isDemo) /* If entering demonstration (tutorial) mode. */
    {
        /* Unfocus controls. They will not be receiving input and we don't want them drawing input prompts. */
        this->_deck.SetFocus(false);
        this->_speechBubble.SetFocus(false);
    }
}

void PregameSubscreen::Exit(void)
{
    this->_SetState(CARDS_PREGAME_STATE_NONE); /* Return the subscreen to a do-nothing state. */

    this->Subscreen::Exit();
}

void PregameSubscreen::SelectCard(int id)
{
    const int index = this->_numSelected;

    if (!IsValidCardId(id)) /* If the selected ID is not one of the 100+ valid IDs. */
        TraceLog(LOG_WARNING, "DD: Tried to select a card with an invalid card ID (%d)", id);
    else if (index < 0 || index >= 5)
        TraceLog(LOG_WARNING, "DD: Tried to select a card as impossible index %d", index);
    else if (IsValidCardId(this->_cardViews[index].id)) /* If this index is already occupied with a card. */
        TraceLog(LOG_WARNING, "DD: Tried to select a card as non-empty index %d", index);
    else if (this->_deck.TryRemove(id, 1)) /* If a single copy was successfully removed from the deck widget. */
    {
        /* All checks have passed, and there's one less copy of the card in the deck widget. */
        this->_numSelected += 1; /* Add one to the count of selected cards. */

        /* The card views can display any card. We want this one to display the card with the given ID.*/
        this->_cardViews[index].SetId(id);
        /* Explicitly make the card player-owned and face up. */
        this->_cardViews[index].isPlayerOwned = true;
        this->_cardViews[index].isFaceUp      = true;

        /* Set the card's destination, animations or not. The card will be smoothly translated towards this point if */
        /* the card's posoition, its top-left corner, doesn't match. */
        this->_flyDestPoints[index] = this->_cardDests[index];

        if (gConfig.areAnimationsEnabled) /* If animations are enabled. */
        {
            /* Position the card view just off-screen. This is the position it will fly in from. The Y component will */
            /* match the destination meaning the card's movement will be just on the X axis. */
            this->_cardViews[index].Move(GetRectRightEdgeXi(gRenderParams.screenRect), this->_cardDests[index].y);
            /* Calculate the velocity needed to finish the animation within the constant duration. */
            this->_flyVelocities[index] = Subscreen::_GetFlyVelocity(this->_cardViews[index].rect.x,
                this->_flyDestPoints[index].x);
            /* Reset the timer for this index. It will be used to ensure the fly-out animation ends. */
            this->_animationTimesInSeconds[index] = 0.0f;
        }
        else /* If animations are NOT enabled. */
        {
            /* Immediately position the card at its destination on the table. */
            this->_cardViews[index].Move(this->_cardDests[index].x, this->_cardDests[index].y);

            if (this->_numSelected >= 5) /* If the card selected now was the fifth of five. */
            {
                /* Move to the confirmation state where we ask the user "ARE YOU SURE?". */
                this->_SetState(CARDS_PREGAME_STATE_CONFIRMATION);
            }
        }
    }
}

void PregameSubscreen::_SetState(int state)
{
    if (state < CARDS_PREGAME_STATE_NONE || state > CARDS_PREGAME_STATE_EXIT)
    {
        TraceLog(LOG_WARNING, "DD: Tried to enter non-existent pre-game state %d", state);
        return;
    }

    this->_speechBubble.Clear();
    switch (state)
    {
    case CARDS_PREGAME_STATE_NONE:
        this->isPaused = true;
        this->_deck.SetFocus(false);
        this->_speechBubble.SetFocus(false);
        this->_speechBubble.Clear();
        this->_speechBubble.onExit = nullptr;
    break;

    case CARDS_PREGAME_STATE_SELECTION:
        this->isPaused = false;
        this->_deck.SetFocus(true); /* Focused. */
        this->_speechBubble.onExit = nullptr; /* The speech bubble is just visual now. No need for an exit response. */
        this->_speechBubble.Orient(true);
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue(GetString("SELECT CARDS"));
        this->_speechBubble.SetFocus(false);
    break;

    case CARDS_PREGAME_STATE_CONFIRMATION:
        this->isPaused = true;
        this->_deck.SetFocus(false);
        this->_speechBubble.SetFocus(true); /* Focused. */
        this->_speechBubble.onExit = [this](void)
        {
            /* Return focus to the deck so the user can continue selecting cards. */
            this->_SetState(CARDS_PREGAME_STATE_SELECTION);
            /* Deselect the last card selected under the assumption that this is the only one the user is */
            /* second-guessing. */
            this->_DeselectCard();
        };
        this->_speechBubble.Orient(true);
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue(GetString("ARE YOU SURE?"));
        this->_speechBubble.AddOption(GetString("YES"), [this](void)
        {
            /* Assign the parameters that the card game screen will need as soon as it loads. */
            for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
                gCardParams.playerCardIds[i] = this->_cardViews[i].id;
            /* Unless the user did something clever to trick this program, the global card parameters are now */
            /* correctly set up for a card game with the rules and opponent's cards. But the in-game subscreen will */
            /* still do checks. */

            this->_TransitionToSubscreen(SUBSCREEN_INGAME);
        });
        this->_speechBubble.AddOption(GetString("NO"), [this](void)
        {
            if (this->_speechBubble.onExit) /* Null check. */
                this->_speechBubble.onExit();
        });
    break;

    case CARDS_PREGAME_STATE_EXIT:
        this->isPaused = true;
        this->_deck.SetFocus(false);
        this->_speechBubble.SetFocus(true);
        PlayFocusSound();
        this->_speechBubble.onExit = [this](void)
        {
            /* Return focus to the deck so the user can continue selecting cards. */
            this->_SetState(CARDS_PREGAME_STATE_SELECTION);
        };
        this->_speechBubble.Orient(true);
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue(GetString("EXIT?"));
        this->_speechBubble.AddOption(GetString("YES"), [this](void)
        {
            /* Drop what we were doing here and exit the cards screen altogether. */
            this->_TransitionToSubscreen(SUBSCREEN_EXIT);
        });
        this->_speechBubble.AddOption(GetString("NO"), [this](void)
        {
            if (this->_speechBubble.onExit) /* Null check. */
                this->_speechBubble.onExit();
        });
    break;
    }

    this->_state = state;
    ResetInputTimer(); /* Make sure input prompts disappear immediately. */
}

void PregameSubscreen::_Reset(const int deck[NUM_CARDS])
{
    /* Remove any cards that may have been selected previously. */
    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
        this->_cardViews[i].SetId(-1);
    this->_numSelected = 0;

    this->_deck.SetDeck(deck); /* Update the counts of cards in the deck based on the counts in this save. */

    /* Populate the key-value pairs dedicated to the rules with said rules in order to show which are enabled and */
    /* which are not. */
    this->_rules.Set(Subscreen::_GetRulesPairs(gCardParams));
    this->_rules.Autosize();
    /* Place the rules in the bottom-left. */
    this->_rules.Move(GetRectLeftEdgeXi(gRenderParams.uiRect),
        GetRectBottomEdgeYi(gRenderParams.uiRect) - this->_rules.rect.height);
}

void PregameSubscreen::_DeselectCard(void)
{
    if (this->_numSelected < 1) /* Sort-of bounds check. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to deselect a card while none were selected");
        return;
    }

    const int index = this->_numSelected - 1;
    if (IsValidCardId(this->_cardViews[index].id)) /* If this index is not empty. */
    {
        /* Return the deselected card to the deck. */
        this->_deck.Add(this->_cardViews[index].id, 1);

        if (gConfig.areAnimationsEnabled) /* If animations are enabled. */
        {
            /* The card view will begin wherever it is now, probably one of the destination points calculated when */
            /* the screen loaded. So, start by calculating the destination somewhere off-screen. */
            this->_flyDestPoints[index] =
            {
                /* x: */ (float)GetRectRightEdgeXi(gRenderParams.screenRect),
                /* y: */ this->_flyDestPoints[index].y
            };
            /* Calculate the velocity needed to finish the animation within the constant duration. */
            this->_flyVelocities[index] = Subscreen::_GetFlyVelocity(this->_cardViews[index].rect.x,
                this->_flyDestPoints[index].x);
            /* Reset the animation stopwatch for this index. It will ensure the fly-out animation ends. */
            this->_animationTimesInSeconds[index] = 0.0f;
        }
        else /* If animations are disabled. */
        {
            /* Immediately invalidate the card view and move it off-screen. */
            this->_cardViews[index].SetId(-1);
            this->_cardViews[index].Move((float)GetRectRightEdgeXi(gRenderParams.screenRect), 0.0f);
        }

        this->_numSelected -= 1;
    }
}

void PregameSubscreen::_OnDeckExit(void)
{
    if (this->_numSelected <= 0) /* If no card has been selected yet or all past selects have been undone. */
        this->_SetState(CARDS_PREGAME_STATE_EXIT); /* Ask the user "EXIT?" with"YES" and "NO" options. */
    else /* If the user is opting to deselect the last card selected. */
        this->_DeselectCard(); /* Deselect a single card, the last one to be selected. */
}

void PregameSubscreen::_OnDeckSelect(int id)
{
    /* If the ID is valid (a bounds check) and the deck has at least one copy of the card with this ID. */
    if (IsValidCardId(id) && this->_deck.GetCount(id) > 0)
        this->SelectCard(id);
}
