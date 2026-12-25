/**
 * @file fast_travel.cpp
 * @brief Implementation of the fast travel dialog.
 */

#include "fast_travel.hpp"

#include <string> /* std::string */

using std::string;

#include "raylib.h"

#include "character.hpp"
#include "common.hpp"
#include "constants.hpp"
#include "filesystem.hpp"
#include "globals.hpp"
#include "input.hpp"
#include "locale.hpp"
#include "save.hpp"
#include "ui.hpp"

static Texture2D sFastTravelTexture = TEXTURE2D_INIT; /**< Texture with various fast travel graphics in it. */

void LoadFastTravel(void)
{
    sFastTravelTexture = LoadTexture(PathAppend(GetUiDirectory(), FAST_TRAVEL_TEXTURE_FILE_NAME).c_str());

    if (IsTextureValid(sFastTravelTexture)) /* If the texture was successfully loaded. */
    {
        /* Apply repeat texture wrapping. This texture is an atlas with one of the graphics in it being water. It's */
        /* drawn with a sort-of animation where the water graphic is shifted back and forth a couple pixels, */
        /* resembling waves. Texture wrapping is set for the sake of this animation. */
        SetTextureWrap(sFastTravelTexture, TEXTURE_WRAP_REPEAT);
    }
}

void UnloadFastTravel(void)
{
    UnloadTexture(sFastTravelTexture);
}

/** @brief Codes for destinations selectable in the fast travel dialog. Correspond to specific maps. */
enum
{
    FAST_TRAVEL_TARGET_NONE = 0, /**< Lack of a target. */
    FAST_TRAVEL_TARGET_HALL, /**< First floor (1F) of the hall. More specifically, the directory in the center. */
    FAST_TRAVEL_TARGET_INFIRMARY, /**< Infirmary. */
    FAST_TRAVEL_TARGET_QUAD, /**< Quad. */
    FAST_TRAVEL_TARGET_CAFETERIA, /**< Cafeteria. */
    FAST_TRAVEL_TARGET_DORMITORY, /**< Dormitory. */
    FAST_TRAVEL_TARGET_PARKING, /**< Parking lot. */
    FAST_TRAVEL_TARGET_TRAINING, /* Training center. */
    FAST_TRAVEL_TARGET_LIBRARY, /**< Library. */
    FAST_TRAVEL_TARGET_FRONT_GATE, /**< Front gate. Only fast travel-able  after a certain main quest chapter. */
    FAST_TRAVEL_TARGET_LENGTH /**< Length of this enumeration. */
};

FastTravelDialog::FastTravelDialog(void) : Widget()
{
    this->onExit = nullptr;
    this->onSelect = nullptr;
    this->_target = FAST_TRAVEL_TARGET_NONE;
    this->_target = FAST_TRAVEL_TARGET_HALL;
    this->_drawTimeInSeconds = 0.0f;
    this->_innerRect = RECTANGLE_INIT;

    this->_label.hAlignment = H_ALIGNMENT_LEFT;
    this->_label.vAlignment = V_ALIGNMENT_CENTER;

    this->inputPrompt.Add(INPUT_PROMPT_FLAG_UP | INPUT_PROMPT_FLAG_DOWN, GetString("MOVE"));
    this->inputPrompt.Add(INPUT_PROMPT_FLAG_ACTION, GetString("SELECT"));

    this->_character.textureIndex = PLAYER_CHARACTER_TEXTURE_INDEX;
}

bool FastTravelDialog::Respond(const Input& input)
{
    const int previousTarget = this->_target;
    int target = this->_target;
    bool isConsumed = false;
    bool isCanceled = false;

    switch (input.action)
    {
    case INPUT_BUTTON_DOWN:
        switch (input.button)
        {
        case VIRTUAL_BUTTON_UP:
            target += 1; /* Increment to the next target. Order comes from the enumeration values. */

            /* If the target would be the front gate but the player doesn't have permission to travel there yet. */
            if (target == FAST_TRAVEL_TARGET_FRONT_GATE && gSave.chapter < CHAPTER_RECEPTION_PERMISSION)
                target += 1; /* Increment one more time to skip over the front gate. */

            if (target >= FAST_TRAVEL_TARGET_LENGTH) /* If we incremented past the last target. */
                target = FAST_TRAVEL_TARGET_HALL; /* Wrap around to the first target. */
        break;

        case VIRTUAL_BUTTON_DOWN:
            target -= 1; /* Decrement to the previous target. Order comes from the enumeration values. */

            if (target <= FAST_TRAVEL_TARGET_NONE) /* If we decremented past the first target. */
                target = FAST_TRAVEL_TARGET_FRONT_GATE; /* Wrap around to the last target. */

            /* If the target would be the front gate but the player doesn't have permission to travel there yet. */
            if (target == FAST_TRAVEL_TARGET_FRONT_GATE && gSave.chapter < CHAPTER_RECEPTION_PERMISSION)
                target -= 1; /* Decrement one more time to skip over the front gate. */
        break;

        case VIRTUAL_BUTTON_ACTION:
            if (target >= FAST_TRAVEL_TARGET_HALL && target < FAST_TRAVEL_TARGET_LENGTH)
                this->_OnSelect();
        break;
        case VIRTUAL_BUTTON_CANCEL:
            isCanceled = true;
        break;
        default: break;
        }
    break;

    case INPUT_MOUSE_HOVER:
    case INPUT_MOUSE_LEFT_DOWN:
    {
        const int collisionTarget = this->_CheckCollisionLandmarks(input.position);
        if (collisionTarget != FAST_TRAVEL_TARGET_NONE)
        {
            if (input.action == INPUT_MOUSE_HOVER)
                target = collisionTarget;
            else if (input.action == INPUT_MOUSE_LEFT_DOWN)
                this->_OnSelect();
        }
    }
    break;

    case INPUT_MOUSE_RIGHT_DOWN:
        isCanceled = true;
    break;

    default: break;
    }

    if (target != previousTarget)
    {
        this->_target = target;
        this->_UpdateLabelAndCursor();
    }

    if (isCanceled && this->onExit)
        this->onExit();

    return isConsumed || isCanceled;
}

void FastTravelDialog::Load(void)
{
    this->Widget::Load();

    this->_label.Load();
}

void FastTravelDialog::Draw(void)
{
    /* Track the draw time in order to animate the water. */
    this->_drawTimeInSeconds += GetFrameTime();
    if (this->_drawTimeInSeconds >= 2.0f * FAST_TRAVEL_MAP_WATER_FRAME_TIME_IN_SECONDS)
        this->_drawTimeInSeconds -= 2.0f * FAST_TRAVEL_MAP_WATER_FRAME_TIME_IN_SECONDS;

    /* Dim the screen outside the map. */
    DrawRectangleRec(RectangleiToRectangle(this->rect), Fade(BLACK, 2.0f / 3.0f));

    /* Draw a solid color as a base for the map. */
    if (gConfig.isLightTheme)
        DrawRectangleRec(this->_innerRect, WHITE);
    else
        DrawRectangleRec(this->_innerRect, COLOR_GB_BLACK);

    /*** Draw the four layers of the fast travel map: water, land, routes, and landmarks, in that order. ***/

    /* Get a source rectangle for the water and translate it a couple pixels if in the latter half of the animation. */
    /* Note that this texture had repeat wrapping set at load. */
    Rectangle waterSourceRect = FAST_TRAVEL_WATER_SOURCE_RECT; /* Unmodified. Used during the former half. */
    if (this->_drawTimeInSeconds >= FAST_TRAVEL_MAP_WATER_FRAME_TIME_IN_SECONDS) /* If in the latter half. */
        waterSourceRect.x += 2; /* Translate the source slightly to show something similar to waves. */

    /* Draw the water. */
    if (gConfig.isLightTheme)
    {
        DrawTexturePro(sFastTravelTexture, waterSourceRect, this->_innerRect, VECTOR2_INIT, 0.0f,
            COLOR_SECONDARY_LIGHT);
    }
    else
        DrawTexturePro(sFastTravelTexture, waterSourceRect, this->_innerRect, VECTOR2_INIT, 0.0f, COLOR_SECONDARY_DARK);


    /* Draw the land. */
    if (gConfig.isLightTheme)
    {
        DrawTexturePro(sFastTravelTexture, FAST_TRAVEL_LAND_SOURCE_RECT, this->_innerRect, VECTOR2_INIT, 0.0f,
            COLOR_SECONDARY_LIGHT);
    }
    else
    {
        DrawTexturePro(sFastTravelTexture, FAST_TRAVEL_LAND_SOURCE_RECT, this->_innerRect, VECTOR2_INIT, 0.0f,
            COLOR_SECONDARY_DARK);
    }


    /* Draw the routes. */
    if (gConfig.isLightTheme)
    {
        DrawTexturePro(sFastTravelTexture, FAST_TRAVEL_ROUTES_SOURCE_RECT, this->_innerRect, VECTOR2_INIT, 0.0f,
            WHITE);
    }
    else
    {
        DrawTexturePro(sFastTravelTexture, FAST_TRAVEL_ROUTES_SOURCE_RECT, this->_innerRect, VECTOR2_INIT, 0.0f,
            COLOR_GB_BLACK);
    }

    /* Draw the landmarks. */
    DrawTexturePro(sFastTravelTexture, FAST_TRAVEL_LANDMARKS_SOURCE_RECT, this->_innerRect, VECTOR2_INIT, 0.0f, WHITE);

    this->_characterView.Draw();
    this->_label.Draw();

    this->Widget::Draw();
}

void FastTravelDialog::Move(int /* x */, int /* y */)
{
    /* Denied. This dialog must be positioned and sized automatically. */
}

void FastTravelDialog::Translate(int /* dx */, int /* dy */)
{
    /* Denied. This dialog must be positioned and sized automatically. */
}

void FastTravelDialog::Resize(int /* width */, int /* height */)
{
    /* Denied. This dialog must be positioned and sized automatically. */
}

void FastTravelDialog::Reset(const string& origin)
{
    /* Determine the origin, meaning the player's current location that it would be travelling from, based on the */
    /* name of the map its currently in. */
    if (origin == MAP_1F_HALL_NAME)
        this->_origin = FAST_TRAVEL_TARGET_HALL;
    else if (origin == MAP_INFIRMARY_NAME || origin == MAP_INFIRMARY_ROOM_NORTHEAST ||
        origin == MAP_INFIRMARY_ROOM_NORTHWEST)
    {
        this->_origin = FAST_TRAVEL_TARGET_INFIRMARY;
    }
    else if (origin == MAP_QUAD_NAME)
        this->_origin = FAST_TRAVEL_TARGET_QUAD;
    else if (origin == MAP_CAFETERIA_NAME)
        this->_origin = FAST_TRAVEL_TARGET_CAFETERIA;
    else if (origin == MAP_DORMITORY_NAME || origin == MAP_DORMITORY_ROOM_NORTHEAST_NAME ||
        origin == MAP_DORMITORY_ROOM_NORTHWEST_NAME || origin == MAP_DORMITORY_SECRET_NAME)
    {
        this->_origin = FAST_TRAVEL_TARGET_DORMITORY;
    }
    else if (origin == MAP_PARKING_NAME)
        this->_origin = FAST_TRAVEL_TARGET_PARKING;
    else if (origin == MAP_TRAINING_NAME || origin == MAP_TRAINING_DECK_NAME)
        this->_origin = FAST_TRAVEL_TARGET_TRAINING;
    else if (origin == MAP_LIBRARY_NAME)
        this->_origin = FAST_TRAVEL_TARGET_LIBRARY;
    else if (origin == MAP_FRONT_GATE_NAME)
        this->_origin = FAST_TRAVEL_TARGET_FRONT_GATE;
    else
        this->_origin = FAST_TRAVEL_TARGET_NONE;

    /* Set the initial target, and cursor's position, to the origin if possible. Fall back to the 1F hall if not. */
    this->_target = this->_origin != FAST_TRAVEL_TARGET_NONE ? this->_origin : FAST_TRAVEL_TARGET_HALL;

    this->_UpdateLabelAndCursor();
}

void FastTravelDialog::_OnSelect(void)
{
    if (this->_target == this->_origin) /* If the user selected the player's current location as a destination. */
    {
        if (this->onExit) /* If there's an "on exit" callback. */
            this->onExit();
        return;
    }

    string mapName = "";
    switch (this->_target)
    {
    /* Fast travel to the first-floor hall really isn't necessary. It would just be an in-place teleport. */
    case FAST_TRAVEL_TARGET_HALL:       mapName = MAP_1F_HALL_NAME;    break;
    case FAST_TRAVEL_TARGET_INFIRMARY:  mapName = MAP_INFIRMARY_NAME;  break;
    case FAST_TRAVEL_TARGET_QUAD:       mapName = MAP_QUAD_NAME;       break;
    case FAST_TRAVEL_TARGET_CAFETERIA:  mapName = MAP_CAFETERIA_NAME;  break;
    case FAST_TRAVEL_TARGET_DORMITORY:  mapName = MAP_DORMITORY_NAME;  break;
    case FAST_TRAVEL_TARGET_PARKING:    mapName = MAP_PARKING_NAME;    break;
    case FAST_TRAVEL_TARGET_TRAINING:   mapName = MAP_TRAINING_NAME;   break;
    case FAST_TRAVEL_TARGET_LIBRARY:    mapName = MAP_LIBRARY_NAME;    break;
    case FAST_TRAVEL_TARGET_FRONT_GATE: mapName = MAP_FRONT_GATE_NAME; break;
    default: break;
    }

    if (!mapName.empty() && this->onSelect) /* If a map was selected and there's an "on select" callback. */
        this->onSelect(mapName); /* Call it and pass it the name of the selected map. */
}

void FastTravelDialog::_UpdateLabelAndCursor(void)
{
    Rectangle landmarkRect = RECTANGLE_INIT;
    string labelText = "";
    switch (this->_target)
    {
    case FAST_TRAVEL_TARGET_NONE:
        /* Nothing to do here. The default values assigned above will work just fine. */
    break;
    case FAST_TRAVEL_TARGET_HALL:
        landmarkRect = FAST_TRAVEL_HALL_DEST_RECT;
        labelText = "TO HALL";
    break;
    case FAST_TRAVEL_TARGET_FRONT_GATE:
        landmarkRect = FAST_TRAVEL_FRONT_GATE_DEST_RECT;
        labelText = "TO FRONT GATE";
    break;
    case FAST_TRAVEL_TARGET_LIBRARY:
        landmarkRect = FAST_TRAVEL_LIBRARY_DEST_RECT;
        labelText = "TO LIBRARY";
    break;
    case FAST_TRAVEL_TARGET_TRAINING:
        landmarkRect = FAST_TRAVEL_TRAINING_DEST_RECT;
        labelText = "TO TRAINING CENTER";
    break;
    case FAST_TRAVEL_TARGET_PARKING:
        landmarkRect = FAST_TRAVEL_PARKING_DEST_RECT;
        labelText = "TO PARKING";
    break;
    case FAST_TRAVEL_TARGET_DORMITORY:
        landmarkRect = FAST_TRAVEL_DORMITORY_DEST_RECT;
        labelText = "TO DORMITORY";
    break;
    case FAST_TRAVEL_TARGET_CAFETERIA:
        landmarkRect = FAST_TRAVEL_CAFETERIA_DEST_RECT;
        labelText = "TO CAFETERIA";
    break;
    case FAST_TRAVEL_TARGET_QUAD:
        landmarkRect = FAST_TRAVEL_QUAD_DEST_RECT;
        labelText = "TO QUAD";
    break;
    case FAST_TRAVEL_TARGET_INFIRMARY:
        landmarkRect = FAST_TRAVEL_INFIRMARY_DEST_RECT;
        labelText = "TO INFIRMARY";
    break;
    default:
        /* Should be impossible. Just in case, log this and quit now before making any changes. */
        TraceLog(LOG_WARNING, "DD: Failed to update fast travel cursor due to an unrecognized target (%d)",
            this->_target);
        return;
    }

    /* Maximize the dialog so its size matches the UI rectangle. */
    this->View::Move(gRenderParams.uiRect.x, gRenderParams.uiRect.y);
    this->View::Resize(gRenderParams.uiRect.width, gRenderParams.uiRect.height);

    /* Calculate the rectangle the textures will be drawn to. This will be centered in the screen and have a size */
    /* equal to the textures. */
    const Rectanglei texturesDestRect =
    {
        /* x: */ GetRectCenterXi(gRenderParams.uiRect) - (LO_RES_WIDTH_IN_PIXELS / 2),
        /* y: */ GetRectCenterYi(gRenderParams.uiRect) - (LO_RES_HEIGHT_IN_PIXELS / 2),
        /* Note: For width and height, the land texture is used but they all have the same dimensions. */
        /* width: */ LO_RES_WIDTH_IN_PIXELS,
        /* height: */ LO_RES_HEIGHT_IN_PIXELS
    };
    this->_innerRect = RectangleiToRectangle(texturesDestRect); /* Get a floating-point rectangle for draw functions. */

    /* Set the dimensions of the player character used as the on-map cursor. The standard dimensions work just fine. */
    this->_character.rect.width  = (float)CHARACTER_FRAME_WIDTH_IN_PIXELS;
    this->_character.rect.height = (float)CHARACTER_FRAME_HEIGHT_IN_PIXELS;

    /* Move the sort-of cursor, a view of the player character, so that it's centered over the landmark. */
    this->_character.rect.x = GetRectLeftEdgeX(this->_innerRect) + GetRectCenterX(landmarkRect) -
        (this->_character.rect.width / 2.0f);
    this->_character.rect.y = GetRectTopEdgeY(this->_innerRect) + GetRectCenterY(landmarkRect) -
        (this->_character.rect.height / 2.0f);
    /* Update the text displayed above the map with the name of this landmark (e.g. "TO FRONT GATE"). */
    this->_label.Set(GetString(labelText));
    /* Size and position the label so that it is at the top-left of the dialog. */
    this->_label.Autosize();
    this->_label.Move(GetRectLeftEdgeXi(texturesDestRect) + PADDING_IN_PIXELS, GetRectTopEdgeYi(texturesDestRect));

    /* Set 'state' to "walk" if the fast travel target is some location other than the player's current location. */
    this->_character.state = this->_target != this->_origin ? CHARACTER_STATE_WALK : CHARACTER_STATE_IDLE;
    /* Sync the view with the model. If the model is walking, the view will do its walking animation. */
    this->_characterView.Sync(this->_character);

    this->_MoveInputPromptCommon(); /* Size and position the input suggestions. */
}

int FastTravelDialog::_CheckCollisionLandmarks(const Vector2i& point)
{
    /* Get an adjusted mouse position that is translated by an amount equal to the map's position. In other words, */
    /* an adjust mouse click at (24, 48) corresponds to pixel (24, 48) in the texture regardless of where its drawn. */
    const Vector2 relativePoint =
    {
        /* x: */ (float)point.x - this->_innerRect.x,
        /* y: */ (float)point.y - this->_innerRect.y
    };

    /* Determine the last target to check for a collision with. This just means we'll exclude the front gate if the */
    /* player doesn't yet have permission to go there. */
    const int lastTarget = gSave.chapter < CHAPTER_RECEPTION_PERMISSION ? FAST_TRAVEL_TARGET_LIBRARY :
                                                                          FAST_TRAVEL_TARGET_FRONT_GATE;
    /* Loop through the possible targets to check each for a collision with the mouse. */
    for (int target = FAST_TRAVEL_TARGET_HALL; target <= lastTarget; target++)
    {
        /* Get the rectangle we'll be comparing the mouse to. The target's destination rectangle (where the landmark */
        /* graphic is drawn to) is used as a base. We're going to modify it after this. */
        Rectangle rect = RECTANGLE_INIT;
        switch (target)
        {
        case FAST_TRAVEL_TARGET_HALL:       rect = FAST_TRAVEL_HALL_DEST_RECT;       break;
        case FAST_TRAVEL_TARGET_INFIRMARY:  rect = FAST_TRAVEL_INFIRMARY_DEST_RECT;  break;
        case FAST_TRAVEL_TARGET_QUAD:       rect = FAST_TRAVEL_QUAD_DEST_RECT;       break;
        case FAST_TRAVEL_TARGET_CAFETERIA:  rect = FAST_TRAVEL_CAFETERIA_DEST_RECT;  break;
        case FAST_TRAVEL_TARGET_DORMITORY:  rect = FAST_TRAVEL_DORMITORY_DEST_RECT;  break;
        case FAST_TRAVEL_TARGET_PARKING:    rect = FAST_TRAVEL_PARKING_DEST_RECT;    break;
        case FAST_TRAVEL_TARGET_TRAINING:   rect = FAST_TRAVEL_TRAINING_DEST_RECT;   break;
        case FAST_TRAVEL_TARGET_LIBRARY:    rect = FAST_TRAVEL_LIBRARY_DEST_RECT;    break;
        case FAST_TRAVEL_TARGET_FRONT_GATE: rect = FAST_TRAVEL_FRONT_GATE_DEST_RECT; break;
        }

        const int originlWidth = rect.width;
        const int originHeight = rect.height;
        rect.width  *= 2;
        rect.height *= 2;
        rect.x -= originlWidth / 2;
        rect.y -= originHeight / 2;

        /* Perform the collision check using the relative mouse position and the relative, enlarged rectangle. */
        if (CheckCollisionPointRec(relativePoint, rect))
            return target;
    }

    /* If we haven't already returned, the position doesn't collide with any targets. Return the "none" code. */
    return FAST_TRAVEL_TARGET_NONE;
}
