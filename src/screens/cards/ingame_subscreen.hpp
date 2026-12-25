/**
 * @file ingame_subscreen.hpp
 * @brief Declaration of the in-game subscreen.
 */

#ifndef _INGAME_SUBSCREEN_HPP_
#define _INGAME_SUBSCREEN_HPP_

#include <functional> /* std::function */

using std::function;

#include "raylib.h"

#include "card.hpp"
#include "input.hpp"
#include "map.hpp"
#include "screen.hpp"
#include "ui.hpp"
#include "subscreen.hpp"

/**
 * @brief Subscreen responsible for the in-game phase where the two participants take turns playing cards on the board.
 */
class IngameSubscreen : public Subscreen
{
public:
    /** @brief Default constructor. */
    IngameSubscreen(void);

    /** @copydoc Subscreen::Step() */
    void Step(void) override;

    /** @copydoc Subscreen::Respond(Input) */
    void Respond(const Input& input) override;

    /** @copydoc Subscreen::Draw() */
    void Draw(void) override;

    /** @copydoc Subscreen::Load(const Map&, const Camera2d&) */
    void Load(const Map& map, const Camera2D& camera) override;

    /** @copydoc Subscreen::Enter(bool) */
    void Enter(bool isDemo) override;

    /** @copydoc Subscreen::Exit() */
    void Exit(void) override;

    /**
     * @brief Resets the game by removing cards from the board and returning the scores to 5/5.
     *
     * @details Returns the state of the game to the beginning. This means removing all cards from the table, setting
     * both scores to five, repopulating both hands, updating the key-value dialog that shows the rules, and assigning
     * elements to board slots. This does not begin either turn nor the coin flip animation.
     */
    void Reset(void);

    /**
     * @brief Enables the walk animation of one of the two avatars, or neither.
     * @param participant Code indicating which avatar should be animated: player, opponent, or neither.
     */
    void AnimateAvatar(int participant);

    /**
     * @brief Plays a card from one of the two decks onto the board.
     * @param index Index in the hand of the card to be played.
     * @param participant Code indicating if the card to play should be taken from the player's hand or the opponent's.
     * @param slot Slots in the table at which to play the card.
     * @param onDone Function to call once the play has finished. Called after the animation(s) has completed or with
     * this call if animations are disabled.
     */
    void PlayCard(int index, int participant, const Vector2i& slot, function<void(void)> onDone);

private:
    int _state; /**< Current state within the subscreen. Affects input response and what's drawn. */
    int _turn; /**< Code indicating which participant, player or opponent, is taking their turn. */
    float _opponentThinkingTimeInSeconds; /**< Time, in seconds, the opponent has spent "thinking." */
    CardBoardWidget _board; /**< 3x3 board where cards are placed and where the rules are applied. */
    VerticalCardHandWidget _opponentHand; /**< The oppoent's hand of cards that it may play on the board. */
    VerticalCardHandWidget _playerHand; /**< The player's hand of cards that he/she may play on the board. */
    NonPlayerCharacter _opponentAvatar; /**< Model of the opponent. Placed near its deck, walks to show its turn. */
    Character _playerAvatar; /**< Model of the player. Placed near his/her deck, walks to show his/her turn. */
    CharacterView _opponentAvatarView; /**< Visual representation of the opponent. */
    CharacterView _playerAvatarView; /**< Visual representation of the player. */
    Label _opponentScoreLabel; /**< Shows the opponent's current score. Value taken from the global card parmaeters. */
    Label _playerScoreLabel; /**< Shows the player's current score. Value taken from the global card parameters. */
    bool _isForfeitBubbleShown; /**< `true` when the "FORFEIT?" speech bubble should be drawn. */
    SpeechBubble _speechBubble; /**< Speech bubble that may ask the user if he/she wants to forfeit. */
    KeyValuePairs _rules; /**< Shows which card rules are enabled and disabled. Shown with the "FORFEIT?" bubble. */
    int _playerHandIndex; /**< Index in the player's hand chosen foor his or her current turn. */
    int _opponentHandIndex; /**< Index in the opponent's hand chosen for its current turn. */
    Vector2i _opponentBoardSlot; /**< Slot on the board chosen for its current turn. */
    float _animationTimeInSeconds; /**< Elapsed time, in seconds, of the current animation. */
    int _flyOutState; /**< Current state of a card fly-out animation. */
    float _coinOriginY; /**< Initial Y position of the coin. It will be offset from here while animating. */
    float _coinWaveOmega; /**< Angular frequency of the sine wave ("omega") used during a coin flip animation. */
    CoinView _coinView; /**< Animated coin graphic. Used to imply the first move is chosen at random. */
    Billboard _winLoseDrawBillboard; /**< Shows "YOU WIN" or "YOU LOSE" or "DRAW" at the end of a game. */
    CardView _flyCardView; /**< Card view used to show cards flying out from a hand to the board. */
    Vector2i _flyBoardSlot; /**< Slot in the board that the fly-out card will ultimately be placed in. */
    Vector2 _flyDestPoint; /**< (X, Y) position the fly-out card is smoothly moving to. */
    float _flyVelocity; /**< Y-axis velocity, in pixels per second, the fly-out card moves at. */
    CardResult _turnResult; /**< Results of the most recent turn by either participant. */
    function<void(void)> _onPlayDone; /**< Function called in two cases: when the fly-out animation finishes and when
                                           the flip animation finishes. */

    /**
     * @brief Enters the given state and configures this subscreen appropriately.
     * @param state The state to enter.
     */
    void _SetState(int state);

    /**
     * @brief Function called when a slot in the board is selected by the user as part of the player's turn.
     * @param slot Column and row of the slot that was selected.
     */
    void _OnBoardSelect(const Vector2i& slot);

    /**
     * @brief Interrupts the current in-game state to show a speech bubble asking the user if he/she wants to forfeit.
     */
    void _ShowForfeitBubble(void);

    /** @brief Begins an animation in which a rotating coin is shown to imply a random first turn is being chosen. */
    void _BeginCoinFlipAnimation(void);

    /**
     * @brief Shows the given card smoothly move off-screen then to a slot in the board.
     * @param card Reference to the card that will fly in and out.
     * @param slot The destination slot in the board that the card will fly to.
     */
    void _BeginFlyoutAnimation(const CardView& card, const Vector2i& slot);

    /** @brief Shows "YOU WIN" or "YOU LOSE" or "DRAW" for a little while. */
    void _BeginWinLoseDrawPause(void);

    /**
     * @brief Transitions to the state in which the user selects a slot in the board as part of the player's turn.
     * @param index Index of the card in the player's hand selected for play.
     */
    void _BeginBoardState(int index);

    /** @brief Transitions to the state in which the opponent chooses a card and where to play it. */
    void _BeginOpponentState(void);

    /** @brief Begins the player's turn or opponent's turn, depending on which was randomly chosen to go first. */
    void _BeginFirstTurn(void);

    /**
     * @brief Updates scores and either begins the next turn or ends the game, if the board is full.
     * @param result Results of the most recent turn.
     * @param wasPlayerTurn `true` if the now-completed turn was the player's, `false` if it was the opponent's.
     */
    void _EndTurn(const CardResult& result, bool wasPlayerTurn);

    /**
     * @brief Begins a game, or round, by choosing the first turn and proceeding to the coin flip or said first turn.
     */
    void _BeginGame(void);

    /**
     * @brief Ends the round andd, potentially, the game.
     *
     * @details Checks the results of the round to determine if there was a winner or if the round was a draw. If there
     * is a winner, the screen transitions to the post-game subscreen. For a draw, two things may happen: 1) The Sudden
     * Death rule will force a follow-up round or 2) the game will return to the overworld screen without a card taken.
     */
    void _EndRound(void);

    /**
     * @brief Function called when background simulations of the opponent's possible plays have finished.
     * @param handIndex Index in the hand that was chosen for the opponent's turn.
     * @param slot Slot in the board that was chosen for the opponent's turn.
     */
    void _OnSimulatePlaysDone(int handIndex, const Vector2i& slot);
};

#endif /* _INGAME_SUBSCREEN_HPP_ */
