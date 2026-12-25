/**
 * @file postgame_subscreen.hpp
 * @brief Declaration of the post-game subscreen.
 */

#ifndef _POSTGAME_SUBSCREEN_HPP_
#define _POSTGAME_SUBSCREEN_HPP_

#include <functional> /* std::function */

using std::function;

#include "raylib.h"

#include "card.hpp"
#include "input.hpp"
#include "map.hpp"
#include "subscreen.hpp"
#include "ui.hpp"

/** @brief Subscreen responsible for the post-game phase where the winner takes a card from the loser. */
class PostgameSubscreen : public Subscreen
{
public:
    /** @brief Default constructor. */
    PostgameSubscreen(void);

    /** @copydoc Subscreen::Respond(Input) */
    void Respond(const Input& input) override;

    /** @copydoc Subscreen::Draw() */
    void Draw(void) override;

    /** @copydoc Subscreen::Load(const Map&, const Camera2D&) */
    void Load(const Map& map, const Camera2D& camera) override;

    /** @copydoc Subscreen::Enter(bool) */
    void Enter(bool isDemo) override;

    /** @copydoc Subscreen::Exit() */
    void Exit(void) override;

    /**
     * @brief Take a card from one of the hands and display it.
     * @param index Index in the hand of the card to take.
     * @param participant Code indicating if the card to take should be taken from the player's hand or the opponent's.
     * @param onDone Function to call once the card has finished displaying.
     */
    void TakeCard(int index, int participant, function<void(void)> onDone);

private:
    int _state; /**< Current state within the subscreen. Affects input response and what's drawn. */
    HorizontalCardHandWidget _opponentHand; /**< Cards held by the opponent at the end of the game. */
    HorizontalCardHandWidget _playerHand; /**< Cards held by the player at the end of the game. */
    SpeechBubble _speechBubble; /**< Displays messages like "CHOOSE A CARD YOU WANT" and "CARD WON". */
    Billboard _billboard; /**< May display messages like "ONE-OF-A-KIND" when the player is choosing cards. */
    bool _isBillboardDrawn; /**< `true` if the "ONE-OF-A-KIND" billboard should be shown. */
    CardView _cardView; /**< Shows the card taken by the winner. Used for the fly out animation and final display. */
    float _drawTimeInSeconds; /**< Counts the time taken during a few animation, or similar, states. */
    float _selectionDelayPerIndexInSeconds; /**< Time in seconds spent hovering over a single index. */
    int _opponentSelectedIndex; /**< Index in the player's hand that the opponent chose to take. */
    int _flyOutState; /**< State within a state. Separates the fly out animation state into a few child states. */
    Vector2 _flyDestPoint; /**< (X,Y) point that the card is currently flying to. */
    float _flyVelocity; /**< Y-axis velocity, in pixels per second, that the card flies at. */
    function<void(void)> _onTakeDone; /**< Function to call when a take animation has finished. */

    /**
     * @brief Enters the given state and configures this subscreen appropriately.
     * @param state The state to enter.
     */
    void _SetState(int state);

    /**
     * @brief Resets the subscreen by populating the player and opponent hands with the cards in the  card parameters.
     */
    void _Reset(void);

    /**
     * @brief Begins selection of the card to take by the winner.
     *
     * @details Begins of one the participants card selection processes. If the player won, the user will be given
     * control of the opponent's hand so he/sh can select a card. If the opponent won, it will choose the card with the
     * greatest ID (and, therefore, greatest total ranks).
     */
    void _BeginCardSelection(void);

    /**
     * @brief Shows the cursor move in steps to the card the opponent has chosen to take from the player.
     * @param index Index in the player's hand of the card the opponent has chosen to take.
     */
    void _BeginOpponentCardSelectionAnimation(int index);

    /**
     * @brief Shows the given card's change in ownership.
     * @param cardView Reference to the card, taken from one of the hands, that will change ownership.
     */
    void _BeginFlipAnimation(const CardView& cardView);

    /**
     * @brief Shows the given card smoothly move off-screen then centered and enlarged on-screen.
     * @param cardView Reference to the card that will fly in and out.
     */
    void _BeginFlyoutAnimation(const CardView& cardView);

    /**
     * @brief Begins showing the taken card centered and enlarged while showing "CARD WON" or "CARD LOST".
     * @param cardView Refernence to the card that was taken and will be shown for a bit.
     */
    void _BeginCardDisplay(const CardView& cardView);

    /**
     * @brief Applies the taking of a card by adding or removing a copy from the player's deck.
     * @param id ID of the card that was taken. A copy of it is added if the player won, a copy is removed if not.
     */
    void _EndTake(int id);

    /**
     * @brief Called when the cursor hovers over a new index in the opponent's hand. May or may not display a billboard.
     * @param index Index in the opponent's hand, in the [0, 4] range, the cursor is now hovering over.
     */
    void _OnHovered(int index);
};

#endif /* _POSTGAME_SUBSCREEN_HPP_ */
