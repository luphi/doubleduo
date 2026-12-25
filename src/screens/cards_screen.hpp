/**
 * @file cards_screen.hpp
 * @brief Declaration of the cards screen.
 */

#ifndef _CARDS_SCREEN_HPP_
#define _CARDS_SCREEN_HPP_

#include <functional> /* std::function */

using std::function;

#include "raylib.h"

#include "card.hpp"
#include "cutscene.hpp"
#include "ingame_subscreen.hpp"
#include "input.hpp"
#include "map.hpp"
#include "postgame_subscreen.hpp"
#include "pregame_subscreen.hpp"
#include "screen.hpp"

/**
 * @brief The cards screen where card games take place.
 * 
 * @details This screen is primarily just a manager of its three subscreens:
 * Pre-game: The player selects five cards to use during the upcoming game.
 * In-game: The player and opponent take turns choosing cards from their hands and placing them in the 3x3 board.
 * Post-game: The winner selects a card to take from the loser.
 */
class CardsScreen : public Screen, public ICutsceneControllableCards
{
public:
    /** @brief Default constructor. */
    CardsScreen(void);

    /***** Functions derived from the parent Screen class. *****/

    /** @copydoc Screen::Step() */
    void Step(void) override;

    /** @copydoc Screen::Respond(Input) */
    void Respond(const Input& input) override;

    /** @copydoc Screen::DrawLoRes() */
    void DrawLoRes(void) override;

    /** @copydoc Screen::DrawHiRes() */
    void DrawHiRes(void) override;

    /** @copydoc Screen::Load() */
    void Load(void) override;

    /** @copydoc Screen::Unload() */
    void Unload(void) override;

    /** @copydoc Screen::Enter(int) */
    void Enter(int fromScreenId) override;

    /** @copydoc ScreenExit(int) */
    void Exit(int toScreenId) override;

    /** @copydoc Screen::GetTransition() */
    int GetTransition(void) override;

    /***** Cutscene interface. *****/

    void SetSubscreen(int id, function<void(void)> onDone) override;
    void SelectCard(int id) override;
    void ResetGame(void) override;
    void AnimateAvatar(int participant) override;
    void PlayCard(int index, int participant, const Vector2i& slot, function<void(void)> onDone) override;
    void TakeCard(int index, int participant, function<void(void)> onDone) override;

private:
    int _state; /**< Current state within the screen. Affects input response and what's drawn. */
    int _control; /**< Current control that input is passed to. */
    int _subscreenId; /**< ID of the subscreen that this parent screen is managing. */
    Camera2D _camera; /**< 2D camera used to pan from one subscreen to another. */
    PregameSubscreen _pregameSubscreen; /**< Instance of the pre-game subscreen where the player chooses cards. */
    IngameSubscreen _ingameSubscreen; /**< Instance of the in-game subscreen where the actual game happens. */
    PostgameSubscreen _postgameSubscreen; /**< Instance of the post-game subscreen where cards are taken. */
    Vector2 _cameraTargets[3]; /**< (X, Y) targets for the camera's focus. Each is the center of a subscreen. */
    CutsceneControl _cutscene; /**< Plays out a series of scripted events. Takes control away from the user, mostly. */
    InputPrompt _inputPrompt; /**< Suggests subscreen-based inputs for things like cancelling the game, forfeitting,
                                   skipping, and opening the developer menu (if enabled). */
    Map _map; /**< Model of the cards room map. Tells us where to draw the cards, scores, and other things. */
    MapView _mapView; /**< Visual representation of the map. Effectively this screen's background. */
    Vector2 _panTarget; /**< (X, Y) position the camera will pan to. */
    Vector2 _panVelocity; /**< Velocities, in pixels per second, the camera should pan to a subscreen at. */
    function<void(void)> _onPanDone; /**< Function called when the camera has finished panning. */
    Menu _devMenu; /**< Menu with developer features. Can switch between subscreens arbitrarily. */

    /**
     * @brief Jumps to one of the three card game states: pre-game, in-game, or post-game.
     * @param subscreenId ID of one of the three subscreens.
     * @param onDone [Optional] Delegate to be run once the subscreen has been set, immediately or after an animation.
     * @param isDemo [Optional] Flag indicating if the subscreen should operate in a demonstration mode. Demonstration
     * mode disables some operations for the purpose of a tutorial.
     * @param isDev [Optional] If `true`, indicates the subscreen is being set as part of a development test causing the
     * subscreen to be configured with randomized values (e.g. random cards in the deck).
     */
    void _SetSubscreen(int subscreenId, function<void(void)> onDone = nullptr, bool isDemo = false, bool isDev = false);

    /**
     * @brief Attempts to choose cards for the player at random.
     *
     * @details Tries to select cards at random from the global save object and assign them to the global card
     * parameters for use in a card game. To be used when the random rule is enabled. In practice, this would only fail
     * if the player has less than five cards on hand.
     *
     * @return `true` if card IDs were successfully assigned to the global card parameters, `false` if not.
     */
    bool _TryAssignPlayerHandAtRandom(void);

    /* Developer menu callbacks */
    void _OnToggleOpenClicked(void);
    void _OnToggleSameClicked(void);
    void _OnToggleSameWallClicked(void);
    void _OnTogglePlusClicked(void);
    void _OnToggleComboClicked(void);
    void _OnToggleElementalClicked(void);
    void _OnCycleDifficultyClicked(void);
};

#endif /* _CARDS_SCREEN_HPP_ */
