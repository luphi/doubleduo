/**
 * @file card.cpp
 * @brief Implementation of card models, views, and logic involved in a card game.
 */

#include "card.hpp"

#include <set> /* std::set */
#include <string> /* std::string */
#include <vector> /* std::vector */

using std::set;
using std::string;
using std::vector;

#include "raylib.h"

#include "audio.hpp"
#include "character.hpp"
#include "common.hpp"
#include "constants.hpp"
#include "filesystem.hpp"
#include "globals.hpp"
#include "locale.hpp"
#include "save.hpp"
#include "ui.hpp"

static Texture2D sBackTexture = TEXTURE2D_INIT; /**< Texture showing the back side of a card. */
static Rectangle sCardBackSourceRect = RECTANGLE_INIT; /**< Source rectangle for the back side of a card. */
static Texture2D sCoinTexture = TEXTURE2D_INIT; /**< Texture with the coin sprite sheet. */
static Texture2D sDecorationsTexture = TEXTURE2D_INIT; /**< Texture with decorations drawn on cards (e.g. elements). */
static RenderTexture2D sFrontsRenderTexture = RENDERTEXTURE2D_INIT; /**< Texture containing the front side of cards. */

void LoadCards(void)
{
    /* Load card-related textures from disk. */
    sCoinTexture = LoadTexture(PathAppend(GetCardsDirectory(), COIN_TEXTURE_FILE_NAME).c_str());
    sDecorationsTexture = LoadTexture(PathAppend(GetCardsDirectory(), CARD_DECORATIONS_TEXTUE_FILE_NAME).c_str());

    /* Use bilinear resizing for the decorations texture. It's relatively high-res and benefits from it. */
    SetTextureFilter(sDecorationsTexture, TEXTURE_FILTER_BILINEAR);

    /* Generate the back (reverse side of a card) and ranks textures programatically. These textures are small enough */
    /* that this is reasonable and allows cards to be (mostly) drawable even if no assets are found on disk. To see */
    /* what these look like, visually, open back.xcvf and ranks.xcf in the "dev" assets. */
    const Color w = WHITE; /* 'w' for "white." */
    const Color t = BLANK; /* 't' for "transparent." */
    Color backData[] =
    {
        w, w, w, w, w, w, w, w, w, w, w, w,
        w, w, w, t, t, t, t, t, t, w, w, w,
        w, w, t, t, t, t, t, t, t, t, w, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, t, t, t, t, t, t, t, t, t, t, w,
        w, w, t, t, t, t, t, t, t, t, w, w,
        w, w, w, t, t, t, t, t, t, w, w, w,
        w, w, w, w, w, w, w, w, w, w, w, w
    };
    Color ranksData[] =
    {
        /* 1. */
        t, w, w, t,
        t, t, w, t,
        t, t, w, t,
        t, t, w, t,
        t, t, w, t,
        /* 2. */
        w, w, w, w,
        t, t, t, w,
        w, w, w, w,
        w, t, t, t,
        w, w, w, w,
        /* 3. */
        w, w, w, w,
        t, t, t, w,
        t, w, w, w,
        t, t, t, w,
        w, w, w, w,
        /* 4. */
        w, t, t, w,
        w, t, t, w,
        w, w, w, w,
        t, t, t, w,
        t, t, t, w,
        /* 5. */
        w, w, w, w,
        w, t, t, t,
        w, w, w, w,
        t, t, t, w,
        w, w, w, w,
        /* 6. */
        w, w, w, w,
        w, t, t, t,
        w, w, w, w,
        w, t, t, w,
        w, w, w, w,
        /* 7. */
        w, w, w, w,
        t, t, t, w,
        t, t, t, w,
        t, t, t, w,
        t, t, t, w,
        /* 8. */
        w, w, w, w,
        w, t, t, w,
        w, w, w, w,
        w, t, t, w,
        w, w, w, w,
        /* 9. */
        w, w, w, w,
        w, t, t, w,
        w, w, w, w,
        t, t, t, w,
        w, w, w, w,
        /* A. */
        t, w, w, t,
        w, t, t, w,
        w, w, w, w,
        w, t, t, w,
        w, t, t, w
    };
    const Image backImage =
    {
        /* data: */ backData,
        /* width: */ CARD_WIDTH_IN_PIXELS, /* 12 pixels wide. */
        /* height: */ CARD_HEIGHT_IN_PIXELS, /* 19 pixel tall. */
        /* mipmaps: */ 1,
        /* format: */ PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 /* Typical RGBA. */
    };
    const Image ranksImage =
    {
        /* data: */ ranksData,
        /* width: */ CARD_RANK_WIDTH_IN_PIXELS, /* Four pixels wide. */
        /* height: */ CARD_RANK_HEIGHT_IN_PIXELS * 10, /* Five pixels per rank * 10 ranks = 50 pixels tall. */
        /* mipmaps: */ 1,
        /* format: */ PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 /* Typical RGBA. */
    };
    sBackTexture = LoadTextureFromImage(backImage);
    sCardBackSourceRect = 
    {
        /* x: */ 0.0f,
        /* y: */ 0.0f,
        /* width: */ (float)sBackTexture.width,
        /* height: */ (float)sBackTexture.height
    };
    /* The ranks are only needed when rendering the cards so this one is a local variable. */
    const Texture2D ranksTexture = LoadTextureFromImage(ranksImage);

    /* Create a render texture that will be the source texture for all cards. When face up, anyway. */
    sFrontsRenderTexture  = LoadRenderTexture(CARD_WIDTH_IN_PIXELS * 5, /* Fives column per row. */
        CARD_HEIGHT_IN_PIXELS * NUM_CARDS / 5); /* N rows where N = # of cards / 5. */

    /* Draw each card to the render texture twice, once for the player and once for the opponent. */
    BeginTextureMode(sFrontsRenderTexture);
    {
        /* For each card ID, render the card to the render texture. */
        for (int id = 0; id < NUM_CARDS; id++)
        {
            const Rectangle destRect = /* Destination rectangle reprsenting the full card. */
            {
                /* x: */ (float)(CARD_WIDTH_IN_PIXELS * (id % 5)), /* Column = id mod 5. */
                /* y: */ (float)(CARD_HEIGHT_IN_PIXELS * (id / 5)), /* Row = id div 5. */
                /* width: */ (float)CARD_WIDTH_IN_PIXELS,
                /* height: */ (float)CARD_HEIGHT_IN_PIXELS
            };

            /* Construct the card from the ID. This is needed to know the ranks, element, etc. drawn below. */
            const Card card(id);

            /* Draw the ranks. */
            Rectangle rankSourceRects[4] = {RECTANGLE_INIT, RECTANGLE_INIT, RECTANGLE_INIT, RECTANGLE_INIT};
            Rectangle rankDestRects[4]   = {RECTANGLE_INIT, RECTANGLE_INIT, RECTANGLE_INIT, RECTANGLE_INIT};
            /* The ranks are arranged like: */
            /*   ---------------------------   */
            /*   |                         |   */
            /*   |           NNN           |   */
            /*   |           NNN           |   */
            /*   |           NNN           |   */
            /*   |                         |   */
            /*   |      WWW       EEE      |   */
            /*   |      WWW       EEE      |   */
            /*   |      WWW       EEE      |   */
            /*   |                         |   */
            /*   |           SSS           |   */
            /*   |           SSS           |   */
            /*   |           SSS           |   */
            /*   |                         |   */
            /*   ---------------------------   */
            /* Ranks are all the same size and positioned with a scheme: centered on one axis and positioned with */
            /* a constant padding from the nearest edge. So, for example, the west rank is vertically centered */
            /* and positioned relative to the west edge of the card. */

            const float rankWidth  = (float)CARD_RANK_WIDTH_IN_PIXELS;
            const float rankHeight = (float)CARD_RANK_HEIGHT_IN_PIXELS;
            const float paddingH   = (float)CARD_RANK_HORIZONTAL_PADDING_IN_PIXELS;
            const float paddingV   = (float)CARD_RANK_VERTICAL_PADDING_IN_PIXELS;
            /* South: */
            rankDestRects[DIRECTION_SOUTH].x = GetRectCenterX(destRect) - (rankWidth / 2.0f);
            rankDestRects[DIRECTION_SOUTH].y = GetRectBottomEdgeY(destRect) - paddingV - rankHeight;
            /* East: */
            rankDestRects[DIRECTION_EAST].x  = GetRectRightEdgeX(destRect) - paddingH - rankWidth;
            rankDestRects[DIRECTION_EAST].y  = GetRectCenterY(destRect) - (rankHeight / 2.0f);
            /* North: */
            rankDestRects[DIRECTION_NORTH].x = GetRectCenterX(destRect) - (rankWidth / 2.0f);
            rankDestRects[DIRECTION_NORTH].y = GetRectTopEdgeY(destRect) + paddingV;
            /* West: */
            rankDestRects[DIRECTION_WEST].x  = GetRectLeftEdgeX(destRect) + paddingH;
            rankDestRects[DIRECTION_WEST].y  = GetRectCenterY(destRect) - (rankHeight / 2.0f);

            /* Calculate the source rectangles for the ranks and draw them. */
            for (int i = 0; i < 4; i++)
            {
                rankDestRects[i].width = rankWidth;
                rankDestRects[i].height = rankHeight;

                /* Ranks are in a single texture. The texture has this format: */
                /*   1 2 3 4 5 6 7 8 9 A   */
                rankSourceRects[i].width  = (float)CARD_RANK_WIDTH_IN_PIXELS;
                rankSourceRects[i].height = (float)CARD_RANK_HEIGHT_IN_PIXELS;
                rankSourceRects[i].x = 0.0f;
                rankSourceRects[i].y = (float)((card.ranks[i] - 1) * CARD_RANK_HEIGHT_IN_PIXELS);

                DrawTexturePro(ranksTexture, rankSourceRects[i], rankDestRects[i], VECTOR2_INIT, 0.0f, WHITE);
            }
        }
    }
    EndTextureMode();

    UnloadTexture(ranksTexture);
    /* Normally, UnloadImage() would be called on an image. However, the ranks image and data here are allocated on */
    /* the stack and will be safely freed when this function exits. */
}

void UnloadCards(void)
{
    UnloadTexture(sBackTexture);
    UnloadTexture(sCoinTexture);
    UnloadTexture(sDecorationsTexture);
    UnloadRenderTexture(sFrontsRenderTexture);
}

bool IsValidCardId(int id)
{
    return id >= 0 && id < NUM_CARDS; /* Card IDs begin at zero and continue to <number of cards> - 1. */
}

bool IsUniqueCardId(int id)
{
    /* The three highest levels contain purely unique cards. Cards of lower levels can have any number of copies with */
    /* one exception: #47. */
    return (id >= 7 * NUM_CARDS_PER_LEVEL && id < NUM_CARDS) || id == 47;
}

bool IsOpenEnabled(int ruleFlags)
{
    return ruleFlags & CARD_RULE_BIT_FLAG_OPEN;
}

bool IsSameEnabled(int ruleFlags)
{
    return ruleFlags & CARD_RULE_BIT_FLAG_SAME;
}

bool IsSameWallEnabled(int ruleFlags)
{
    return ruleFlags & CARD_RULE_BIT_FLAG_SAME_WALL;
}

bool IsSuddenDeathEnabled(int ruleFlags)
{
    return ruleFlags & CARD_RULE_BIT_FLAG_SUDDEN_DEATH;
}

bool IsRandomEnabled(int ruleFlags)
{
    return ruleFlags & CARD_RULE_BIT_FLAG_RANDOM;
}

bool IsPlusEnabled(int ruleFlags)
{
    return ruleFlags & CARD_RULE_BIT_FLAG_PLUS;
}

bool IsComboEnabled(int ruleFlags)
{
    return ruleFlags & CARD_RULE_BIT_FLAG_COMBO;
}

bool IsElementalEnabled(int ruleFlags)
{
    return ruleFlags & CARD_RULE_BIT_FLAG_ELEMENTAL;
}

Card::Card(void) : Card(-1)
{
}

Card::Card(int id)
{
    this->isPlayerOwned = true;

    this->SetId(id); /* Assign zero or invalid values to all other properties. */
}

void Card::SetId(int id)
{
    if (!IsValidCardId(id)) /* If the ID is not one of the valid 110 IDs. */
    {
        /* Give this model values that are equivalent to zero or "none." */
        this->id = -1;
        this->level = 0;
        this->ranks[DIRECTION_SOUTH] = 0;
        this->ranks[DIRECTION_EAST]  = 0;
        this->ranks[DIRECTION_NORTH] = 0;
        this->ranks[DIRECTION_WEST]  = 0;
        this->element = CARD_ELEMENT_NONE;
        return;
    }

    this->id = id;

    /* IDs 0-10 are level 1, 11-21 are level 2, 22-32 are level 3, etc. so integer division of the cards ID / 11 */
    /* results in the level - 1. So, level = (card ID / 11) + 1. */
    this->level = (id / NUM_CARDS_PER_LEVEL) + 1;

    /* Set the four rank values from knowing the card's ID. */
    /* Note: Index numbers are used in place of direction enum values below for the sake of formatting. */
    /*       0 = DIRECTION_SOUTH, 1 = DIRECTION_EAST, 2 = DIRECTION_NORTH, 3 = DIRECTION_WEST.          */
    switch (id)
    {
    /***** Level 1: *****/
    case 0:   this->ranks[0] = 1,  this->ranks[1] = 4,  this->ranks[2] = 1,  this->ranks[3] = 5;  break;
    case 1:   this->ranks[0] = 1,  this->ranks[1] = 1,  this->ranks[2] = 5,  this->ranks[3] = 3;  break;
    case 2:   this->ranks[0] = 3,  this->ranks[1] = 3,  this->ranks[2] = 1,  this->ranks[3] = 5;  break;
    case 3:   this->ranks[0] = 1,  this->ranks[1] = 1,  this->ranks[2] = 6,  this->ranks[3] = 2;  break;
    case 4:   this->ranks[0] = 1,  this->ranks[1] = 3,  this->ranks[2] = 2,  this->ranks[3] = 5;  break;
    case 5:   this->ranks[0] = 4,  this->ranks[1] = 1,  this->ranks[2] = 2,  this->ranks[3] = 4;  break;
    case 6:   this->ranks[0] = 4,  this->ranks[1] = 5,  this->ranks[2] = 1,  this->ranks[3] = 1;  break;
    case 7:   this->ranks[0] = 2,  this->ranks[1] = 5,  this->ranks[2] = 3,  this->ranks[3] = 1;  break;
    case 8:   this->ranks[0] = 6,  this->ranks[1] = 1,  this->ranks[2] = 2,  this->ranks[3] = 1;  break;
    case 9:   this->ranks[0] = 3,  this->ranks[1] = 2,  this->ranks[2] = 4,  this->ranks[3] = 4;  break;
    case 10:  this->ranks[0] = 2,  this->ranks[1] = 1,  this->ranks[2] = 2,  this->ranks[3] = 6;  break;

    /***** Level 2: *****/
    case 11:  this->ranks[0] = 3,  this->ranks[1] = 1,  this->ranks[2] = 7,  this->ranks[3] = 1;  break;
    case 12:  this->ranks[0] = 2,  this->ranks[1] = 2,  this->ranks[2] = 6,  this->ranks[3] = 3;  break;
    case 13:  this->ranks[0] = 3,  this->ranks[1] = 3,  this->ranks[2] = 5,  this->ranks[3] = 4;  break;
    case 14:  this->ranks[0] = 4,  this->ranks[1] = 1,  this->ranks[2] = 6,  this->ranks[3] = 3;  break;
    case 15:  this->ranks[0] = 5,  this->ranks[1] = 4,  this->ranks[2] = 3,  this->ranks[3] = 3;  break;
    case 16:  this->ranks[0] = 2,  this->ranks[1] = 3,  this->ranks[2] = 5,  this->ranks[3] = 5;  break;
    case 17:  this->ranks[0] = 3,  this->ranks[1] = 1,  this->ranks[2] = 5,  this->ranks[3] = 5;  break;
    case 18:  this->ranks[0] = 5,  this->ranks[1] = 2,  this->ranks[2] = 5,  this->ranks[3] = 2;  break;
    case 19:  this->ranks[0] = 5,  this->ranks[1] = 4,  this->ranks[2] = 4,  this->ranks[3] = 2;  break;
    case 20:  this->ranks[0] = 1,  this->ranks[1] = 2,  this->ranks[2] = 3,  this->ranks[3] = 7;  break;
    case 21:  this->ranks[0] = 5,  this->ranks[1] = 2,  this->ranks[2] = 5,  this->ranks[3] = 3;  break;

    /***** Level 3: *****/
    case 22:  this->ranks[0] = 3,  this->ranks[1] = 6,  this->ranks[2] = 6,  this->ranks[3] = 2;  break;
    case 23:  this->ranks[0] = 1,  this->ranks[1] = 3,  this->ranks[2] = 6,  this->ranks[3] = 6;  break;
    case 24:  this->ranks[0] = 5,  this->ranks[1] = 5,  this->ranks[2] = 3,  this->ranks[3] = 5;  break;
    case 25:  this->ranks[0] = 1,  this->ranks[1] = 5,  this->ranks[2] = 7,  this->ranks[3] = 3;  break;
    case 26:  this->ranks[0] = 5,  this->ranks[1] = 1,  this->ranks[2] = 7,  this->ranks[3] = 3;  break;
    case 27:  this->ranks[0] = 3,  this->ranks[1] = 6,  this->ranks[2] = 5,  this->ranks[3] = 3;  break;
    case 28:  this->ranks[0] = 2,  this->ranks[1] = 6,  this->ranks[2] = 5,  this->ranks[3] = 4;  break;
    case 29:  this->ranks[0] = 7,  this->ranks[1] = 4,  this->ranks[2] = 4,  this->ranks[3] = 2;  break;
    case 30:  this->ranks[0] = 6,  this->ranks[1] = 2,  this->ranks[2] = 6,  this->ranks[3] = 3;  break;
    case 31:  this->ranks[0] = 4,  this->ranks[1] = 6,  this->ranks[2] = 3,  this->ranks[3] = 4;  break;
    case 32:  this->ranks[0] = 3,  this->ranks[1] = 2,  this->ranks[2] = 7,  this->ranks[3] = 5;  break;

    /***** Level 4: *****/
    case 33:  this->ranks[0] = 6,  this->ranks[1] = 3,  this->ranks[2] = 2,  this->ranks[3] = 7;  break;
    case 34:  this->ranks[0] = 4,  this->ranks[1] = 5,  this->ranks[2] = 6,  this->ranks[3] = 5;  break;
    case 35:  this->ranks[0] = 2,  this->ranks[1] = 6,  this->ranks[2] = 4,  this->ranks[3] = 7;  break;
    case 36:  this->ranks[0] = 6,  this->ranks[1] = 7,  this->ranks[2] = 2,  this->ranks[3] = 3;  break;
    case 37:  this->ranks[0] = 4,  this->ranks[1] = 6,  this->ranks[2] = 1,  this->ranks[3] = 7;  break;
    case 38:  this->ranks[0] = 1,  this->ranks[1] = 3,  this->ranks[2] = 7,  this->ranks[3] = 6;  break;
    case 39:  this->ranks[0] = 4,  this->ranks[1] = 4,  this->ranks[2] = 7,  this->ranks[3] = 4;  break;
    case 40:  this->ranks[0] = 3,  this->ranks[1] = 7,  this->ranks[2] = 3,  this->ranks[3] = 6;  break;
    case 41:  this->ranks[0] = 7,  this->ranks[1] = 2,  this->ranks[2] = 6,  this->ranks[3] = 3;  break;
    case 42:  this->ranks[0] = 5,  this->ranks[1] = 5,  this->ranks[2] = 4,  this->ranks[3] = 6;  break;
    case 43:  this->ranks[0] = 4,  this->ranks[1] = 5,  this->ranks[2] = 7,  this->ranks[3] = 3;  break;

    /***** Level 5: *****/
    case 44:  this->ranks[0] = 6,  this->ranks[1] = 5,  this->ranks[2] = 6,  this->ranks[3] = 5;  break;
    case 45:  this->ranks[0] = 5,  this->ranks[1] = 6,  this->ranks[2] = 3,  this->ranks[3] = 7;  break;
    case 46:  this->ranks[0] = 5,  this->ranks[1] = 6,  this->ranks[2] = 7,  this->ranks[3] = 3;  break;
    /* Found in parking.tmx and held by a girl that missed the obvious. (This card is one-of-a-kind.) */
    case 47:  this->ranks[0] = 2,  this->ranks[1] = 10, this->ranks[2] = 3,  this->ranks[3] = 1;  break;
    case 48:  this->ranks[0] = 6,  this->ranks[1] = 2,  this->ranks[2] = 6,  this->ranks[3] = 7;  break;
    case 49:  this->ranks[0] = 7,  this->ranks[1] = 5,  this->ranks[2] = 5,  this->ranks[3] = 4;  break;
    case 50:  this->ranks[0] = 4,  this->ranks[1] = 7,  this->ranks[2] = 7,  this->ranks[3] = 2;  break;
    case 51:  this->ranks[0] = 7,  this->ranks[1] = 2,  this->ranks[2] = 7,  this->ranks[3] = 4;  break;
    case 52:  this->ranks[0] = 7,  this->ranks[1] = 3,  this->ranks[2] = 5,  this->ranks[3] = 6;  break;
    case 53:  this->ranks[0] = 7,  this->ranks[1] = 6,  this->ranks[2] = 4,  this->ranks[3] = 4;  break;
    case 54:  this->ranks[0] = 2,  this->ranks[1] = 6,  this->ranks[2] = 6,  this->ranks[3] = 7;  break;

    /***** Level 6: *****/
    case 55:  this->ranks[0] = 8,  this->ranks[1] = 8,  this->ranks[2] = 2,  this->ranks[3] = 4;  break;
    case 56:  this->ranks[0] = 3,  this->ranks[1] = 8,  this->ranks[2] = 7,  this->ranks[3] = 4;  break;
    case 57:  this->ranks[0] = 7,  this->ranks[1] = 8,  this->ranks[2] = 4,  this->ranks[3] = 3;  break;
    case 58:  this->ranks[0] = 8,  this->ranks[1] = 2,  this->ranks[2] = 7,  this->ranks[3] = 5;  break;
    case 59:  this->ranks[0] = 8,  this->ranks[1] = 8,  this->ranks[2] = 1,  this->ranks[3] = 3;  break;
    case 60:  this->ranks[0] = 8,  this->ranks[1] = 2,  this->ranks[2] = 8,  this->ranks[3] = 2;  break;
    case 61:  this->ranks[0] = 4,  this->ranks[1] = 8,  this->ranks[2] = 6,  this->ranks[3] = 5;  break;
    case 62:  this->ranks[0] = 5,  this->ranks[1] = 8,  this->ranks[2] = 4,  this->ranks[3] = 6;  break;
    case 63:  this->ranks[0] = 4,  this->ranks[1] = 8,  this->ranks[2] = 1,  this->ranks[3] = 8;  break;
    case 64:  this->ranks[0] = 8,  this->ranks[1] = 5,  this->ranks[2] = 6,  this->ranks[3] = 4;  break;
    case 65:  this->ranks[0] = 8,  this->ranks[1] = 5,  this->ranks[2] = 7,  this->ranks[3] = 1;  break;

    /***** Level 7: *****/
    case 66:  this->ranks[0] = 4,  this->ranks[1] = 4,  this->ranks[2] = 8,  this->ranks[3] = 8;  break;
    case 67:  this->ranks[0] = 4,  this->ranks[1] = 8,  this->ranks[2] = 8,  this->ranks[3] = 4;  break;
    case 68:  this->ranks[0] = 2,  this->ranks[1] = 5,  this->ranks[2] = 8,  this->ranks[3] = 8;  break;
    case 69:  this->ranks[0] = 6,  this->ranks[1] = 6,  this->ranks[2] = 5,  this->ranks[3] = 8;  break;
    case 70:  this->ranks[0] = 7,  this->ranks[1] = 6,  this->ranks[2] = 8,  this->ranks[3] = 3;  break;
    case 71:  this->ranks[0] = 5,  this->ranks[1] = 3,  this->ranks[2] = 8,  this->ranks[3] = 8;  break;
    case 72:  this->ranks[0] = 5,  this->ranks[1] = 8,  this->ranks[2] = 8,  this->ranks[3] = 4;  break;
    case 73:  this->ranks[0] = 8,  this->ranks[1] = 7,  this->ranks[2] = 5,  this->ranks[3] = 5;  break;
    case 74:  this->ranks[0] = 4,  this->ranks[1] = 8,  this->ranks[2] = 6,  this->ranks[3] = 7;  break;
    case 75:  this->ranks[0] = 7,  this->ranks[1] = 8,  this->ranks[2] = 1,  this->ranks[3] = 7;  break;
    case 76:  this->ranks[0] = 2,  this->ranks[1] = 7,  this->ranks[2] = 7,  this->ranks[3] = 8;  break;

    /***** Level 8 (each card is one-of-a-kind): *****/
    /* Found in reception.tmx and held by the guard. */
    case 77:  this->ranks[0] = 8,  this->ranks[1] = 4,  this->ranks[2] = 4,  this->ranks[3] = 9;  break;
    /* Found in infirmary_room_nw.tmx and held by the sick guy. */
    case 78:  this->ranks[0] = 7,  this->ranks[1] = 6,  this->ranks[2] = 9,  this->ranks[3] = 3;  break;
    /* Found in infirmary_room_ne.tmx and held by the guy that dreamt he was a moron. */
    case 79:  this->ranks[0] = 9,  this->ranks[1] = 7,  this->ranks[2] = 3,  this->ranks[3] = 6;  break;
    /* Found in library.tmx and held by the girl that commits time-travelling crimes. */
    case 80:  this->ranks[0] = 9,  this->ranks[1] = 3,  this->ranks[2] = 9,  this->ranks[3] = 2;  break;
    /* Found in parking_path.tmx and held by the guy that dismisses the "he's actually dead" theory. */
    case 81:  this->ranks[0] = 8,  this->ranks[1] = 4,  this->ranks[2] = 9,  this->ranks[3] = 4;  break;
    /* Found in ballroom.tmx and held by the guy gatekeeping spandex. */
    case 82:  this->ranks[0] = 9,  this->ranks[1] = 9,  this->ranks[2] = 2,  this->ranks[3] = 4;  break;
    /* Found in dormitory.tmx and held by the high school pharaoh that wishes he had the Forbidden One. */
    case 83:  this->ranks[0] = 4,  this->ranks[1] = 7,  this->ranks[2] = 6,  this->ranks[3] = 9;  break;
    /* Found in 2f_hall.tmx and held by a girl near the non-functioning door in the northwestern corner. */
    case 84:  this->ranks[0] = 2,  this->ranks[1] = 6,  this->ranks[2] = 9,  this->ranks[3] = 8;  break;
    /* Found in 1f_hall.tmx and held by the punk rock fan close to the dormitory exit. */
    case 85:  this->ranks[0] = 6,  this->ranks[1] = 9,  this->ranks[2] = 8,  this->ranks[3] = 2;  break;
    /* Found in front_gate.tmx and held by the alt rock fan blocking the east path. */
    case 86:  this->ranks[0] = 9,  this->ranks[1] = 1,  this->ranks[2] = 5,  this->ranks[3] = 9;  break;
    /* Found in training.tmx and held by a determined ikemen in the northeastern corner. */
    case 87:  this->ranks[0] = 2,  this->ranks[1] = 5,  this->ranks[2] = 9,  this->ranks[3] = 9;  break;

    /***** Level 9 (each card is one-of-a-kind): *****/
    /* Found in cafeteria.tmx and held by a girl sitting in the most southeastern seat. */
    case 88:  this->ranks[0] = 10, this->ranks[1] = 4,  this->ranks[2] = 8,  this->ranks[3] = 4;  break;
    /* Found in promenade.tmx and held by the magic lamp guy. */
    case 89:  this->ranks[0] = 8,  this->ranks[1] = 10, this->ranks[2] = 5,  this->ranks[3] = 3;  break;
    /* Found in quad.tmx and held by the very unforunate man walking around the stage.*/
    case 90:  this->ranks[0] = 1,  this->ranks[1] = 10, this->ranks[2] = 7,  this->ranks[3] = 7;  break;
    /* Found in promenade.tmx and held by a child with opinions on the direction of modern technology. */
    case 91:  this->ranks[0] = 3,  this->ranks[1] = 10, this->ranks[2] = 8,  this->ranks[3] = 5;  break;
    /* Found in 1f_hall.tmx and held by a child across from the training center sign. */
    case 92:  this->ranks[0] = 7,  this->ranks[1] = 1,  this->ranks[2] = 10, this->ranks[3] = 7;  break;
    /* Found in 1f_hall.tmx and held by a man feeling nostalgic near the elavator, on its west side. */
    case 93:  this->ranks[0] = 6,  this->ranks[1] = 4,  this->ranks[2] = 7,  this->ranks[3] = 10; break;
    /* Found in quad_path.tmx and held by an anxious teenager in the northwestern corner of the north half. */
    case 94:  this->ranks[0] = 4,  this->ranks[1] = 10, this->ranks[2] = 9,  this->ranks[3] = 2;  break;
    /* Found in library_path.tmx and held by a girl sharing life advice. */
    case 95:  this->ranks[0] = 7,  this->ranks[1] = 2,  this->ranks[2] = 7,  this->ranks[3] = 10; break;
    /* Found in cafeteria_path.tmx and held by a girl with the bright idea of just making more hot dogs. */
    case 96:  this->ranks[0] = 2,  this->ranks[1] = 8,  this->ranks[2] = 10, this->ranks[3] = 6;  break;
    /* Found in infirmary.tmx and held by a guy at the southwestern desk. */
    case 97:  this->ranks[0] = 10, this->ranks[1] = 1,  this->ranks[2] = 3,  this->ranks[3] = 10; break;
    /* Found in training.tmx and held by a philosopher in the southwestern corner. */
    case 98:  this->ranks[0] = 9,  this->ranks[1] = 4,  this->ranks[2] = 4,  this->ranks[3] = 10; break;

    /***** Level 10 (each card is one-of-a-kind): *****/
    /* Found in front_gate.tmx and held by a girl that cycles through a dozen or so quotes from a French masterpiece. */
    case 99:  this->ranks[0] = 2,  this->ranks[1] = 7,  this->ranks[2] = 10, this->ranks[3] = 8;  break;
    /* Found in classroom_se.tmx and held by the philospher instructor. */
    case 100: this->ranks[0] = 6,  this->ranks[1] = 7,  this->ranks[2] = 6,  this->ranks[3] = 10; break;
    /* Found in dormitory_path.tmx and held by the sister the player forgot about. */
    case 101: this->ranks[0] = 3,  this->ranks[1] = 10, this->ranks[2] = 5,  this->ranks[3] = 9;  break;
    /* FFound in infirmary_path.tmx and held by a guy with 0xFF cats. */
    case 102: this->ranks[0] = 6,  this->ranks[1] = 8,  this->ranks[2] = 10, this->ranks[3] = 4;  break;
    /* Rewarded for finishing the hot dog side quest. */
    case 103: this->ranks[0] = 10, this->ranks[1] = 6,  this->ranks[2] = 9,  this->ranks[3] = 2;  break;
    /* Found in training_deck.tmx and held by an insecure, teenage boy. */
    case 104: this->ranks[0] = 9,  this->ranks[1] = 6,  this->ranks[2] = 2,  this->ranks[3] = 10; break;
    /* Rewarded for finishing the pigtail girl side quest. */
    case 105: this->ranks[0] = 10, this->ranks[1] = 5,  this->ranks[2] = 8,  this->ranks[3] = 6;  break;
    /* Rewarded for finishing the card club side quest. */
    case 106: this->ranks[0] = 2,  this->ranks[1] = 10, this->ranks[2] = 4,  this->ranks[3] = 10; break;
    /* Rewarded for finding the man lost in the secret cave reachable from the dormitory. */
    case 107: this->ranks[0] = 3,  this->ranks[1] = 10, this->ranks[2] = 10, this->ranks[3] = 3;  break;
    /* Rewarded for finding the trash can man hiding in one of the many trash cans. */
    case 108: this->ranks[0] = 10, this->ranks[1] = 9,  this->ranks[2] = 6,  this->ranks[3] = 4;  break;
    /* Found in dormitory_room_ne.tmx and held by the brooding teenager. */
    case 109: this->ranks[0] = 6,  this->ranks[1] = 4,  this->ranks[2] = 10, this->ranks[3] = 9;  break;
    }

    /* A subset of cards have an element. Set the element type from the given ID. */
    switch (id)
    {
    case 5:  this->element = CARD_ELEMENT_LIGHTNING; break;
    case 7:  this->element = CARD_ELEMENT_EARTH;     break;
    case 10: this->element = CARD_ELEMENT_LIGHTNING; break;
    case 14: this->element = CARD_ELEMENT_ICE;       break;
    case 16: this->element = CARD_ELEMENT_WIND;      break;
    case 17: this->element = CARD_ELEMENT_POISON;    break;
    case 18: this->element = CARD_ELEMENT_LIGHTNING; break;
    case 19: this->element = CARD_ELEMENT_LIGHTNING; break;
    case 23: this->element = CARD_ELEMENT_EARTH;     break;
    case 24: this->element = CARD_ELEMENT_POISON;    break;
    case 25: this->element = CARD_ELEMENT_EARTH;     break;
    case 26: this->element = CARD_ELEMENT_ICE;       break;
    case 28: this->element = CARD_ELEMENT_FIRE;      break;
    case 29: this->element = CARD_ELEMENT_FIRE;      break;
    case 32: this->element = CARD_ELEMENT_EARTH;     break;
    case 36: this->element = CARD_ELEMENT_FIRE;      break;
    case 37: this->element = CARD_ELEMENT_LIGHTNING; break;
    case 41: this->element = CARD_ELEMENT_POISON;    break;
    case 42: this->element = CARD_ELEMENT_EARTH;     break;
    case 43: this->element = CARD_ELEMENT_FIRE;      break;
    case 46: this->element = CARD_ELEMENT_WATER;     break;
    case 50: this->element = CARD_ELEMENT_POISON;    break;
    case 51: this->element = CARD_ELEMENT_FIRE;      break;
    case 56: this->element = CARD_ELEMENT_WIND;      break;
    case 59: this->element = CARD_ELEMENT_POISON;    break;
    case 68: this->element = CARD_ELEMENT_LIGHTNING; break;
    case 82: this->element = CARD_ELEMENT_LIGHTNING; break;
    case 83: this->element = CARD_ELEMENT_ICE;       break;
    case 84: this->element = CARD_ELEMENT_FIRE;      break;
    case 86: this->element = CARD_ELEMENT_EARTH;     break;
    case 87: this->element = CARD_ELEMENT_EARTH;     break;
    case 90: this->element = CARD_ELEMENT_WATER;     break;
    case 92: this->element = CARD_ELEMENT_WIND;      break;
    case 94: this->element = CARD_ELEMENT_HOLY;      break;
    case 95: this->element = CARD_ELEMENT_FIRE;      break;
    case 97: this->element = CARD_ELEMENT_POISON;    break;
    default: this->element = CARD_ELEMENT_NONE;      break;
    }
}

CardHand::CardHand(void)
{
    this->isPlayerOwned = false;
    this->numCards = 0;
    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
        this->cards[i].SetId(-1);
}

void CardHand::Reset(bool isPlayerOwned, int id1, int id2, int id3, int id4, int id5)
{
    this->isPlayerOwned = isPlayerOwned;
    this->numCards = 0;
    this->cards[0].SetId(id1);
    this->cards[1].SetId(id2);
    this->cards[2].SetId(id3);
    this->cards[3].SetId(id4);
    this->cards[4].SetId(id5);
    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
    {
        this->cards[i].isPlayerOwned = isPlayerOwned;
        this->numCards += IsValidCardId(this->cards[i].id) ? 1 : 0;
    }
}

bool CardHand::IsIndexOccupied(int index) const
{
    /* The index is occupied if the index is in-bounds and the card at that index is assigned with a valid ID. */
    return (index >= 0) && (index < 5) && IsValidCardId(this->cards[index].id);
}

bool CardHand::TryGetAt(int index, Card* outCardPtr) const
{
    if (!outCardPtr) /* Null check. */
        return false; /* Can't output the card without somewhere to put it. */

    /* If the index is out-of-bounds or the index is empty. */
    if (index < 0 || index >= NUM_CARDS_PER_HAND || !IsValidCardId(this->cards[index].id))
    {
        *outCardPtr = Card(); /* Assign a default card to the output so it isn't based on random memory. */
        return false;
    }

    *outCardPtr = this->cards[index]; /* Copy the card from the hand to the output. */
    return true;
}

bool CardHand::TryRemoveAt(int index, Card* outCardPtr)
{
    /* If the index is out of bounds or the index is empty. */
    if (index < 0 || index >= NUM_CARDS_PER_HAND || !IsValidCardId(this->cards[index].id))
    {
        if (outCardPtr) /* Null check. */
            *outCardPtr = Card(); /* Assign a default card to the output so it isn't based on random memory. */
        return false;
    }

    if (outCardPtr) /* Null check. */
        *outCardPtr = this->cards[index]; /* Copy the card from the hand to the output. */

    /* Place an invalid card at this index in the array to indicate that sleeve is now empty. */
    this->cards[index].SetId(-1);
    this->numCards -= 1;
    return true;
}

CardBoard::CardBoard(void)
{
    this->Reset(CARD_ELEMENT_NONE, CARD_ELEMENT_NONE, CARD_ELEMENT_NONE,
                CARD_ELEMENT_NONE, CARD_ELEMENT_NONE, CARD_ELEMENT_NONE,
                CARD_ELEMENT_NONE, CARD_ELEMENT_NONE, CARD_ELEMENT_NONE);
}

/**
 * Helper function for determining if the given slot, a column and row, is within the bounds of the 3x3 board.
 *
 * @param slot The slot (column and row) in the board.
 * @return `true` if the column and row are inside the 3x3 board, `false` otherwise.
 */
static bool IsValidBoardSlot(const Vector2i& slot)
{
    return slot.x >= 0 && slot.x <= 2 && slot.y >= 0 && slot.y <= 2;
}

bool CardBoard::IsSlotEmpty(const Vector2i& slot) const
{
    if (!IsValidBoardSlot(slot)) /* Bounds check. */
        return false; /* It's not a slot and, therefore, cannot hold a card. */

    /* The array is set up such that a card with an invalid ID (i.e. -1) is treated as an empty slot. So, if the card */
    /* in this slot has an valid ID, it is empty. */
    return !IsValidCardId(this->cards[slot.x][slot.y].id);
}

bool CardBoard::IsSlotOccupied(const Vector2i& slot) const
{
    if (!IsValidBoardSlot(slot)) /* Bounds check. */
        return false; /* It's not a slot and, therefore, cannot be occupied with a card. */

    /* The array is set up such that a card with an invalid ID (i.e. -1) is treated as an empty slot. So, if the card */
    /* in this slot has a valid ID, it is occupied. */
    return IsValidCardId(this->cards[slot.x][slot.y].id);
}

bool CardBoard::TryPlayCard(const Card& card, const Vector2i& slot, CardResult* outResultPtr)
{
    if (!outResultPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to CardBoard::TryPlayCard()");
        return false;
    }
    *outResultPtr = CARDRESULT_INIT; /* Assign a default value just so it isn't based on random memory. */

    if (!IsValidCardId(card.id)) /* If the card being played is invalid. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to play a card with an invalid ID (%d)", card.id);
        return false;
    }

    if (!this->IsSlotEmpty(slot)) /* If the card is being played in a slot that is not empty (or isn't a slot). */
    {
        TraceLog(LOG_WARNING, "DD: Tried to play a card in an occupied or out-of-bounds slot");
        return false;
    }

    /* Add the card to the board by assigning it to the slot in the board's 3x3 array of cards. */
    this->cards[slot.x][slot.y] = card; /* Note: The "is empty" check above is also a bounds checks. */
    /* Track the number of cards on the board. When the 3x3 board has nine cards, the game is done. */
    this->numCards += 1;

    CardResult result; /* Output parameter. */
    if (!CardBoard::_TryPlayCard(*this, slot, &result))
        return false;
    *outResultPtr = result;

    /* For the cards that changed ownership with this play, apply the ownership change to this instance. */
    for (const set<Vector2i>& slots : result.flippedSlots)
    {
        for (const Vector2i& slot : slots)
        {
            if (IsValidBoardSlot(slot)) /* Bounds check. */
            {
                /* Invert the "is player owned" flag. */
                this->cards[slot.x][slot.y].isPlayerOwned = !this->cards[slot.x][slot.y].isPlayerOwned;
            }
        }
    }

    return true;
}

void CardBoard::Reset(int e00, int e10, int e20, int e01, int e11, int e21, int e02, int e12, int e22)
{
    for (int column = 0; column < 3; column++)
    {
        for (int row = 0; row < 3; row++)
            this->cards[column][row].SetId(-1); /* Invalidate the card ID effectively making it a "none" card. */
    }
    this->numCards = 0;

    /* Assign elements for all slots. These values may also be a "none" element meaning the slot lacks an element. */
    this->elements[0][0] = e00;
    this->elements[1][0] = e10;
    this->elements[2][0] = e20;
    this->elements[0][1] = e01;
    this->elements[1][1] = e11;
    this->elements[2][1] = e21;
    this->elements[0][2] = e02;
    this->elements[1][2] = e12;
    this->elements[2][2] = e22;
}

/* static */ bool CardBoard::_TryPlayCard(const CardBoard& board, const Vector2i& slot, CardResult* outResultPtr)
{
    if (!outResultPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to CardBoard::_TryPlayCard()");
        return false;
    }
    *outResultPtr = CARDRESULT_INIT; /* Assign a default value just so it isn't based on random memory. */

    if (!IsValidBoardSlot(slot)) /* If the slot isn't even within the board. Effectively a bounds check. */
    {
        TraceLog(LOG_WARNING, "DD: [_TryPlayCard] Attempted to play a card in an invalid board slot: %s",
            Vector2iToString(slot).c_str());
        return false; /* Cannot continue. */
    }
    else if (!board.IsSlotOccupied(slot)) /* If the slot is currently uncoppied. */
    {
        TraceLog(LOG_WARNING, "DD: [_TryPlayCard] Attempted to play a card in an occupied board slot: %s",
            Vector2iToString(slot).c_str());
        return false; /* Cannot continue. */
    }

    CardResult result = CARDRESULT_INIT;
    /* Slots to be treated as cards being played. This will initially be the card played this turn. If that card */
    /* flips others and the Combo rule is enabled, those flipped cards will subsequently be added. */
    vector<Vector2i> slotsToPlay = { slot };
    /* Cards flipped by the Same, Same Wall, or Plus rules eligible for subsequent plays. */
    vector<Vector2i> slotsEligibleForPlay;
    /* Cards flipped, eligible for subsequent plays or not. */
    set<Vector2i> flippedSlots;

    CardBoard beforeBoard = board; /* Make a copy of the passed board to act as the before photo. */
    CardBoard afterBoard; /* A separate board instance to act as the after photo. */

    while (!slotsToPlay.empty())
    {
        for (const Vector2i& slot : slotsToPlay)
        {
            /* If the Same, Same Wall, and/or Plus rules are enabled. */
            if (IsSameEnabled(gCardParams.ruleFlags) || IsSameWallEnabled(gCardParams.ruleFlags) ||
                IsPlusEnabled(gCardParams.ruleFlags))
            {
                /* Apply the Plus, Same, and/or Same Wall rules. */
                CardBoard afterBoard; /* Output parameter. */
                if (!CardBoard::_TryApplyPlusOrSameOrSameWallRules(beforeBoard, slot, &afterBoard))
                    return false;

                /* Loop through the before and after boards' cards to look for cards whose owner has changed. */
                for (int column = 0; column < 3; column++)
                {
                    for (int row = 0; row < 3; row++)
                    {
                        /* If the slot isn't the one a card was just played at and the card's owner changed. */
                        if ((slot.x != column || slot.y != row) && beforeBoard.cards[column][row].isPlayerOwned !=
                            afterBoard.cards[column][row].isPlayerOwned)
                        {
                            /* Increment or decrement the player's and opponent's scores based on the new owner. */
                            result.playerScoreDelta   += afterBoard.cards[column][row].isPlayerOwned ?  1 : -1;
                            result.opponentScoreDelta += afterBoard.cards[column][row].isPlayerOwned ? -1 :  1;
                            /* Add the slot to the list of those eligible for subsequent plays and the list of flips. */
                            const Vector2i eligibleSlot = {/* x: */ column, /* y: */ row};
                            slotsEligibleForPlay.push_back(eligibleSlot);
                            flippedSlots.insert(eligibleSlot);
                        }
                    }
                }

                /* The "before" board is now the "after" board. This needs to be done before applying the Rank rule. */
                beforeBoard = afterBoard;
            }

            /* Apply the basic "my number is bigger than your number" Rank rule. */
            CardBoard afterBoard; /* Output parameter. */
            if (!CardBoard::_TryApplyRankRule(beforeBoard, slot, &afterBoard))
                return false;

            /* Loop through the before and after boards' cards to look for cards whose owner has changed again. */
            for (int column = 0; column < 3; column++)
            {
                for (int row = 0; row < 3; row++)
                {
                    if ((slot.x != column || slot.y != row) &&
                        beforeBoard.cards[column][row].isPlayerOwned != afterBoard.cards[column][row].isPlayerOwned)
                    {
                        result.playerScoreDelta   += afterBoard.cards[column][row].isPlayerOwned ?  1 : -1;
                        result.opponentScoreDelta += afterBoard.cards[column][row].isPlayerOwned ? -1 :  1;
                        /* Cards flipped by this are not eligible for subsequent plays but do affect the score. */
                        flippedSlots.insert({/* x: */ column, /* y: */ row});
                    }
                }
            }

            beforeBoard = afterBoard;
        }

        /* Clear the list of slots to play but potentially add more slots if conditions are met. */
        slotsToPlay.clear();
        if (IsComboEnabled(gCardParams.ruleFlags)) /* If the Combo rule is enabled. */
            slotsToPlay = slotsEligibleForPlay; /* The slots flipped above will now be plays of their own. */

        /* Add the slots flipped during this round/layer to the results. (If animations are enabled, these slots will */
        /* be shown flipping, one layer at a time. They have no use beyond that.) */
        if (!flippedSlots.empty())
            result.flippedSlots.push_back(flippedSlots);

        /* Clear the eligible and flipped slots lists. These need to be empty if the loop continues. */
        slotsEligibleForPlay.clear();
        flippedSlots.clear();
    }

    *outResultPtr = result;
    return true;
}

/* static */ bool CardBoard::_TryApplyRankRule(CardBoard board, const Vector2i& slot, CardBoard* outBoardPtr)
{
    if (!outBoardPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to CardBoard::_TryApplyRankRule()");
        return false;
    }
    *outBoardPtr = board; /* Assign the original board to the output just so it isn't based on random memory. */

    if (!IsValidBoardSlot(slot)) /* If the slot isn't even within the board. Effectively a bounds check. */
    {
        TraceLog(LOG_WARNING, "DD: [_TryApplyRankRule] Attempted to apply the Rank rule on an invalid board slot: %s",
            Vector2iToString(slot).c_str());
        return false; /* Cannot continue. */
    }
    else if (!board.IsSlotOccupied(slot)) /* If the slot is currently unoccupied. */
    {
        TraceLog(LOG_WARNING, "DD: [_TryApplyRankRule] Attempted to apply the Rank rule on an occupied board slot: %s",
            Vector2iToString(slot).c_str());
        return false; /* Cannot continue. */
    }

    const Card& card = board.cards[slot.x][slot.y]; /* Alias. */
    /* The 'board' parameter, passed by value, will have its cards modified and eventually be returned. */

    /* Step 1: Figure out which slots are above, below, right of, and left of the card being played. If there is no */
    /* card in a particular direction, the slot vector will be given invalid (-1) values. */
    Vector2i adjacentSlots[4]
    {
        /* DIRECTION_SOUTH: */ {/* x: */ slot.x,     /* y: */ slot.y + 1},
        /* DIRECTION_EAST:  */ {/* x: */ slot.x + 1, /* y: */ slot.y},
        /* DIRECTION_NORTH: */ {/* x: */ slot.x,     /* y: */ slot.y - 1},
        /* DIRECTION_WEST:  */ {/* x: */ slot.x - 1, /* y: */ slot.y}
    };
    for (int i = 0; i < 4; i++)
    {
        if (!IsValidBoardSlot(adjacentSlots[i]))
            adjacentSlots[i] = {/* x: */ -1, /* y: */ -1};
    }

    /* Step 2: Cycle through the adjacent slots and see if the opposing ranks will cause the card being played to */
    /* flip any adjacent ones. */
    for (int i = 0; i < 4; i++)
    {
        const Vector2i adjacentSlot = adjacentSlots[i];
        if (!IsValidBoardSlot(adjacentSlot)) /* Effectively a bounds check. */
            continue; /* Not a valid slot in the board. Skip. */

        Card& adjacentCard = board.cards[adjacentSlot.x][adjacentSlot.y]; /* Alias. */
        /* If the card being played and the adjacent card are owned by the same player or the slot is empty. */
        if (adjacentCard.isPlayerOwned == card.isPlayerOwned || !IsValidCardId(adjacentCard.id))
            continue; /* Can't flip your own card and you can't flip a non-existant card. Skip. */

        int localRank    = card.ranks[i];
        int adjacentRank = adjacentCard.ranks[GetOppositeDirection(i)];

        /* Add or subtract 1 to rank values depending on the element of the cards and the slots they're in. */
        /* Matching elements increase, non-matching elements decrease, and slots without elements do nothing. */
        if (board.elements[slot.x][slot.y] != CARD_ELEMENT_NONE)
            localRank += board.elements[slot.x][slot.y] == card.element ? 1 : -1;
        if (board.elements[adjacentSlot.x][adjacentSlot.y] != CARD_ELEMENT_NONE)
            adjacentRank += board.elements[adjacentSlot.x][adjacentSlot.y] == adjacentCard.element ? 1 : -1;

        if (localRank > adjacentRank) /* If the played card has a higher rank. */
            adjacentCard.isPlayerOwned = card.isPlayerOwned; /* Flip the adjacent card. */
    }

    *outBoardPtr = board;
    return true;
}

/* static */ bool CardBoard::_TryApplyPlusOrSameOrSameWallRules(CardBoard board, const Vector2i& slot,
    CardBoard* outBoardPtr)
{
    if (!outBoardPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to "
            "CardBoard::_TryApplyPlusOrSameOrSameWallRules()");
        return false;
    }
    *outBoardPtr = board; /* Assign the original board to the output just so it isn't based on random memory. */

    if (!IsValidBoardSlot(slot)) /* If the slot isn't even within the board. Effectively a bounds check. */
    {
        TraceLog(LOG_WARNING, "DD: [_TryApplyPlusOrSameOrSameWallRules] Attempted to play a card in an invalid board "
            "slot: %s", Vector2iToString(slot).c_str());
        return false; /* Cannot continue. */
    }
    else if (!board.IsSlotOccupied(slot)) /* If the slot is currently uncoppied. */
    {
        TraceLog(LOG_WARNING, "DD: [_TryApplyPlusOrSameOrSameWallRules] Attempted to play a card in an occupied board "
            "slot: %s", Vector2iToString(slot).c_str());
        return false; /* Cannot continue. */
    }

    const bool isSameEnabled     = IsSameEnabled(gCardParams.ruleFlags);
    const bool isSameWallEnabled = IsSameWallEnabled(gCardParams.ruleFlags);
    const bool isPlusEnabled     = IsPlusEnabled(gCardParams.ruleFlags);

    /* The 'board' parameter, passed by value, will have its cards modified as we go and eventually be returned. */

    /* Step 1: Figure out which slots are above, below, right of, and left of the card being played. If there is no */
    /* card in a particular direction, the tuple will be given invalid (-1) values. */
    Vector2i adjacentSlots[4]
    {
        /* DIRECTION_SOUTH: */ {/* x: */ slot.x,     /* y: */ slot.y + 1},
        /* DIRECTION_EAST:  */ {/* x: */ slot.x + 1, /* y: */ slot.y},
        /* DIRECTION_NORTH: */ {/* x: */ slot.x,     /* y: */ slot.y - 1},
        /* DIRECTION_WEST:  */ {/* x: */ slot.x - 1, /* y: */ slot.y}
    };

    const Card& card = board.cards[slot.x][slot.y]; /* Alias. */

    /* Step 2: Cycle through the adjacent cards and, for each adjacent card, cycle through the remaning adjacent */
    /* cards to add and/or compare their rank values. */
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (i == j) /* If both adjacent slots are the same. */
                continue; /* Skip. */

            const Vector2i adjacentSlot1         = adjacentSlots[i];
            const Vector2i adjacentSlot2         = adjacentSlots[j];
            const bool isAdjacentSlot1Valid      = IsValidBoardSlot(adjacentSlot1);
            const bool isAdjacentSlot2Valid      = IsValidBoardSlot(adjacentSlot2);
            const bool isAdjacentSlot1Occupied   = board.IsSlotOccupied(adjacentSlot1);
            const bool isAdjacentSlot2Occupied   = board.IsSlotOccupied(adjacentSlot2);
            const bool areBothAdjacentSlotsValid = isAdjacentSlot1Valid && isAdjacentSlot2Valid;

            if (!isAdjacentSlot1Valid && !isAdjacentSlot2Valid) /* If both adjacent slots are the wall of the board. */
                continue; /* The conditions below require at least one to be valid. Skip. */

            if (/* If both adjacent "slots" are actual slots that may hold a card (i.e. neither is the wall). */
                areBothAdjacentSlotsValid &&
                /* This block does checks for both the Plus and Same rules. If either is enabled. */
                (isPlusEnabled || isSameEnabled) &&
                /* If both adjacent slots are occupied with a card. */
                isAdjacentSlot1Occupied && isAdjacentSlot2Occupied &&
                /* If at least one of the adjacent cards is owned by the other participant. */
                (board.cards[adjacentSlot1.x][adjacentSlot1.y].isPlayerOwned != card.isPlayerOwned ||
                    board.cards[adjacentSlot2.x][adjacentSlot2.y].isPlayerOwned != card.isPlayerOwned))
            {
                Card& adjacentCard1 = board.cards[adjacentSlot1.x][adjacentSlot1.y]; /* Alias. */
                Card& adjacentCard2 = board.cards[adjacentSlot2.x][adjacentSlot2.y]; /* Alias. */
                /* Get the ranks of the adjacent cards that are facing the initiating card. */
                const int adjacentRank1 = adjacentCard1.ranks[GetOppositeDirection(i)];
                const int adjacentRank2 = adjacentCard2.ranks[GetOppositeDirection(j)];
                /* Note: Elements are not a factor when applying these rules. */

                /* If the Plus rule is in effect and, as per the rule, the sum of the rank pairs facing one another */
                /* are equal. */
                if (isPlusEnabled && card.ranks[i] + adjacentRank1 == card.ranks[j] + adjacentRank2)
                {
                    adjacentCard1.isPlayerOwned = card.isPlayerOwned;
                    adjacentCard2.isPlayerOwned = card.isPlayerOwned;
                }

                /* If the Same rule is in effect and, as per the rule, the rank pairs facing one another are equal. */
                if (isSameEnabled && card.ranks[i] == adjacentRank1 && card.ranks[j] == adjacentRank2)
                {
                    adjacentCard1.isPlayerOwned = card.isPlayerOwned;
                    adjacentCard2.isPlayerOwned = card.isPlayerOwned;
                }
            }

            if (/* If the Same Wall rule is in effect. */
                isSameWallEnabled &&
                /* If one of the adajcent "slots" is the wall of the board (with the other being an actual slot). */
                !areBothAdjacentSlotsValid &&
                /* If the first adjacent "slot" is the wall OR a slot occupied by a card. */
                (isAdjacentSlot1Occupied || !isAdjacentSlot1Valid) &&
                /* If the second adjacent "slot" is the wall OR a slot occupied by a card. */
                (isAdjacentSlot2Occupied || !isAdjacentSlot2Valid))
            {
                /* Get the ranks of the adjacent cards that are facing the initiating card. The Same Wall rule */
                /* considers the rank of the wall to be 10 ('A'), hence the `false` value. */
                const int adjacentRank1 = isAdjacentSlot1Occupied ?
                    board.cards[adjacentSlot1.x][adjacentSlot1.y].ranks[GetOppositeDirection(i)] : 10;
                const int adjacentRank2 = isAdjacentSlot2Occupied ?
                    board.cards[adjacentSlot2.x][adjacentSlot2.y].ranks[GetOppositeDirection(j)] : 10;
                /* Note: Elements are not a factor when applying this rule. */

                /* If, as per the Same Wall rule, the rank pairs facing one another are equal. */
                if (card.ranks[i] == adjacentRank1 && card.ranks[j] == adjacentRank2)
                {
                    if (isAdjacentSlot1Occupied) /* If the first adjacent "slot" is occupied by a card. */
                        board.cards[adjacentSlot1.x][adjacentSlot1.y].isPlayerOwned = card.isPlayerOwned; /* Flip. */
                    if (isAdjacentSlot2Occupied) /* If the second acjacent "slot" is occupied by a card. */
                        board.cards[adjacentSlot2.x][adjacentSlot2.y].isPlayerOwned = card.isPlayerOwned; /* Flip. */
                }
            }
        }
    }

    *outBoardPtr = board;
    return true;
}

static Rectangle _GetCardFrontSourceRect(int id)
{
    if (!IsValidCardId(id)) /* If the given card ID doesn't identify any of the 100+ actual cards. */
    {
        /* This isn't necessarily a mistake. ID -1 is used in some places to represent a lack of a card. Whatever the */
        /* reason, there's no texture for this ID so we'll return a zeroed source rectangle. */
        return RECTANGLE_INIT;
    }

    /* All card fronts are drawn to a single render texture in an array. It's essentailly a sprite sheet. This */
    /* texture is organized into an array like: */
    /*    0   1   2   3   4    */
    /*    5   6   7   8   9    */
    /*    10  11  12  13  14   */
    /*    and so on.........   */
    /* So if this function is called for ID 9, we want to return a rectangle over the fifth column of the second row. */

    /* Calculate the column (X) and row (Y) of the card from knowing the ID. */
    const int column = id % 5;
    int row          = id / 5;
    /* ...and then reverse the row. Why? See the note below on Y flipping. */
    row = (NUM_CARDS / 5) - row - 1;
    return
    {
        /* x: */ (float)(column * CARD_WIDTH_IN_PIXELS),
        /* y: */ (float)(row * CARD_HEIGHT_IN_PIXELS),
        /* width: */ (float)CARD_WIDTH_IN_PIXELS,
        /* Note: The negative height is intentional. Without it, the texture would be vertically mirrored. raylib's */
        /* mouse painting example mentions the "render texture must be y-flipped due to default OpenGL coordinates." */
        /* height: */ (float)-CARD_HEIGHT_IN_PIXELS
    };
}

/**
 * @brief Gets a source rectangle for an element or modifier graphic in the decorations texture.
 * @param isElement `true` if getting an element icon and the element is being passed with 'element'.
 * @param element Enumeration value of the element whose graphic is needed.
 * @return Source rectangle matching one of the graphics in the decorations texture.
 */
static Rectangle _GetElementSourceRect(bool isElement, int element)
{

    /* Elements are part of the decorations texture and line up horizontally like: */
    /*    Earth   Fire   Water   Poison   Holy   Lightning   Wind   Ice   Modifier    */
    /* The modifier, however, is the one card decoration that isn't an element. Still, it's in the same texture. */

    int index = -1;

    if (isElement && element > CARD_ELEMENT_NONE && element < CARD_ELEMENT_LENGTH) /* If a valid element. */
        index = element - 1; /* e.g. "Earth" - 1 where the enum value for earth is 1 resulting in index 0. */
    else if (!isElement) /* If getting a card decoration that is not an element. */
        index = CARD_DECORATION_INDEX_MODIFIER; /* The only other decoration is the modifier graphic. */

    return
    {
        /* x: */ (float)CARD_DECORATION_GRAPHIC_WIDTH_IN_PIXELS * (float)index,
        /* y: */ 0.0f,
        /* width: */ (float)CARD_DECORATION_GRAPHIC_WIDTH_IN_PIXELS,
        /* height: */ (float)CARD_DECORATION_GRAPHIC_HEIGHT_IN_PIXELS
    };
}

CardView::CardView(void) : Card()
{
    this->isFaceUp = true;
    this->isAnimating = false;
    this->modifier = 0;
    this->rect = RECTANGLE_INIT;
    this->_isDrawn = true;
    this->_innerRect = this->rect;
    this->_sourceRect = RECTANGLE_INIT;
    this->_elementDestRect = RECTANGLE_INIT;
    this->_elementSourceRect = RECTANGLE_INIT;
    this->_modifierDestRect = RECTANGLE_INIT;
    this->_modifierSourceRect = RECTANGLE_INIT;
    this->_flashCount = 0;
    this->_drawTimeInSeconds = 0.0f;
}

CardView::CardView(int id) : CardView()
{
    this->SetId(id);
}

void CardView::Draw(void)
{
    if (this->isAnimating)
    {
        this->_drawTimeInSeconds += GetFrameTime(); /* Increment the time counter to progress the animation. */

        /* Determine if the card is drawn at the moment or not. This will result in the "is drawn" flag being `true` */
        /* a certain percentage of each flash period. So, for a 0.5f duty cycle, it will be drawn 50% of the time. */
        const float ratio = this->_drawTimeInSeconds / CARD_FLIP_ANIMATION_PERIOD_IN_SECONDS;
        this->_isDrawn = ratio <= CARD_FLIP_ANIMATION_DUTY_CYCLE;

        if (this->_drawTimeInSeconds >= CARD_FLIP_ANIMATION_PERIOD_IN_SECONDS) /* If this period is done. */
        {
            this->_isDrawn = true; /* Appear. */
            this->_drawTimeInSeconds -= CARD_FLIP_ANIMATION_PERIOD_IN_SECONDS; /* Step back by one period. */

            this->_flashCount += 1; /* Increment the count of flashes, possibly for the last time. */
            if (this->_flashCount >= CARD_FLIP_ANIMATION_NUMBER_OF_FLASHES) /* If the card has finished flashing. */
                this->isAnimating = false; /* End the animation. */
            else if (this->_flashCount == CARD_FLIP_ANIMATION_NUMBER_OF_FLASHES - 1) /* If the second-to-last flash. */
                this->isPlayerOwned = !this->isPlayerOwned; /* This is a good time to actually change ownership. */
        } 
    }

    if (this->_isDrawn)
    {
        /* Draw a base. This is a solid rectangle with a theme-based color. Applies for face-up and face-down cards. */
        if (gConfig.isLightTheme)
            DrawRectangleRec(this->_innerRect, WHITE);
        else
            DrawRectangleRec(this->_innerRect, COLOR_GB_BLACK);

        if (this->isFaceUp) /* If face-up with the ranks on display. */
        {
            Color tint;
            if (gConfig.isLightTheme)
            {
                if (this->isPlayerOwned)
                    tint = COLOR_PRIMARY_DARK;
                else
                    tint = COLOR_SECONDARY_DARK;
            }
            else
            {
                if (this->isPlayerOwned)
                    tint = COLOR_PRIMARY_LIGHT;
                else
                    tint = COLOR_SECONDARY_LIGHT;
            }
            DrawTexturePro(sFrontsRenderTexture.texture,this->_sourceRect, this->_innerRect, VECTOR2_INIT, 0.0f, tint);

            if (gConfig.isLightTheme)
            {
                if (this->isPlayerOwned)
                    tint = COLOR_PRIMARY_DARK;
                else
                    tint = COLOR_SECONDARY_DARK;
            }
            else
            {
                if (this->isPlayerOwned)
                    tint = COLOR_PRIMARY_LIGHT;
                else
                    tint = COLOR_SECONDARY_LIGHT;
            }

             /* If this card has an element whose icon should be drawn. */
            if (this->element > CARD_ELEMENT_NONE && this->element < CARD_ELEMENT_LENGTH)
            {
                /* Draw the element icon in the top-right corner. */
                DrawTexturePro(sDecorationsTexture, this->_elementSourceRect, this->_elementDestRect, VECTOR2_INIT,
                    0.0f, tint);
            }

            if (this->modifier != 0) /* If this card has a rank modifier due to matching or clashing elements. */
            {
                /* Draw the modifier icon in the bottom-left corner. */
                DrawTexturePro(sDecorationsTexture, this->_modifierSourceRect, this->_modifierDestRect, VECTOR2_INIT,
                    0.0f, tint);
            }
        }
        else /* If face-down, showing a generic graphic for the back side of all cards. */
        {
            if (gConfig.isLightTheme)
                DrawTexturePro(sBackTexture, sCardBackSourceRect, this->_innerRect, VECTOR2_INIT, 0.0f, COLOR_GB_BLACK);
            else
                DrawTexturePro(sBackTexture, sCardBackSourceRect, this->_innerRect, VECTOR2_INIT, 0.0f, WHITE);
        }
    }
}

void CardView::Move(float x, float y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);
}

void CardView::Translate(float dx, float dy)
{
    this->rect.x              += dx;
    this->rect.y              += dy;
    this->_innerRect.x        += dx;
    this->_innerRect.y        += dy;
    this->_elementDestRect.x  += dx;
    this->_elementDestRect.y  += dy;
    this->_modifierDestRect.x += dx;
    this->_modifierDestRect.y += dy;
}

void CardView::Resize(float width, float height)
{
    this->rect.width  = width;
    this->rect.height = height;

    /* The inner rectangle, where the card is actually drawn, needs to have dimensions that are integer multiples of */
    /* a card's native dimensions (AKA integer scaling). Without this, resizing the texture when drawing it will */
    /* distort it in ugly ways. */
    this->_innerRect = GetIntegerScaledInnerRect(this->rect, CARD_WIDTH_IN_PIXELS, CARD_HEIGHT_IN_PIXELS);

    const float paddingH = (float)CARD_RANK_HORIZONTAL_PADDING_IN_PIXELS;
    const float paddingV = (float)CARD_RANK_VERTICAL_PADDING_IN_PIXELS;

    /* Calculate the destination rectangle for the element icon. This is in the upper-right corner of the card. */
    this->_elementDestRect.width  = this->_innerRect.width * 0.25f;
    this->_elementDestRect.height = this->_elementDestRect.width; /* 1:1 aspect ratio. */
    this->_elementDestRect.x = GetRectRightEdgeX(this->_innerRect) - this->_elementDestRect.width - paddingH;
    this->_elementDestRect.y = GetRectTopEdgeY(this->_innerRect) + paddingV;

    /* Calculate the destination rectangle for the modifier icon. This is in the bottom-left corner of hte card. */
    this->_modifierDestRect.width  = this->_elementDestRect.width; /* Copy the element icon's dimensions. */
    this->_modifierDestRect.height = this->_modifierDestRect.width; /* 1:1 aspect ratio. */
    this->_modifierDestRect.x = GetRectLeftEdgeX(this->_innerRect) + paddingH;
    this->_modifierDestRect.y = GetRectBottomEdgeY(this->_innerRect) - this->_modifierDestRect.height - paddingV;
}

void CardView::SetId(int id)
{
    this->Card::SetId(id);

    /* Flag the card as face-up if it already is and the new ID is a valid one. */
    this->isFaceUp = this->isFaceUp && IsValidCardId(id);
    /* The cards share one big texture. Get the rectangle within that texture for the card with this ID. */
    this->_sourceRect = _GetCardFrontSourceRect(id);
    /* The element icons similarly share one big texture. Get the rectangle within that texture. (May be zeroed.) */
    this->_elementSourceRect = _GetElementSourceRect(true, this->element);
}

void CardView::SetModifier(int modifier)
{
    /* Clamp the modifier to the [-1, 1] range. */
    if (modifier < -1)
        modifier = -1;
    if (modifier > 1)
        modifier = 1;
    this->modifier = modifier;

    if (modifier == -1 || modifier == 1) /* If the card has a rank modifier to be shown in the bottom-left corner. */
    {
        /* The modifier is part of the card decorations texture (atlas). It depicts two upward-facing arrows. */
        this->_modifierSourceRect = _GetElementSourceRect(false, CARD_ELEMENT_NONE);
        /* This single modifer graphic is used to show both +1 and -1 modifiers. If unmodified, those two arrows */
        /* point up and represent a +1 modifier. We can represent a -1 by vertically mirroring it, making the arrows */
        /* point down. That's done by negating the height (i.e. 96 becomes -96). */
        if (modifier == -1)
            this->_modifierSourceRect.height *= -1.0f;
    }
    else /* If the card does not have a modifier. */
    {
        /* Zero the source rectangle. Draw() should skip it anyway but this guarantees it won't be visible. */
        this->_modifierSourceRect = RECTANGLE_INIT;
    }
}

void CardView::AnimateFlip(void)
{
    this->isAnimating = true;
    this->_flashCount = 0;
    this->_drawTimeInSeconds = 0.0f;
}

CardHandWidgetBase::CardHandWidgetBase(bool isMirrored /* = false */) : CardHand(), Widget()
{
    this->onExit = nullptr;
    this->onHover = nullptr;
    this->onSelect = nullptr;
    this->isFaceUp = true;
    this->isMirrored = isMirrored;
    this->hasSelected = false;
    this->_hoveredIndex = -1;
    this->_selectedIndex = -1;

    this->_cursor.isAnimated = true;
}

void CardHandWidgetBase::SetFocus(bool isFocused)
{
    const bool wasFocused = this->_isFocused;
    this->Control::SetFocus(isFocused);

    if (isFocused && !wasFocused && this->_hoveredIndex < 0) /* If coming into focus and not hovering over a card. */
        this->HoverFirst();
}

void CardHandWidgetBase::Load(void)
{
    this->Widget::Load();

    this->_cursor.Load();
}

void CardHandWidgetBase::Draw(void)
{
    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
    {
        if (IsValidCardId(this->_cardViews[i].id)) /* If this index is not empty. */
        {
            this->_cardViews[i].isFaceUp = this->isFaceUp; /* Make sure the card is face up/down to match the hand. */
            this->_cardViews[i].Draw(); /* Draw the card. */
        }
    }

    if (this->_isFocused)
    {
        this->_cursor.isAnimated = IsInputIdle();
        this->_cursor.Draw();
    }

    this->Widget::Draw();
}

void CardHandWidgetBase::Move(int x, int y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);
}

void CardHandWidgetBase::Translate(int dx, int dy)
{
    this->Widget::Translate(dx, dy);

    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
        this->_cardViews[i].Translate(dx, dy);
}

void CardHandWidgetBase::Resize(int width, int height)
{
    this->Widget::Resize(width, height);

    this->_MoveInputPrompt();
}

void CardHandWidgetBase::Reset(bool isPlayerOwened, int id1, int id2, int id3, int id4, int id5)
{
    this->CardHand::Reset(isPlayerOwened, id1, id2, id3, id4, id5);

    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
    {
        this->_cardViews[i].isPlayerOwned = isPlayerOwened;
        this->_cardViews[i].SetId(this->cards[i].id);
    }

    this->_SetSelectedIndex(-1); /* Also sets the hovered index to the same value. */
}

void CardHandWidgetBase::HoverFirst(void)
{
    /* Reset the hovered and selected indices. In any scenario where the first card should be hovered over, it's safe */
    /* to assume the selected card is no longer selected. The hovered index will either be set in the upcoming loop */
    /* or should be -1 anyway due to this hand being empty. */
    this->_SetSelectedIndex(-1); /* Also sets the hovered index to the same value. */

    for (int i = 0; i < NUM_CARDS_PER_HAND; i++) /* Loop through all indices to find the first non-empty one, if any. */
    {
        if (IsValidCardId(this->cards[i].id)) /* If this index is occupied by a card. */
        {
            this->SetHoveredIndex(i);
            break;
        }
    }
}

void CardHandWidgetBase::SetHoveredIndex(int index)
{
    const int prevHoveredIndex = this->_hoveredIndex;
    this->_hoveredIndex = index;

    /* If the index is out-of-bounds or there is no card at the in-bound index. */
    if (index < 0 || index >= 5 || !IsValidCardId(this->_cardViews[index].id))
        return;

    /* Move the cursor so it is pointing at the now-hovered index. */
    this->_cursor.PointAt(RectangleToRectanglei(this->_cardViews[index].rect),
        this->isMirrored ? DIRECTION_WEST : DIRECTION_EAST);

    /* If the hovered index changed and there's an "on hover" callback. */
    if (index != prevHoveredIndex && this->onHover)
        this->onHover(index); /* Call the callback and pass it the newly-hovered index. */
}

int CardHandWidgetBase::GetHoveredIndex(void) const
{
    return this->_hoveredIndex;
}

bool CardHandWidgetBase::TryGetSelectedIndex(int* outIndexPtr) const
{
    if (!outIndexPtr) /* Null check. */
        return false;

    /* If no card is selected, the selected index is out-of-bounds, or the index is not occupied with a card. */
    if (!this->hasSelected || this->_selectedIndex < 0 || this->_selectedIndex > 4 ||
        !IsValidCardId(this->cards[this->_selectedIndex].id))
    {
        *outIndexPtr = -1; /* Assign a default vector to the output so it isn't based on random memory. */
        return false;
    }

    *outIndexPtr = this->_selectedIndex;
    return true;
}

bool CardHandWidgetBase::TryRemoveAt(int index, CardView* outCardPtr)
{
    const bool isRemoved = this->CardHand::TryRemoveAt(index, nullptr);

    if (isRemoved) /* If the card model was removed. Effectively a bounds check for 'index' too. */
    {
        if (outCardPtr) /* Null check. */
            *outCardPtr = this->_cardViews[index];

        this->_cardViews[index].SetId(-1); /* Indicate the slot is empty by giving the card view an invalid ID. */
    }

    if (isRemoved) /* If a card was successfully removed. */
    {
        if (index == this->_selectedIndex) /* If the index was selected. */
            this->_SetSelectedIndex(-1); /* Also sets the hovered index to the same value. */
        else if (index == this->_hoveredIndex) /* If the index was only hovered over, not selected. */
            this->SetHoveredIndex(-1);
    }

    return isRemoved;
}

bool CardHandWidgetBase::TryRemoveSelected(CardView* outCardPtr)
{
    return this->TryRemoveAt(this->_selectedIndex, outCardPtr);
}

void CardHandWidgetBase::_SetSelectedIndex(int index)
{
    this->hasSelected = index >= 0 && index < 5 && IsValidCardId(this->cards[index].id);
    this->_selectedIndex = this->hasSelected ? index : -1;

    if (this->hasSelected) /* If the index is valid and has a card. */
    {
        this->SetHoveredIndex(-1);
        this->_selectedIndex = index;
        this->hasSelected = true;

        if (this->onSelect) /* If there is a valid "on select" callback. */
        {
            PlaySelectSound();
            this->onSelect(index);
        }
    }
    else /* If the would-be index is invalid or does not have a card. */
    {
        this->_selectedIndex = -1;
        this->hasSelected = false;
    }

    /* The selected card protrudes in order to show which card was selected. Borrow the resizing function to */
    /* reposition the cards appropriately. */
    this->Resize(this->rect.width, this->rect.height);
}

void CardHandWidgetBase::_MoveInputPrompt(void)
{
    /* This implementation should be overridden and hidden. But just in case... */
    this->_MoveInputPromptCommon();
}

VerticalCardHandWidget::VerticalCardHandWidget(bool isMirrored /* = false */) : CardHandWidgetBase(isMirrored)
{
    this->inputPrompt.Add(INPUT_PROMPT_FLAG_UP | INPUT_PROMPT_FLAG_DOWN, GetString("MOVE"));
    this->inputPrompt.Add(INPUT_PROMPT_FLAG_ACTION, GetString("SELECT"));
}

bool VerticalCardHandWidget::Respond(const Input& input)
{
    if (this->numCards == 0) /* If there are no cards in this hand of cards. */
        return false; /* This widget exists to choose a card but no card exists. Cannot continue. */

    const int prevHoveredIndex  = this->_hoveredIndex;
    const int prevSelectedIndex = this->_selectedIndex;
    int hoveredIndex  = this->_hoveredIndex;
    int selectedIndex = this->_selectedIndex;
    bool isExit = false;

    switch (input.action)
    {
    case INPUT_BUTTON_DOWN:
        switch (input.button)
        {
        case VIRTUAL_BUTTON_UP: /* D-pad up. */
        case VIRTUAL_BUTTON_DOWN: /* D-pad down. */
            if (!this->hasSelected) /* If no card has been selected yet. */
            {
                if (input.button == VIRTUAL_BUTTON_DOWN)
                {
                    /* Loop through the other cards looking for the next occupied slot, or stopping where we started */
                    /* if we hit it again. */
                    do
                    {
                        hoveredIndex += 1;
                        if (hoveredIndex > 4) /* If trying to hover over a card below the bottom-most one. */
                            hoveredIndex = 0; /* Wrap around to the top-most card. */
                    }
                    while (!IsValidCardId(this->cards[hoveredIndex].id) && hoveredIndex != prevHoveredIndex);
                }
                else if (input.button == VIRTUAL_BUTTON_UP)
                {
                    /* Loop through the other cards looking for the next occupied slot, or stopping where we started */
                    /* if we hit it again. */
                    do
                    {
                        hoveredIndex -= 1;
                        if (hoveredIndex < 0) /* If trying to hover over a card above the top-most one. */
                            hoveredIndex = 4; /* Wrap around to the bottom-most card. */
                    }
                    while (!IsValidCardId(this->cards[hoveredIndex].id) && hoveredIndex != prevHoveredIndex);
                }
            }
        break;

        case VIRTUAL_BUTTON_ACTION:
        case VIRTUAL_BUTTON_CHALLENGE:
            if (hoveredIndex >= 0) /* If a card is hovered. */
                selectedIndex = hoveredIndex; /* The hovered card is now also selected. */
        break;

        case VIRTUAL_BUTTON_CANCEL:
            if (this->hasSelected) /* If a card has been selected. */
                selectedIndex = -1; /* It shouldn't be selected anymore. */
            else
                isExit = true;
        break;

        default: break;
        }
    break;

    case INPUT_MOUSE_HOVER:
    case INPUT_MOUSE_LEFT_DOWN:
        for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
        {
            /* The collision rectangle has the same height and Y position of the card at this index but its width */
            /* extends to the whole width of the widget. This way, hovering over the region to the side of the card */
            /* that would normally hold the cursor also counts towards a potential collision. */
            const Rectangle collisionRect
            {
                /* x: */ (float)GetRectLeftEdgeXi(this->rect),
                /* y: */ this->_cardViews[i].rect.y,
                /* width: */ (float)this->rect.width,
                /* height: */ this->_cardViews[i].rect.height
            };

            if (input.action == INPUT_MOUSE_HOVER && IsValidCardId(this->cards[i].id) &&
                CheckCollisionPointRec(Vector2iToVector2(input.position), collisionRect))
            {
                /* For mouse hovers, if this slot isn't empty and the mouse collided with the collision rectangle. */

                hoveredIndex = i;
                break;
            }
            else if (input.action == INPUT_MOUSE_LEFT_DOWN && hoveredIndex >= 0 && hoveredIndex <= 4 &&
                CheckCollisionPointRec(Vector2iToVector2(input.position), collisionRect))
            {
                /* For mouse left clicks, if the card is hovered and the click was inside it. */

                selectedIndex = hoveredIndex; /* The hovered card is now also selected. */
                break;
            }
        }
    break;

    case INPUT_MOUSE_RIGHT_DOWN:
        if (this->hasSelected) /* If a card has been selected. */
            selectedIndex = -1; /* It shouldn't be selected anymore. */
        else
            isExit = true;
    break;

    default: break;
    }

    if (selectedIndex != prevSelectedIndex) /* If a card in the hand was selected to be played on the board. */
        this->_SetSelectedIndex(selectedIndex);
    else if (hoveredIndex != prevHoveredIndex) /* If a new card was hovered over with this input. */
        this->SetHoveredIndex(hoveredIndex);

    if (isExit && this->onExit) /* If the input caused a back/exit event and there's a valid "on exit" callback. */
    {
        PlayFocusSound();
        this->onExit();
    }

    return hoveredIndex != prevHoveredIndex || selectedIndex != prevSelectedIndex || (isExit && this->onExit);
}

void VerticalCardHandWidget::Resize(int width, int height)
{
    this->CardHandWidgetBase::Resize(width, height);

    /* This vertical hand widget lays cards out vertically like so: */
    /*   -------------   */
    /*   |           |   */
    /*   |   ------- |   */
    /*   |   |     | |   */
    /*   | > |  0  | |   */
    /*   |   |     | |   */
    /*   |   ------- |   */
    /*   |           |   */
    /*   |   ------- |   */
    /*   |   |     | |   */
    /*   |   |  1  | |   */
    /*   |   |     | |   */
    /*   |   ------- |   */
    /*   |           |   */
    /*   |   ------- |   */
    /*   |   |     | |   */
    /*   |   |  2  | |   */
    /*   |   |     | |   */
    /*   |   ------- |   */
    /*   |           |   */
    /*   |   ------- |   */
    /*   |   |     | |   */
    /*   |   |  3  | |   */
    /*   |   |     | |   */
    /*   |   ------- |   */
    /*   |           |   */
    /*   |   ------- |   */
    /*   |   |     | |   */
    /*   |   |  4  | |   */
    /*   |   |     | |   */
    /*   |   ------- |   */
    /*   |           |   */
    /*   -------------   */
    /* When not mirrored, the cards are right-aligned and the cursor is to their left as shown above. When mirrored, */
    /* the cards are left-aligned and the cursor is to their right. */

    const float cardWidth  = (float)(width - this->_cursor.rect.width);
    const float cardHeight = (float)height / 5.0f;
    const float x = this->isMirrored ? (float)GetRectLeftEdgeXi(this->rect) :
                                       (float)GetRectRightEdgeXi(this->rect) - cardWidth;
    const float protrudeX = this->isMirrored ? (float)GetRectRightEdgeXi(this->rect) - cardWidth :
                                               (float)GetRectLeftEdgeXi(this->rect);
    float y = (float)GetRectTopEdgeYi(this->rect);
    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
    {
        if (i != this->_selectedIndex) /* If this index isn't selected. */
            this->_cardViews[i].Move(x, y);
        else /* If this index is selected and, therefore, should be offset from the other cards. */
            this->_cardViews[i].Move(protrudeX, y);

        this->_cardViews[i].Resize(cardWidth, cardHeight);
        y += cardHeight;
    }

    this->SetHoveredIndex(this->_hoveredIndex); /* Reposition the cursor. */
}

void VerticalCardHandWidget::_MoveInputPrompt(void)
{
    this->inputPrompt.Autosize();
    const int width       = this->inputPrompt.rect.width;
    const int height      = this->inputPrompt.rect.height;
    const int totalHeight = height + (2 * PADDING_IN_PIXELS);

    /* This is a minor hack. Vertical hand widgets are only used in the in-game subscreen during a card game where */
    /* the typical placement of an input prompt causes it to be drawn above the board. The user needs to see the */
    /* board when deciding on a play so that isn't acceptable. We'll try to place the input prompt immediately below */
    /* the hand, if it fits, and fall back to place it at the bottom of the screen with horizontal centering. */

    if (totalHeight <= GetRectBottomEdgeYi(gRenderParams.screenRect) - GetRectBottomEdgeYi(this->rect))
    {
        /* If the input prompt fits within the screen rectangle below the widget. */

        this->inputPrompt.Move(GetRectCenterXi(this->rect) - (width / 2),
            GetRectBottomEdgeYi(this->rect) + PADDING_IN_PIXELS);
    }
    else /* If the input prompt doesn't fit in its ideal location below the hand. */
    {
        this->inputPrompt.Move(GetRectCenterXi(gRenderParams.screenRect) - (this->inputPrompt.rect. width / 2),
            GetRectBottomEdgeYi(gRenderParams.screenRect) - this->inputPrompt.rect.height - PADDING_IN_PIXELS);
    }
}

HorizontalCardHandWidget::HorizontalCardHandWidget(bool isMirrored /* = false */) : CardHandWidgetBase(isMirrored)
{
    this->inputPrompt.Add(INPUT_PROMPT_FLAG_RIGHT | INPUT_PROMPT_FLAG_LEFT, GetString("MOVE"));
    this->inputPrompt.Add(INPUT_PROMPT_FLAG_ACTION, GetString("SELECT"));
}

bool HorizontalCardHandWidget::Respond(const Input& input)
{
    if (this->numCards == 0) /* If there are no cards in this hand of cards. */
        return false; /* This widget exists to choose a card but no card exists. Cannot continue. */

    const int prevHoveredIndex  = this->_hoveredIndex;
    const int prevSelectedIndex = this->_selectedIndex;
    int hoveredIndex  = this->_hoveredIndex;
    int selectedIndex = this->_selectedIndex;
    bool isExit = false;

    switch (input.action)
    {
    case INPUT_BUTTON_DOWN:
        switch (input.button)
        {
        case VIRTUAL_BUTTON_RIGHT: /* D-pad right. */
        case VIRTUAL_BUTTON_LEFT: /* D-pad left. */
            if (!this->hasSelected) /* If no card has been selected yet. */
            {
                if (input.button == VIRTUAL_BUTTON_RIGHT)
                {
                    /* Loop through the other cards looking for the next occupied slot, or stopping where we started */
                    /* if we hit it again. */
                    do
                    {
                        hoveredIndex += 1;
                        if (hoveredIndex > 4) /* If trying to hover over a card right of the right-most one. */
                            hoveredIndex = 0; /* Wrap around to the left-most card. */
                    }
                    while (!IsValidCardId(this->cards[hoveredIndex].id) && hoveredIndex != prevHoveredIndex);
                }
                else if (input.button == VIRTUAL_BUTTON_LEFT)
                {
                    /* Loop through the other cards looking for the next occupied slot, or stopping where we started */
                    /* if we hit it again. */
                    do
                    {
                        hoveredIndex -= 1;
                        if (hoveredIndex < 0) /* If trying to hover over a card left of the left-most one. */
                            hoveredIndex = 4; /* Wrap around to the right-most card. */
                    }
                    while (!IsValidCardId(this->cards[hoveredIndex].id) && hoveredIndex != prevHoveredIndex);
                }
            }
        break;

        case VIRTUAL_BUTTON_ACTION:
        case VIRTUAL_BUTTON_CHALLENGE:
            if (hoveredIndex >= 0) /* If a card is hovered. */
                selectedIndex = hoveredIndex; /* The hovered card is now also selected. */
        break;

        case VIRTUAL_BUTTON_CANCEL:
            if (this->hasSelected) /* If a card has been selected. */
                selectedIndex = -1; /* It shouldn't be selected anymore. */
            else
                isExit = true;
        break;

        default: break;
        }
    break;

    case INPUT_MOUSE_HOVER:
    case INPUT_MOUSE_LEFT_DOWN:
        for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
        {
            /* The collision rectangle has the same height and Y position of the card at this index but its width */
            /* extends to beyond the card by including the width of the cursor. This way, hovering over the region to */
            /* the side of the card that would normally hold the cursor also counts towards a potential collision. */
            const float cursorWidth = (float)this->_cursor.rect.width;
            const Rectangle collisionRect
            {
                /* x: */ GetRectLeftEdgeX(this->_cardViews[i].rect) - (this->isMirrored ? 0.0f : cursorWidth),
                /* y: */ this->_cardViews[i].rect.y,
                /* width: */ this->_cardViews[i].rect.width + cursorWidth,
                /* height: */ this->_cardViews[i].rect.height
            };

            if (input.action == INPUT_MOUSE_HOVER && IsValidCardId(this->cards[i].id) &&
                CheckCollisionPointRec(Vector2iToVector2(input.position), collisionRect))
            {
                /* For mouse hovers, if this slot isn't empty and the mouse collided with the collision rectangle. */

                hoveredIndex = i;
                break;
            }
            else if (input.action == INPUT_MOUSE_LEFT_DOWN && hoveredIndex >= 0 && hoveredIndex <= 4 &&
                CheckCollisionPointRec(Vector2iToVector2(input.position), collisionRect))
            {
                /* For mouse left clicks, if the card is hovered over and the click was inside it. */

                selectedIndex = hoveredIndex; /* The hovered card is now also selected. */
                break;
            }
        }
    break;

    case INPUT_MOUSE_RIGHT_DOWN:
        if (this->hasSelected) /* If a card has been selected. */
            selectedIndex = -1; /* It shouldn't be selected anymore. */
        else
            isExit = true;
    break;

    default: break;
    }

    /* If a new card was hovered over with this input. */
    if (hoveredIndex != prevHoveredIndex)
    {
        /* Borrow the setter to properly respond by reassigning the member variable and undoing any selection. */
        this->SetHoveredIndex(hoveredIndex);
    }

    if (selectedIndex != prevSelectedIndex)
        this->_SetSelectedIndex(selectedIndex);

    if (isExit && this->onExit) /* If the input caused a back/exit event and there's a valid "on exit" callback. */
    {
        PlayFocusSound();
        this->onExit();
    }

    return hoveredIndex != prevHoveredIndex || selectedIndex != prevSelectedIndex;
}

void HorizontalCardHandWidget::Resize(int width, int height)
{
    this->CardHandWidgetBase::Resize(width, height);

    /* This horizontal hand widget lays cards out horizontally with spacing between them like so: */
    /*   -------------------------------------------------------   */
    /*   |   |     |   |     |   |     |   |     |   |     |   |   */
    /*   | > |  0  |   |  1  |   |  2  |   |  3  |   |  4  |   |   */
    /*   |   |     |   |     |   |     |   |     |   |     |   |   */
    /*   -------------------------------------------------------   */
    /* When not mirrored, the cursor is to the left of the card it points at, with space reserved for it, as shown */
    /* above. When mirrored, the cursor is to the right of the card. */

    const float combinedWidth = (float)width / 5.0f; /* Combined with of a single card and cursor. */
    const float cursorWidth   = (float)this->_cursor.rect.width;
    const float cardWidth     = combinedWidth - cursorWidth;
    const float cardHeight    = (float)height;
    const float y             = (float)GetRectTopEdgeYi(this->rect);
    float x = (float)GetRectLeftEdgeXi(this->rect) + (this->isMirrored ? 0.0f : cursorWidth);
    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
    {
        this->_cardViews[i].Move(x, y);
        this->_cardViews[i].Resize(cardWidth, cardHeight);
        x += combinedWidth;
    }
}

void HorizontalCardHandWidget::_MoveInputPrompt(void)
{
    this->inputPrompt.Autosize();
    const int width       = this->inputPrompt.rect.width;
    const int height      = this->inputPrompt.rect.height;
    const int totalHeight = height + (2 * PADDING_IN_PIXELS);
    const int x           = GetRectCenterXi(this->rect) - (width / 2);
    if (totalHeight <= GetRectBottomEdgeYi(gRenderParams.screenRect) - GetRectBottomEdgeYi(this->rect))
    {
        /* If the input prompt fits within the screen rectangle below the hand. */

        this->inputPrompt.Move(x, GetRectBottomEdgeYi(this->rect) + PADDING_IN_PIXELS);
    }
    else if (totalHeight <= GetRectTopEdgeYi(this->rect) - GetRectTopEdgeYi(gRenderParams.screenRect))
    {
        /* If the input prompt fits within the screen rectangle above the hand. */

        this->inputPrompt.Move(x, GetRectTopEdgeYi(this->rect) - height - PADDING_IN_PIXELS);
    }
    else /* If the input prompt doesn't fit above nor below the hand. */
    {
        /* Impossible though it should be, we'll fall back to a position inside the hand's bounds on the bottom edge. */
        this->inputPrompt.Move(x, GetRectBottomEdgeYi(this->rect) - height - PADDING_IN_PIXELS);
    }
}

CardBoardWidget::CardBoardWidget(void) : CardBoard(), Widget()
{
    this->onExit = nullptr;
    this->onSelect = nullptr;
    for (int column = 0; column < 3; column++)
    {
        for (int row = 0; row < 3; row++)
        {
            this->_elementDestRects[column][row]   = RECTANGLE_INIT;
            this->_elementSourceRects[column][row] = RECTANGLE_INIT;
        }
    }

    this->Reset(CARD_ELEMENT_NONE, CARD_ELEMENT_NONE, CARD_ELEMENT_NONE,
                CARD_ELEMENT_NONE, CARD_ELEMENT_NONE, CARD_ELEMENT_NONE,
                CARD_ELEMENT_NONE, CARD_ELEMENT_NONE, CARD_ELEMENT_NONE);

    const int flags = INPUT_PROMPT_FLAG_UP | INPUT_PROMPT_FLAG_RIGHT | INPUT_PROMPT_FLAG_DOWN | INPUT_PROMPT_FLAG_LEFT;
    this->inputPrompt.Add(flags, GetString("MOVE"));
    this->inputPrompt.Add(INPUT_PROMPT_FLAG_ACTION, GetString("SELECT"));
}

bool CardBoardWidget::Respond(const Input& input)
{
    const Vector2i prevHoveredSlot = this->_hoveredSlot;
    const Vector2i prevSelectedSlot = this->_selectedSlot;
    Vector2i hoveredSlot = this->_hoveredSlot;
    Vector2i selectedSlot = this->_selectedSlot;
    bool isExit = false;

    switch (input.action)
    {
    case INPUT_BUTTON_DOWN:
        switch (input.button)
        {
        case VIRTUAL_BUTTON_UP: /* D-pad up. */
        case VIRTUAL_BUTTON_DOWN: /* D-pad down. */
            if (input.button == VIRTUAL_BUTTON_UP)
                hoveredSlot.y -= 1;
            else if (input.button == VIRTUAL_BUTTON_DOWN)
                hoveredSlot.y += 1;

            if (hoveredSlot.x == -1) /* If no column was set. */
                hoveredSlot.x = 1; /* Default to the center column. */

            if (hoveredSlot.y < 0) /* If trying to hover over a slot above the top row. */
                hoveredSlot.y = 2; /* Wrap around to the bottom row. */
            else if (hoveredSlot.y > 2) /* If trying to hover over a lot below the bottom row. */
                hoveredSlot.y = 0; /* Wrap around to the top row. */
        break;

        case VIRTUAL_BUTTON_RIGHT: /* D-pad right. */
        case VIRTUAL_BUTTON_LEFT: /* D-pad left. */
            if (input.button == VIRTUAL_BUTTON_LEFT)
                hoveredSlot.x -= 1;
            else if (input.button == VIRTUAL_BUTTON_RIGHT)
                hoveredSlot.x += 1;

            if (hoveredSlot.y == -1) /* If no row was set. */
                hoveredSlot.y = 1; /* Default to the center row. */

            if (hoveredSlot.x < 0) /* If trying to hover over a slot left of the left-most column. */
                hoveredSlot.x = 2; /* Wrap around to the right-most column. */
            else if (hoveredSlot.x > 2) /* If trying to hover over a slot right of the right-most column. */
                hoveredSlot.x = 0; /* Wrap around to the left-most column. */
        break;

        case VIRTUAL_BUTTON_CANCEL:
            this->_SetSelectedSlot({/* x: */ -1, /* y: */ -1}); /* Deselect anything selected to be safe. */
            isExit = true; /* Treat this like a back event. */
        break;

        case VIRTUAL_BUTTON_ACTION:
        case VIRTUAL_BUTTON_CHALLENGE:
            /* If an in-bounds slot is hovered over and that slot is not occupied with a card. */
            if (hoveredSlot.x >= 0 && hoveredSlot.x <= 2 && hoveredSlot.y >= 0 && hoveredSlot.y <= 2 &&
                !this->IsSlotOccupied(hoveredSlot))
            {
                selectedSlot = hoveredSlot; /* The hovered slot is now the selected slot. */
            }
        break;

        default: break;
        }
        break; /* case INPUT_BUTTON_DOWN */

    case INPUT_MOUSE_HOVER:
        /* Cycle through both dimensions of the cards array. */
        for (int column = 0; column < 3; column++)
        {
            for (int row = 0; row < 3; row++)
            {
                if (CheckCollisionPointRec(Vector2iToVector2(input.position), this->_cardViews[column][row].rect))
                {
                    hoveredSlot.x = column;
                    hoveredSlot.y = row;
                    break;
                }
            }
        }
    break;

    case INPUT_MOUSE_LEFT_DOWN:
        /* If the cursor is hovering over an in-bounds slot. */
        if (hoveredSlot.x >= 0 && hoveredSlot.x <= 2 && hoveredSlot.y >= 0 && hoveredSlot.y <= 2)
        {
            const Rectangle& cardRect = this->_cardViews[hoveredSlot.x][hoveredSlot.y].rect; /* Alias. */
            if (CheckCollisionPointRec(Vector2iToVector2(input.position), cardRect)) /* If inside the card. */
                selectedSlot = hoveredSlot; /* The hovered slot is now the selected slot. */
        }
    break;

    case INPUT_MOUSE_RIGHT_DOWN:
        this->_SetSelectedSlot({/* x: */ -1, /* y: */ -1}); /* Deselect anything selected to be safe. */
        isExit = true; /* Treat this like a back event. */
    break;

    default: break;
    }

    if (hoveredSlot != prevHoveredSlot) /* If a new slot was hovered over with this input. */
    {
        /* Borrow the setter to properly respond by reassigning the member variable, undoing any selection, and */
        /* pointing the cursor at this slot. */
        this->_SetHoveredSlot(hoveredSlot);
    }

    if (selectedSlot != prevSelectedSlot || (isExit && this->onExit))
        PlaySelectSound();

    if (selectedSlot != prevSelectedSlot)
        this->_SetSelectedSlot(selectedSlot);

    if (isExit && this->onExit) /* If the input caused a back/exit event and there's a valid "on exit" callback. */
    {
        PlayFocusSound();
        this->onExit();
    }

    return hoveredSlot != prevHoveredSlot || selectedSlot != prevSelectedSlot;
}

void CardBoardWidget::Load(void)
{
    this->Widget::Load();

    this->_cursor.Load();
}

void CardBoardWidget::Draw(void)
{
    Color elementColor = WHITE;
    if (gConfig.isLightTheme)
        elementColor = COLOR_PRIMARY_DARK;
    else
        elementColor = COLOR_PRIMARY_LIGHT;

    for (int column = 0; column < 3; column++)
    {
        for (int row = 0; row < 3; row++)
        {
            if (IsValidCardId(this->cards[column][row].id)) /* If this slot is not empty. */
                this->_cardViews[column][row].Draw(); /* Draw the card in this slot. */
            else if (this->elements[column][row] > CARD_ELEMENT_NONE &&
                this->elements[column][row] < CARD_ELEMENT_LENGTH) /* If the slot is empty and has an element. */
            {
                /* Draw the element icon in the top-right corner. */
                DrawTexturePro(sDecorationsTexture, this->_elementSourceRects[column][row],
                    this->_elementDestRects[column][row], VECTOR2_INIT, 0.0f, elementColor);
            }
        }
    }

    if (this->_isFocused)
    {
        this->_cursor.isAnimated = IsInputIdle();
        this->_cursor.Draw();
    }

    if (this->isAnimating)
    {
        bool isLayerDone = true;

        for (const Vector2i& slot : this->_slotsToFlip.front())
        {
            if (IsValidBoardSlot(slot)) /* Bounds check. */
            {
                if (this->_cardViews[slot.x][slot.y].isAnimating) /* If this card has not finished its animation. */
                {
                    /* This layer of flips is still animating if any of the cards within it are. */
                    isLayerDone = false; /* Not done yet. */
                }
            }
        }

        if (isLayerDone) /* If all cards in this layer have finished their flip animations. */
        {
            /* Remove the layer that just finished. This returns an iterator pointing to the next layer, or end(). */
            vector<set<Vector2i>>::iterator it = this->_slotsToFlip.erase(this->_slotsToFlip.begin());

            if (it != this->_slotsToFlip.end()) /* If there's at least one layer left to animate. */
            {
                /* Begin the flip animation for this layer. */
                for (const Vector2i& slot : *it)
                {
                    if (IsValidBoardSlot(slot)) /* Bounds check. */
                        this->_cardViews[slot.x][slot.y].AnimateFlip(); /* Begin the animation for this card. */
                }
            }
            else /* If the layer that just finished its animation was the last one. */
                this->isAnimating = false;
        }
    }

    this->Widget::Draw();
}

void CardBoardWidget::Move(int x, int y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);

    this->_MoveInputPrompt();
}

void CardBoardWidget::Translate(int dx, int dy)
{
    this->Widget::Translate(dx, dy);

    for (int column = 0; column < 3; column++)
    {
        for (int row = 0; row < 3; row++)
        {
            this->_cardViews[column][row].Translate((float)dx, (float)dy);
            this->_elementDestRects[column][row].x += dx;
            this->_elementDestRects[column][row].y += dy;
        }
    }

    this->_cursor.Translate(dx, dy);
}

void CardBoardWidget::Resize(int width, int height)
{
    this->Widget::Resize(width, height);

    /* This board widget lays cards out in a 3x3 array. They're positioned like so: */
    /* ----------------------- */
    /* |     | |     | |     | */
    /* | 0,0 | | 1,0 | | 2,0 | */
    /* |     | |     | |     | */
    /* |------ ------- ------| */
    /* |------ ------- ------| */
    /* |     | |     | |     | */
    /* | 0,1 | | 1,1 | | 2,1 | */
    /* |     | |     | |     | */
    /* |------ ------- ------| */
    /* |------ ------- ------| */
    /* |     | |     | |     | */
    /* | 0,2 | | 1,2 | | 2,2 | */
    /* |     | |     | |     | */
    /* ----------------------- */
    /* ...with one-pixel spacing between each card. */

    /* Calculate the dimensions of a card in screen coordinates. */
    const float cardWidth  = (float)CARD_WIDTH_IN_PIXELS;
    const float cardHeight = (float)CARD_HEIGHT_IN_PIXELS;

    float x = GetRectLeftEdgeXi(this->rect);
    for (int column = 0; column < 3; column++)
    {
        float y = GetRectTopEdgeYi(this->rect);
        for (int row = 0; row < 3; row++)
        {
            this->_cardViews[column][row].Move(x, y);
            this->_cardViews[column][row].Resize(cardWidth, cardHeight);

            /* The element will be half as wide as its slot with an equal height to keep a 1:1 aspect ratio. It will */
            /* be placed in the top-right of the slot just like its placement on cards (that have elements). */
            const Rectangle& cardRect = this->_cardViews[column][row].rect; /* Alias. */
            const float elementWidth = cardRect.width / 2.0f;
            this->_elementDestRects[column][row].width  = elementWidth;
            this->_elementDestRects[column][row].height = elementWidth;
            /* The -1 and +1 place a single pixel between the icon and the edge of the slot. Padding looks nice. */
            this->_elementDestRects[column][row].x = GetRectRightEdgeX(cardRect) - elementWidth - 1.0f;
            this->_elementDestRects[column][row].y = GetRectTopEdgeY(cardRect) + 1.0f;

            y += cardHeight + 1.0f; /* +1 to add a pixel of spacing. */
        }
        x += cardWidth + 1.0f; /* +1 to add a pixel of spacing. */
    }

    this->_MoveInputPrompt();
}

bool CardBoardWidget::TryPlayCard(const Card& card, const Vector2i& slot, CardResult* outResultPtr)
{
    if (!outResultPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to CardBoardWidget::TryPlayCard()");
        return false;
    }
    *outResultPtr = CARDRESULT_INIT; /* Assign a default value just so it isn't based on random memory. */

    if (!IsValidCardId(card.id))
    {
        TraceLog(LOG_WARNING, "DD: Tried to play a card with an invalid ID (%d)", card.id);
        return false;
    }

    if (this->IsSlotOccupied(slot))
    {
        TraceLog(LOG_WARNING, "DD: Tried to play a card in an occupied or out-of-bounds slot");
        return false;
    }

    /* Visually add the card being played on the board by updating the values of the existing-but-invalid card view */
    /* with the values of the card being played. */
    CardView& cardView = this->_cardViews[slot.x][slot.y]; /* Alias. */
    cardView.isPlayerOwned = card.isPlayerOwned;
    cardView.isFaceUp = true;
    cardView.SetId(card.id);

    /* Compare the element of the slot with the element of the card. If the slot has an element, matching elements */
    /* give the card a +1 modifier while any others give it a -1. */
    const int slotElement = this->elements[slot.x][slot.y];
    if (slotElement != CARD_ELEMENT_NONE)
        cardView.SetModifier(slotElement == cardView.element ? 1 : -1);

    /* If the elemental rule is in effect and the slot the card was played at has an element. */
    if (IsElementalEnabled(gCardParams.ruleFlags) && this->elements[slot.x][slot.y] != CARD_ELEMENT_NONE)
    {
        if (this->_cardViews[slot.x][slot.y].element == this->elements[slot.x][slot.y]) /* If the elements match. */
            this->_cardViews[slot.x][slot.y].modifier = 1; /* Apply a +1 to the card's four ranks. */
        else /* If the slot and card both have elements but they differ. */
            this->_cardViews[slot.x][slot.y].modifier = -1; /* Apply a -1 to the card's four ranks. */
    }

    /* Use the base function to actually due all the card flipping logic. This will update the 'cards' array. */
    CardResult result; /* Output parameter. */
    if (!this->CardBoard::TryPlayCard(card, slot, &result))
        return false;

    if (gConfig.areAnimationsEnabled) /* If animations are enabled. */
    {
        /* Begin the flipping animations. The card views' ownership will change during this animation. */
        this->_AnimateFlips(result);
        /* If an animation began (i.e. if 1+ card[s] changed ownership this turn), 'isAnimating' will be `true`. */
    }
    else /* If animations are disabled. */
    {
        /* Immediately update the card views' ownership to match the card models. */
        for (int column = 0; column < 3; column++)
        {
            for (int row = 0; row < 3; row++)
            {
                if (column != slot.x || row != slot.y) /* If not the slot of the card we just added. */
                {
                    /* Sync the card widget with the card model. */
                    this->_cardViews[column][row].isPlayerOwned = this->cards[column][row].isPlayerOwned;
                }
            }
        }
    }

    *outResultPtr = result;
    return true;
}

void CardBoardWidget::Reset(int e00, int e10, int e20, int e01, int e11, int e21, int e02, int e12, int e22)
{
    this->CardBoard::Reset(e00, e10, e20, e01, e11, e21, e02, e12, e22);

    this->hasSelected = false;
    this->isAnimating = false;
    for (int column = 0; column < 3; column++)
    {
        for (int row = 0; row < 3; row++)
        {
            this->_cardViews[column][row].SetId(-1);
            this->_elementSourceRects[column][row] = _GetElementSourceRect(true, this->elements[column][row]);
        }
    }
    this->_hoveredSlot = {/* x: */ -1, /* y: */ -1};
    this->_selectedSlot = this->_hoveredSlot;
    this->_slotsToFlip.clear();
}

void CardBoardWidget::HoverCenter(void)
{
    this->_SetHoveredSlot({/* x: */ 1, /* y: */ 1}); /* Hover over the center slot. */
    this->_selectedSlot = {/* x: */ -1, /* y: */ -1}; /* Invalidate the selected slot. */
    this->hasSelected = false; /* Indicate that no slot is selected. */
}

bool CardBoardWidget::TryGetSlotRect(const Vector2i& slot, Rectangle* outRectPtr) const
{
    if (!outRectPtr) /* Null check. */
        return false;

    if (!IsValidBoardSlot(slot)) /* If the given column or row is out-of-bounds. */
    {
        *outRectPtr = RECTANGLE_INIT; /* Assign a zeroed rectangle to the output so it isn't based on random memory. */
        return false;
    }

    *outRectPtr = this->_cardViews[slot.x][slot.y].rect;
    return true;
}

bool CardBoardWidget::TryGetSelectedSlot(Vector2i* outSlotPtr) const
{
    if (!outSlotPtr) /* Null check. */
        return false;

    /* If no card is selected, the selected column or row is out-of-bounds, or the card at the selected slot is */
    /* already occupied. */
    if (!this->hasSelected || this->_selectedSlot.x < 0 || this->_selectedSlot.x > 2 || this->_selectedSlot.y < 0 ||
        this->_selectedSlot.x > 2 || this->IsSlotOccupied(this->_selectedSlot))
    {
        *outSlotPtr = Vector2i(); /* Assign a default vector to the output so it isn't based on random memory. */
        return false;
    }

    *outSlotPtr = this->_selectedSlot;
    return true;
}

void CardBoardWidget::_SetHoveredSlot(const Vector2i& slot)
{
    this->hasSelected = false;
    this->_hoveredSlot = slot;
    this->_selectedSlot = {/* x: */ -1, /* y: */ -1};

    if (IsValidBoardSlot(slot)) /* Bounds check. */
    {
        /* Place the cursor inside the slot it's meant to point at. This is along the slot's left edge like: */
        /*    --------   */
        /*    |      |   */
        /*    | >    |   */
        /*    |      |   */
        /*    --------   */
        const Rectanglei cardRect = RectangleToRectanglei(this->_cardViews[slot.x][slot.y].rect);
        this->_cursor.Move(GetRectLeftEdgeXi(cardRect), GetRectCenterYi(cardRect) - (this->_cursor.rect.height / 2));
    }
}

void CardBoardWidget::_SetSelectedSlot(const Vector2i& slot)
{
    if (this->IsSlotEmpty(slot)) /* If the slot is empty and, therefore, a card may be placed in it. */
    {
        this->_SetHoveredSlot({/* x: */ -1, /* y: */ -1});
        this->_selectedSlot = slot;
        this->hasSelected = true;

        if (this->onSelect) /* If there is a valid "on select" callback. */
        {
            PlaySelectSound();
            this->onSelect(slot);
        }
    }
    else /* If the would-be selected slot already has a card in it. Or if it's not in-bounds, like (-1, -1). */
    {
        this->_selectedSlot = {/* x: */ -1, /* y: */ -1};
        this->hasSelected = false;
    }
}

void CardBoardWidget::_AnimateFlips(const CardResult& result)
{
    /* The goal is to animate card flips in the order and layers in which they happen. Here, layers refers to the */
    /* possible chained series of card flips that can result from the combo rule. If the first card played flipped */
    /* others via the e.g. plus rule, and those flipped cards flipped others in turn, then those cards flipped by the */
    /* plus rule should flip together followed by the cards flipped in turn. */

    if (!result.flippedSlots.empty())
    {
        this->_slotsToFlip = result.flippedSlots;

        for (const Vector2i& slot : this->_slotsToFlip.front())
        {
            if (IsValidBoardSlot(slot)) /* Bounds check. */
                this->_cardViews[slot.x][slot.y].AnimateFlip(); /* Begin the animation for this card. */
        }
    }

    /* The board widget is animating one or more card flips if this queue is not empty. */
    this->isAnimating = !this->_slotsToFlip.empty();
}

void CardBoardWidget::_MoveInputPrompt(void)
{
    this->inputPrompt.Autosize();
    const int width       = this->inputPrompt.rect.width;
    const int height      = this->inputPrompt.rect.height;
    const int totalHeight = height + (2 * PADDING_IN_PIXELS);
    const int x           = GetRectCenterXi(this->rect) - (width / 2);
    if (totalHeight <= GetRectBottomEdgeYi(gRenderParams.screenRect) - GetRectBottomEdgeYi(this->rect))
    {
        /* If the input prompt fits within the screen rectangle below the board. */

        this->inputPrompt.Move(x, GetRectBottomEdgeYi(this->rect) + PADDING_IN_PIXELS);
    }
    else if (totalHeight <= GetRectTopEdgeYi(this->rect) - GetRectTopEdgeYi(gRenderParams.screenRect))
    {
        /* If the input prompt fits within the screen rectangle above the board. */

        this->inputPrompt.Move(x, GetRectTopEdgeYi(this->rect) - height - PADDING_IN_PIXELS);
    }
    else /* If the input prompt doesn't fit above nor below the board. */
    {
        /* This board widget is only used in one screen where there will be some space above and below it so this */
        /* should be impossible. Impossible though it should be, we'll fall back to a position inside the board's */
        /* bounds on the bottom edge. */
        this->inputPrompt.Move(x, GetRectBottomEdgeYi(this->rect) - height - PADDING_IN_PIXELS);
    }
}

CardDeckWidget::CardDeckWidget(void) : Widget()
{
    this->onExit = nullptr;
    this->onSelect = nullptr;
    for (int column = 0; column < NUM_CARDS_PER_LEVEL; column++)
    {
        for (int row = 0; row < NUM_CARD_LEVELS; row++)
        {
            this->_cells[column][row] = RECTANGLE_INIT;
            this->_boxes[column][row] = RECTANGLE_INIT;
        }
    }
    this->_hoveredCell = VECTOR2I_INIT;
    for (int id = 0; id < NUM_CARDS; id++)
        this->_counts[id] = 0;

    this->_countLabel.hAlignment = H_ALIGNMENT_CENTER;

    this->_countLabel.Set("x000");
    this->_backLabel.Set(GetString("BACK"));
    this->SetDeck(gSave.deck);

    const int flags = INPUT_PROMPT_FLAG_UP | INPUT_PROMPT_FLAG_RIGHT | INPUT_PROMPT_FLAG_DOWN | INPUT_PROMPT_FLAG_LEFT;
    this->inputPrompt.Add(flags, GetString("MOVE"));
    this->inputPrompt.Add(INPUT_PROMPT_FLAG_ACTION, GetString("SELECT"));
}

bool CardDeckWidget::Respond(const Input& input)
{
    Vector2i hoveredCell = this->_hoveredCell;
    const Vector2i prevHoveredCell = hoveredCell;
    int hoveredId = CardDeckWidget::_GetIdFromColumnRow(this->_hoveredCell.x, this->_hoveredCell.y);
    const int prevHoveredId = hoveredId;
    bool isExit = false;
    int selectedId = -1; /* 0+ means the user wants to select the card with this ID. */

    switch (input.action)
    {
    case INPUT_BUTTON_DOWN:
        switch (input.button)
        {
        case VIRTUAL_BUTTON_UP: /* Directional up. */
        case VIRTUAL_BUTTON_DOWN: /* Directional down. */
        case VIRTUAL_BUTTON_RIGHT: /* Directional right. */
        case VIRTUAL_BUTTON_LEFT: /* Directional left. */
        {
            int column = this->_hoveredCell.x;
            int row    = this->_hoveredCell.y;
            
            if (input.button == VIRTUAL_BUTTON_UP)
                row -= 1;
            else if (input.button == VIRTUAL_BUTTON_DOWN)
                row += 1;
            else if (input.button == VIRTUAL_BUTTON_RIGHT)
                column += 1;
            else if (input.button == VIRTUAL_BUTTON_LEFT)
                column -= 1;

            if (column >= NUM_CARDS_PER_LEVEL) /* If we went too far to the right. */
                column = 0; /* Wrap around to the left-most column */
            else if (column < 0) /* If we went too far to the left. */
                column = NUM_CARDS_PER_LEVEL - 1; /* Wrap around to the right-most column. */

            if (row > NUM_CARD_LEVELS) /* If we went too far down. */
                row = 0; /* Wrap around to the top-most row. */
            else if (row < 0) /* If we went too far up. */
                row = NUM_CARD_LEVELS; /* Wrap around to the bottom-most row. */

            if (prevHoveredId == NUM_CARDS &&
                (input.button == VIRTUAL_BUTTON_UP || input.button == VIRTUAL_BUTTON_DOWN))
            {
                /* If previously hovering over the "BACK" button and up or down was pressed. */

                /* Special case. The button is placed on its own row and there's no cell that's objectively above or */
                /* below it. */

                if (input.button == VIRTUAL_BUTTON_UP) /* If the cursor should move up. */
                {
                    /* Move up to the bottom-right cell just above the "BACK" button. */
                    row    = NUM_CARD_LEVELS - 1;
                    column = NUM_CARDS_PER_LEVEL - 1;
                }
                else /* If the cursor should move down. */
                {
                    /* Nothing is below the "BACK" button. Wrap around to the top-right cell, opposite the button. */
                    row    = 0;
                    column = NUM_CARDS_PER_LEVEL - 1;
                }
            }

            hoveredCell.x = column;
            hoveredCell.y = row;

            /* Calculate the card ID from the column and row. */
            hoveredId = CardDeckWidget::_GetIdFromColumnRow(column, row);
            if (!IsValidCardId(hoveredId)) /* If the would-be ID is an invalid card ID. */
                hoveredId = NUM_CARDS; /* Hover over the "BACK" button. */
        }
        break;

        case VIRTUAL_BUTTON_ACTION:
            if (IsValidCardId(hoveredId))
                selectedId = hoveredId;
            else
                isExit = true;
        break;

        case VIRTUAL_BUTTON_CANCEL:
            isExit = true;
        break;

        default: break;
        }
    break;

    case INPUT_MOUSE_HOVER:
    case INPUT_MOUSE_LEFT_DOWN:
    {
        if (CheckCollisionPointReci(input.position, this->_backLabel.rect))
        {
            /* If the mouse is hovering over the "BACK" button. */
            hoveredCell.x = -1;
            hoveredCell.y = -1;
            hoveredId = NUM_CARDS; /* We use NUM_CARDS to indicate the "BACK" button is hovered over. */

            if (input.action == INPUT_MOUSE_LEFT_DOWN) /* If a left-click, not just hovering. */
                isExit = true;
        }
        else
        {
            /* Loop through the cells to find which, if any, the mouse is currently hovering over. */
            bool isColliding = false; /* Assigned to `true` if hovering over a cell, or close enough to one. */
            for (int column = 0; column < NUM_CARDS_PER_LEVEL && !isColliding; column++)
            {
                for (int row = 0; row < NUM_CARD_LEVELS; row++)
                {
                    Rectanglei collisionRect = RectangleToRectanglei(this->_boxes[column][row]);
                    /* The collision rectangle will be wider than the cell where its total width is <width of cell> + */
                    /* <width of cursor>. This width is added to the left of the cell, where the cursor would go. */
                    collisionRect.x     -= this->_cursor.rect.width;
                    collisionRect.width += this->_cursor.rect.width;
                    isColliding = CheckCollisionPointReci(input.position, collisionRect);
                    if (isColliding)
                    {
                        hoveredCell.x = column;
                        hoveredCell.y = row;
                        hoveredId = CardDeckWidget::_GetIdFromColumnRow(column, row);
                        if (input.action == INPUT_MOUSE_LEFT_DOWN) /* If a left-click, not just hovering. */
                            selectedId = hoveredId;
                        break;
                    }
                }
            }
        }
    }
    break;

    case INPUT_MOUSE_RIGHT_DOWN:
        isExit = true;
    break;

    default: break;
    }

    if (hoveredCell != prevHoveredCell)
        this->_SetHoveredCell(hoveredCell);

    if (IsValidCardId(selectedId) && this->onSelect)
    {
        PlaySelectSound();
        this->onSelect(selectedId);
    }
    else
        selectedId = -1; /* Prevents this function from returning `true` if making a callback isn't possible. */

    if (isExit && this->onExit)
    {
        PlayFocusSound();
        this->onExit();
    }

    return isExit || selectedId > 0 || hoveredId != prevHoveredId;
}

void CardDeckWidget::Load(void)
{
    this->Widget::Load();

    this->_frame.Load();
    this->_cursor.Load();
    this->_countLabel.Load();
    this->_backLabel.Load();
}

void CardDeckWidget::Draw(void)
{
    this->_frame.Draw();
    this->_card.Draw();

    Color color = WHITE;
    if (gConfig.isLightTheme)
        color = COLOR_PRIMARY_DARK;
    else
        color = COLOR_PRIMARY_LIGHT;

    for (int column = 0; column < NUM_CARDS_PER_LEVEL; column++)
    {
        for (int row = 0; row < NUM_CARD_LEVELS; row++)
        {
            const int id = CardDeckWidget::_GetIdFromColumnRow(column, row);
            if (IsValidCardId(id) && this->_counts[id] > 0)
                DrawRectangleRec(this->_boxes[column][row], color);
            else
                DrawRectangleLinesEx(this->_boxes[column][row], 1.0f, color);
        }
    }

    if (this->_isFocused)
        this->_cursor.Draw();

    this->_countLabel.Draw();
    this->_backLabel.Draw();

    this->Widget::Draw();
}

void CardDeckWidget::Move(int x, int y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);

    this->_MoveInputPrompt();
}

void CardDeckWidget::Translate(int dx, int dy)
{
    this->Widget::Translate(dx, dy);

    this->_frame.Translate(dx, dy);
    this->_cursor.Translate(dx, dy);
    this->_card.Translate((float)dx, (float)dy);
    this->_countLabel.Translate(dx, dy);
    for (int column = 0; column < NUM_CARDS_PER_LEVEL; column++)
    {
        for (int row = 0; row < NUM_CARD_LEVELS; row++)
        {
            this->_cells[column][row].x += (float)dx;
            this->_cells[column][row].y += (float)dy;
            this->_boxes[column][row].x += (float)dx;
            this->_boxes[column][row].y += (float)dy;
        }
    }
    this->_backLabel.Translate(dx, dy);
}

void CardDeckWidget::Resize(int width, int height)
{
    this->Widget::Resize(width, height);

    /* Resize the frame to use the full width and height of this widget. */
    this->_frame.Resize(width, height);

    /* This widget looks something like this: */
    /*   --------------------------------------------------------------   */
    /*   |   ------------   ■   ■   ■   ■   ■   ■   ■   ■   ■   ■   ■ |   */
    /*   |   |          |   ■   ■   ■   ■   ■   ■   □   □   □   □   □ |   */
    /*   |   |          |   □ > ■   □   ■   □   □   □   □   □   □   □ |   */
    /*   |   |          |   □   □   □   □   □   □   □   □   □   □   □ |   */
    /*   |   |          |   □   □   □   □   □   □   □   □   □   □   □ |   */
    /*   |   |          |   □   □   □   □   □   □   □   □   □   □   □ |   */
    /*   |   ------------   □   □   □   □   □   □   □   □   □   □   □ |   */
    /*   |       x003                                            BACK |   */
    /*   --------------------------------------------------------------   */
    /* The grid on the (upper) right shows something like check boxes. Those that are filled indicate the player has */
    /* at least one copy of a particular card. Each row in the grid is one level of cards. */
    /* The region on the left is a card view showing whichever card the cursor is hovering over. If the player has no */
    /* copies of the card, it shows a generic back side of a card. */
    /* The "x003" text is a label showing how many copies of the card the player owns. */
    /* The "BACK" text is a standard back button, although it's implemented as Label. */

    /* Automatically size the labels so we can know how much height is left for the card and grid. */
    this->_countLabel.Autosize();
    this->_backLabel.Autosize();

    /* Calculate a region for the grid first. Give the grid as much width as reasonably possible by alloting all */
    /* available width to it after accounting for the width of a 3x card view and padding between it and the grid. */
    const Rectanglei cardRect =
    {
        /* x: */ GetRectLeftEdgeXi(this->_frame.innerRect),
        /* y: */ GetRectTopEdgeYi(this->_frame.innerRect),
        /* width: */ this->_frame.innerRect.width / 5,
        /* height: */ this->_frame.innerRect.height - this->_countLabel.rect.height
    };
    const Rectanglei gridRect =
    {
        /* x: */ GetRectRightEdgeXi(cardRect) + PADDING_IN_PIXELS,
        /* y: */ cardRect.y,
        /* width: */ this->_frame.innerRect.width - cardRect.width - PADDING_IN_PIXELS,
        /* height: */ cardRect.height
    };

    /* Size and position the boxes. These are inside the cells of the 10x10 grid. */
    const int cellHeight = gridRect.height / NUM_CARD_LEVELS; /* Each row has one level of cards. */
    const int cellWidth  = gridRect.width / NUM_CARDS_PER_LEVEL; /* One row per level. */
    const int boxWidth   = cellWidth - this->_cursor.rect.width;
    for (int column = 0; column < NUM_CARDS_PER_LEVEL; column++)
    {
        for (int row = 0; row < NUM_CARD_LEVELS; row++)
        {
            this->_cells[column][row] =
            {
                /* x: */ (float)(GetRectLeftEdgeXi(gridRect) + (cellWidth * column)),
                /* y: */ (float)(GetRectTopEdgeYi(gridRect) + (cellHeight * row)),
                /* width: */ (float)cellWidth,
                /* height: */ (float)cellHeight
            };
            this->_boxes[column][row] =
            {
                /* x: */ GetRectRightEdgeX(this->_cells[column][row]) - (float)boxWidth,
                /* y: */ GetRectCenterY(this->_cells[column][row]) - (float)(boxWidth / 2),
                /* width: */ (float)boxWidth,
                /* height: */ (float)boxWidth
            };
        }
    }

    /* Size the card so that it fills the remaining space on the (upper) left and place it there. */
    this->_card.Resize(cardRect.width, cardRect.height);
    this->_card.Move((float)GetRectLeftEdgeXi(this->_frame.innerRect), (float)GetRectTopEdgeYi(this->_frame.innerRect));

    /* Place the count label below the card along the bottom edge of the frame. */
    this->_countLabel.Move(GetRectCenterXi(cardRect) - (this->_countLabel.rect.width / 2),
        GetRectBottomEdgeYi(this->_frame.innerRect) - this->_countLabel.rect.height);

    /* Place the "BACK" label in the bottom-right corner of the frame. */
    this->_backLabel.Move(GetRectRightEdgeXi(gridRect) - this->_backLabel.rect.width,
        GetRectBottomEdgeYi(this->_frame.innerRect) - this->_backLabel.rect.height);

    this->_SetHoveredCell(this->_hoveredCell);

    this->_MoveInputPrompt();
}

void CardDeckWidget::SetDeck(const int deck[NUM_CARDS])
{
    for (int i = 0; i < NUM_CARDS; i++)
        this->_counts[i] = deck[i];

    /* Borrow another function in order to update the count label. The count probably changed. */
    this->_SetHoveredCell({/* x: */ 0, /* y: */ 0});
}

int CardDeckWidget::GetCount(int id) const
{
    return IsValidCardId(id) /* Bounds check. */ ? this->_counts[id] : 0;
}

void CardDeckWidget::Add(int id, int count)
{
    if (!IsValidCardId(id)) /* Also acts as a bounds check as the card count array's indices are IDs. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to add %d card(s) of invalid ID %d to a deck widget", count, id);
        return;
    }
    else if (count < 0)
    {
        TraceLog(LOG_WARNING, "DD: Tried to add negative copies (%d) of card ID %d to a deck widget", count, id);
        return;
    }

    this->_counts[id] += count;
    this->_SetLabelCount(this->_counts[id]);
}

bool CardDeckWidget::TryRemove(int id, int count)
{
    if (!IsValidCardId(id)) /* Also acts as a bounds check as the card count array's indices are IDs. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to remove %d copies of invalid card ID %d from a deck widget", count, id);
        return false;
    }
    else if (count > this->_counts[id]) /* If trying to remove more copies than are in the deck. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to remove %d copies of card ID %d from a deck widget with %d available", count,
            id, this->_counts[id]);
        return false;
    }

    this->_counts[id] -= count;
    this->_SetLabelCount(this->_counts[id]);
    return true;
}

void CardDeckWidget::_SetHoveredCell(const Vector2i& cell)
{
    this->_hoveredCell = cell;
    const int id = CardDeckWidget::_GetIdFromColumnRow(cell.x, cell.y); /* Card ID. */

    if (IsValidCardId(id)) /* If hovering over an in-bounds cell within the grid. Effectively a bounds check. */
    {
        this->_cursor.PointAt(RectangleToRectanglei(this->_boxes[cell.x][cell.y])); /* Point at the cell. */

        /* Update the card view to show the card the cursor is hovering over. */
        if (this->_counts[id] > 0) /* If the player has 1+ copies of the card with this ID. */
        {
            this->_card.SetId(id); /* Update the ranks and element for this ID. */
            this->_card.isFaceUp = true; /* Show the ranks and element rather than the back side of the card. */
        }
        else
            this->_card.isFaceUp = false; /* Show a generic back side of a card, any card. */

        this->_SetLabelCount(this->_counts[id]);
    }
    else /* If not hovering over any cell in the grid. */
        this->_cursor.PointAt(this->_backLabel.rect); /* Hover over the back button. */
}

void CardDeckWidget::_SetLabelCount(int count)
{
    if (count < 0)
    {
        TraceLog(LOG_WARNING, "DD: Attempted to set the count of a deck widget to a negative value (%d)", count);
        count = 0;
    }

    const int digits = 3;
    this->_countLabel.Set(CountToString(count, &digits)); /* Set the label to something like "x005". */
}

void CardDeckWidget::_MoveInputPrompt(void)
{
    this->inputPrompt.Autosize();
    const int width       = this->inputPrompt.rect.width;
    const int height      = this->inputPrompt.rect.height;
    const int totalHeight = height + (2 * PADDING_IN_PIXELS);
    const int x           = GetRectRightEdgeXi(this->rect) - width - PADDING_IN_PIXELS; /* The deck's right edge. */
    if (totalHeight <= GetRectTopEdgeYi(this->rect) - GetRectTopEdgeYi(gRenderParams.screenRect))
    {
        /* If the input prompt fits within the screen rectangle above the deck. */

        this->inputPrompt.Move(x, GetRectTopEdgeYi(this->rect) - height - PADDING_IN_PIXELS);
    }
    else if (totalHeight <= GetRectBottomEdgeYi(gRenderParams.screenRect) - GetRectBottomEdgeYi(this->rect))
    {
        /* If the input prompt fits within the screen rectangle below the deck. */

        this->inputPrompt.Move(x, GetRectBottomEdgeYi(this->rect) + PADDING_IN_PIXELS);
    }
    else /* If the input prompt doesn't fit above nor below the deck. */
    {
        /* We'll fall back to a position inside the deck's bounds in the top-right corner. */
        this->inputPrompt.Move(x, GetRectTopEdgeYi(this->rect) + PADDING_IN_PIXELS);
    }
}

/* static */ int CardDeckWidget::_GetIdFromColumnRow(int column, int row)
{
    const int id = (row * NUM_CARDS_PER_LEVEL) + column;
    return IsValidCardId(id) ? id : -1;
}

/**
 * @brief Gets a source rectangle for the given frame in the coin texture.
 * @param frame The frame number in the flipping coin animation.
 * @return Source rectangle of the coin within the coin texture, or a zeroed rectangle if the frame is not valid.
 */
static Rectangle _GetCoinSourceRect(int frame)
{
    const float width  = (float)sCoinTexture.width / (float)COIN_FRAME_COUNT; /* Frames are lined up horizontally. */
    const float height = (float)sCoinTexture.height;

    return
    {
        /* x: */ width * (float)frame,
        /* y: */ 0.0f,
        /* width: */ width,
        /* height: */ height
    };
}

CoinView::CoinView(void)
{
    this->rect = RECTANGLE_INIT;
    this->_frame = 0;
    this->_frameTimeInSeconds = 0.0f;
    this->_sourceRect = RECTANGLE_INIT;
    this->_innerRect = RECTANGLE_INIT;
}

void CoinView::Load(void)
{
    this->_sourceRect = _GetCoinSourceRect(this->_frame);
}

void CoinView::Draw(void)
{
    /* Increment the frame time counter so we know how long we've spent on the current frame. */
    this->_frameTimeInSeconds += GetFrameTime();

    /* If we've spent enough time on this animation frame. */
    if (this->_frameTimeInSeconds >= COIN_FRAME_TIME_IN_SECONDS)
    {
        /* Step the frame time counter back so it can continue incrementing towards the threshold. */
        this->_frameTimeInSeconds -= COIN_FRAME_TIME_IN_SECONDS;
        /* Continue to the next frame and wrap around to the first frame if this was the last one. */
        this->_frame += 1;
        if (this->_frame >= COIN_FRAME_COUNT)
            this->_frame = 0;
        /* Update the source rectangle in order to draw the appropriate portion of the texture. */
        this->_sourceRect = _GetCoinSourceRect(this->_frame);
    }

    DrawTexturePro(sCoinTexture, this->_sourceRect, this->rect, VECTOR2_INIT, 0.0f, WHITE);
}

void CoinView::Move(float x, float y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);
}

void CoinView::Translate(float dx, float dy)
{
    this->rect.x       += dx;
    this->rect.y       += dy;
    this->_innerRect.x += dx;
    this->_innerRect.y += dy;
}

void CoinView::Resize(float width, float height)
{
    this->rect.width  = width;
    this->rect.height = height;

    /* The inner rectangle, where the coin is actually drawn, needs to have dimensions that are integer multiples of */
    /* a card's native dimensions (AKA integer scaling). Without this, resizing the texture when drawing it will */
    /* distort it in ugly ways. */
    this->_innerRect = GetIntegerScaledInnerRect(this->rect, COIN_FRAME_WIDTH_IN_PIXELS, COIN_FRAME_HEIGHT_IN_PIXELS);
}

bool TryGetRandomPlay(const CardHand& hand, const CardBoard& board, int* outHandIndexPtr, Vector2i* outBoardSlotPtr)
{
    if (!outHandIndexPtr || !outBoardSlotPtr) /* Null checks. */
    {
        TraceLog(LOG_WARNING, "DD: At least one output parameter passed to TryGetRandomPlay() was null");
        return false;
    }

    if (hand.numCards == 0) /* If there are no cards in the hand to be played. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to get a randomized play with an empty card hand");
        *outHandIndexPtr = -1;
        *outBoardSlotPtr = {/* x: */ -1, /* y: */ -1};
        return false;
    }
    else if (board.numCards >= 9) /* If there are no slots available on the board at which to play a card. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to get a randomized play with a hand with %d cards", board.numCards);
        *outHandIndexPtr = -1;
        *outBoardSlotPtr = {/* x: */ -1, /* y: */ -1};
        return false;
    }

    /* Randomly select a card from the hand. */
    vector<int> validIndexesInHand;
    for (int i = 0; i < NUM_CARDS_PER_HAND; i++)
    {
        
        if (IsValidCardId(hand.cards[i].id)) /* If there is a card at this index in the hand. */
            validIndexesInHand.push_back(i); /* Include it in the list of indices to choose from (at random). */
    }
    /* Choose one of the valid hand indices at random. */
    *outHandIndexPtr = validIndexesInHand[GetRandomValue(0, validIndexesInHand.size() - 1)];

    /* Randomly find an open slot on the board to play the card. */
    vector<Vector2i> unoccupiedSlots;
    for (int column = 0; column < 3; column++)
    {
        for (int row = 0; row < 3; row++)
        {
            const Vector2i slot = {/* x: */ column, /* y: */ row};
            if (!board.IsSlotOccupied(slot)) /* If this slot on the board is empty. */
                unoccupiedSlots.push_back(slot); /* Include it in the list of slots to choose from (at random). */
        }
    }

    /* Choose one of the empty board slots at random. */
    *outBoardSlotPtr = unoccupiedSlots[GetRandomValue(0, unoccupiedSlots.size() - 1)];

    return true;
}

/**
 * @brief Holds the parameters and results of a single card play simulation.
 */
typedef struct
{
    int scoreDelta; /**< The change in the (opponent's) score resulting from this play. */
    int handIndex; /**< Index in the hand indicating the card to be played. */
    Vector2i slot; /**< Slot on the board indicating where to play the card. */
} CardPlay;

void SimulatePlays(const CardHand& hand, const CardBoard& board, int difficulty, function<void(int, Vector2i)> onDone)
{
    if (!onDone) /* Null checks. */
    {
        TraceLog(LOG_WARNING, "DD: SimulatePlays() was called with a null \"on done\" callback");
        return;
    }

    if (hand.numCards == 0) /* If there are no cards in the hand to be played. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to simulate a play with an empty card hand");
        return;
    }
    else if (board.numCards >= 9) /* If there are no slots available on the board at which to play a card. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to simulate a play with a hand with %d cards", board.numCards);
        return;
    }

    QueueForBackgroundThread([hand, board, difficulty, onDone](void)
    {
        /* Simulate all possible plays and add them to a collection. One of them will be selected later. */
        vector<CardPlay> simulatedPlays;
        for (int handIndex = 0; handIndex < 5; handIndex++) /* Iterate through the five hand indices. */
        {
            for (int column = 0; column < 3; column++) /* Iterate through the three columns in the board. */
            {
                for (int row = 0; row < 3; row++) /* Iterate through the three rows in the board. */
                {
                    const Vector2i slot = { /* x: */ column, /* y: */ row }; /* Slot in the board. */

                    /* If playing the card at this index in the hand in this board slot is impossible because there */
                    /* is no card at this index in the hand and/or there already is a card on this board slot. */
                    if (!hand.IsIndexOccupied(handIndex) || board.IsSlotOccupied(slot))
                        continue; /* This play is impossible. Continue to the next board slot and/or hand index. */

                    Card card; /* Output parameter. */
                    if (hand.TryGetAt(handIndex, &card))
                    {
                        CardBoard boardCopy = board; /* Make a copy of the board that can be modified. */
                        CardResult result = CARDRESULT_INIT; /* Output parameter. */
                        if (boardCopy.TryPlayCard(card, slot, &result))
                        {
                            simulatedPlays.push_back(
                            {
                                /* scoreDelta: */ result.opponentScoreDelta,
                                /* handIndex: */ handIndex,
                                /* slot: */ slot
                            });
                        }
                        else
                        {
                            TraceLog(LOG_WARNING, "DD: An attempt to simulate a play of card ID %d in slot %s failed",
                                card.id, Vector2iToString(slot).c_str());
                        }
                    }
                }
            }
        }

        int randomHandIndex; /* Output parameter. Potentially used by the second case. */
        Vector2i randomBoardSlot; /* Output parameter. Potentially used by the second case. */
        if (simulatedPlays.size() > 0) /* If there are 1+ possible plays to choose from. */
        {
            TraceLog(LOG_DEBUG, "DD: Simulated %d play(s)", (int)simulatedPlays.size());

            /* Choose a play from the simulated plays. This is semi-random. */
            /* Populate a list of plays with the best changes in score where "best" depends on the difficulty. */
            vector<CardPlay> plays = { simulatedPlays.front() }; /* Initialize with any simulated play. Just in case. */
            int bestScoreDelta = difficulty == CARD_DIFFICULTY_VIZZINI ? 10 : -1;

            string difficultyString = "unknown";
            switch (difficulty)
            {
            case CARD_DIFFICULTY_VIZZINI: difficultyString = "easy";   break;
            case CARD_DIFFICULTY_TESLA:   difficultyString = "meidum"; break;
            case CARD_DIFFICULTY_EULER:   difficultyString = "hard";   break;
            }

            for (const CardPlay& play : simulatedPlays)
            {
                if ((difficulty == CARD_DIFFICULTY_VIZZINI && play.scoreDelta < bestScoreDelta) ||
                    (difficulty == CARD_DIFFICULTY_EULER   && play.scoreDelta > bestScoreDelta))
                {
                    /* If, for Vizzini, this play is worse that the worst-known one or, for Euler, this play is */
                    /* better than the best-known one. */

                    bestScoreDelta = play.scoreDelta;
                    plays.clear();
                    plays.push_back(play);
                }
                else if (play.scoreDelta == bestScoreDelta) /* If equal to the worst/best option(s) known so far. */
                    plays.push_back(play);
            }

            /* Choose a play from the list of best, or worst, plays at random. */
            const CardPlay& selectedPlay = plays[GetRandomValue(0, plays.size() - 1)];
            QueueForMainThread([onDone, selectedPlay](void)
            {
                onDone(selectedPlay.handIndex, selectedPlay.slot);
            });
        }
        else if (TryGetRandomPlay(hand, board, &randomHandIndex, &randomBoardSlot))
        {
            /* If we somehow failed to simulate any opponent plays but randomization succeeded. */

            TraceLog(LOG_WARNING, "DD: Failed to simulate plays - fell back to randomization");
            QueueForMainThread([onDone, randomHandIndex, randomBoardSlot](void)
            {
                onDone(randomHandIndex, randomBoardSlot);
            });
        }
        else
            TraceLog(LOG_ERROR, "DD: Failed opponent simulations AND the randomization fallback");
    });
}
