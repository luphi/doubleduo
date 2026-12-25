/**
 * @file ui.cpp
 * @brief Implementations of most UI components.
 */

#include "ui.hpp"

#include <algorithm> /* std::find(), std::max(), std::min() */
#include <cmath> /* abs(), ceilf(), roundf() */
#include <cstddef> /* size_t */
#include <functional> /* std::function */
#include <string> /* std::string, std::to_string() */
#include <utility> /* std::make_pair(), std::pair */

using std::find;
using std::function;
using std::make_pair;
using std::max;
using std::min;
using std::pair;
using std::string;
using std::to_string;

#include "raylib.h"

#include "audio.hpp"
#include "common.hpp"
#include "constants.hpp"
#include "filesystem.hpp"
#include "globals.hpp"
#include "locale.hpp"
#include "map.hpp"
#include "save.hpp"
#include "screen.hpp"

static Texture2D sFrameTexture = TEXTURE2D_INIT; /**< Texture for Frame. */
static Texture2D sCursorTexture = TEXTURE2D_INIT; /**< Texture for Cursor. */
static Texture2D sPermissionsTexture = TEXTURE2D_INIT; /**< Texture for PermissionsView.  */
static Texture2D sInputPromptsTexture = TEXTURE2D_INIT; /**< Texture with dozens of input prompt icons. */

void LoadUi(void)
{
    /* Generate the frame, cursor, and permissions textures programatically. These textures are small enough that */
    /* this is reasonable and allows the UI to be usable even if no assets are found on disk. */
    /* To see what these look like, visually, open frame.xcf, cursor.xcf, and/or permissions.xcf in the "dev" assets. */
    const Color b = COLOR_GB_BLACK; /* 'b' for "black." */
    const Color w = WHITE; /* 'w' for "white." */
    const Color t = BLANK; /* 't' for "transparent" since 'b' is already used. */
    Color frameData[] =
    {
        /* The upper half of this image is the frame of the light theme. */
        t, t, b, b, b, b, b, b, b, b, b, b, b, b, b, b, t, t,
        t, b, w, w, w, w, w, w, w, w, w, w, w, w, w, w, b, t,
        b, w, w, b, b, b, b, b, b, b, b, b, b, b, b, w, w, b,
        b, w, b, b, b, b, b, b, b, b, b, b, b, b, b, b, w, b,
        b, w, b, b, w, w, w, w, w, w, w, w, w, w, b, b, w, b,
        b, w, b, w, w, w, w, w, w, w, w, w, w, w, w, b, w, b,
        b, w, b, w, w, w, w, w, w, w, w, w, w, w, w, b, w, b,
        b, w, b, w, w, w, w, w, w, w, w, w, w, w, w, b, w, b,
        b, w, b, w, w, w, w, w, w, w, w, w, w, w, w, b, w, b,
        b, w, b, w, w, w, w, w, w, w, w, w, w, w, w, b, w, b,
        b, w, b, w, w, w, w, w, w, w, w, w, w, w, w, b, w, b,
        b, w, b, w, w, w, w, w, w, w, w, w, w, w, w, b, w, b,
        b, w, b, w, w, w, w, w, w, w, w, w, w, w, w, b, w, b,
        b, w, b, w, w, w, w, w, w, w, w, w, w, w, w, b, w, b,
        b, w, w, b, b, b, b, b, b, b, b, b, b, b, b, w, w, b,
        b, b, w, w, w, w, w, w, w, w, w, w, w, w, w, w, b, b,
        t, b, b, b, b, b, b, b, b, b, b, b, b, b, b, b, b, t,
        t, t, b, b, b, b, b, b, b, b, b, b, b, b, b, b, t, t,
        /* The lower half of this image is the frame of the dark theme. Same as the above, but with inverted colors. */
        t, t, w, w, w, w, w, w, w, w, w, w, w, w, w, w, t, t,
        t, w, b, b, b, b, b, b, b, b, b, b, b, b, b, b, w, t,
        w, b, b, w, w, w, w, w, w, w, w, w, w, w, w, b, b, w,
        w, b, w, w, w, w, w, w, w, w, w, w, w, w, w, w, b, w,
        w, b, w, w, b, b, b, b, b, b, b, b, b, b, w, w, b, w,
        w, b, w, b, b, b, b, b, b, b, b, b, b, b, b, w, b, w,
        w, b, w, b, b, b, b, b, b, b, b, b, b, b, b, w, b, w,
        w, b, w, b, b, b, b, b, b, b, b, b, b, b, b, w, b, w,
        w, b, w, b, b, b, b, b, b, b, b, b, b, b, b, w, b, w,
        w, b, w, b, b, b, b, b, b, b, b, b, b, b, b, w, b, w,
        w, b, w, b, b, b, b, b, b, b, b, b, b, b, b, w, b, w,
        w, b, w, b, b, b, b, b, b, b, b, b, b, b, b, w, b, w,
        w, b, w, b, b, b, b, b, b, b, b, b, b, b, b, w, b, w,
        w, b, w, b, b, b, b, b, b, b, b, b, b, b, b, w, b, w,
        w, b, b, w, w, w, w, w, w, w, w, w, w, w, w, b, b, w,
        w, w, b, b, b, b, b, b, b, b, b, b, b, b, b, b, w, w,
        t, w, w, w, w, w, w, w, w, w, w, w, w, w, w, w, w, t,
        t, t, w, w, w, w, w, w, w, w, w, w, w, w, w, w, t, t
    };
    Color cursorData[] =
    {
        /* The upper half of this image is the cursor of the light theme.  */
        b, b, t, t, t, t, t, t, b, t, t, t,
        b, b, b, t, t, t, t, b, b, b, t, t,
        b, b, b, b, t, t, b, b, b, b, b, t,
        b, b, b, b, b, b, b, b, b, b, b, b,
        b, b, b, b, t, b, b, b, b, b, b, b,
        b, b, b, t, t, t, t, t, t, t, t, t,
        b, b, t, t, t, t, t, t, t, t, t, t,
        /* The lower half of this image is the cursor of the dark theme. Same as the above, but white. */
        w, w, t, t, t, t, t, t, w, t, t, t,
        w, w, w, t, t, t, t, w, w, w, t, t,
        w, w, w, w, t, t, w, w, w, w, w, t,
        w, w, w, w, w, w, w, w, w, w, w, w,
        w, w, w, w, t, w, w, w, w, w, w, w,
        w, w, w, t, t, t, t, t, t, t, t, t,
        w, w, t, t, t, t, t, t, t, t, t, t
    };
    Color permissionsData[] =
    {
        /* The upper half of this image is the maru (〇). */
        /* (By using just transparent and white pixels, the color can set programatically at draw time.) */
        t, t, t, t, t, t, w, w, w, w, t, t, t, t, t, t,
        t, t, t, t, w, w, w, w, w, w, w, w, t, t, t, t,
        t, t, t, w, w, w, w, w, w, w, w, w, w, t, t, t,
        t, t, w, w, w, w, t, t, t, t, w, w, w, w, t, t,
        t, w, w, w, w, t, t, t, t, t, t, w, w, w, w, t,
        t, w, w, w, t, t, t, t, t, t, t, t, w, w, w, t,
        w, w, w, t, t, t, t, t, t, t, t, t, t, w, w, w,
        w, w, w, t, t, t, t, t, t, t, t, t, t, w, w, w,
        w, w, w, t, t, t, t, t, t, t, t, t, t, w, w, w,
        w, w, w, t, t, t, t, t, t, t, t, t, t, w, w, w,
        t, w, w, w, t, t, t, t, t, t, t, t, w, w, w, t,
        t, w, w, w, w, t, t, t, t, t, t, w, w, w, w, t,
        t, t, w, w, w, w, t, t, t, t, w, w, w, w, t, t,
        t, t, t, w, w, w, w, w, w, w, w, w, w, t, t, t,
        t, t, t, t, w, w, w, w, w, w, w, w, t, t, t, t,
        t, t, t, t, t, t, w, w, w, w, t, t, t, t, t, t,
        /* The lower half of this image is the batsu (✕). */
        t, t, t, t, t, t, t, t, t, t, t, t, t, t, t, t,
        t, t, w, w, t, t, t, t, t, t, t, t, w, w, t, t,
        t, w, w, w, w, t, t, t, t, t, t, w, w, w, w, t,
        t, w, w, w, w, w, t, t, t, t, w, w, w, w, w, t,
        t, t, w, w, w, w, w, t, t, w, w, w, w, w, t, t,
        t, t, t, w, w, w, w, w, w, w, w, w, w, t, t, t,
        t, t, t, t, w, w, w, w, w, w, w, w, t, t, t, t,
        t, t, t, t, t, w, w, w, w, w, w, t, t, t, t, t,
        t, t, t, t, t, w, w, w, w, w, w, t, t, t, t, t,
        t, t, t, t, w, w, w, w, w, w, w, w, t, t, t, t,
        t, t, t, w, w, w, w, w, w, w, w, w, w, t, t, t,
        t, t, w, w, w, w, w, t, t, w, w, w, w, w, t, t,
        t, w, w, w, w, w, t, t, t, t, w, w, w, w, w, t,
        t, w, w, w, w, t, t, t, t, t, t, w, w, w, w, t,
        t, t, w, w, t, t, t, t, t, t, t, t, w, w, t, t,
        t, t, t, t, t, t, t, t, t, t, t, t, t, t, t, t
    };
    const Image frameImage =
    {
        /* data: */ frameData,
        /* width: */ 18, /* 18 pixels wide. */
        /* height: */ 36, /* 36 pixels tall. */
        /* mipmaps: */ 1,
        /* format: */ PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 /* Typical RGBA. */
    };
    const Image cursorImage =
    {
        /* data: */ cursorData,
        /* width: */ 12, /* 12 pixels wide. */
        /* height: */ 14, /* 14 pixels tall. */
        /* mipmaps: */ 1,
        /* format: */ PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 /* Typical RGBA. */
    };
    const Image permissionsImage =
    {
        /* data: */ permissionsData,
        /* width: */ 16, /* 16 pixels wide. */
        /* height: */ 32, /* 32 pixels tall. */
        /* mipmaps: */ 1,
        /* format: */ PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 /* Typical RGBA. */
    };
    sFrameTexture = LoadTextureFromImage(frameImage);
    sCursorTexture = LoadTextureFromImage(cursorImage);
    sPermissionsTexture = LoadTextureFromImage(permissionsImage);
    /* Normally, UnloadImage() would be called on an image. However, the images and data here are allocated on the */
    /* stack and will be safely freed when this function exits. */

    /* Load a generic UI texture from disk. */
    sInputPromptsTexture = LoadTexture(PathAppend(GetUiDirectory(), INPUT_PROMPTS_TEXTURE_FILE_NAME).c_str());

    /* Use bilinear resizing for the input prompts texture. It's relatively high-res and benefits from it. */
    SetTextureFilter(sInputPromptsTexture, TEXTURE_FILTER_BILINEAR);
}

void UnloadUi(void)
{
    UnloadTexture(sFrameTexture);
    UnloadTexture(sCursorTexture);
    UnloadTexture(sInputPromptsTexture);
    UnloadTexture(sPermissionsTexture);
}

View::View(void)
{
    this->rect = RECTANGLEI_INIT;
}

View::~View(void)
{
}

void View::Load(void)
{
}

void View::Draw()
{
}

void View::Move(int x, int y)
{
    this->rect.x = x;
    this->rect.y = y;
}

void View::Translate(int dx, int dy)
{
    this->rect.x += dx;
    this->rect.y += dy;
}

void View::Resize(int width, int height)
{
    this->rect.width  = width;
    this->rect.height = height;
}

/* static */ void View::ClampInScreen(View* viewPtr)
{
    if (!viewPtr) /* Null check. */
        return;

    const Rectanglei& viewRect = viewPtr->rect; /* Alias. */
    const Rectanglei& screenRect = GetPaddedRecti(gRenderParams.screenRect);
 
    if (GetRectRightEdgeXi(viewRect) > GetRectRightEdgeXi(screenRect)) /* If the view extends too far right. */
    {
        const int overrun = abs(GetRectRightEdgeXi(viewRect) - GetRectRightEdgeXi(screenRect));
        viewPtr->Translate(-overrun , 0.0f); /* Move the view left just enough to fit. */
    }

    if (GetRectLeftEdgeXi(viewRect) < GetRectLeftEdgeXi(screenRect)) /* If the view extends too far left. */
    {
        const int overrun = abs(GetRectLeftEdgeXi(viewRect) - GetRectLeftEdgeXi(screenRect));
        viewPtr->Translate(overrun, 0.0f); /* Move the view right just enough to fit. */
    }

    if (GetRectBottomEdgeYi(viewRect) > GetRectBottomEdgeYi(screenRect)) /* If the view extends too far down. */
    {
        const int overrun = abs(GetRectBottomEdgeYi(viewRect) - GetRectBottomEdgeYi(screenRect));
        viewPtr->Translate(0.0f , -overrun); /* Move the view up just enough to fit. */
    }

    if (GetRectTopEdgeYi(viewRect) < GetRectTopEdgeYi(screenRect)) /* If the view extends too far up. */
    {
        const int overrun = abs(GetRectTopEdgeYi(viewRect) - GetRectTopEdgeYi(screenRect));
        viewPtr->Translate(0.0f, overrun); /* Move the view down just enough to fit. */
    }
}

Frame::Frame(void) : View()
{
    this->innerRect =
    {
        /* x: */ BORDER_THICKNESS_IN_PIXELS,
        /* y: */ BORDER_THICKNESS_IN_PIXELS,
        /* width: */ 0,
        /* height: */ 0
    };

    for (int i = 0; i < FRAME_INDICES_LENGTH; i++)
    {
        this->_sourceRects[i] = RECTANGLE_INIT;
        this->_destRects[i] = RECTANGLE_INIT;
    }
}

void Frame::Load(void)
{
    const float cellWidth  = (float)sFrameTexture.width  / 3.0f;
    const float cellHeight = (float)sFrameTexture.height / 6.0f;

    for (int i = 0; i < FRAME_INDICES_LENGTH; i++)
    {
        this->_sourceRects[i].width  = cellWidth;
        this->_sourceRects[i].height = cellHeight;
    }

    this->_sourceRects[FRAME_INDICES_TOP].x = 1.0f * cellWidth;
    this->_sourceRects[FRAME_INDICES_TOP].y = gConfig.isLightTheme ? 0.0f * cellHeight : 3.0f * cellHeight;
    this->_sourceRects[FRAME_INDICES_RIGHT].x = 2.0f * cellWidth;
    this->_sourceRects[FRAME_INDICES_RIGHT].y = gConfig.isLightTheme ? 1.0f * cellHeight : 4.0f * cellHeight;
    this->_sourceRects[FRAME_INDICES_BOTTOM].x = 1.0f * cellWidth;
    this->_sourceRects[FRAME_INDICES_BOTTOM].y = gConfig.isLightTheme ? 2.0f * cellHeight : 5.0f * cellHeight;
    this->_sourceRects[FRAME_INDICES_LEFT].x = 0.0f * cellWidth;
    this->_sourceRects[FRAME_INDICES_LEFT].y = gConfig.isLightTheme ? 1.0f * cellHeight : 4.0f * cellHeight;
    this->_sourceRects[FRAME_INDICES_CENTER].x = 1.0f * cellWidth;
    this->_sourceRects[FRAME_INDICES_CENTER].y = gConfig.isLightTheme ? 1.0f * cellHeight : 4.0f * cellHeight;
    this->_sourceRects[FRAME_INDICES_TOP_LEFT].x = 0.0f;
    this->_sourceRects[FRAME_INDICES_TOP_LEFT].y = gConfig.isLightTheme ? 0.0f : 3.0f * cellHeight;
    this->_sourceRects[FRAME_INDICES_TOP_RIGHT].x = 2.0f * cellWidth;
    this->_sourceRects[FRAME_INDICES_TOP_RIGHT].y = gConfig.isLightTheme ? 0.0f : 3.0f * cellHeight;
    this->_sourceRects[FRAME_INDICES_BOTTOM_RIGHT].x = 2.0f * cellWidth;
    this->_sourceRects[FRAME_INDICES_BOTTOM_RIGHT].y = gConfig.isLightTheme ? 2.0f * cellHeight : 5.0f * cellHeight;
    this->_sourceRects[FRAME_INDICES_BOTTOM_LEFT].x = 0.0f;
    this->_sourceRects[FRAME_INDICES_BOTTOM_LEFT].y = gConfig.isLightTheme ? 2.0f * cellHeight : 5.0f * cellHeight;
}

void Frame::Draw(void)
{
    DrawTexturePro(sFrameTexture, this->_sourceRects[FRAME_INDICES_CENTER], this->_destRects[FRAME_INDICES_CENTER],
        VECTOR2_INIT, 0.0f, WHITE);
    DrawTexturePro(sFrameTexture, this->_sourceRects[FRAME_INDICES_TOP], this->_destRects[FRAME_INDICES_TOP],
        VECTOR2_INIT, 0.0f, WHITE);
    DrawTexturePro(sFrameTexture, this->_sourceRects[FRAME_INDICES_RIGHT], this->_destRects[FRAME_INDICES_RIGHT],
        VECTOR2_INIT, 0.0f, WHITE);
    DrawTexturePro(sFrameTexture, this->_sourceRects[FRAME_INDICES_BOTTOM], this->_destRects[FRAME_INDICES_BOTTOM],
        VECTOR2_INIT, 0.0f, WHITE);
    DrawTexturePro(sFrameTexture, this->_sourceRects[FRAME_INDICES_LEFT], this->_destRects[FRAME_INDICES_LEFT],
        VECTOR2_INIT, 0.0f, WHITE);
    DrawTexturePro(sFrameTexture, this->_sourceRects[FRAME_INDICES_TOP_LEFT], this->_destRects[FRAME_INDICES_TOP_LEFT],
        VECTOR2_INIT, 0.0f, WHITE);
    DrawTexturePro(sFrameTexture,  this->_sourceRects[FRAME_INDICES_TOP_RIGHT],
        this->_destRects[FRAME_INDICES_TOP_RIGHT], VECTOR2_INIT, 0.0f, WHITE);
    DrawTexturePro(sFrameTexture,  this->_sourceRects[FRAME_INDICES_BOTTOM_RIGHT],
        this->_destRects[FRAME_INDICES_BOTTOM_RIGHT], VECTOR2_INIT, 0.0f, WHITE);
    DrawTexturePro(sFrameTexture,  this->_sourceRects[FRAME_INDICES_BOTTOM_LEFT],
        this->_destRects[FRAME_INDICES_BOTTOM_LEFT], VECTOR2_INIT, 0.0f, WHITE);
}

void Frame::Move(int x, int y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);
}

void Frame::Translate(int dx, int dy)
{
    this->View::Translate(dx, dy);

    this->innerRect.x += dx;
    this->innerRect.y += dy;

    for (int i = 0; i < FRAME_INDICES_LENGTH; i++)
    {
        this->_destRects[i].x += dx;
        this->_destRects[i].y += dy;
    }
}

void Frame::Resize(int width, int height)
{
    this->View::Resize(width, height);

    /* The borders and corners are in a single texture with a layout like: */
    /*   C | E | C   */
    /*   ---------   */
    /*   E |   | E   */
    /*   ---------   */
    /*   C | E | C   */
    /* The corners ('C') are drawn with a 1:1 aspect ratio in the corners of this frame. The edges of the border */
    /* ('E') are drawn with the same thickness but stretched from corner to corner on the other axis. The center slot */
    /* is stretched in both dimensions to fill all area not used by the borders. For example: */
    /*   C |         E         | C   */
    /*   -------------------------   */
    /*     |                   |     */
    /*     |                   |     */
    /*   E |                   | E   */
    /*     |                   |     */
    /*     |                   |     */
    /*   -------------------------   */
    /*   C |         E         | C   */

    this->innerRect =
    {
        /* x: */ GetRectLeftEdgeXi(this->rect) + BORDER_THICKNESS_IN_PIXELS,
        /* y: */ GetRectTopEdgeYi(this->rect)  + BORDER_THICKNESS_IN_PIXELS,
        /* width: */ width   - (2 * BORDER_THICKNESS_IN_PIXELS),
        /* height: */ height - (2 * BORDER_THICKNESS_IN_PIXELS)
    };

    /* The fill. This is the center and just a solid color. Other content will be placed on top of this area. */
    this->_destRects[FRAME_INDICES_CENTER] =
    {
        /* x: */ (float)(GetRectLeftEdgeXi(this->rect) + BORDER_THICKNESS_IN_PIXELS),
        /* y: */ (float)(GetRectTopEdgeYi(this->rect)  + BORDER_THICKNESS_IN_PIXELS),
        /* width: */ (float)(this->rect.width   - (2 * BORDER_THICKNESS_IN_PIXELS)),
        /* height: */ (float)(this->rect.height - (2 * BORDER_THICKNESS_IN_PIXELS))
    };

    /* The edges. These have a width xor height equal to border thickness with the other dimension maximized. */
    this->_destRects[FRAME_INDICES_TOP] =
    {
        /* x: */ (float)(GetRectLeftEdgeXi(this->rect) + BORDER_THICKNESS_IN_PIXELS),
        /* y: */ (float)GetRectTopEdgeYi(this->rect),
        /* width: */ (float)(this->rect.width - (2 * BORDER_THICKNESS_IN_PIXELS)),
        /* height: */ (float)BORDER_THICKNESS_IN_PIXELS
    };
    this->_destRects[FRAME_INDICES_RIGHT] =
    {
        /* x: */ (float)(GetRectRightEdgeXi(this->rect) - BORDER_THICKNESS_IN_PIXELS),
        /* y: */ (float)(GetRectTopEdgeYi(this->rect)   + BORDER_THICKNESS_IN_PIXELS),
        /* width: */ (float)BORDER_THICKNESS_IN_PIXELS,
        /* height: */ (float)(this->rect.height - (2 * BORDER_THICKNESS_IN_PIXELS))
    };
    this->_destRects[FRAME_INDICES_BOTTOM] =
    {
        /* x: */ (float)(GetRectLeftEdgeXi(this->rect)   + BORDER_THICKNESS_IN_PIXELS),
        /* y: */ (float)(GetRectBottomEdgeYi(this->rect) - BORDER_THICKNESS_IN_PIXELS),
        /* width: */ (float)(this->rect.width - (2 * BORDER_THICKNESS_IN_PIXELS)),
        /* height: */ (float)BORDER_THICKNESS_IN_PIXELS
    };
    this->_destRects[FRAME_INDICES_LEFT] =
    {
        /* x: */ (float)GetRectLeftEdgeXi(this->rect),
        /* y: */ (float)GetRectTopEdgeYi(this->rect) + BORDER_THICKNESS_IN_PIXELS,
        /* width: */ (float)BORDER_THICKNESS_IN_PIXELS,
        /* height: */ (float)(this->rect.height - (2 * BORDER_THICKNESS_IN_PIXELS))
    };

    /* The corners. These have the same width and height. */
    for (int i = FRAME_INDICES_TOP_LEFT; i <= FRAME_INDICES_BOTTOM_LEFT; i++)
    {
        this->_destRects[i].width  = (float)BORDER_THICKNESS_IN_PIXELS;
        this->_destRects[i].height = (float)BORDER_THICKNESS_IN_PIXELS;
    }
    this->_destRects[FRAME_INDICES_TOP_LEFT].x = (float)GetRectLeftEdgeXi(this->rect);
    this->_destRects[FRAME_INDICES_TOP_LEFT].y = (float)GetRectTopEdgeYi(this->rect);
    this->_destRects[FRAME_INDICES_TOP_RIGHT].x = (float)(GetRectRightEdgeXi(this->rect) - BORDER_THICKNESS_IN_PIXELS);
    this->_destRects[FRAME_INDICES_TOP_RIGHT].y = (float)GetRectTopEdgeYi(this->rect);
    this->_destRects[FRAME_INDICES_BOTTOM_RIGHT].x = (float)(GetRectRightEdgeXi(this->rect) -
        BORDER_THICKNESS_IN_PIXELS);
    this->_destRects[FRAME_INDICES_BOTTOM_RIGHT].y = (float)(GetRectBottomEdgeYi(this->rect) -
        BORDER_THICKNESS_IN_PIXELS);
    this->_destRects[FRAME_INDICES_BOTTOM_LEFT].x = (float)GetRectLeftEdgeXi(this->rect);
    this->_destRects[FRAME_INDICES_BOTTOM_LEFT].y = (float)(GetRectBottomEdgeYi(this->rect) -
        BORDER_THICKNESS_IN_PIXELS);
}

void Frame::ResizeForContent(int width, int height)
{
    this->Resize(Frame::FrameWidthFromContentWidth(width), Frame::FrameHeightFromContentHeight(height));
}

/* static */ int Frame::FrameWidthFromContentWidth(int width)
{
    return width + (2 * BORDER_THICKNESS_IN_PIXELS);
}

/* static */ int Frame::ContentWidthFromFrameWidth(int width)
{
    return width - (2 * BORDER_THICKNESS_IN_PIXELS);
}

/* static */ int Frame::FrameHeightFromContentHeight(int height)
{
    return height + (2 * BORDER_THICKNESS_IN_PIXELS);
}

/* static */ int Frame::ContentHeightFromFrameHeight(int height)
{
    return height - (2 * BORDER_THICKNESS_IN_PIXELS);
}

Control::Control(void)
{
    this->_isFocused = false;
}

Control::~Control(void)
{
}

bool Control::Respond(const Input& /* input */)
{
    return false;
}

void Control::SetFocus(bool isFocused)
{
    this->_isFocused = isFocused;
}

Label::Label(void) : View()
{
    this->font = FONT_INIT;
    this->color = COLOR_GB_BLACK;
    this->hAlignment = H_ALIGNMENT_CENTER;
    this->vAlignment = V_ALIGNMENT_CENTER;
    this->_text = "";
    this->_fontSize = FONT_SIZE_DEFAULT;
    this->_textSize = VECTOR2_INIT;
}

Label::Label(const string& text) : Label()
{
    this->_text = text;

    this->Autosize();
}

void Label::Load(void)
{
    if (gConfig.isLightTheme)
        this->color = COLOR_GB_BLACK;
    else
        this->color = WHITE;
    this->_fontSize = gConfig.fontSize;
}

void Label::Draw(void)
{
    Vector2 position = VECTOR2_INIT;

    if (this->hAlignment == H_ALIGNMENT_LEFT)
        position.x = (float)GetRectLeftEdgeXi(this->rect);
    else if (this->hAlignment == H_ALIGNMENT_RIGHT)
        position.x = (float)GetRectRightEdgeXi(this->rect) - this->_textSize.x;
    else /* if (this->hAlignment == H_ALIGNMENT_CENTER) */
        position.x = GetRectCenterX(RectangleiToRectangle(this->rect)) - (this->_textSize.x / 2.0f);

    if (this->vAlignment == V_ALIGNMENT_TOP)
        position.y = (float)GetRectTopEdgeYi(this->rect);
    else if (this->vAlignment == V_ALIGNMENT_BOTTOM)
        position.y = (float)GetRectBottomEdgeYi(this->rect) - this->_textSize.y;
    else /* if (this->vAlignment == V_ALIGNMENT_CENTER) */
        position.y = GetRectCenterY(RectangleiToRectangle(this->rect)) - (this->_textSize.y / 2.0f);

    DrawTextEx(this->font, this->_text.c_str(), position, (float)this->_fontSize, gTextSpacing, this->color);
}

void Label::Resize(int width, int height)
{
    this->View::Resize(width, height);

    if (width <= 0 || height <= 0) /* Error checks. */
        return;

    if (!IsFontValid(this->font))
        this->font = gFont;

    /* Calculate the text's dimensions with the default font size in order to know if it fits in the bounding box. */
    this->_fontSize = gConfig.fontSize;
    this->_textSize = MeasureTextEx(this->font, this->_text.c_str(), (float)this->_fontSize, gTextSpacing);

    if (this->_textSize.x > (float)this->rect.width || this->_textSize.y > (float)this->rect.height) /* If too big. */
    {
        /* The font size is the height of the text, as drawn, so we'll start with the height as the font size. */
        this->_fontSize = (float)height;
        /* Shrink the size until the text, as drawn, fits within the bounding box. */
        do
        {
            this->_fontSize -= 1;
            this->_textSize = MeasureTextEx(this->font, this->_text.c_str(), (float)this->_fontSize, gTextSpacing);
        }
        while ((this->_textSize.x > (float)this->rect.width || this->_textSize.y > (float)this->rect.height) &&
            this->_fontSize > 1);
    }
    else /* If the text still fits within the bounding box. */
        this->_fontSize = gConfig.fontSize; /* Use the default (configured) font size. */
}

void Label::Autosize(void)
{
    if (!IsFontValid(this->font))
        this->font = gFont;

    this->_fontSize = gConfig.fontSize;
    this->_textSize = MeasureTextEx(this->font, this->_text.c_str(), (float)this->_fontSize, gTextSpacing);

    this->View::Resize((int)ceilf(this->_textSize.x), (int)ceilf(this->_textSize.y));
}

string Label::GetText(void) const
{
    return this->_text;
}

void Label::Set(const string& text, const int* fontSizePtr /* = nullptr */)
{
    if (!IsFontValid(this->font))
        this->font = gFont;

    this->_text = text;
    if (fontSizePtr) /* Null check. */
        this->_fontSize = *fontSizePtr;

    /* Calculate the text's as-displayed dimensions now that the font size is known. */
    this->_textSize = MeasureTextEx(this->font, this->_text.c_str(), (float)this->_fontSize, gTextSpacing);

    // /* Enlarge the bounding box if the text no longer fits. */
    // const int width = max((int)ceilf(this->_textSize.x), this->rect.width);
    // const int height = max((int)ceilf(this->_textSize.y), this->rect.height);
    // if (width > this->rect.width || height > this->rect.height)
    //     this->View::Resize(width, height);
}

/**
 * @brief Determines if the given codepoint is a whitespace character.
 *
 * @details Helper that detects whitespace characters in place of the C standard library's isspace(). This is preferred
 * due to some UTF-8 character codepoints effectively being false positives due to locale settings. Although isspace()
 * could potentially still be used, this is just simpler and likely faster.
 * 
 * @param codepoint Codepoint of the character that may be whitespace.
 * @return `true` if the codepoint is one of the six recognized whitespace characters, `false` if not.
 */
static bool _IsWhitespace(unsigned codepoint)
{
    const unsigned masked = codepoint & 0x000000FF;
    return masked == 0x20 /* ' ' */  || masked == 0x0C /* '\f' */ || masked == 0x0A /* '\n' */ ||
           masked == 0x0D /* '\r' */ || masked == 0x09 /* '\t' */ || masked == 0x0B /* '\v' */;
}

/**
 * @brief Constructs a collection of 1+ Labels that fit within the given width on the X-axis.
 *
 * @details Constructs a series of at least one Labels from the given string whose width is no larger than the given
 * width. In cases where the whole string does not fit, it is split at word boundaries. For example, if "two words"
 * doesn't fit then one Label ends with "two" and the next begins with "words."
 *
 * @param str String to create Labels for.
 * @param font Font the string would be drawn with. Affects the text's resulting dimensions.
 * @param width Maximum width the Labels are allowed to have.
 * @param fontSizePtr [Optional] Size the string would be drawn with. Effectively the height of the string. If not
 * given, the global font size is used.
 * @return 1+ Labels with constrained widths.
 */
static vector<Label> CreateLabelsForWidth(const string& str, const Font& font, int width,
    const int* fontSizePtr = nullptr)
{
    const int fontSize = fontSizePtr ? *fontSizePtr : gConfig.fontSize;
    vector<Label> labels;
    const char* iteratorPtr = str.c_str();
    string lineBuffer = ""; /* Generic buffer that we'll append characters to one at a time. */
    string fittingLine = ""; /* The last known line that would fit. */
    bool isDelimited = false; /* `true` when the would-be label is delimited (i.e. it has 1+ space in it). */

    int codepointBytes = 0;
    int codepoint = GetCodepointNext(iteratorPtr, &codepointBytes);
    int previousCodepoint = 0;
    while (codepoint != 0) /* While not at the terminator. */
    {
        if (_IsWhitespace(codepoint))
            isDelimited = true;

        /* If the character is not whitespace or it is whitespace following a non-whitespace charcter. Basically, */
        /* this prevents extra spaces from being included. So "Hello      there" would become "Hello there." */
        if (!_IsWhitespace(codepoint) || !_IsWhitespace(previousCodepoint))
        {
            /* Append the encoded character to the buffer. Remember, UTF-8 characters can span multiple bytes. */
            lineBuffer.append(iteratorPtr, codepointBytes);

            const Vector2 textSize = MeasureTextEx(font, lineBuffer.c_str(), (float)fontSize, gTextSpacing);

            if (textSize.x <= (float)width) /* If the text with the character appended still fits. */
            {
                if (!isDelimited)
                {
                    /* If the line has no space/delimiter. This is expected for some languages, like Chinese, but */
                    /* may also be triggered by really long words (e.g. "supercalifragilisticexpialidocious"). */

                    fittingLine = lineBuffer; /* Remember the full string as it is in the buffer. */
                }
                else if (_IsWhitespace(codepoint) && !_IsWhitespace(previousCodepoint))
                {
                    /* If this charcter is a space and the previous character was not. In this case, the */
                    /* whitespace character is the delimiter. */

                    /* Remember the string, minus the space. */
                    fittingLine = lineBuffer.substr(0, lineBuffer.length() - 1);
                }
            }
            else /* If appending the character caused the label to become too wide for the bounds. */
            {
                /* Add the fitting string, without the last character, and reset the string building variables. */
                Label label;
                label.font = font;
                label.Set(fittingLine);
                label.Autosize();
                labels.push_back(label);
                /* Trim the buffer by removing the portion of it that was just added as a label. The ternary use */
                /* will trim one additional character if there is a trailing space. We don't want it. */
                lineBuffer = lineBuffer.substr(fittingLine.length() + (isDelimited ? 1 : 0));
                fittingLine = "";
                isDelimited = false;
            }
        }

        /* Iterate to the next character, continue tracking the length of the remaining text (in bytes), remember */
        /* the previous character for future whitespace checks, and decode the next character. */
        iteratorPtr += codepointBytes;
        previousCodepoint = codepoint;
        codepoint = GetCodepointNext(iteratorPtr, &codepointBytes);
    }

    if (!lineBuffer.empty()) /* If iteration finished with some characters left over not added as a label. */
    {
        /* Add one last label for the remaining characters. */
        Label label;
        label.font = font;
        label.Set(lineBuffer);
        label.Autosize();
        labels.push_back(label);
    }

    return labels;
}

/**
 * @brief Indices of graphics within the input prompts texture.
 *
 * @details Indices in the input prompts texture. Values correspond to a left-down order of graphics so index zero would
 * be the top-left graphic, index 11 would be the graphic below it, and so on.
 */
enum
{
    PROMPTS_TEXTURE_INDEX_NONE = -1, /**< Not an index. Equivalent ot null. */
    PROMPTS_TEXTURE_INDEX_A, /**< Letter A key. */
    PROMPTS_TEXTURE_INDEX_B, /**< Letter B key. */
    PROMPTS_TEXTURE_INDEX_C, /**< Letter C key. */
    PROMPTS_TEXTURE_INDEX_D, /**< Letter D key. */
    PROMPTS_TEXTURE_INDEX_E, /**< Letter E key. */
    PROMPTS_TEXTURE_INDEX_F, /**< Letter F key. */
    PROMPTS_TEXTURE_INDEX_G, /**< Letter G key. */
    PROMPTS_TEXTURE_INDEX_H, /**< Letter H key. */
    PROMPTS_TEXTURE_INDEX_I, /**< Letter I key. */
    PROMPTS_TEXTURE_INDEX_J, /**< Letter J key. */
    PROMPTS_TEXTURE_INDEX_K, /**< Letter K key. */
    PROMPTS_TEXTURE_INDEX_L, /**< Letter L key. */
    PROMPTS_TEXTURE_INDEX_M, /**< Letter M key. */
    PROMPTS_TEXTURE_INDEX_N, /**< Letter N key. */
    PROMPTS_TEXTURE_INDEX_O, /**< Letter O key. */
    PROMPTS_TEXTURE_INDEX_P, /**< Letter P key. */
    PROMPTS_TEXTURE_INDEX_Q, /**< Letter Q key. */
    PROMPTS_TEXTURE_INDEX_R, /**< Letter R key. */
    PROMPTS_TEXTURE_INDEX_S, /**< Letter S key. */
    PROMPTS_TEXTURE_INDEX_T, /**< Letter T key. */
    PROMPTS_TEXTURE_INDEX_U, /**< Letter U key. */
    PROMPTS_TEXTURE_INDEX_V, /**< Letter V key. */
    PROMPTS_TEXTURE_INDEX_W, /**< Letter W key. */
    PROMPTS_TEXTURE_INDEX_X, /**< Letter X key. */
    PROMPTS_TEXTURE_INDEX_Y, /**< Letter Y key. */
    PROMPTS_TEXTURE_INDEX_Z, /**< Letter Z key. */
    PROMPTS_TEXTURE_INDEX_0, /**< Number 0 key. */
    PROMPTS_TEXTURE_INDEX_1, /**< Number 1 key. */
    PROMPTS_TEXTURE_INDEX_2, /**< Number 2 key. */
    PROMPTS_TEXTURE_INDEX_3, /**< Number 3 key. */
    PROMPTS_TEXTURE_INDEX_4, /**< Number 4 key. */
    PROMPTS_TEXTURE_INDEX_5, /**< Number 5 key. */
    PROMPTS_TEXTURE_INDEX_6, /**< Number 6 key. */
    PROMPTS_TEXTURE_INDEX_7, /**< Number 7 key. */
    PROMPTS_TEXTURE_INDEX_8, /**< Number 8 key. */
    PROMPTS_TEXTURE_INDEX_9, /**< Number 9 key. */
    PROMPTS_TEXTURE_INDEX_UP, /**< Arrow up key. */
    PROMPTS_TEXTURE_INDEX_RIGHT, /**< Arrow right key. */
    PROMPTS_TEXTURE_INDEX_DOWN, /**< Arrow down key. */
    PROMPTS_TEXTURE_INDEX_LEFT, /**< Arrow left key. */
    PROMPTS_TEXTURE_INDEX_F1, /**< Function 1 key. */
    PROMPTS_TEXTURE_INDEX_F2, /**< Function 1 key. */
    PROMPTS_TEXTURE_INDEX_F3, /**< Function 1 key. */
    PROMPTS_TEXTURE_INDEX_F4, /**< Function 1 key. */
    PROMPTS_TEXTURE_INDEX_F5, /**< Function 1 key. */
    PROMPTS_TEXTURE_INDEX_F6, /**< Function 1 key. */
    PROMPTS_TEXTURE_INDEX_F7, /**< Function 1 key. */
    PROMPTS_TEXTURE_INDEX_F8, /**< Function 1 key. */
    PROMPTS_TEXTURE_INDEX_F9, /**< Function 1 key. */
    PROMPTS_TEXTURE_INDEX_F10, /**< Function 1 key. */
    PROMPTS_TEXTURE_INDEX_F11, /**< Function 1 key. */
    PROMPTS_TEXTURE_INDEX_F12, /**< Function 1 key. */
    PROMPTS_TEXTURE_INDEX_FUNCTION, /**< Function key. The one that enables the F1-F12 keys. */
    PROMPTS_TEXTURE_INDEX_SPACE, /**< Space bar. */
    PROMPTS_TEXTURE_INDEX_SHIFT, /**< Shift key. */
    PROMPTS_TEXTURE_INDEX_TAB, /**< Tab key. */
    PROMPTS_TEXTURE_INDEX_CAPS, /**< Caps lock key. */
    PROMPTS_TEXTURE_INDEX_ENTER, /**< Enter/return key. */
    PROMPTS_TEXTURE_INDEX_CONTROL, /**< Control ("Ctrl") key. */
    PROMPTS_TEXTURE_INDEX_ESCAPE, /**< Escape key. */
    PROMPTS_TEXTURE_INDEX_DELETE, /**< Delete key. */
    PROMPTS_TEXTURE_INDEX_BACKSPACE, /**< Backspace key. */
    PROMPTS_TEXTURE_INDEX_SCROLL_LOCK, /**< Scroll lock key. */
    PROMPTS_TEXTURE_INDEX_PRINT_SCREEN, /**< Print screen, also called system request, key. */
    PROMPTS_TEXTURE_INDEX_LEFT_BRACKET, /**< Left square bracket ('[') key. */
    PROMPTS_TEXTURE_INDEX_RIGHT_BRACKET, /**< Right square bracket (']') key. */
    PROMPTS_TEXTURE_INDEX_SEMICOLON, /**< Semicolon key. */
    PROMPTS_TEXTURE_INDEX_PERIOD, /**< Period key. */
    PROMPTS_TEXTURE_INDEX_COMMA, /**< Comma key. */
    PROMPTS_TEXTURE_INDEX_APOSTROPHE, /**< Apostrphe, also called single quotation mark, key. */
    PROMPTS_TEXTURE_INDEX_ALT, /**< Alt key. */
    PROMPTS_TEXTURE_INDEX_FORWARD_SLASH, /** Forward slash, or divide, key. */
    PROMPTS_TEXTURE_INDEX_BACKSLASH, /**< Back slash key. */
    PROMPTS_TEXTURE_INDEX_EQUALS, /**< Equal ('=') key. */
    PROMPTS_TEXTURE_INDEX_TILDE, /**< Tilde or grave ('~' or '`') key. */
    PROMPTS_TEXTURE_INDEX_PAGE_UP, /**< Page up key. */
    PROMPTS_TEXTURE_INDEX_PAGE_DOWN, /**< Page down key. */
    PROMPTS_TEXTURE_INDEX_PAUSE, /**< Pause/break key. */
    PROMPTS_TEXTURE_INDEX_HOME, /**< Home key. */
    PROMPTS_TEXTURE_INDEX_END, /**< End key. */
    PROMPTS_TEXTURE_INDEX_INSERT, /**< Insert key. */
    PROMPTS_TEXTURE_INDEX_MINUS, /**< Minus/hyphen/dash ('-') key. */
    PROMPTS_TEXTURE_INDEX_PLUS, /**< Plus ('+') key. */
    PROMPTS_TEXTURE_INDEX_ASTERISK, /** Asterisk ('*') key. */
    PROMPTS_TEXTURE_INDEX_MENU, /**< Keyboard menu key. (The graphic is just a keyboard. Closest we can get.) */
    PROMPTS_TEXTURE_INDEX_ANY, /**< Any key. Not a specific key. */
    PROMPTS_TEXTURE_INDEX_WINDOWS, /**< Super key. Shows a Windows logo. */
    PROMPTS_TEXTURE_INDEX_COMMAND, /**< Super key. Shows a looped square as seen on Apple devices. */
    PROMPTS_TEXTURE_INDEX_OPTION, /**< Option key. */
    PROMPTS_TEXTURE_INDEX_NUM_LOCK, /**< Number lock key. */
    PROMPTS_TEXTURE_INDEX_DPAD_UP, /**< D-pad up button. Shows a D-pad with the up button highlighted. */
    PROMPTS_TEXTURE_INDEX_DPAD_RIGHT, /**< D-pad right button. Shows a D-pad with the right button highlighted. */
    PROMPTS_TEXTURE_INDEX_DPAD_DOWN, /**< D-pad down button. Shows a D-pad with the down button highlighted. */
    PROMPTS_TEXTURE_INDEX_DPAD_LEFT, /**< D-pad left button. Shows a D-pad with the left button highlighted. */
    PROMPTS_TEXTURE_INDEX_TRIANGLE, /**< Circular button with a triangle (△) inside. */
    PROMPTS_TEXTURE_INDEX_CIRCLE, /**< Circular button with a circle (○) inside. */
    PROMPTS_TEXTURE_INDEX_CROSS, /**< Circlular button with a cross (✖) inside. */
    PROMPTS_TEXTURE_INDEX_SQUARE, /**< Circular button with a square (□) inside. */
    PROMPTS_TEXTURE_INDEX_LEFT_JOYSTICK_UP, /**< Upward tilt of the left joystick. */
    PROMPTS_TEXTURE_INDEX_LEFT_JOYSTICK_RIGHT, /**< Rightward tilt of the left joystick. */
    PROMPTS_TEXTURE_INDEX_LEFT_JOYSTICK_DOWN, /**< Downward tilt of the left joystick. */
    PROMPTS_TEXTURE_INDEX_LEFT_JOYSTICK_LEFT, /**< Leftward tilt of the left joystick. */
    PROMPTS_TEXTURE_INDEX_RIGHT_JOYSTICK_UP, /**< Upward tilt of the right joystick. */
    PROMPTS_TEXTURE_INDEX_RIGHT_JOYSTICK_RIGHT, /**< Rightward tilt of the right joystick. */
    PROMPTS_TEXTURE_INDEX_RIGHT_JOYSTICK_DOWN, /**< Downward tilt of the right joystick. */
    PROMPTS_TEXTURE_INDEX_RIGHT_JOYSTICK_LEFT, /**< Leftward tilt of the right joystick. */
    PROMPTS_TEXTURE_INDEX_L1, /**< Upper left shoulder button. */
    PROMPTS_TEXTURE_INDEX_L2, /**< Lower left shoulder button. */
    PROMPTS_TEXTURE_INDEX_L3, /**< Left joystick button. */
    PROMPTS_TEXTURE_INDEX_R1, /**< Upper right shoulder button. */
    PROMPTS_TEXTURE_INDEX_R2, /**< Lower right shoulder button. */
    PROMPTS_TEXTURE_INDEX_R3, /**< Right joystick button. */
    PROMPTS_TEXTURE_INDEX_SELECT, /**< Left-center button. For example, the "select" button on PS controllers. */
    PROMPTS_TEXTURE_INDEX_START, /**< Right-center button. For example, the "start" button on PS controllers. */
    PROMPTS_TEXTURE_INDEX_MIDDLE, /**< Middle button. Varies from gamepad to gamepad. On a PS controller, this would be
                                       the PS button. On an XB controller, this would be the guide button. */
    PROMPTS_TEXTURE_INDEX_LENGTH /**< Not an index. Indicates the length of this enumeration. */
};

/**
 * @brief Gets an appropriate value for the diameter (i.e. width and height) of a single input prompt icon.
 * @return Diameter value of a single input prompt icon in pixels.
 */
static int _GetInputPromptIconDiameter(void)
{
    /* Use 125% of the font size. The reasoning here is that those who require a larger font size will also require a */
    /* larger icon. And, those who want smaller text presumably want smaller icons too. */
    /* Note that there's padding in the icons meaning that, while they are inside a grid of e.g. 64x64 pixels, the */
    /* actual graphic is e.g. 56x56 pixels. */
    return (int)roundf((float)gConfig.fontSize * 1.25f);
}

/**
 * @brief Gets a source rectangle for the given index specific to the input prompts texture.
 * @param index The 0+ index of the icon/graphic to be drawn.
 * @return Source rectangle of the icon/graphic within the input prompt texture, or a zeroed rectangle if the index is
 * not valid.
 */
static Rectangle _GetInputPromptsSourceRect(int index)
{
    if (index <= PROMPTS_TEXTURE_INDEX_NONE || index >= PROMPTS_TEXTURE_INDEX_LENGTH)
        return RECTANGLE_INIT;

    /* The texture (atlas) has a 10x12 (W x H) layout so the width of an individual icon is <texture width> / 10 and */
    /* the height is <texture height> / 12. */
    const float width  = (float)sInputPromptsTexture.width  / 10.0f;
    const float height = (float)sInputPromptsTexture.height / 12.0f;
    const float x = (float)(index % 10) * width; /* Column. */
    const float y = (float)(index / 10) * height; /* Row. */
    return { /* x: */ x, /* y: */ y, /* width: */ width, /* height: */ height };
}

/**
 * @brief Draws a single input prompt icon/graphic with the given flag, singular, at the given destination rectangle.
 * @param flag Integer with a single input flag set indicating the input prompt icon to draw.
 * @param rect Destination rectangle determining where he icon is drawn and its dimensions.
 */
static void _DrawInputPromptIcon(int flag, Rectangle rect)
{
    /* The goal here is pretty simple: choose an icon/graphic within the prompts texture to draw or get a very short */
    /* string to be drawn instead. */
    /* There are icons/graphics to indicate gamepad D-pad buttons, gamepad face buttons, and specific keyboard keys */
    /* with recognizable symbols. For most keys, a short string or a character, like "F" or "ALT", is drawn. */
    /* We need to figure out if we're going to draw from the prompts texture or if we'll draw a string. This will */
    /* depend on the current peripheral used for input and what's bound for this flag. */

    /* Color of the graphic or letter that indicates the button or key ('A', arrow graphic like ↑, etc.). */
    Color color = WHITE;
    if (gConfig.isLightTheme)
        color = COLOR_SECONDARY_DARK;
    else
        color = COLOR_SECONDARY_LIGHT;
    /* Most recent source of input. This breaks down to gamepads*/
    const int device = GetLastInputDevice(); /* Most recent source of input. Gamepad or keyboard/mouse. */
    GamepadButton button = GAMEPAD_BUTTON_UNKNOWN; /* May be reassigned with a particular button. */
    KeyboardKey key = KEY_NULL; /* May be reassigned with a particular key. */
    int index = PROMPTS_TEXTURE_INDEX_NONE; /* May be reassigned with a 0+ index of the prompts texture. */

    /* Determine which input source's graphic, gamepad or desktop, should be shown. */
    switch (flag)
    {
    case INPUT_PROMPT_FLAG_UP:
        if (device == INPUT_DEVICE_GAMEPAD)
            button = gConfig.buttonUp;
        else
            key = gConfig.keyUp;
    break;
    case INPUT_PROMPT_FLAG_RIGHT:
        if (device == INPUT_DEVICE_GAMEPAD)
            button = gConfig.buttonRight;
        else
            key = gConfig.keyRight;
    break;
    case INPUT_PROMPT_FLAG_DOWN:
        if (device == INPUT_DEVICE_GAMEPAD)
            button = gConfig.buttonDown;
        else
            key = gConfig.keyDown;
    break;
    case INPUT_PROMPT_FLAG_LEFT:
        if (device == INPUT_DEVICE_GAMEPAD)
            button = gConfig.buttonLeft;
        else
            key = gConfig.keyLeft;
    break;
    case INPUT_PROMPT_FLAG_ACTION:
        if (device == INPUT_DEVICE_GAMEPAD)
            button = gConfig.buttonAction;
        else
            key = gConfig.keyAction;
    break;
    case INPUT_PROMPT_FLAG_CANCEL:
        if (device == INPUT_DEVICE_GAMEPAD)
            button = gConfig.buttonCancel;
        else
            key = gConfig.keyCancel;
    break;
    case INPUT_PROMPT_FLAG_MENU:
        if (device == INPUT_DEVICE_GAMEPAD)
            button = gConfig.buttonMenu;
        else
            key = gConfig.keyMenu;
    break;
    case INPUT_PROMPT_FLAG_CHALLENGE:
        if (device == INPUT_DEVICE_GAMEPAD)
            button = gConfig.buttonChallenge;
        else
            key = gConfig.keyChallenge;
    break;
    }

    if (button != GAMEPAD_BUTTON_UNKNOWN) /* If the most recent input came from a gamepad. */
    {
        const int directional = GetLastGamepadDirectionSource();

        switch (button)
        {
        case GAMEPAD_BUTTON_LEFT_FACE_UP:
            if (directional == GAMEPAD_DIRECTIONAL_JOYSTICK)
            {
                if (gConfig.joystick == JOYSTICK_LEFT)
                    index = PROMPTS_TEXTURE_INDEX_LEFT_JOYSTICK_UP;
                else if (gConfig.joystick == JOYSTICK_RIGHT)
                    index = PROMPTS_TEXTURE_INDEX_RIGHT_JOYSTICK_UP;
            }
            else
                index = PROMPTS_TEXTURE_INDEX_DPAD_UP;
        break;
        case GAMEPAD_BUTTON_LEFT_FACE_RIGHT:
            if (directional == GAMEPAD_DIRECTIONAL_JOYSTICK)
            {
                if (gConfig.joystick == JOYSTICK_LEFT)
                    index = PROMPTS_TEXTURE_INDEX_LEFT_JOYSTICK_RIGHT;
                else if (gConfig.joystick == JOYSTICK_RIGHT)
                    index = PROMPTS_TEXTURE_INDEX_RIGHT_JOYSTICK_RIGHT;
            }
            else
                index = PROMPTS_TEXTURE_INDEX_DPAD_RIGHT;
        break;
        case GAMEPAD_BUTTON_LEFT_FACE_DOWN:
            if (directional == GAMEPAD_DIRECTIONAL_JOYSTICK)
            {
                if (gConfig.joystick == JOYSTICK_LEFT)
                    index = PROMPTS_TEXTURE_INDEX_LEFT_JOYSTICK_DOWN;
                else if (gConfig.joystick == JOYSTICK_RIGHT)
                    index = PROMPTS_TEXTURE_INDEX_RIGHT_JOYSTICK_DOWN;
            }
            else
                index = PROMPTS_TEXTURE_INDEX_DPAD_DOWN;
        break;
        case GAMEPAD_BUTTON_LEFT_FACE_LEFT:
            if (directional == GAMEPAD_DIRECTIONAL_JOYSTICK)
            {
                if (gConfig.joystick == JOYSTICK_LEFT)
                    index = PROMPTS_TEXTURE_INDEX_LEFT_JOYSTICK_LEFT;
                else if (gConfig.joystick == JOYSTICK_RIGHT)
                    index = PROMPTS_TEXTURE_INDEX_RIGHT_JOYSTICK_LEFT;
            }
            else
                index = PROMPTS_TEXTURE_INDEX_DPAD_LEFT;
        break;

        case GAMEPAD_BUTTON_RIGHT_FACE_UP:    index = PROMPTS_TEXTURE_INDEX_TRIANGLE; break;
        case GAMEPAD_BUTTON_RIGHT_FACE_RIGHT: index = PROMPTS_TEXTURE_INDEX_CIRCLE;   break;
        case GAMEPAD_BUTTON_RIGHT_FACE_DOWN:  index = PROMPTS_TEXTURE_INDEX_CROSS;    break;
        case GAMEPAD_BUTTON_RIGHT_FACE_LEFT:  index = PROMPTS_TEXTURE_INDEX_SQUARE;   break;
        case GAMEPAD_BUTTON_LEFT_TRIGGER_1:   index = PROMPTS_TEXTURE_INDEX_L1;       break;
        case GAMEPAD_BUTTON_LEFT_TRIGGER_2:   index = PROMPTS_TEXTURE_INDEX_L2;       break;
        case GAMEPAD_BUTTON_RIGHT_TRIGGER_1:  index = PROMPTS_TEXTURE_INDEX_R1;       break;
        case GAMEPAD_BUTTON_RIGHT_TRIGGER_2:  index = PROMPTS_TEXTURE_INDEX_R2;       break;
        case GAMEPAD_BUTTON_MIDDLE_LEFT:      index = PROMPTS_TEXTURE_INDEX_SELECT;   break;
        case GAMEPAD_BUTTON_MIDDLE:           index = PROMPTS_TEXTURE_INDEX_MIDDLE;   break;
        case GAMEPAD_BUTTON_MIDDLE_RIGHT:     index = PROMPTS_TEXTURE_INDEX_START;    break;
        case GAMEPAD_BUTTON_LEFT_THUMB:       index = PROMPTS_TEXTURE_INDEX_L3;       break;
        case GAMEPAD_BUTTON_RIGHT_THUMB:      index = PROMPTS_TEXTURE_INDEX_R3;       break;
        default: break; /* Unknown. */
        }
    }
    else if (key != KEY_NULL) /* If the most recent input came from a desktop (keyboard). */
    {
        if (key >= KEY_A && key <= KEY_Z) /* If a letter key. */
            index = key + PROMPTS_TEXTURE_INDEX_A - KEY_A;
        else if (key >= KEY_ZERO && key <= KEY_NINE) /* If a (regular, above-the-letters) number key. */
            index = key + PROMPTS_TEXTURE_INDEX_0 - KEY_ZERO;
        else if (key >= KEY_KP_0 && key <= KEY_KP_9) /* If a keypad number key. */
            index = key + PROMPTS_TEXTURE_INDEX_0 - KEY_KP_0;
        else if (key >= KEY_F1 && key <= KEY_F12) /* If a function key. */
            index = key + PROMPTS_TEXTURE_INDEX_F1 - KEY_F1;
        else /* If any other keyboard key. */
        {
            /* These don't necessarily have continuguous values so they can't be calculated as we do above. */
            switch (key)
            {
            case KEY_APOSTROPHE:    index = PROMPTS_TEXTURE_INDEX_APOSTROPHE;   break;
            case KEY_COMMA:         index = PROMPTS_TEXTURE_INDEX_COMMA;         break;
            case KEY_MINUS: /* Fall through. */
            case KEY_KP_SUBTRACT:   index = PROMPTS_TEXTURE_INDEX_MINUS;         break;
            case KEY_PERIOD: /* Fall through. */
            case KEY_KP_DECIMAL:    index = PROMPTS_TEXTURE_INDEX_PERIOD;        break;
            case KEY_SLASH: /* Fall through. */
            case KEY_KP_DIVIDE:     index = PROMPTS_TEXTURE_INDEX_FORWARD_SLASH; break;
            case KEY_SEMICOLON:     index = PROMPTS_TEXTURE_INDEX_SEMICOLON;     break;
            case KEY_EQUAL: /* Fall through. */
            case KEY_KP_EQUAL:      index = PROMPTS_TEXTURE_INDEX_EQUALS;        break;
            case KEY_LEFT_BRACKET:  index = PROMPTS_TEXTURE_INDEX_LEFT_BRACKET;  break;
            case KEY_BACKSLASH:     index = PROMPTS_TEXTURE_INDEX_BACKSLASH;     break;
            case KEY_RIGHT_BRACKET: index = PROMPTS_TEXTURE_INDEX_RIGHT_BRACKET; break;
            case KEY_GRAVE:         index = PROMPTS_TEXTURE_INDEX_TILDE;         break;
            case KEY_SPACE:         index = PROMPTS_TEXTURE_INDEX_SPACE;         break;
            case KEY_ESCAPE:        index = PROMPTS_TEXTURE_INDEX_ESCAPE;        break;
            case KEY_ENTER: /* Fall through. */
            case KEY_KP_ENTER:      index = PROMPTS_TEXTURE_INDEX_ENTER;         break;
            case KEY_TAB:           index = PROMPTS_TEXTURE_INDEX_TAB;           break;
            case KEY_BACKSPACE:     index = PROMPTS_TEXTURE_INDEX_BACKSPACE;     break;
            case KEY_INSERT:        index = PROMPTS_TEXTURE_INDEX_INSERT;        break;
            case KEY_DELETE:        index = PROMPTS_TEXTURE_INDEX_DELETE;        break;
            case KEY_RIGHT:         index = PROMPTS_TEXTURE_INDEX_RIGHT;         break;
            case KEY_LEFT:          index = PROMPTS_TEXTURE_INDEX_LEFT;          break;
            case KEY_DOWN:          index = PROMPTS_TEXTURE_INDEX_DOWN;          break;
            case KEY_UP:            index = PROMPTS_TEXTURE_INDEX_UP;            break;
            case KEY_PAGE_UP:       index = PROMPTS_TEXTURE_INDEX_PAGE_UP;       break;
            case KEY_PAGE_DOWN:     index = PROMPTS_TEXTURE_INDEX_PAGE_DOWN;     break;
            case KEY_HOME:          index = PROMPTS_TEXTURE_INDEX_HOME;          break;
            case KEY_END:           index = PROMPTS_TEXTURE_INDEX_END;           break;
            case KEY_CAPS_LOCK:     index = PROMPTS_TEXTURE_INDEX_CAPS;          break;
            case KEY_SCROLL_LOCK:   index = PROMPTS_TEXTURE_INDEX_SCROLL_LOCK;   break;
            case KEY_NUM_LOCK:      index = PROMPTS_TEXTURE_INDEX_NUM_LOCK;      break;
            case KEY_PRINT_SCREEN:  index = PROMPTS_TEXTURE_INDEX_PRINT_SCREEN;  break;
            case KEY_PAUSE:         index = PROMPTS_TEXTURE_INDEX_PAGE_UP;       break;
            case KEY_LEFT_SHIFT: /* Fall through. */
            case KEY_RIGHT_SHIFT:   index = PROMPTS_TEXTURE_INDEX_SHIFT;         break;
            case KEY_LEFT_CONTROL: /* Fall through. */
            case KEY_RIGHT_CONTROL: index = PROMPTS_TEXTURE_INDEX_CONTROL;       break;
        #if defined(__APPLE__) || defined(__MACH__)
            /* This is a macOS build so so let's opt for the Option and Command icons. */
            case KEY_LEFT_ALT: /* Fall through. */
            case KEY_RIGHT_ALT:     index = PROMPTS_TEXTURE_INDEX_OPTION;        break;
            case KEY_LEFT_SUPER: /* Fall through. */
            case KEY_RIGHT_SUPER:   index = PROMPTS_TEXTURE_INDEX_COMMAND;       break;
        #else
            case KEY_LEFT_ALT: /* Fall through. */
            case KEY_RIGHT_ALT:     index = PROMPTS_TEXTURE_INDEX_ALT;           break;
            /* This is a Windows, Linux, or other build. The super key probably is one with the Windows logo. */
            case KEY_LEFT_SUPER: /* Fall through. */
            case KEY_RIGHT_SUPER:   index = PROMPTS_TEXTURE_INDEX_WINDOWS;       break;
        #endif
            case KEY_KB_MENU:       index = PROMPTS_TEXTURE_INDEX_MENU;          break;
            case KEY_KP_MULTIPLY:   index = PROMPTS_TEXTURE_INDEX_ASTERISK;      break;
            case KEY_KP_ADD:        index = PROMPTS_TEXTURE_INDEX_PLUS;          break;
            default:                index = PROMPTS_TEXTURE_INDEX_NONE;          break;
            }
        }
    }

    if (index > PROMPTS_TEXTURE_INDEX_NONE && index < PROMPTS_TEXTURE_INDEX_LENGTH)
        DrawTexturePro(sInputPromptsTexture, _GetInputPromptsSourceRect(index), rect, VECTOR2_INIT, 0.0f, color);
}

/**
 * @brief Draws N input prompt icons identified by the given flags at the given position.
 *
 * @details Draws all input prompt icons appropriate for the given flags starting at the given position. When there are
 * 2+ flags, the subsequent icons are drawn to the right of the previous icon.
 *
 * @param flags Integer with with 0+ input prompt flags.
 * @param position (X, Y) position to draw the icons at. This corresponds to the top-left corner of the first icon.
 */
static void _DrawInputPromptIcons(int flags, const Vector2i& position)
{
    /* The goal here is to create a destination rectangle in which to draw a single icon and then move it to an */
    /* adjacent position where the next icon, if there is one, is drawn. */
    const float iconDiameter = _GetInputPromptIconDiameter();
    Rectangle rect =
    {
        /* x: */ (float)position.x,
        /* y: */ (float)position.y,
        /* width: */ iconDiameter,
        /* height: */ iconDiameter
    };

    int flag = 1 << 0; /* Compared against the LSB in the loop below. Should start with the actual LSB. */
    while (flags > 0) /* While 1+ input prompt(s) should be drawn. */
    {
        if ((flags & 1) == 1) /* If the least significant bit (LSB) is set. */
        {
            _DrawInputPromptIcon(flag, rect);

            /* Move the icon rectangle to an adjacent position for the next draw. */
            rect.x += rect.width;
        }

        flags >>= 1; /* Shift bits right by one such that the second-least significant is now least significant. */
        flag <<= 1; /* Shift bits left by one, effectively doubling its value and moving to the next bit flag. */
    }
}

/**
 * @brief Counts the number of input prompt flags set in the given integer.
 * @param flags Integer set with 0+ input prompt flags.
 * @return Number of input prompt flags set in the given integer.
 */
static int _GetInputPromptFlagsCount(int flags)
{
    int count = 0; /* Ultimately assigned with the number of icons. */

    while (flags > 0) /* While there is at least one bit set in the local flags variable */
    {
        if ((flags & 1) == 1) /* If the least significant bit is set (1). */
            count += 1;
        flags >>= 1; /* Shift by one bit. */
    }

    return count;
}

InputPrompt::InputPrompt(void) : View()
{
}

void InputPrompt::Load(void)
{
    this->_frame.Load();
    for (InputPromptData& prompt : this->_prompts)
        prompt.label.Load();
}

void InputPrompt::Draw(void)
{
    this->_frame.Draw(); /* Draw the frame that goes behind and around everything. */

    Vector2i position = {/* x: */ this->_frame.innerRect.x, /* y: */ this->_frame.innerRect.y};
    for (InputPromptData& prompt : this->_prompts)
    {
        _DrawInputPromptIcons(prompt.flags, position); /* Draw the icon(s) indicating the specific input. */
        prompt.label.Draw(); /* Draw the label telling the user what the input causes. */
        position.y += max(_GetInputPromptIconDiameter(), prompt.label.rect.height); /* Move to the next line. */
    }
}

void InputPrompt::Move(int x, int y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);
}

void InputPrompt::Translate(int dx, int dy)
{
    this->View::Translate(dx, dy);

    this->_frame.Translate(dx, dy);

    for (InputPromptData& prompt : this->_prompts)
    {
        prompt.position.x += dx;
        prompt.position.y += dy;
        prompt.label.Translate(dx, dy);
    }
}

void InputPrompt::Autosize(void)
{
    const int promptHeight = max(_GetInputPromptIconDiameter(), gConfig.fontSize);
    int greatestWidth = 0;
    int totalHeight = 0;
    for (InputPromptData& prompt : this->_prompts)
    {
        const int iconsWidth = _GetInputPromptFlagsCount(prompt.flags) * _GetInputPromptIconDiameter();
        prompt.label.Autosize();
        greatestWidth = max(greatestWidth, iconsWidth + prompt.label.rect.width + PADDING_IN_PIXELS);
        totalHeight += promptHeight;
    }

    this->_frame.ResizeForContent(greatestWidth, totalHeight);

    int y = this->_frame.innerRect.y;
    for (InputPromptData& prompt : this->_prompts)
    {
        prompt.position =
        {
            /* x: */ this->_frame.innerRect.x,
            /* y: */ y + (promptHeight / 2) - (_GetInputPromptIconDiameter() / 2)
        };
        prompt.label.Move(GetRectRightEdgeXi(this->_frame.innerRect) - prompt.label.rect.width,
            y + (promptHeight / 2) - (prompt.label.rect.height / 2));
        y += promptHeight;
    }

    this->View::Resize(this->_frame.rect.width, this->_frame.rect.height);
}

void InputPrompt::Add(int flags, const string& description)
{
    Label label(description);
    label.Load();

    this->_prompts.push_back(
    {
        /* flags: */ flags,
        /* position: */ VECTOR2I_INIT, /* Set by Autosize(). */
        /* label: */ label
    });
}

void InputPrompt::Clear(void)
{
    this->_prompts.clear();
}

Widget::Widget(void) : Control(), View()
{
    this->isInputPromptEnabled = true;
}

void Widget::Load(void)
{
    this->inputPrompt.Load();
}

void Widget::Draw(void)
{
    /* If the widget is active, the input prompt is enabled, we should suggest some possible input to the user. */
    if (this->_isFocused && this->isInputPromptEnabled && ShouldShowInputPrompt())
        this->inputPrompt.Draw(); /* Show which keys, buttons, whatever are consumed by the widget. */
}

void Widget::Translate(int dx, int dy)
{
    this->View::Translate(dx, dy);

    this->inputPrompt.Translate(dx, dy);
}

void Widget::_MoveInputPromptCommon()
{
    /* The goal here is to move the input prompt right next to, but outside, the widget. The input prompt should also */
    /* be fully within the bounds of the screen rectangle. */

    /* Automatically size the input prompt. */
    this->inputPrompt.Autosize();
    const int width       = this->inputPrompt.rect.width;
    const int height      = this->inputPrompt.rect.height;
    const int totalWidth  = width  + (2 * PADDING_IN_PIXELS);
    const int totalHeight = height + (2 * PADDING_IN_PIXELS);
    if (totalWidth <= GetRectLeftEdgeXi(this->rect) - GetRectLeftEdgeXi(gRenderParams.screenRect))
    {
        /* If the input prompt fits within the screen rectangle to the left of the widget. */

        this->inputPrompt.Move(GetRectLeftEdgeXi(this->rect) - width - PADDING_IN_PIXELS,
            GetRectCenterYi(this->rect) - (height / 2));
    }
    else if (totalWidth <= GetRectRightEdgeXi(gRenderParams.screenRect) - GetRectRightEdgeXi(this->rect))
    {
        /* If the input prompt fits within the screen rectangle to the right of the widget. */

        this->inputPrompt.Move(GetRectRightEdgeXi(this->rect) + PADDING_IN_PIXELS,
            GetRectCenterYi(this->rect) - (height / 2));
    }
    else if (totalHeight <= GetRectTopEdgeYi(this->rect) - GetRectTopEdgeYi(gRenderParams.screenRect))
    {
        /* If the input prompt fits within the screen rectangle above the widget. */

        this->inputPrompt.Move(GetRectCenterXi(this->rect) - (width / 2),
            GetRectTopEdgeYi(this->rect) - height - PADDING_IN_PIXELS);
    }
    else if (totalHeight <= GetRectBottomEdgeYi(gRenderParams.screenRect) - GetRectBottomEdgeYi(this->rect))
    {
        /* If the input prompt fits within the screen rectangle below the widget. */

        this->inputPrompt.Move(GetRectCenterXi(this->rect) - (width / 2),
            GetRectBottomEdgeYi(this->rect) + PADDING_IN_PIXELS);
    }
    else /* If the cases above failed, the input prompt cannot fit outside this (apparently huge) widget. */
    {
        /* As a fallback, place the input prompt in the widget's bottom-right corner. */
        this->inputPrompt.Move(GetRectRightEdgeXi(this->rect) - width, GetRectBottomEdgeYi(this->rect) - height);
    }

    View::ClampInScreen(&(this->inputPrompt));
}

Billboard::Billboard(void) : View()
{
    this->_font = FONT_INIT;
    this->_isOnTop = false;
    this->_uiRect = RECTANGLEI_INIT;
}

void Billboard::Load(void)
{
    this->_frame.Load();
    for (Label& label : this->_labels)
        label.Load();
}

void Billboard::Draw(void)
{
    this->_frame.Draw();
    for (Label& label : this->_labels)
        label.Draw();
}

void Billboard::Move(int /* x */, int /* y */)
{
    /* Denied. Billboards must be positioned and sized automatically. */
}

void Billboard::Translate(int /* dx */, int /* dy */)
{
    /* Denied. Billboards must be positioned and sized automatically. */
}

void Billboard::Resize(int /* width */, int /* height */)
{
    /* Denied. Billboards must be positioned and sized automatically. */
}

void Billboard::Set(const string& text, bool isOnTop /* = false */, const Rectanglei* uiRectPtr /* = nullptr */,
    const Font* fontPtr /* = nullptr*/)
{
    this->_isOnTop = isOnTop;

    if (fontPtr) /* Null check. (If a font was passed.) */
        this->_font = *fontPtr; /* Use the given font. */
    else if (!IsFontValid(this->_font)) /* If no font has been assigned yet. */
        this->_font = gFont; /* We need one so use the global font. */
    /* else */
        /* Continue using whatever font is assigned to the member variable. */

    if (uiRectPtr) /* Null check. (If a UI rectangle was passed.) */
        this->_uiRect = *uiRectPtr;
    else if (this->_uiRect.width <= 0 || this->_uiRect.height <= 0) /* if no UI rectangle has been assigned yet. */
        this->_uiRect = gRenderParams.uiRect; /* We need one so use the render parameters'. */
    /* else */
        /* Continue using whatever rectangle is assigned to the member variable. */

    this->_labels.clear(); /* Clear any previous labels. They probably won't fit correctly anymore. */

    /* Calculate the width that will be available to the text inside the frame. */
    const int innerWidth = Frame::ContentWidthFromFrameWidth(this->_uiRect.width);

    /* Create the labels just wide enough for the available width and sum their heights. */
    int innerHeight = 0;
    if (!text.empty())
    {
        /* Create labels to graphically show the dialogue within the available width, a process that is much more */
        /* complicated than it appears at first. */
        this->_labels = CreateLabelsForWidth(text, this->_font, innerWidth);
        /* Add the total height of the label(s) to the height variable tracking the whole bubble height. */
        for (const Label& label : this->_labels)
            innerHeight += label.rect.height;
    }

    this->_frame.ResizeForContent(innerWidth, innerHeight);
    int y = isOnTop ? GetRectTopEdgeYi(this->_uiRect) : GetRectBottomEdgeYi(this->_uiRect) - this->_frame.rect.height;
    this->_frame.Move(GetRectLeftEdgeXi(this->_uiRect), y);

    /* With the overall position and available height finally known, we can assign Y positions for labels. */
    y = GetRectTopEdgeYi(this->_frame.innerRect);
    for (Label& label : this->_labels)
    {
        label.Load();
        label.Autosize(); /* Resize the label to use the default font size. */

        /* Position the label such that it's horizontally centered and at a Y position that is either immediately */
        /* below the previous label or at the top. */
        label.Move(GetRectCenterXi(this->_frame.innerRect) - (int)ceilf((float)label.rect.width / 2.0f), y);

        y += label.rect.height; /* Increment the Y position to the next row. */
    }

    /* The frame is the outer-most component so its position and dimensions are effectively this view's. */
    this->View::Move(this->_frame.rect.x, this->_frame.rect.y);
    this->View::Resize(this->_frame.rect.width, this->_frame.rect.height);
}

Cursor::Cursor(void) : View()
{
    this->isAnimated = false;
    this->_direction = DIRECTION_EAST;
    this->_sourceRect = RECTANGLE_INIT;
    this->_destRect = RECTANGLE_INIT;
}

/**
 * @brief Gets a source rectangle for a graphic in the cursor texture for the given direction.
 * @param direction Cardinal direction the cursor is pointing.
 * @return Source rectangle of the graphic within the cursor texture, or a zeroed rectangle if the direction is not
 * valid.
 */
static Rectangle _GetCursorSourceRect(int direction)
{
    const bool isEastOrWest = direction == DIRECTION_EAST || direction == DIRECTION_WEST || !IsDirection(direction);
    const float width       = (float)CURSOR_WIDTH_IN_PIXELS;
    const float height      = (float)CURSOR_HEIGHT_IN_PIXELS;

    Rectangle sourceRect =
    {
        /* x: */ isEastOrWest ? 0.0f : width,
        /* y: */ gConfig.isLightTheme ? 0.0f : height,
        /* width: */ isEastOrWest ? width : height,
        /* height: */ isEastOrWest ? height : width
    };

    if (direction == DIRECTION_WEST) /* If the cursor should visually point west/left. */
        sourceRect.width *= -1.0f; /* Horizontally mirror the graphic. */
    else if (direction == DIRECTION_SOUTH) /* If the cursor should visually point south/down. */
        sourceRect.height *= -1.0f; /* Vertically mirror the graphic. */

    return sourceRect;
}

void Cursor::Load(void)
{
    this->SetDirection(DIRECTION_EAST); /* East is the default. */
}

void Cursor::Draw(void)
{
    static float sDrawTimeInSeconds = 0.0f;
    static unsigned int sLastFrame = 0;

    /* If this cursor is configured to do its simple flashing animation. */
    /* (Note: This is independent of the "use animations" setting. Although animated, this is different in that it is */
    /* just to get attention and does not add delays.) */
    if (this->isAnimated)
    {
        if (sLastFrame != gFrameNumber)
        {
            sLastFrame = gFrameNumber;
            sDrawTimeInSeconds += GetFrameTime(); /* Increment the draw time to continue the animation. */
            if (sDrawTimeInSeconds >= CURSOR_PERIOD_IN_SECONDS) /* If the counter exceeded the period. */
                sDrawTimeInSeconds -= CURSOR_PERIOD_IN_SECONDS; /* Wrap around to stay in the [0, period] range. */
        }

        /* If the time is within the part of the flash animation duty cycle during which it should not be drawn. */
        if (sDrawTimeInSeconds >= CURSOR_PERIOD_IN_SECONDS * (CURSOR_DUTY_CYCLE_IN_PERCENT / 100.0f))
            return; /* Stop here so the cursor isn't drawn. */
    }

    DrawTexturePro(sCursorTexture, this->_sourceRect, this->_destRect, VECTOR2_INIT, 0.0f, WHITE);
}

void Cursor::Move(int x, int y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);
}

void Cursor::Translate(int dx, int dy)
{
    this->View::Translate(dx, dy);

    this->_destRect.x += (float)dx;
    this->_destRect.y += (float)dy;
}

void Cursor::Resize(int /* width */, int /* height */)
{
    /* Denied. Cursors must sized automatically. */
}

void Cursor::PointAt(const Rectanglei& rect, int direction /* = DIRECTION_EAST */)
{
    if (!IsDirection(direction)) /* If not one of the four cardinal directions */
    {
        TraceLog(LOG_WARNING, "DD: An invalid direction was passed to Cursor::PointAt(): %d", direction);
        direction = DIRECTION_EAST; /* Default to the most common cursor direction, east. */
    }

    /* Depending on the direction this cursor will be pointing, calculate the center point of the edge to point at. */
    Vector2i point = VECTOR2I_INIT;
    switch (direction)
    {
    case DIRECTION_SOUTH: /* Pointing down at the rectangle's top edge. */
        point = {/* x: */ GetRectCenterXi(rect), /* y: */ GetRectTopEdgeYi(rect)};
    break;
    case DIRECTION_EAST: /* Pointing right at the rectangle's left edge. */
    default:
        point = {/* x: */ GetRectLeftEdgeXi(rect), /* y: */ GetRectCenterYi(rect)};
    break;
    case DIRECTION_NORTH: /* Pointing up at the rectangle's bottom edge. */
        point = {/* x: */ GetRectCenterXi(rect), /* y: */ GetRectBottomEdgeYi(rect)};
    break;
    case DIRECTION_WEST: /* Pointing left at the rectangle's right edge. */
        point = {/* x: */ GetRectRightEdgeXi(rect), /* y: */ GetRectCenterYi(rect)};
    break;
    }

    this->PointAt(point, direction);
}

void Cursor::PointAt(const Vector2i& point, int direction /* = DIRECTION_EAST */)
{
    if (!IsDirection(direction)) /* If not one of the four cardinal directions */
    {
        TraceLog(LOG_WARNING, "DD: An invalid direction was passed to Cursor::PointAt(): %d", direction);
        direction = DIRECTION_EAST; /* Default to the most common cursor direction, east. */
    }

    /* Set the cursor's direction. Because the graphic's aspect ratio isn't 1:1, this also determines the dimensions. */
    /* For that reason, this must be done before positioning the cursor adjacent to 'point'. */
    this->SetDirection(direction);

    /* Depending on the direction this cursor will be pointing, place it on the top, left, bottom, or right of the */
    /* point being pointed at. */
    switch (direction)
    {
    case DIRECTION_SOUTH: /* Pointing down from above the point. */
        this->Move(point.x - (this->rect.width / 2), point.y - this->rect.height);
    break;
    case DIRECTION_EAST: /* Pointing right from the left of the point. */
        this->Move(point.x - this->rect.width, point.y - (this->rect.height / 2));
    break;
    case DIRECTION_NORTH: /* Pointing up from below the point. */
        this->Move(point.x - (this->rect.width / 2), point.y);
    break;
    case DIRECTION_WEST: /* Pointing left from the right of the point. */
        this->Move(point.x, point.y - (this->rect.height / 2));
    break;
    }
}

int Cursor::GetDirection(void) const
{
    return this->_direction;
}

void Cursor::SetDirection(int direction)
{
    if (IsDirection(direction))
    {
        this->_direction = direction;
        this->_sourceRect = _GetCursorSourceRect(direction);

        /* Decide on a padding, in pixels, that will surround the cursor texture. */
        const int padding = 1;

        /* Determine if the cursor will be pointing east or west as opposed to north or south. */
        const bool isEastOrWest = direction == DIRECTION_EAST || direction == DIRECTION_WEST || !IsDirection(direction);

        /* The cursor graphic does not have a 1:1 aspect ratio. When pointing north/south, the dimensions are flipped.*/
        const int width  = isEastOrWest ? CURSOR_WIDTH_IN_PIXELS : CURSOR_HEIGHT_IN_PIXELS;
        const int height = isEastOrWest ? CURSOR_HEIGHT_IN_PIXELS : CURSOR_WIDTH_IN_PIXELS;

        /* Calculate the (inner) destination rectangle the graphic is drawn to. */
        this->_destRect =
        {
            /* x: */ (float)(this->rect.x + padding),
            /* y: */ (float)(this->rect.y + padding),
            /* width: */ (float)width,
            /* height: */ (float)height
        };

        /* Calculate the cursor view's rectangle which is just the destination rectangle with padding all around. */
        this->View::Resize(width + (2 * padding), height + (2 * padding));
    }
    else
        TraceLog(LOG_WARNING, "DD: Attempted to set a cursor's direction to a non-direction value (%d)", direction);
}

Button::Button(void) : Label(), Control()
{
    this->onClick = nullptr;
    this->onHover = nullptr;
    this->_isMouseInside = false;
}

Button::Button(const string& text, const function<void(void)>& onClick /* = nullptr */,
        const function<void(void)>& onHover /* = nullptr */) : Label(text), Control()
{
    this->onClick = onClick;
    this->onHover = onHover;
    this->_isMouseInside = false;
}

bool Button::Respond(const Input& input)
{
    const bool wasMouseInside = this->_isMouseInside;
    bool isConsumed = false;

    if (input.action == INPUT_MOUSE_HOVER) /* If the mouse moved. */
        this->_isMouseInside = CheckCollisionPointReci(input.position, this->rect);

    switch (input.action)
    {
    case INPUT_MOUSE_LEFT_DOWN: /* The left mouse button was pressed/clicked. */
        /* If the left-click happened inside the button and there is an "on click" callback. */
        if (this->_isMouseInside && this->onClick)
        {
            PlaySelectSound();
            this->onClick();
            isConsumed = true;
        }
    break;

    case INPUT_BUTTON_DOWN: /* The action button was pressed. */
        /* If the action button was pressed and there is an "on click" callback. */
        if (input.button == VIRTUAL_BUTTON_ACTION && this->onClick)
        {
            PlaySelectSound();
            this->onClick();
            isConsumed = true;
        }
    break;

    default: break;
    }

    /* If the mouse just moved inside/over this button and there is an "on hover" callback. */
    if (this->_isMouseInside && !wasMouseInside && this->onHover)
    {
        this->onHover();
        isConsumed = true;
    }

    return isConsumed;
}

MenuItem::MenuItem(void) : Control(), View()
{
    this->onClick = nullptr;
    this->onHover = nullptr;
    this->onSelect = nullptr;
    this->_isSetting = false;
    this->_isMouseInside = false;
    this->_index = -1;

    this->_nameLabel.hAlignment   = H_ALIGNMENT_LEFT;
    this->_stringLabel.hAlignment = H_ALIGNMENT_RIGHT;
}

MenuItem::MenuItem(const string& text) : MenuItem()
{
    this->_isSetting = false;
    this->_nameLabel.Set(text);
}

MenuItem::MenuItem(const string& name, const vector<pair<string, int>>& valuePairs, const string& initialString)
    : MenuItem()
{
    this->_isSetting = true;
    this->_nameLabel.Set(name);
    this->_stringValuePairs = valuePairs;
    this->SetSelected(initialString, false);
}

MenuItem::MenuItem(const string& name, const vector<pair<string, int>>& valuePairs, int initialValue) : MenuItem()
{
    this->_isSetting = true;
    this->_nameLabel.Set(name);
    this->_stringValuePairs = valuePairs;
    this->SetSelected(initialValue, false);
}

bool MenuItem::Respond(const Input& input)
{
    const bool wasMouseInside = this->_isMouseInside;
    bool isConsumed = false;
    
    if (input.action == INPUT_MOUSE_HOVER) /* If the mouse moved. */
        this->_isMouseInside = CheckCollisionPointReci(input.position, this->rect);

    if (this->_isSetting)
    {
        const int prevIndex = this->_index;

        switch (input.action)
        {
        case INPUT_BUTTON_DOWN:
            if (input.button == VIRTUAL_BUTTON_LEFT)
                this->_CycleLeft();
            else if (input.button == VIRTUAL_BUTTON_RIGHT ||
                (input.button == VIRTUAL_BUTTON_ACTION && this->_stringValuePairs.size() == 2))
            {
                /* If the pressed button is "right" (e.g. the right arrow key) or it's the generic, affirmative */
                /* action button and this setting has exactly two possible values (e.g. "ON" and "OFF"). */
                this->_CycleRight();
            }
        break;

        case INPUT_MOUSE_LEFT_DOWN:
            if (this->_isMouseInside) /* If the mouse click was within the bounds of this item. */
                this->_CycleRight(); /* Treat it as a click as if it means "select the next value." */
        break;

        default: break;
        }

        isConsumed = this->_index != prevIndex;
    }
    else /* if (!this->_isSetting) */
    {
        switch (input.action)
        {
        case INPUT_MOUSE_LEFT_DOWN: /* The left mouse button was pressed/clicked. */
            /* If the left-click happened inside the item and there is an "on click" callback. */
            if (this->_isMouseInside && this->onClick)
            {
                PlaySelectSound();
                this->onClick();
                isConsumed = true;
            }
        break;

        case INPUT_BUTTON_DOWN: /* The action button was pressed. */
            /* If the action button was pressed and there is an "on click" callback. */
            if (input.button == VIRTUAL_BUTTON_ACTION && this->onClick)
            {
                PlaySelectSound();
                this->onClick();
                isConsumed = true;
            }
        break;

        default: break;
        }
    }

    /* If the mouse just moved inside/over this item and there is an "on hover" callback. */
    if (this->_isMouseInside && !wasMouseInside && this->onHover)
    {
        this->onHover();
        isConsumed = true;
    }

    return isConsumed;
}

void MenuItem::Load(void)
{
    this->_nameLabel.Load();
    this->_stringLabel.Load();
}

void MenuItem::Draw(void)
{
    this->_nameLabel.Draw();

    if (this->_isSetting)
        this->_stringLabel.Draw();
}

void MenuItem::Move(int x, int y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);
}

void MenuItem::Translate(int dx, int dy)
{
    this->View::Translate(dx, dy);

    this->_nameLabel.Translate(dx, dy);
    this->_stringLabel.Translate(dx, dy);
}

void MenuItem::Resize(int width, int height)
{
    this->View::Resize(width, height);

    if (this->_isSetting)
    {
        /* The name and value labels are set with opposite horizontal alignments. Name on the left, value on the */
        /* right. And because of that, we can give them this item's dimensions and they'll adjust accordingly.  */
        this->_nameLabel.Resize(width, height);
        this->_stringLabel.Resize(width, height);
    }
    else /* if (!this->_isSetting) */
        this->_nameLabel.Resize(width, height);
}

void MenuItem::Autosize(void)
{
    if (this->_isSetting)
    {
        const Vector2 nameTextSize = MeasureTextEx(this->_nameLabel.font, this->_nameLabel.GetText().c_str(),
            (float)gConfig.fontSize, gTextSpacing);

        float maxValueWidth = 0.0f;
        for (const pair<string, int>& pair : this->_stringValuePairs)
        {
            const Vector2 textSize = MeasureTextEx(this->_stringLabel.font, pair.first.c_str(), gConfig.fontSize,
                gTextSpacing);
            if (maxValueWidth < textSize.x)
                maxValueWidth = textSize.x;
        }

        /* Include padding in the full width as a means of creating a space between e.g. "SETTING:" and "VALUE 1". */
        this->Resize((int)ceilf(nameTextSize.x + maxValueWidth) + (3 * PADDING_IN_PIXELS), (int)ceilf(nameTextSize.y));
    }
    else /* if (!this->_isSetting) */
    {
        this->_nameLabel.Autosize();
        this->View::Resize(this->_nameLabel.rect.width, this->_nameLabel.rect.height);
    }
}

string MenuItem::GetName(void) const
{
    return this->_nameLabel.GetText();
}

int MenuItem::GetSelected(void) const
{
    /* If there is nothing hovered or, by some bug, a non-existent index was hovered. */
    if (this->_index < 0 || this->_index >= (int)this->_stringValuePairs.size())
    {
        TraceLog(LOG_WARNING, "DD: Tried to get the selected value of a MenuItem with index %d and %d value(s)",
            this->_index, (int)this->_stringValuePairs.size());
        return -1;
    }

    /* Return the code associated with the currently-selected value. */
    return this->_stringValuePairs[this->_index].second;
}

void MenuItem::SetSelected(const string& str, bool shouldInvoke /* = true */)
{
    const size_t pairsLength = this->_stringValuePairs.size();
    for (size_t i = 0; i < pairsLength; i++)
    {
        if (this->_stringValuePairs[i].first == str)
        {
            this->SetSelected(this->_stringValuePairs[i].second, shouldInvoke);
            break;
        }
    }
}

void MenuItem::SetSelected(int value, bool shouldInvoke /* = true */)
{
    const int prevIndex = this->_index;

    const size_t pairsLength = this->_stringValuePairs.size();
    for (size_t i = 0; i < pairsLength; i++)
    {
        if (this->_stringValuePairs[i].second == value)
        {
            this->_index = (int)i;
            break;
        }
    }

    /* If the selected index changed and it's in the bounds of the value pairs vector. */
    if (this->_index != prevIndex && this->_index >= 0 && this->_index < (int)this->_stringValuePairs.size())
    {
        /* Update the label with the selected value. */
        this->_stringLabel.Set(this->_stringValuePairs[this->_index].first);

        if (shouldInvoke && this->onSelect) /* If the "on select" callback should be called and there is one. */
        {
            PlaySelectSound();
            this->onSelect(this->_stringValuePairs[this->_index].second);
        }
    }
}

void MenuItem::_CycleRight(void)
{
    if (this->_stringValuePairs.empty())
        return;

    int index = this->_index + 1;
    if (index >= (int)this->_stringValuePairs.size()) /* If trying to select an item after the last one. */
        index = 0; /* Wrap around to the first item. */

    if (index >= 0 && index < (int)this->_stringValuePairs.size()) /* Bounds check. */
        this->SetSelected(this->_stringValuePairs[index].first); /* Update the label and invoke the callback. */
}

void MenuItem::_CycleLeft(void)
{
    if (this->_stringValuePairs.empty())
        return;

    int index = this->_index - 1;
    if (index < 0) /* If trying to select an item before the first one. */
        index = (int)this->_stringValuePairs.size() - 1; /* Wrap around to the last item. */

    if (index >= 0 && index < (int)this->_stringValuePairs.size()) /* Bounds check. */
        this->SetSelected(this->_stringValuePairs[index].first); /* Update the label and invoke the callback. */
}

/** @brief Enumeration used in a similar manner to a #define that defines indices for the array of cursors. */
enum
{
    MENU_CURSOR_INDEX_ABOVE = 0, /**< Index of the upper cursor that points upward. */
    MENU_CURSOR_INDEX_BELOW /**< Index of hte lower cursor that points down. */
};

Menu::Menu(void) : Widget()
{
    this->onExit = nullptr;
    this->_hoveredIndex = -1;
    this->_isCursorDrawn = false;
    for (int i = 0; i < 2; i++)
    {
        this->_hasMoreItems[i] = false;
        this->_overflowCursors[i].isAnimated = true;
    }

    /* Set the input prompt assuming this menu will not have setting-mode items. This may change later. */
    this->_SetInputPrompt(false);
}

bool Menu::Respond(const Input& input)
{
    const int prevHoveredIndex = this->_hoveredIndex;
    int hoveredIndex = this->_hoveredIndex;
    bool isConsumed = false;

    switch (input.action)
    {
    case INPUT_BUTTON_DOWN:
        switch (input.button)
        {
        case VIRTUAL_BUTTON_UP: /* D-pad up was pressed. */
            hoveredIndex -= 1;
            if (hoveredIndex < 0) /* If trying to select a item above the top one. */
                hoveredIndex = (int)this->_items.size() - 1; /* Wrap around to the bottom item. */
        break;

        case VIRTUAL_BUTTON_DOWN: /* D-pad down was pressed. */
            hoveredIndex += 1;
            /* If trying to select a item below the bottom one. */
            if (hoveredIndex > (int)this->_items.size() - 1)
                hoveredIndex = 0; /* Wrap around to the top item. */
        break;

        case VIRTUAL_BUTTON_CANCEL: /* The back, exit, or "I changed my mind" button was pressed. */
            if (this->onExit) /* If there is an "on exit" callback. */
            {
                PlayFocusSound();
                this->onExit();
                isConsumed = true;
            }
        break;

        default: /* All other button presses. Left, right, action, etc. */
            /* Pass this button input to the hovered item, if there is one. */
            if (hoveredIndex >= 0 && hoveredIndex < (int)this->_items.size()) /* Bounds check. */
                isConsumed = this->_items[hoveredIndex].Respond(input);
        break;
        }
    break;

    case INPUT_MOUSE_HOVER:
        if (CheckCollisionPointReci(input.position, this->rect)) /* If the mouse is within the bounds of this menu. */
        {
            /* Find the exact item its hovering over. */
            for (int& i : this->_visibleIndices)
            {
                if (CheckCollisionPointReci(input.position, this->_items[i].rect)) /* Collision check. */
                    hoveredIndex = i;
            }
        }
    break;

    case INPUT_MOUSE_SCROLL_UP:
        if (CheckCollisionPointReci(input.position, this->rect)) /* If the mouse is within the bounds of this menu. */
        {
            hoveredIndex -= 1;
            if (hoveredIndex < 0) /* If trying to select a item above the top one. */
                hoveredIndex = (int)this->_items.size() - 1; /* Wrap around to the bottom item. */
        }
    break;

    case INPUT_MOUSE_SCROLL_DOWN:
        if (CheckCollisionPointReci(input.position, this->rect)) /* If the mouse is within the bounds of this menu. */
        {
            hoveredIndex += 1;
            /* If trying to select a item below the bottom one. */
            if (hoveredIndex > (int)this->_items.size() - 1)
                hoveredIndex = 0; /* Wrap around to the top item. */
        }
    break;

    case INPUT_MOUSE_RIGHT_DOWN: /* A mouse right-click. This is treated as a request to go back or exit. */
        if (this->onExit) /* If there's an "on exit" callback. */
        {
            PlayFocusSound();
            this->onExit();
            isConsumed = true;
        }
    break;

    default: break;
    }

    if (hoveredIndex != prevHoveredIndex)
    {
        this->SetHoveredIndex(hoveredIndex);
        this->_UpdateVisibleIndices();
        isConsumed = true;
    }

    if (IsMouseInput(input)) /* If the input is somehow from a mouse. */
    {
        /* Pass the input to every (visible) item. Mouse input needs to be passed to all items in order for them to */
        /* know if the mouse is now, or is no longer, hovering over them. And since they're already handling that, */
        /* they also handle clicks. */
        for (int& i : this->_visibleIndices)
            isConsumed = this->_items[i].Respond(input) || isConsumed;
    }

    return isConsumed;
}

void Menu::Load(void)
{
    this->Widget::Load();

    this->_frame.Load();
    this->_cursor.Load();
    for (MenuItem& item : this->_items)
        item.Load();
    for (int i = 0; i < 2; i++)
        this->_overflowCursors[i].Load();
    this->_overflowCursors[MENU_CURSOR_INDEX_ABOVE].SetDirection(DIRECTION_NORTH);
    this->_overflowCursors[MENU_CURSOR_INDEX_BELOW].SetDirection(DIRECTION_SOUTH);
}

void Menu::Draw(void)
{
    this->_frame.Draw();

    if (this->_isFocused) /* If the cursor should be drawn. */
    {
        if (this->_isCursorDrawn)
        {
            this->_cursor.isAnimated = IsInputIdle();
            this->_cursor.Draw(); /* Draw the cursor next to the hovered item. */
        }

        if (this->_hasMoreItems[MENU_CURSOR_INDEX_ABOVE])
            this->_overflowCursors[MENU_CURSOR_INDEX_ABOVE].Draw();
        if (this->_hasMoreItems[MENU_CURSOR_INDEX_BELOW])
            this->_overflowCursors[MENU_CURSOR_INDEX_BELOW].Draw();
    }

    for (int& i : this->_visibleIndices)
        this->_items[i].Draw();

    this->Widget::Draw();
}

void Menu::Move(int x, int y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);

    this->_MoveInputPromptCommon();
}

void Menu::Translate(int dx, int dy)
{
    this->Widget::Translate(dx, dy);

    this->_frame.Translate(dx, dy);
    this->_cursor.Translate(dx, dy);
    for (MenuItem& item : this->_items)
        item.Translate(dx, dy);
    for (int i = 0; i < 2; i++)
        this->_overflowCursors[i].Translate(dx, dy);
}

void Menu::Resize(int /* width */, int /* height */)
{
    /* Denied. Menus must sized automatically. */
}

void Menu::Autosize(const int* maxHeightPtr /* = nullptr */)
{
    /* Use the given maximum height, in pixels, or default to the UI rectangle's height. */
    const int maxHeight = maxHeightPtr ? *maxHeightPtr : gRenderParams.uiRect.height;

    /* Resize the items to fit the default font size and use the items' resulting dimensions to figure out the */
    /* minimum space required inside the frame. */
    const int maxFrameInnerHeight = Frame::ContentHeightFromFrameHeight(maxHeight);
    int totalHeight = 0; /* Total height required by all items. May exceed the available height. */
    int constrainedHeight = 0; /* Total height of items that still fits within the available height. */
    int maxItemWidth = 0; /* Greatest width of any item. */
    for (MenuItem& item : this->_items)
    {
        item.Autosize();
        totalHeight += item.rect.height;
        if (totalHeight <= maxFrameInnerHeight)
            constrainedHeight = totalHeight;
        if (maxItemWidth < item.rect.width)
            maxItemWidth = item.rect.width;
    }

    /* Give each item the same width for the sake of alignment. For example, imagine a menu with settings like: */
    /*    OPEN   OFF            */
    /*    SUDDEN DEATH   OFF    */
    /* This will give them the same width causing them to look like: */
    /*    OPEN           OFF    */
    /*    SUDDEN DEATH   OFF    */
    for (MenuItem& item : this->_items)
        item.Resize(maxItemWidth, item.rect.height);

    /* The total height of the menu, in pixels, including the frame. With enough items, a large enough font, or a */
    /* small enough 'maxHeight', this could trigger an overflow. */
    const int totalMenuHeight = Frame::FrameHeightFromContentHeight(totalHeight);
    /* `true` if the menu is taller than the maximum height resulting in an overflow. Here, "overflow" means the same */
    /* thing it does in HTML/CSS. */
    const bool isOverflow = totalMenuHeight > maxHeight;
    /* Ultimate height of the menu after considering overflow. */
    const int menuHeight = isOverflow ? Frame::FrameHeightFromContentHeight(constrainedHeight) : totalMenuHeight;
    /* The total width required for all cursors. There's at least one. There are two with overflows. */
    const int totalCursorWidth = this->_cursor.rect.width + (isOverflow ? this->_overflowCursors[0].rect.width : 0);
    /* Ultimate width of the menu after considering (the number of cursors due to) overflow. */
    const int menuWidth = Frame::FrameWidthFromContentWidth(maxItemWidth + totalCursorWidth);

    this->Widget::Resize(menuWidth, menuHeight);
    this->_frame.Resize(menuWidth, menuHeight);

    const int cursorX = GetRectRightEdgeXi(this->_frame.innerRect) - this->_overflowCursors[0].rect.width;
    this->_overflowCursors[MENU_CURSOR_INDEX_ABOVE].Move(cursorX, GetRectTopEdgeYi(this->_frame.innerRect));
    this->_overflowCursors[MENU_CURSOR_INDEX_BELOW].Move(cursorX,
        GetRectBottomEdgeYi(this->_frame.innerRect) - this->_overflowCursors[0].rect.height);

    this->SetHoveredIndex(this->_hoveredIndex);
    this->_UpdateVisibleIndices();
    this->_MoveInputPromptCommon();
}

void Menu::AddButton(const string& text, function<void(void)> onClick, function<void(void)> onHover /* = nullptr */)
{
    MenuItem item(text);
    item.onClick = onClick;
    item.onHover = onHover;
    this->_Add(item);
}

void Menu::AddSetting(const string& name, const vector<pair<string, int>>& stringValuePairs,
    const string& initialString, function<void(int)> onSelect, function<void(void)> onHover /* = nullptr */)
{
    MenuItem item(name, stringValuePairs, initialString);
    item.onSelect = onSelect;
    item.onHover  = onHover;
    this->_Add(item);

    /* Re-set the input prompt so that it now includes left and right inputs because settings use them. */
    this->_SetInputPrompt(true);
}

void Menu::AddSetting(const string& name, const vector<pair<string, int>>& stringValuePairs, int initialValue,
    function<void(int)> onSelect, function<void(void)> onHover /* = nullptr */)
{
    MenuItem item(name, stringValuePairs, initialValue);
    item.onSelect = onSelect;
    item.onHover  = onHover;
    this->_Add(item);

    /* Re-set the input prompt so that it now includes left and right inputs because settings use them. */
    this->_SetInputPrompt(true);
}

void Menu::Clear(void)
{
    this->_items.clear();
    this->_hoveredIndex = -1;
    this->_hasMoreItems[MENU_CURSOR_INDEX_ABOVE] = false;
    this->_hasMoreItems[MENU_CURSOR_INDEX_BELOW] = false;
    this->_visibleIndices.clear();

    /* Re-set the input prompt assuming this menu will not have setting-mode items. (It doesn't, at least not now.) */
    this->_SetInputPrompt(false);
}

int Menu::GetHoveredIndex(void) const
{
    return this->_hoveredIndex;
}

void Menu::SetHoveredIndex(int index)
{
    this->_hoveredIndex  = index;
    this->_isCursorDrawn = index >= 0 && index < (int)this->_items.size();

    if (this->_isCursorDrawn) /* Effectively a bounds check. */
    {
        this->_cursor.PointAt(this->_items[index].rect);

        if (this->_items[index].onHover) /* If there is an "on hover" callback. */
            this->_items[index].onHover();
    }
}

void Menu::SetSelected(const string& name, int code)
{
    for (MenuItem& item : this->_items)
    {
        if (item.GetName() == name)
        {
            item.SetSelected(code, false);
            break;
        }
    }
}

void Menu::_Add(MenuItem& item)
{
    item.Load();
    this->_items.push_back(item);

    if (this->_hoveredIndex < 0) /* If no item is hovered because no item had been added until now. */
        this->_hoveredIndex = 0; /* Hover over this first item. */
}

void Menu::_UpdateVisibleIndices(void)
{
    if (this->_items.empty()) /* If the menu lacks items. */
    {
        this->SetHoveredIndex(-1); /* Have the cursor just not hover over anything. */
        this->_hasMoreItems[MENU_CURSOR_INDEX_ABOVE] = false; /* There is nothing above. */
        this->_hasMoreItems[MENU_CURSOR_INDEX_BELOW] = false; /* There is also nothing below. */
        return;
    }

    const int heightPerItem = gConfig.fontSize; /* Height of a single button or setting item. Equal to font size. */
    const int denominator = heightPerItem != 0 ? heightPerItem : FONT_SIZE_DEFAULT; /* Avoid division by zero. */
    const int numVisible = this->_frame.innerRect.height / denominator; /* Number of items that fit in the menu. */
    const vector<int>::iterator end = this->_visibleIndices.end(); /* May be used for find(). */
    int firstIndex = 0; /* Will be set with the lowest-valued index that will be visible. */
    int lastIndex = 0; /* Will be set with the highest-valued index that will be visible. */

    if (this->_visibleIndices.empty() || numVisible != (int)this->_visibleIndices.size())
    {
        /* If this is the first time calculating the visible items or at least one item has been added since. */

        /* This case is basically part of building the menu. As a result, and because it's simple, we'll assume the */
        /* cursor's index is first and zero. Then the last index will whatever fits. */
        firstIndex = 0;
        lastIndex = numVisible - 1;
    }
    else if (find(this->_visibleIndices.begin(), end, this->_hoveredIndex) != end)
    {
        /* If the index the cursor is hovering over is already visible. */

        /* This case is the most common one. The goal is to leave the visible items as-is and just let the cursor */
        /* move to whichever one its pointing at. */
        firstIndex = this->_visibleIndices.front();
        lastIndex = this->_visibleIndices.back();
    }
    else
    {
        /* If visible items have already been calculated and the cursor is now hovering over an item that is not one. */

        /* This case is possible for menus that overflow and the user moves the cursor to one above or below the */
        /* visible items. If the cursor moved above those visible items, we want the new visible items to start at */
        /* the cursor's index. If below, we want them to end at the cursor's index. */
        const bool isAbove = this->_hoveredIndex < this->_visibleIndices.front();
        firstIndex = isAbove ? this->_hoveredIndex : this->_hoveredIndex - numVisible + 1;
        lastIndex = isAbove ? this->_hoveredIndex + numVisible - 1 : this->_hoveredIndex;
    }

    if (lastIndex >= firstIndex)
    {
        /* Clear the current collection. It's about to be (re)populated. */
        this->_visibleIndices.clear();

        /* Update the collection of visible indices and move the menu items that are visible. */
        const int x = GetRectLeftEdgeXi(this->_frame.innerRect) + this->_cursor.rect.width;
        int y = GetRectCenterYi(this->_frame.innerRect) - (heightPerItem * numVisible / 2);
        for (int i = firstIndex; i <= lastIndex; i++)
        {
            this->_visibleIndices.push_back(i);
            this->_items[i].Move(x, y);
            y += heightPerItem;
        }
        /* Update the cursor so that it is positioned next to the item it's meant to be hovering over. */
        this->SetHoveredIndex(this->_hoveredIndex);
        /* Set a couple flags that indicate if there are more items above and/or below what's now visible. */
        this->_hasMoreItems[MENU_CURSOR_INDEX_ABOVE] = this->_visibleIndices.front() > 0;
        this->_hasMoreItems[MENU_CURSOR_INDEX_BELOW] = this->_visibleIndices.back() < (int)this->_items.size() - 1;
    }
}

void Menu::_SetInputPrompt(bool hasSettingItem)
{
    this->inputPrompt.Clear(); /* Remove all prompts from the input prompt widget. */

    /* Add input-action pairs to tell the user how to use the menu. Menus with settings get an additional one. */
    this->inputPrompt.Add(INPUT_PROMPT_FLAG_UP | INPUT_PROMPT_FLAG_DOWN, GetString("MOVE"));
    if (hasSettingItem)
        this->inputPrompt.Add(INPUT_PROMPT_FLAG_RIGHT | INPUT_PROMPT_FLAG_LEFT, GetString("CHANGE VALUE"));
    this->inputPrompt.Add(INPUT_PROMPT_FLAG_ACTION, GetString("SELECT"));

    /* Resize the input prompt to fit its content and then move it somewhere approriate. */
    this->inputPrompt.Autosize();
    this->_MoveInputPromptCommon();
}

/** @brief Enumeration used in a similar manner to a #define that defines indices for the array of labels. */
enum
{
    COUNTER_INDEX_COUNTER = 0, /* Index of the e.g. "x10" label. */
    COUNTER_INDEX_DONE /* Index of the "DONE" button. */
};

Counter::Counter(void) : Widget()
{
    this->onSelect = nullptr;
    this->onExit = nullptr;
    this->_hoveredIndex = COUNTER_INDEX_COUNTER;
    this->_min = 0;
    this->_max = 0;
    this->_count = 0;

    this->inputPrompt.Add(INPUT_PROMPT_FLAG_UP | INPUT_PROMPT_FLAG_DOWN, GetString("MOVE"));
    this->inputPrompt.Add(INPUT_PROMPT_FLAG_RIGHT | INPUT_PROMPT_FLAG_LEFT, GetString("CHANGE VALUE"));
    this->inputPrompt.Add(INPUT_PROMPT_FLAG_ACTION, GetString("SELECT"));
    this->_doneLabel.Set(GetString("DONE"));
}

bool Counter::Respond(const Input& input)
{
    const int previousCount = this->_count;
    int count = this->_count;
    bool isSelect = false;
    bool isExit = false;

    switch (input.action)
    {
    case INPUT_BUTTON_DOWN:
        if (input.button == VIRTUAL_BUTTON_RIGHT && this->_hoveredIndex == COUNTER_INDEX_COUNTER)
            count += 1;
        else if (input.button == VIRTUAL_BUTTON_LEFT && this->_hoveredIndex == COUNTER_INDEX_COUNTER)
            count -= 1;
        else if (input.button == VIRTUAL_BUTTON_UP || input.button == VIRTUAL_BUTTON_DOWN)
        {
            this->_SetHoveredIndex(this->_hoveredIndex == COUNTER_INDEX_DONE ?
                COUNTER_INDEX_COUNTER : COUNTER_INDEX_DONE);
        }
        else if (input.button == VIRTUAL_BUTTON_ACTION && this->_hoveredIndex == COUNTER_INDEX_DONE)
        {
            isSelect = true;
            isExit   = true;
        }
        else if (input.button == VIRTUAL_BUTTON_CANCEL)
            isExit = true;
    break;

    case INPUT_MOUSE_HOVER:
        if (CheckCollisionPointReci(input.position, this->_countLabel.rect))
            this->_SetHoveredIndex(COUNTER_INDEX_COUNTER);
        else if (CheckCollisionPointReci(input.position, this->_doneLabel.rect))
            this->_SetHoveredIndex(COUNTER_INDEX_DONE);
    break;

    case INPUT_MOUSE_LEFT_DOWN:
        if (CheckCollisionPointReci(input.position, this->_countLabel.rect)) /* Left-click on the count. */
            count += 1; /* Increment the count, possibly wrapping around. */
        else if (CheckCollisionPointReci(input.position, this->_doneLabel.rect)) /* Left-click on the "DONE" label. */
        {
            isSelect = true;
            isExit   = true;
        }
    break;

    case INPUT_MOUSE_RIGHT_DOWN:
        if (CheckCollisionPointReci(input.position, this->_countLabel.rect)) /* Right-click on the count. */
            count -= 1; /* Decrement the count, possibly wrapping around. */
        else /* If there was a right-click outisde the count label. */
            isExit = true; /* Following the typical pattern, this is equivalent to a cancel button press. */
    break;

    default: break; /* Ignore other forms of input. */
    }

    if ((isSelect && this->onSelect) || (isExit && this->onExit))
        PlaySelectSound();

    if (isSelect && this->onSelect) /* If this is a select event and there's an "on select" callback. */
    {
        PlaySelectSound();
        this->onSelect(count);
    }
    if (isExit && this->onExit) /* If this is an exit event and there's an "on exit" callback. */
    {
        PlayFocusSound();
        this->onExit();
    }

    if (count < this->_min) /* If the count was decremeneted below the minimum. */
        count = this->_max; /* Wrap around to the maximum. */
    if (count > this->_max) /* If the count was incremented above the maximum. */
        count = this->_min; /* Wrap around to the minimum. */

    if (count != previousCount) /* If the count should change. */
        this->_SetCount(count); /* Update the count variable and label. */

    return count != previousCount || isSelect || isExit;
}

void Counter::Load()
{
    this->Widget::Load();

    this->_frame.Load();
    this->_cursor.Load();
    this->_countLabel.Load();
    this->_doneLabel.Load();
}

void Counter::Draw(void)
{
    this->_frame.Draw();
    this->_cursor.Draw();
    this->_countLabel.Draw();
    this->_doneLabel.Draw();

    this->Widget::Draw();
}

void Counter::Move(int x, int y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);

    this->_MoveInputPromptCommon();
}

void Counter::Translate(int dx, int dy)
{
    this->Widget::Translate(dx, dy);

    this->_frame.Translate(dx, dy);
    this->_cursor.Translate(dx, dy);
    this->_countLabel.Translate(dx, dy);
    this->_doneLabel.Translate(dx, dy);
}

void Counter::Resize(int width, int height)
{
    this->Widget::Resize(width, height);

    this->_frame.Resize(width, height);
    const Rectanglei& innerRect = this->_frame.innerRect;
    this->_countLabel.Resize(innerRect.width - this->_cursor.rect.width, gConfig.fontSize);
    this->_countLabel.Move(GetRectLeftEdgeXi(innerRect) + this->_cursor.rect.width, GetRectTopEdgeYi(innerRect));
    this->_doneLabel.Resize(innerRect.width, gConfig.fontSize);
    this->_doneLabel.Move(GetRectLeftEdgeXi(this->_countLabel.rect), GetRectBottomEdgeYi(this->_countLabel.rect));

    this->_SetHoveredIndex(this->_hoveredIndex); /* Positions the cursor */
    this->_MoveInputPromptCommon();
}

void Counter::Autosize(void)
{
    this->_countLabel.Autosize();
    this->_doneLabel.Autosize();
    this->_frame.ResizeForContent(
        max(this->_countLabel.rect.width, this->_doneLabel.rect.width) + this->_cursor.rect.width,
        this->_countLabel.rect.height + this->_doneLabel.rect.height);

    const Rectanglei& innerRect = this->_frame.innerRect; /* Alias. */
    this->_countLabel.Move(GetRectLeftEdgeXi(innerRect) + this->_cursor.rect.width, GetRectTopEdgeYi(innerRect));
    this->_doneLabel.Move(GetRectLeftEdgeXi(this->_countLabel.rect), GetRectBottomEdgeYi(this->_countLabel.rect));

    this->_SetHoveredIndex(this->_hoveredIndex); /* Positions the cursor. */

    this->Widget::Resize(this->_frame.rect.width, this->_frame.rect.height);
    this->_MoveInputPromptCommon();
}

void Counter::SetRange(int min, int max)
{
    if (min < 0)
    {
        TraceLog(LOG_WARNING, "DD: Tried to set a Counter's range with a negative minimum value (%d)", min);
        return;
    }
    else if (min > max)
    {
        TraceLog(LOG_WARNING, "DD: Tried to set a Counter's range with a minimum value (%d) greater than its maximum "
            "value (%d)", min, max);
        return;
    }

    this->_min = min;
    this->_max = max;

    /* Borrow the count setter in order to limit the current count to a value within this range and update the label. */
    this->_SetCount(min);

    /* The caller should now resize or autosize this view to account for the possible change in count label width. */
}

int Counter::GetCount(void) const
{
    return this->_count;
}

void Counter::Reset(void)
{
    this->_SetCount(this->_min);
    this->_SetHoveredIndex(COUNTER_INDEX_COUNTER);
}

void Counter::_SetHoveredIndex(int index)
{
    this->_hoveredIndex = index;

    if (this->_hoveredIndex == COUNTER_INDEX_COUNTER)
        this->_cursor.PointAt(this->_countLabel.rect);
    else if (this->_hoveredIndex == COUNTER_INDEX_DONE)
        this->_cursor.PointAt(this->_doneLabel.rect);
}

void Counter::_SetCount(int count)
{
    /* Clamp the count to a value within the inclusive minimum, maximum range. */
    this->_count = max(this->_min, min(this->_max, count));

    /* Get the maximum number of digits the count's string might contain. For example, if the range is set to */
    /* [0, 128], we want the label to show "x000" for count == 0. */
    const int digits = this->_GetMaxDigits();

    /* Format a string to use for the label. The string will be prepended with an 'x' like "x15" as a way to imply */
    /* a count. The number of digits will match the maximum value so the string will be "x001" for count == 1 where */
    /* the maximum is something like 256. */
    this->_countLabel.Set(CountToString(this->_count, &digits));
}

int Counter::_GetMaxDigits(void) const
{
    /* Iteratively calculate the maximum number of digits the count might contain. This will depend on the maximum */
    /* value where a maximum value of e.g. 16 has two digits, 128 has three digits, etc. */
    int digits = 0;
    int max = this->_max;
    while (max)
    {
        max /= 10;
        digits += 1;
    }

    return digits;
}

SpeechBubble::SpeechBubble(void) : Widget()
{
    this->font = gFont;
    this->onExit = nullptr;
    this->_hasOptions = false;
    this->_areOptionsDrawn = false;
    this->_dialoguesIndex = -1;
    this->_isOnTop = false;

    const int flags = INPUT_PROMPT_FLAG_ACTION | INPUT_PROMPT_FLAG_MENU | INPUT_PROMPT_FLAG_CHALLENGE;
    this->inputPrompt.Add(flags, GetString("NEXT"));
}

bool SpeechBubble::Respond(const Input& input)
{
    /* If options are shown in addition to the speech bubble and it used the input. */
    if (this->_areOptionsDrawn && this->_optionsMenu.Respond(input))
        return true;
    /* If the options menu didn't use the consume this input, the regular speech bubble response can continue. */

    bool isConsumed  = false;
    bool isContinued = false;
    bool isCanceled  = false;

    switch (input.action)
    {
    case INPUT_BUTTON_DOWN:
        /* This speech bubble will continue to the next dialogue, if there is one, if any of these three was pressed. */
        isContinued = input.button == VIRTUAL_BUTTON_ACTION || input.button == VIRTUAL_BUTTON_CHALLENGE ||
                      input.button == VIRTUAL_BUTTON_MENU;
        /* This speech bubble will be canceled if the "cancel" button was pressed. */
        isCanceled  = input.button == VIRTUAL_BUTTON_CANCEL;
    break;

    case INPUT_MOUSE_LEFT_DOWN:
        /* We use left clicks for affirmative actions. Here, that means continuing to the next dialogue. */
        isContinued = true;
    break;

    case INPUT_MOUSE_RIGHT_DOWN:
        /* We use right clicks for negative actions. Here, that means canceling this speech bubble. */
        isCanceled = true;
    break;

    default: break; /* Mouse hover and whatever other input actions might pop up are ignored. */
    }

    if (isContinued && !this->_areOptionsDrawn)
    {
        isConsumed = true;
        this->_NextDialogue();
    }

    if (isCanceled && this->onExit) /* If this is a request to exit the bubble and there's an "on exit" callback. */
    {
        PlayFocusSound();
        this->onExit(); /* Call the callback. */
    }

    return isConsumed;
}

void SpeechBubble::SetFocus(bool isFocused)
{
    this->Control::SetFocus(isFocused);

    this->_optionsMenu.SetFocus(isFocused);
}

void SpeechBubble::Load(void)
{
    this->Widget::Load();

    this->_billboard.Load();
    this->_optionsMenu.Load();
}

void SpeechBubble::Draw(void)
{
    this->_billboard.Draw();

    if (this->_areOptionsDrawn)
        this->_optionsMenu.Draw();
    else
        this->Widget::Draw();
}

void SpeechBubble::Move(int /* x */, int /* y */)
{
    /* Denied. Speech bubbles must be positioned and sized automatically. */
}

void SpeechBubble::Translate(int /* dx */, int /* dy */)
{
    /* Denied. Speech bubbles must be positioned and sized automatically. */
}

void SpeechBubble::Resize(int /* width */, int /* height */)
{
    /* Denied. Speech bubbles must be positioned and sized automatically. */
}

void SpeechBubble::Orient(bool isOnTop /* = false */, const Rectanglei* uiRectPtr /*= nullptr */,
    const Font* fontPtr /* = nullptr */)
{
    this->_isOnTop = isOnTop;

    string text = "";
    if (this->_dialoguesIndex >= 0 && this->_dialoguesIndex < (int)this->_dialogues.size())
        text = this->_dialogues[this->_dialoguesIndex];
    this->_Set(text, isOnTop, uiRectPtr, fontPtr);
}

void SpeechBubble::AddDialogue(string dialogue)
{
    if (!dialogue.empty())
    {
        this->_dialogues.push_back(dialogue); /* Add this dialogue to the end of the collection. */

        if (this->_dialoguesIndex < 0) /* If this is the first dialogue (as known by the index being -1). */
        {
            this->_dialoguesIndex = 0; /* Set the index to the first one, zero. */
            this->_Set(dialogue, this->_isOnTop); /* Set the text that's currently shown with this first dialogue. */
        }

        /* Determine if the options menu are shown. It's drawn if there are options and we're on the last dialogue. */
        this->_areOptionsDrawn = this->_hasOptions && this->_dialoguesIndex == (int)(this->_dialogues.size() - 1);
        this->_optionsMenu.SetFocus(this->_isFocused && this->_areOptionsDrawn);

        /* Update the input prompt. The input prompt shown will change depending on the presence of the options. */
        this->_MoveInputPrompt();
    }
    else
        TraceLog(LOG_WARNING, "DD: Attempted to add an empty string as speech bubble dialogue");
}

void SpeechBubble::AddOption(const string& text , function<void(void)> onClick)
{
    this->_hasOptions = true;
    this->_areOptionsDrawn = this->_hasOptions && this->_dialoguesIndex == (int)(this->_dialogues.size() - 1);

    this->_optionsMenu.SetFocus(this->_isFocused && this->_areOptionsDrawn);
    this->_optionsMenu.AddButton(text, onClick);

    if (this->_areOptionsDrawn) /* If the newly-added options should be shown immediately. */
    {
        string text = "";
        if (this->_dialoguesIndex >= 0 && this->_dialoguesIndex < (int)this->_dialogues.size())
            text = this->_dialogues[this->_dialoguesIndex];
        this->_Set(text, this->_isOnTop); /* Borrow the setter to size and position the options menu. */
    }
}

void SpeechBubble::Clear(void)
{
    this->_dialoguesIndex = -1;
    this->_dialogues.clear();

    this->_hasOptions = false;
    this->_areOptionsDrawn = false;
    this->_optionsMenu.Clear();
}

void SpeechBubble::_NextDialogue(void)
{
    this->_dialoguesIndex += 1;
    this->_areOptionsDrawn = this->_hasOptions && this->_dialoguesIndex == (int)(this->_dialogues.size() - 1);
    const bool isDone = this->_dialoguesIndex >= (int)this->_dialogues.size();

    if (!isDone) /* If there's still dialogue to be shown. Effectively a bounds check. */
    {
        this->_Set(this->_dialogues[this->_dialoguesIndex], this->_isOnTop);

        /* With the billboard being set with new text, its dimensions (well, just height) probably changed. */
        const int spacing = 1; /* One pixel of spacing between the bubble and options menu. */
        const int y = this->_isOnTop ? GetRectBottomEdgeYi(this->_billboard.rect) + spacing :
            GetRectTopEdgeYi(this->_billboard.rect) - this->_optionsMenu.rect.height - spacing;
        this->_optionsMenu.Move(GetRectRightEdgeXi(this->_billboard.rect) - this->_optionsMenu.rect.width, y);
        this->_optionsMenu.SetFocus(this->_isFocused && this->_areOptionsDrawn);

        this->_MoveInputPrompt();
    }
    else
    {
        if (this->onExit)
        {
            PlayFocusSound();
            this->onExit();
        }
        else
            TraceLog(LOG_WARNING, "DD: A speech bubble ended without an \"on exit\" callback");
    }
}

void SpeechBubble::_Set(const string& text, bool isOnTop /* = false */, const Rectanglei* uiRectPtr /* = nullptr */,
    const Font* fontPtr /* = nullptr */)
{
    this->_isOnTop = isOnTop;

    /* Automatically size and position the billboard that displays the text. It will use no more height than needed. */
    this->_billboard.Set(text, isOnTop, uiRectPtr, fontPtr);

    /* The billboard is the outer-most component so its position and dimensions are effectively this view's. */
    this->View::Move(this->_billboard.rect.x, this->_billboard.rect.y);
    this->View::Resize(this->_billboard.rect.width, this->_billboard.rect.height);

    /* Size the options menu to fit its content and place it immediately above or below the bubble, snapped to the */
    /* right edge of the screen. */
    const int maxHeight = gRenderParams.uiRect.height - this->_billboard.rect.height - PADDING_IN_PIXELS;
    this->_optionsMenu.Autosize(&maxHeight);
    const int spacing = 1; /* One pixel of spacing between the bubble and options menu. */
    const int y = isOnTop ? GetRectBottomEdgeYi(this->_billboard.rect) + spacing :
        GetRectTopEdgeYi(this->_billboard.rect) - this->_optionsMenu.rect.height - spacing;
    this->_optionsMenu.Move(GetRectRightEdgeXi(this->_billboard.rect) - this->_optionsMenu.rect.width, y);

    this->_MoveInputPrompt();
}

void SpeechBubble::_MoveInputPrompt(void)
{
    if (this->_areOptionsDrawn) /* If the option menu is currently shown. */
    {
        /* Move the option menu's input prompt above or below the menu, horizontally centered. If this speech bubble */
        /* is on top, the input prompt goes below the option menu. If not on top, it goes above. */
        const int width  = this->_optionsMenu.inputPrompt.rect.width;
        const int height = this->_optionsMenu.inputPrompt.rect.height;
        const int y = this->_isOnTop ? GetRectBottomEdgeYi(this->_optionsMenu.rect) + PADDING_IN_PIXELS :
            GetRectTopEdgeYi(this->_optionsMenu.rect) - height - PADDING_IN_PIXELS;
        this->_optionsMenu.inputPrompt.Move(GetRectCenterXi(this->_optionsMenu.rect) - (width / 2), y);

        View::ClampInScreen(&(this->_optionsMenu.inputPrompt)); /* Keep the prompt fully in the UI rectangle. */
    }
    else /* If the option menu is NOT currently shown. */
    {
        /* Move the input prompt above or below this speech bubble, horizontally snapped to the left edge. If this */
        /* speech bubble is on top, the input prompt goes below. If not on top, it goes above.*/
        this->inputPrompt.Autosize();
        const int y = this->_isOnTop ? GetRectBottomEdgeYi(this->_billboard.rect) + PADDING_IN_PIXELS :
            GetRectTopEdgeYi(this->_billboard.rect) - this->inputPrompt.rect.height - PADDING_IN_PIXELS;
        this->inputPrompt.Move(GetRectLeftEdgeXi(this->rect), y);
    }
}

AlertDialog::AlertDialog(void) : Control(), View()
{
    this->_destRect = RECTANGLE_INIT;
    this->onExit = nullptr;
}

bool AlertDialog::Respond(const Input& input)
{
    switch (input.action)
    {
    case INPUT_BUTTON_DOWN:
    case INPUT_MOUSE_LEFT_DOWN:
    case INPUT_MOUSE_RIGHT_DOWN:
        /* A press of a recognized keyboard key or any gamepad button is considered acknowledgment, confirmation, */
        /* etc. by the user that the alert has been seen. Left and right mouse clicks are too. */
        if (this->onExit) /* If there is a function to call once the user has acknowledged this alert. */
        {
            PlayFocusSound();
            this->onExit(); /* Call it. */
        }
        return true;
    default:
        return false;
    }
}

void AlertDialog::Load(void)
{
    for (Label& label : this->_labels)
        label.Load();
}

void AlertDialog::Draw(void)
{
    if (gConfig.isLightTheme)
        DrawRectangleRounded(this->_destRect, RECTANGLE_ROUNDNESS, RECTANGLE_ROUNDED_SEGMENTS, WHITE);
    else
        DrawRectangleRounded(this->_destRect, RECTANGLE_ROUNDNESS, RECTANGLE_ROUNDED_SEGMENTS, COLOR_GB_BLACK);

    for (Label& label : this->_labels)
        label.Draw();
}

void AlertDialog::Move(int /* x */, int /* y */)
{
    /* Denied. Alert dialogs must be positioned and sized automatically. */
}

void AlertDialog::Translate(int /* dx */, int /* dy */)
{
    /* Denied. Alert dialogs must be positioned and sized automatically. */
}

void AlertDialog::Resize(int /* width */, int /* height */)
{
    /* Denied. Alert dialogs must be positioned and sized automatically. */
}

void AlertDialog::Set(const string& text)
{
    this->_text = text;

    /* Rectangle representing the screen. Unlike the UI rectangle, this matches the screen's aspect ratio. */
    const Rectanglei screenRect = RectangleToRectanglei(gRenderParams.target);

    /* Calculate the amount of the screen's width to alot to the alert's text. */
    const int innerWidth = screenRect.width / 2; /* Half the width of the screen. */
    const int outerWidth = (int)ceilf((float)innerWidth * 1.05f); /* 5% larger than the text's region. */

    /* Clear any previous labels. They probably won't fit correctly anymore. */
    this->_labels.clear();

    /* Create labels to graphically show the message within the available width, a process that is much more */
    /* complicated than it appears at first. */
    this->_labels = CreateLabelsForWidth(this->_text, gFont, innerWidth);

    /* Resize the labels so their widths match this dialog's, thereby centering them by using the center horizontal */
    /* alignment, and sum the heights of the labels while we're at it. */
    int innerHeight = 0;
    for (Label& label : this->_labels)
    {
        label.Load();
        label.Resize(innerWidth, label.rect.height);
        innerHeight += label.rect.height;
    }

    /* With this view's final positions and dimensions known, position the labels within it. */
    const int x = GetRectCenterXi(screenRect) - (innerWidth  / 2);
    int y       = GetRectCenterYi(screenRect) - (innerHeight / 2);
    for (Label& label : this->_labels)
    {
        label.Move(x, y);
        y += label.rect.height;
    }

    this->View::Resize(outerWidth, innerHeight + (outerWidth - innerWidth));
    this->View::Move(GetRectCenterXi(screenRect) - (this->rect.width / 2),
        GetRectCenterYi(screenRect) - (this->rect.height / 2));

    /* Get a floating-point equivalent of the rectangle. Drawing requires this so calculating it now saves time. */
    this->_destRect = RectangleiToRectangle(this->rect);
}

KeyValuePairs::KeyValuePairs(void) : View()
{
    this->useSeparateLines = true;
}

KeyValuePairs::KeyValuePairs(const vector<pair<string, string>>& pairs) : KeyValuePairs()
{
    this->Set(pairs);
}

void KeyValuePairs::Load(void)
{
    this->_frame.Load();
    for (Label& label : this->_labels)
        label.Load();
}

void KeyValuePairs::Draw(void)
{
    this->_frame.Draw();
    for (Label& label : this->_labels)
        label.Draw();
}

void KeyValuePairs::Move(int x, int y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);
}

void KeyValuePairs::Translate(int dx, int dy)
{
    this->View::Translate(dx, dy);
    this->_frame.Translate(dx, dy);
    for (Label& label : this->_labels)
        label.Translate(dx, dy);
}

void KeyValuePairs::Resize(int width, int height)
{
    this->View::Resize(width, height);

    /* The frame will use the full width and height but the content, the key-value pairs, will be in a slightly */
    /* smaller, padded region. */
    this->_frame.Resize(width, height);
    /* Resize each label to use the full width available and a uniform height. */
    for (Label& label : this->_labels)
        label.Resize(this->_frame.innerRect.width, gConfig.fontSize);
    /* Set the positions of the labels. */
    this->_MoveLabels();
}

/**
 * @brief Gets the width needed for all key and value labels among the given pairs.
 * @param pairs Group of key-value pairs as strings.
 * @param useSeparateLines `true` if the keys and values will be positioned on separate lines or `false` if they should
 *                         be side-by-side on the same line. When using the same line, the resulting width is enough to
 *                         fit both with some padding between them.
 * @return Greatest width of the labels, as drawn, for the given key-value string pairs.
 */
static float _GetWidthForPairs(const vector<pair<string, string>>& pairs, bool useSeparateLines)
{
    int greatestWidth = 0;

    for (const pair<string, string>& pair : pairs)
    {
        /* Measure the widths, and heights, of both strings as they would be drawn. */
        Vector2 keySize   = MeasureTextEx(gFont, pair.first.c_str(),  gConfig.fontSize, gTextSpacing);
        Vector2 valueSize = MeasureTextEx(gFont, pair.second.c_str(), gConfig.fontSize, gTextSpacing);

        /* Round the floating-point widths to integers. */
        const int keyWidth   = (int)ceilf(keySize.x); /* Integer width of the key. */
        const int valueWidth = (int)ceilf(valueSize.x); /* Integer width of the value. */

        if (useSeparateLines) /* If placing keys and values on separate lines. */
        {
            /* Track the greatest width of the keys OR values. */
            greatestWidth = max(greatestWidth, max(keyWidth, valueWidth));
        }
        else /* If placing keys and values on the same line. */
        {
            /* Track the greatest width of the keys AND values, plus padding between them. */
            greatestWidth = max(greatestWidth, keyWidth + valueWidth + (3 * PADDING_IN_PIXELS));
        }
    }

    return greatestWidth;
}

void KeyValuePairs::Autosize(void)
{
    if (this->_pairs.empty())
        return;

    const float width = _GetWidthForPairs(this->_pairs, this->useSeparateLines);
    for (Label& label : this->_labels)
        label.Resize(width, gConfig.fontSize);
    /* Calculate the total height of the labels. If not using separate lines for each key-value pair, divide by two. */
    const int height = gConfig.fontSize * (int)this->_labels.size () / (this->useSeparateLines ? 1 : 2);
    /* Resize the frame and this view such keeping in mind that the frame and this view have the same size. */
    this->_frame.ResizeForContent(width, height);
    this->View::Resize(this->_frame.rect.width, this->_frame.rect.height);

    this->_MoveLabels(); /* With the size of everything known, place the key and value labels where they belong. */
}

void KeyValuePairs::Set(const vector<pair<string, string>>& pairs)
{
    this->_pairs = pairs;
    this->_labels.clear(); /* Remove any past labels. */

    /* Loop through the key-value pairs to create two labels for each pair, one for the key and one for the value. */
    const int labelWidth = this->_frame.innerRect.width;
    for (size_t i = 0; i < pairs.size(); i++)
    {
        if (!pairs[i].first.empty()) /* If the key string has text (i.e. isn't an empty string). */
        {
            /* Create a label for the key to be placed on the left and aligned to the left. */
            Label keyLabel;
            keyLabel.Load();
            keyLabel.Set(pairs[i].first);
            keyLabel.Resize(labelWidth, gConfig.fontSize);
            if (gConfig.isLightTheme)
                keyLabel.color  = COLOR_GB_BLACK;
            else
                keyLabel.color  = WHITE;
            keyLabel.hAlignment = H_ALIGNMENT_LEFT;
            keyLabel.vAlignment = V_ALIGNMENT_CENTER;
            this->_labels.push_back(keyLabel);
        }

        if (!pairs[i].second.empty()) /* If the value string has text (i.e. isn't an empty string). */
        {
            /* Create a label for the value to be placed on the right and aligned to the right. */
            Label valueLabel;
            valueLabel.Load();
            valueLabel.Set(pairs[i].second);
            valueLabel.Resize(labelWidth, gConfig.fontSize);
            if (gConfig.isLightTheme)
                valueLabel.color  = COLOR_PRIMARY_DARK;
            else
                valueLabel.color  = COLOR_PRIMARY_LIGHT;
            valueLabel.hAlignment = H_ALIGNMENT_RIGHT;
            valueLabel.vAlignment = V_ALIGNMENT_CENTER;
            this->_labels.push_back(valueLabel);
        }
    }

    this->_MoveLabels();
}

void KeyValuePairs::_MoveLabels(void)
{
    const int x = GetRectLeftEdgeXi(this->_frame.innerRect);
    int y = GetRectTopEdgeYi(this->_frame.innerRect);
    for (size_t i = 0; i < this->_labels.size(); i++)
    {
        this->_labels[i].Move(x, y);

         /* If placing keys and values on separate lines or the label moved just now was a value. */
        if (this->useSeparateLines || i % 2 == 1)
            y += gConfig.fontSize; /* Increment the Y position to the next row. */
    }
}

PermissionsView::PermissionsView(void) : View()
{
    for (int i = 0; i < NUM_PERMISSIONS; i++)
    {
        this->_numberLabels[i].Set(to_string(i + 1)); /* "1", "2", "3", ..., "8" */
        this->_sourceRects[i] = RECTANGLE_INIT;
        this->_permissionDestRects[i] = RECTANGLE_INIT;
        this->_numberDestRects[i] = RECTANGLE_INIT;
        this->_numberShadowDestRects[i] = RECTANGLE_INIT;
        this->_permissionColors[i] = WHITE;
    }
}

/** @brief Enumeration used like a #define that defines indices for graphics in the permissions texture. */
enum
{
    PERMISSION_TEXTURE_INDEX_MARU = 0, /**< Index of the maru (〇). */
    PERMISSION_TEXTURE_INDEX_BATSU /**< Index of the batsu (✕). */
};

/**
 * @brief Gets a source rectangle for the given index specific to the permissions texture.
 * @param index The 0+ index of the graphic to be drawn.
 * @return Source rectangle of the graphic within the permissions texture.
 */
static Rectangle _GetPermissionSourceRect(int index)
{
    /* The permissions texture has a 1x2 layout like: */
    /*   〇   */
    /*   ✕   */
    const float height = (float)PERMISSION_HEIGHT_IN_PIXELS;
    return
    {
        /* x: */ 0.0f,
        /* y: */ (float)index * height,
        /* width: */ (float)PERMISSION_WIDTH_IN_PIXELS,
        /* height: */ height
    };
}

void PermissionsView::Load(void)
{
    this->_frame.Load();
    for (int i = 0; i < NUM_PERMISSIONS; i++)
    {
        this->_numberLabels[i].Load();
        /* Override the light/dark theme's color. These labels are always drawn on top of the same color. */
        this->_numberLabels[i].color = COLOR_GB_BLACK;
    }
}

void PermissionsView::Draw(void)
{
    this->_frame.Draw();

    for (int i = 0; i < NUM_PERMISSIONS; i++)
    {
        /* Draw a graphic indicating if the player has this permission (〇) or doesn't (✕). */
        DrawTexturePro(sPermissionsTexture, this->_sourceRects[i], this->_permissionDestRects[i], VECTOR2_INIT, 0.0f,
            this->_permissionColors[i]);
        /* Draw the number label's background and its shadow. Shadow first so it's in the back. */
        DrawRectangleRec(this->_numberShadowDestRects[i], COLOR_SECONDARY_DARK); // COLOR_PRIMARY_DARK);
        DrawRectangleRec(this->_numberDestRects[i], COLOR_SECONDARY_LIGHT); // COLOR_PRIMARY_LIGHT);
    }

    for (int i = 0; i < NUM_PERMISSIONS; i++)
        this->_numberLabels[i].Draw();
}

void PermissionsView::Move(int x, int y)
{
    this->Translate(x - this->rect.x, y - this->rect.y);
}

void PermissionsView::Translate(int dx, int dy)
{
    this->View::Translate(dx ,dy);

    this->_frame.Translate(dx, dy);
    for (int i = 0; i < NUM_PERMISSIONS; i++)
    {
        this->_numberLabels[i].Translate(dx, dy);
        this->_permissionDestRects[i].x += (float)dx;
        this->_permissionDestRects[i].y += (float)dy;
        this->_numberDestRects[i].x += (float)dx;
        this->_numberDestRects[i].y += (float)dy;
        this->_numberShadowDestRects[i].x += (float)dx;
        this->_numberShadowDestRects[i].y += (float)dy;
    }
}

void PermissionsView::Resize(int width, int height)
{
    this->View::Resize(width, height);

    /* Resize the frame to match the graphics's overall dimensions, then grab its inner rectangle. */
    this->_frame.Resize(width, height);
    const Rectanglei& innerRect = this->_frame.innerRect;

    /* Assign values for the destination rectangles. This just means calculating the 4x2 (columns x rows) grid tiles */
    /* within the inner rectangle. The permission graphics will be drawn in these rectangles. */
    for (int i = 0; i < NUM_PERMISSIONS; i++)
    {
        /* Calculate this grid cell's region. The permission's index and graphic will both go inside the cell. */
        Rectanglei cellRect = RECTANGLEI_INIT;
        cellRect.width  = innerRect.width / 4;
        cellRect.height = innerRect.height / 2;
        cellRect.x = GetRectLeftEdgeXi(innerRect) + cellRect.width  * (i % 4);
        cellRect.y = GetRectTopEdgeYi(innerRect)  + cellRect.height * (i / 4);
        /* Get a 1:1 aspect ratio rectangle inside the cell. */
        cellRect = GetInnerRecti(cellRect, 1.0f);

        /* Get an integer-scaled rectangle even further within the cell for the actual permission graphic. */
        this->_permissionDestRects[i] = RectangleiToRectangle(
            GetIntegerScaledInnerRecti(cellRect, PERMISSION_WIDTH_IN_PIXELS, PERMISSION_HEIGHT_IN_PIXELS));

        /* Resize the permission's number label to something appropriate. There's no real reasoning behind this size. */
        this->_numberLabels[i].Resize(cellRect.width / 4, cellRect.height / 4);
        this->_numberLabels[i].Move(cellRect.x, cellRect.y);

        /* Calculate rectangles that act as backgrounds for the number label. One is the actual border and the other */
        /* looks like a shadow. */
        const Rectangle numberRect = RectangleiToRectangle(this->_numberLabels[i].rect);
        this->_numberDestRects[i] = numberRect;
        this->_numberShadowDestRects[i] =
        {
            /* x: */ numberRect.x + 1.0f, /* Offset by one pixel. */
            /* y: */ numberRect.y + 1.0f, /* Offset by one pixel. */
            /* width: */ numberRect.width,
            /* height: */ numberRect.height
        };
    }
}

void PermissionsView::Set(const Save& save)
{
    /* Determine the source rectangles and colors appropriate for this save. Basically, if the player has a */
    /* permission we choose the source of maru (〇) and if the player doesn't have a permission we choose batsu (✕). */
    /* A "maru" means "yes" or "correct" while a "batsu" means "no" or "wrong." */
    const Rectangle maruSourceRect  = _GetPermissionSourceRect(PERMISSION_TEXTURE_INDEX_MARU);
    const Rectangle batsuSourceRect = _GetPermissionSourceRect(PERMISSION_TEXTURE_INDEX_BATSU);
    const Color maruColor  = COLOR_PRIMARY_DARK;
    const Color batsuColor = MAROON; /* Why not pure red? Because maroon is a better red. */
    const int numPermissions = save.GetNumberOfPermissions();
    for (int i = 0; i < NUM_PERMISSIONS; i++)
    {
        this->_sourceRects[i] = i < numPermissions ? maruSourceRect : batsuSourceRect;
        this->_permissionColors[i] = i < numPermissions ? maruColor : batsuColor;
    }
}

/** @brief Discrete states of the saves dialog. */
enum
{
    SAVES_DIALOG_STATE_MENU = 0, /**< The menu listing save slots is in focus and consuming input. */
    SAVES_DIALOG_STATE_ARE_YOU_SURE /**< The user is asked "ARE YOU SURE?" by a speech bubble. */
};

SavesDialog::SavesDialog(void) : Control(), View()
{
    this->onExit = nullptr;
    this->onSelect = nullptr;
    this->_state = SAVES_DIALOG_STATE_MENU;
    this->_mode = SAVES_DIALOG_MODE_NONE;
    this->_areDetailsShown = false;
    this->_selectedSlot = -1;
}

bool SavesDialog::Respond(const Input& input)
{
    switch (this->_state)
    {
    case SAVES_DIALOG_STATE_MENU:
        this->_menu.onExit = this->onExit;
        return this->_menu.Respond(input);
    case SAVES_DIALOG_STATE_ARE_YOU_SURE:
        return this->_speechBubble.Respond(input);
    default:
        return false;
    }
}

void SavesDialog::SetFocus(bool isFocused)
{
    this->Control::SetFocus(isFocused);

    this->_menu.SetFocus(isFocused);
}

void SavesDialog::Load(void)
{
    this->_menu.Load();
    this->_details.Load();
    this->_speechBubble.Load();
}

void SavesDialog::Draw(void)
{
    if (this->_areDetailsShown) /* If hovering over a slot menu item whose details should be shown. */
        this->_details.Draw();

    this->_menu.Draw(); /* Draw the menu second so its input prompt is on top (if it overlaps with the details). */

    if (this->_state == SAVES_DIALOG_STATE_ARE_YOU_SURE) /* If asking the user "ARE YOU SURE?" */
        this->_speechBubble.Draw();
}

void SavesDialog::Move(int /* x */, int /* y */)
{
    /* Denied. Save dialogs must be positioned and sized automatically. */
}

void SavesDialog::Translate(int /* dx */, int /* dy */)
{
    /* Denied. Save dialogs must be positioned and sized automatically. */
}

void SavesDialog::Resize(int /* width */, int /* height */)
{
    /* Denied. Save dialogs must be positioned and sized automatically. */
}

/**
 * @brief Attempts to generate several key-value pairs for a saves dialog for the given save slot.
 * @param slot 0+ slot number of the slot whose information should be used.
 * @param[out] outPairsPtr Pointer to a collection of strings pairs to be populated with the key-value pairs.
 * @return `true` if the save slot exists and its key-value pairs were output.
 */
static bool _TryGetKeyValuePairs(int slot, vector<pair<string, string>>* outPairsPtr)
{
    if (!outPairsPtr) /* Null check. */
        return false;

    Save save; /* Output parameter. */
    if (Save::TryGetSave(slot, &save))
    {
        const pair<string, string> dateAndTime = UnixTimeToDateAndTimeString(save.timestamp);
        outPairsPtr->push_back(make_pair(dateAndTime.first, dateAndTime.second));
        outPairsPtr->push_back(make_pair(GetString("PLAY TIME"), SecondsToTimeString(save.playTimeInSeconds)));
        outPairsPtr->push_back(make_pair(GetString("MAP"), Map::GetReadableMapName(save.map)));
        outPairsPtr->push_back(make_pair(GetString("CARDS"), to_string(save.GetNumberOfCards())));
        return true;
    }

    return false;
}

void SavesDialog::Reset(int mode)
{
    this->_mode = mode;
    this->_menu.Clear(); /* Clear the whole menu. It will be built from scratch. */
    this->_slots.clear(); /* Clear the listed slot numbers. They may change depending on the new mode. */

    for (const Save& save : Save::GetSaves()) /* Loop through all known saves on disk and create a button for each. */
    {
        /* If this save is the automatic one and the dialog is using the manual save mode. */
        if (save.slot == AUTOSAVE_SLOT_NUMBER && mode == SAVES_DIALOG_MODE_SAVE)
            continue; /* Exclude this save. Wouldn't want to manually save over the automatic save. */

        /* Slot zero is reserved for the autosave. All other slots will be "SLOT 1", "SLOT 2", etc. */
        const string text = save.slot == AUTOSAVE_SLOT_NUMBER ? GetString("AUTOSAVE") :
                                                                GetString("SLOT ") + " " + to_string(save.slot);
        this->_menu.AddButton(text, [this, save](void) { this->_OnSlotClicked(save.slot); },
            [this, save](void) { this->_OnSlotHovered(save.slot); });
        this->_slots.push_back(save.slot);
    }

    if (mode == SAVES_DIALOG_MODE_SAVE) /* If a menu item for creating a new slot should be included. */
    {
        int newSlotNumber = Save::GetNewSaveSlotNumber();
        this->_menu.AddButton(GetString("NEW SLOT"),
            [this, newSlotNumber](void) { this->_OnSlotClicked(newSlotNumber); },
            [this, newSlotNumber](void) { this->_OnSlotHovered(newSlotNumber); });
    }

    this->_menu.AddButton(GetString("BACK"), [this](void) { this->_OnBackClicked(); },
        [this](void) { this->_OnSlotHovered(-1); });

    this->_menu.Autosize();

    /* Iterate through the currently-listed slots and resize the details (key-value pairs) for each. Track the */
    /* maximum width and height as we iterate. */
    Vector2i detailsMaximums = VECTOR2I_INIT;
    for (int slot : this->_slots)
    {
        vector<pair<string, string>> pairs; /* Output parameter. */
        if (_TryGetKeyValuePairs(slot, &pairs)) /* Get the text that would be shown for this save. */
        {
            /* Borrow the key-value pairs view, set its pairs, and autosize it. We want to know its dimensions. */
            this->_details.Set(pairs);
            this->_details.Autosize();
            /* Check this view's dimensions against the currently-known maximums. */
            if (detailsMaximums.x < this->_details.rect.width)
                detailsMaximums.x = this->_details.rect.width;
            if (detailsMaximums.y < this->_details.rect.height)
                detailsMaximums.y = this->_details.rect.height;
        }
    }
    this->_details.Resize(detailsMaximums.x, detailsMaximums.y);

    /* Create a rectangle that fits both the width of the menu and greatest width of the details, and fits the */
    /* greatest height of either. Then center it in the screen. */
    Rectanglei menuAndDetailsRect = RECTANGLEI_INIT;
    menuAndDetailsRect.width  = this->_menu.rect.width + detailsMaximums.x + PADDING_IN_PIXELS,
    menuAndDetailsRect.height = max(this->_menu.rect.height, detailsMaximums.y);
    menuAndDetailsRect.x = GetRectCenterXi(gRenderParams.uiRect) - (menuAndDetailsRect.width / 2);
    menuAndDetailsRect.y = GetRectCenterYi(gRenderParams.uiRect) - (menuAndDetailsRect.height / 2);
    /* Resize and move this view's bounding box to match. */
    this->View::Move(menuAndDetailsRect.x, menuAndDetailsRect.y);
    this->View::Resize(menuAndDetailsRect.width, menuAndDetailsRect.height);

    /* Center the menu and details such that they, together, are in the center of the screen with the menu towards */
    /* the left and the details toward the right. */
    this->_menu.Move(GetRectLeftEdgeXi(menuAndDetailsRect), GetRectTopEdgeYi(menuAndDetailsRect));
    this->_details.Move(GetRectRightEdgeXi(this->_menu.rect) + PADDING_IN_PIXELS, GetRectTopEdgeYi(this->rect));

    this->_MoveInputPrompt();

    /* Hover over the first item in the menu. This also triggers an update of the details so the details of a save, */
    /* probably an autosave or slot one, will be shown right after this refresh. */
    this->_menu.SetHoveredIndex(0);

    if (mode == SAVES_DIALOG_MODE_DELETE) /* If selecting a save means opting to delete it. */
    {
        /* Configure the speech bubble to ask the user "ARE YOU SURE?" with "YES" and "NO" options. It will be shown */
        /* and consume input when the user selects a save to (potentially) delete. */
        this->_speechBubble.onExit = [this](void)
        {
            this->_state = SAVES_DIALOG_STATE_MENU;
            this->_menu.SetFocus(true);
            this->_speechBubble.SetFocus(false);
        };
        this->_speechBubble.Orient(false);
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue(GetString("ARE YOU SURE?"));
        this->_speechBubble.AddOption(GetString("YES"), [this](void)
        {
            if (this->onSelect) /* Null check. */
            {
                PlaySelectSound();
                this->onSelect(this->_selectedSlot);
            }

            if (this->_speechBubble.onExit) /* Null check. */
                this->_speechBubble.onExit();
        });
        this->_speechBubble.AddOption(GetString("NO"), this->_speechBubble.onExit);
    }
}

void SavesDialog::_OnBackClicked(void)
{
    if (this->onExit)
    {
        /* No need to play the focus sound here. The menu already does that. */
        this->onExit();
    }
}

void SavesDialog::_OnSlotClicked(int slot)
{
    if (this->_mode == SAVES_DIALOG_MODE_DELETE)
    {
        this->_selectedSlot = slot;
        this->_state = SAVES_DIALOG_STATE_ARE_YOU_SURE;
        this->_menu.SetFocus(false);
        this->_speechBubble.SetFocus(true);
    }
    else if (this->onSelect)
    {
        /* No need to play the select sound here. The menu already does that. */
        this->onSelect(slot);
    }
}

void SavesDialog::_OnSlotHovered(int slot)
{
    vector<pair<string, string>> pairs; /* Output parameter. */
    if (_TryGetKeyValuePairs(slot, &pairs))
    {
        this->_details.Set(pairs);
        this->_areDetailsShown = true;
    }
    else /* If not a save slot (e.g. a "NEW SLOT" or "BACK" item). */
        this->_areDetailsShown = false;

    this->_MoveInputPrompt();
}

void SavesDialog::_MoveInputPrompt(void)
{
    /* The goal here is to move the menu's input prompt somewhere visible. For this dialog, that's complicated by the */
    /* details drawn just to the right of the menu that may collide with the input prompt. */
    const int width       = this->_menu.inputPrompt.rect.width;
    const int height      = this->_menu.inputPrompt.rect.height;
    const int totalWidth  = width  + (2 * PADDING_IN_PIXELS);
    const int totalHeight = height + (2 * PADDING_IN_PIXELS);
    if (totalWidth <= GetRectLeftEdgeXi(this->rect) - GetRectLeftEdgeXi(gRenderParams.screenRect))
    {
        /* If the menu's input prompt fits within the screen rectangle to the left of this dialog. */

        this->_menu.inputPrompt.Move(GetRectLeftEdgeXi(this->_menu.rect) - width - PADDING_IN_PIXELS,
            GetRectCenterYi(this->_menu.rect) - (height / 2));
        return;
    }
    else if (totalWidth <= GetRectRightEdgeXi(gRenderParams.screenRect) - GetRectRightEdgeXi(this->rect) &&
        !this->_areDetailsShown)
    {
        /* If the menu's input prompt fits within the screen rectangle to the right of this dialog and wouldn't */
        /* collide with the details. */

        this->_menu.inputPrompt.Move(GetRectRightEdgeXi(this->_menu.rect) + PADDING_IN_PIXELS,
            GetRectCenterYi(this->_menu.rect) - (height / 2));
        return;
    }
    else if (totalHeight <= GetRectTopEdgeYi(this->_menu.rect) - GetRectTopEdgeYi(gRenderParams.screenRect))
    {
        /* If the menu's input prompt fits within the screen rectangle above this dialog. */

        this->_menu.inputPrompt.Move(GetRectCenterXi(this->_menu.rect) - (width / 2),
            GetRectTopEdgeYi(this->_menu.rect) - height - PADDING_IN_PIXELS);
    }
    else if (totalHeight <= GetRectBottomEdgeYi(gRenderParams.screenRect) - GetRectBottomEdgeYi(this->_menu.rect))
    {
        /* If the input prompt fits within the screen rectangle below this dialog. */

        this->_menu.inputPrompt.Move(GetRectCenterXi(this->_menu.rect) - (width / 2),
            GetRectBottomEdgeYi(this->_menu.rect) + PADDING_IN_PIXELS);
    }

    const int screenLeftEdgeX = GetRectLeftEdgeXi(gRenderParams.screenRect);
    const int menuLeftEdgeX = GetRectLeftEdgeXi(this->_menu.rect);
    if (menuLeftEdgeX < screenLeftEdgeX) /* If the input prompt extends past the left edge of the screen. */
    {
        /* Translate the menu's input prompt just enough so it doesn't extend too far. */
        this->_menu.inputPrompt.Translate(screenLeftEdgeX - menuLeftEdgeX + PADDING_IN_PIXELS, 0);
    }
}
