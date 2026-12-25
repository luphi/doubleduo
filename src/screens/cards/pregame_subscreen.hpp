/**
 * @file pregame_subscreen.hpp
 * @brief Declaration of the pre-game subscreen.
 */

#ifndef _PREGAME_SUBSCREEN_HPP_
#define _PREGAME_SUBSCREEN_HPP_

#include "raylib.h"

#include "card.hpp"
#include "input.hpp"
#include "map.hpp"
#include "subscreen.hpp"
#include "ui.hpp"

/** @brief Subscreen responsible for the pre-game phase where the player chooses five cards to play with. */
class PregameSubscreen : public Subscreen
{
public:
    /** @brief Default constructor. */
    PregameSubscreen(void);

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
     * @brief Add a single copy of the given card ID to be available to the player in an upcoming card game.
     * @param id ID of the card to add to the player's hand.
     */
    void SelectCard(int id);

private:
    int _state; /**< Current state within the subscreen. Affects input response and what's drawn. */
    CardDeckWidget _deck; /**< Lists the cards owned by the player. The sole control. */
    SpeechBubble _speechBubble; /**< Displays "SELECT CARDS" instructions or asks "ARE YOU SURE?" or "EXIT?". */
    Vector2 _cardDests[5]; /**< Positions for the selected cards. Cards are placed here once selected. */
    CardView _cardViews[5]; /**< Cards the player has selected for the upcoming game. */
    int _numSelected; /**< The 0+ number of cards currently selected. */
    KeyValuePairs _rules; /**< Displays the on/off status of rules when "ARE YOU SURE?" or "EXIT?" is asked. */
    Vector2 _flyDestPoints[5]; /**< (X, Y) positions cards will fly to when selected. */
    float _flyVelocities[5]; /**< X-axis velocities, in pixels per second, that selected cards fly in at. */
    float _animationTimesInSeconds[5]; /**< Tracks the time, in seconds, cards have been flying about. */

    /**
     * @brief Enters the given state and configures this subscreen appropriately.
     * @param state The state to enter.
     */
    void _SetState(int state);

    /**
     * @brief Returns the subscreen to a state where no cards are selected.
     * @param deck An array whose indices are [0, NUM_CARDS - 1] card IDs and whose values are counts.
     */
    void _Reset(const int deck[NUM_CARDS]);

    /** @brief Reverses the selection of the last card selected and adds it back to the deck widget. */
    void _DeselectCard(void);

    /** @brief Function called on the deck's "on exit" event. Deselects a card or asks the user to exit the screen. */
    void _OnDeckExit(void);

    /**
     * @brief Function called when a card is selected within the deck.
     * @param id ID of the card the user selected to be used in the upcoming game.
     */
    void _OnDeckSelect(int id);
};

#endif /* _PREGAME_SUBSCREEN_HPP_ */
