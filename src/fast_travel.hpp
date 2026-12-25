/**
 * @file fast_travel.hpp
 * @brief Declarations of the fast travel dialog.
 */

#ifndef _FAST_TRAVEL_HPP_
#define _FAST_TRAVEL_HPP_

#include <functional> /* std::function */
#include <string> /* std::string */

using std::function;
using std::string;

#include "raylib.h"

#include "character.hpp"
#include "common.hpp"
#include "input.hpp"
#include "ui.hpp"

/** @brief Load fast travel graphics. To be called when the program is starting up. Requires an OpenGL context. */
extern void LoadFastTravel(void);

/** @brief Unload fast travel graphics. To be called when the program is shutting down. Requires an OpenGL context. */
extern void UnloadFastTravel(void);

/** @brief Shows a map with selectable destination a player may teleport to. */
class FastTravelDialog : public Widget
{
public:
    function<void(void)> onExit; /**< Function to call when the user wants to leave the fast travel dialog. */
    function<void(string)> onSelect; /**< Function to call when a teleport destination has been selected. */

    /** @brief Default constructor. */
    FastTravelDialog(void);

    /** @copydoc Control::Respond(Input) */
    bool Respond(const Input& input) override;

    /** @copydoc View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, intt) */
    void Translate(int dx, int dy) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

    /**
     * @brief Returns the dialog to an initial state where the cursor (player) is placed over its current location.
     *
     * @details Returns the dialog to a state in which the cursor, a view of the player, begins at its current location
     * or the nearest landmark. (For example, if currently in the path between the infirmary and 1F hall, the player is
     * initially placed at the infirmary.) This also has the effect of disabling the cursor's (player's) walk animation
     * while hovering over this origin.
     *
     * @param origin The name (e.g. "1f_hall.tmx") of the map the player is currently in.
     */
    void Reset(const string& origin);

private:
    int _origin; /**< Current location, or the closest landmark, the player is fast travelling from. */
    int _target; /**< Destination the cursor (player) is hovering over and may teleport to. */
    float _drawTimeInSeconds; /**< Timer used for an animation. */
    Rectangle _innerRect; /**< Region within the screen with a constant aspect ratio for this dialog. */
    Label _label; /**< Shows text like "TO LIBRARY" in the top-left of the dialog. Changes based on target. */
    Character _character; /**< The model feeding the character view. */
    CharacterView _characterView; /**< One of two cursors. Drawn on top of landmarks to indicate destination. */

    /** @brief Function called when a target/destination is selected. */
    void _OnSelect(void);

    /** @brief Places the player (cursor) over the current target and updates the "TO ____" label. */
    void _UpdateLabelAndCursor(void);

    /**
     * @brief Checks for a collision between the given mouse position and a landmark in the map.
     * @param point The mouse position.
     * @return Target enum value that the mouse is hovering over, or the "none" value if not colliding with any.
     */
    int _CheckCollisionLandmarks(const Vector2i& point);
};

#endif /* _FAST_TRAVEL_HPP_ */
