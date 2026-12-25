/**
 * @file ui.hpp
 * @brief Declarations of most UI components.
 */

#ifndef _UI_HPP_
#define _UI_HPP_

#include <functional> /* std::function */
#include <string> /* std::string */
#include <utility> /* std::pair */
#include <vector> /* std::vector */

using std::function;
using std::pair;
using std::string;
using std::vector;

#include "raylib.h"

#include "common.hpp"
#include "constants.hpp"
#include "input.hpp"
#include "save.hpp"
#include "screen.hpp"

/** @brief Load UI graphics. To be called when the program is starting up. Requires an OpenGL context. */
extern void LoadUi(void);

/** @brief Unload UI graphics. To be called when the program is shutting down. Requires an OpenGL context. */
extern void UnloadUi(void);

/** @brief Base class for any object drawn to a surface. */
class View
{
public:
    Rectanglei rect; /**< Outer bounding box surrounding the view. */

    /** @brief Default constructor. */
    View(void);

    /** @brief Empty virtual destructor. Provides defiend "delete" behavior for child classes. */
    virtual ~View(void);

    /**
     * @brief Performs initialization that requires an OpenGL context.
     *
     * @details Finishes view initialization by doing steps that require an OpenGL context. For example, a view that
     * must calculate a source rectangle from the dimensions of a texture requiring the texture to be loaded.
     */
    virtual void Load(void);

    /** @brief Renders the view to the screen or other surface. */
    virtual void Draw(void);

    /**
     * @brief Positions the view with its top-left corner being the given X and Y components.
     * @param x The X-axis, horizontal component of the position.
     * @param y The Y-axis, vertical component of the position.
     */
    virtual void Move(int x, int y);

    /**
     * @brief Repositions the view by moving it by an amount equal to the given X and Y deltas.
     * @param dx The X-axis, horizontal delta.
     * @param dy The Y-axis, veritcal delta.
     */
    virtual void Translate(int dx, int dy);

    /**
     * @brief Sizes the view to match the given width and height.
     *
     * @details Changes the dimensions of the view to the given values. This applies to the outer bounding box. Things
     * inside the view are adjusted to fit.
     *
     * @param width The X-axis, horizontal dimension.
     * @param height The Y-axis, vertical dimension.
     */
    virtual void Resize(int width, int height);

    /**
     * @brief Moves the given view just enough to keep all of it in the screen's bounds.
     * @param viewPtr Pointer to a View intance to potentially have its position adjusted. Must be sized.
     */
    static void ClampInScreen(View* viewPtr);
};

/**
 * @brief Organizational element that displays a bordered region for other context to be placed in.
 *
 * @details Looks something like:
 *     _______________
 *   //———————————————\\
 *   ||               ||
 *   ||               ||
 *   ||               ||
 *   \\———————————————//
 *     ‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾
 * This frame resizes with 9-slice scaling.
 */
class Frame : public View
{
public:
    Rectanglei innerRect; /**< The blank region inside the frame's borders. Where other things may go. */

    /** @brief Default constructor. */
    Frame(void);

    /** @brief View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, int) */
    void Translate(int dx, int dy) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

    /**
     * @brief Resizes the frame such that its inner rectangle has the given dimensions.
     *
     * @details Resizes the frame to fit the given dimensions of the content it should contain. These dimensions are the
     * measurements of the region within, but not overlapping, the frame's borders.
     *
     * @param width Width, in pixels, of the inner content.
     * @param height Height, in pixels, of the inner content.
     */
    void ResizeForContent(int width, int height);

    /**
     * @brief Gets the total width of a frame that would fit content of the given width.
     * @param width Width, in pixels, of a would-be inner rectangle.
     * @return Width, in pixels, of a frame with an inner rectangle of the given width.
     */
    static int FrameWidthFromContentWidth(int width);

    /**
     * @brief Gets the inner width of a frame that has the given total width.
     * @param width Total width, in pixels, of a would-be frame.
     * @return Inner width, in pixels, for a frame with the given total width.
     */
    static int ContentWidthFromFrameWidth(int width);

    /**
     * @brief Gets the total height of a frame that would fit content of the given height.
     * @param height Height, in pixels, of a would-be inner rectangle.
     * @return Height, in pixels, of a frame with an inner rectangle of the given height.
     */
    static int FrameHeightFromContentHeight(int height);

    /**
     * @brief Gets the inner height of a frame that has the given total height.
     * @param height Total height, in pixels, of a would-be frame.
     * @return Inner height, in pixels, for a frame with the given total height.
     */
    static int ContentHeightFromFrameHeight(int height);

private:
    /** @brief Array indices for the nine slices (referring to 9-slice scaling) that make of the parts of a Frame. */
    enum
    {
        FRAME_INDICES_CENTER = 0, /**< Index of the center piece. */
        FRAME_INDICES_TOP, /**< Index of the top edge. */
        FRAME_INDICES_RIGHT, /**< Index of the right edge. */
        FRAME_INDICES_BOTTOM, /**< Index of the bottom edge. */
        FRAME_INDICES_LEFT, /**< Index of the left edge. */
        FRAME_INDICES_TOP_LEFT, /**< Index of the top-left corner piece. */
        FRAME_INDICES_TOP_RIGHT, /**< Index of the top-right corner piece. */
        FRAME_INDICES_BOTTOM_RIGHT, /**< Index of the bottom-right corner piece. */
        FRAME_INDICES_BOTTOM_LEFT, /**< Index of the bottom-left corner piece. */
        FRAME_INDICES_LENGTH /**< Not an index. This value is used as the length of this enumeration of indices. */
    };

    Rectangle _sourceRects[FRAME_INDICES_LENGTH]; /**< Source rectangles determing regions of a texture to drawn. */
    Rectangle _destRects[FRAME_INDICES_LENGTH]; /**< Rectangles determining where the nine pieces are drawn. */
};

/**
 * @brief Base class for any object that consumes input.
 */
class Control
{
public:
    /** @brief Default constructor. */
    Control(void);

    /**
     * @brief Empty virtual destructor. Provides defiend "delete" behavior for child classes.
     */
    virtual ~Control(void);

    /**
     * @brief Responds to an input event. Returns `true` if something happened.
     *
     * @details For the given input event, potentially respond in whatever way is appropriate. For example, a button
     * given a left mouse click on top of the button would perform some "on click" routine. If this input causes
     * something to happen and/or change, `true` is returned to indicate the input was consumed or used.
     *
     * @param input Single input event from any input source.
     * @return `true` if the input was consumed and a response was triggered, `false` if nothing happened.
     */
    virtual bool Respond(const Input& input);

    /**
     * @brief Tells the control if it is coming into focus or if the user's attention is going elsewhere.
     *
     * @details Instructs the control to configure itself from knowing if it is becoming the center of attention
     * (`true`) or if the user's attention has moved to another control (`false`).
     *
     * @param isFocused `true` when this control is becoming the active one, `false` when becoming inactive.
     */
    virtual void SetFocus(bool isFocused);

protected:
    bool _isFocused; /**< `true` when this control is the one being fed input by the user, `false` when idle. */
};

/** @brief Codes for the possible horizontal alignments. */
enum
{
    H_ALIGNMENT_CENTER = 0, /**< Horizontally centered. Positioned in the middle of the X-axis bounds. */
    H_ALIGNMENT_LEFT, /**< Positioned to the left edge. */
    H_ALIGNMENT_RIGHT /**< Positioned to the right edge. */
};

/** @brief Codes for the possible vertical alignments. */
enum
{
    V_ALIGNMENT_CENTER = 0, /**< Vertically centered. Positioned in the middle f the Y-axis bounds. */
    V_ALIGNMENT_TOP, /**< Positioned to the top edge. */
    V_ALIGNMENT_BOTTOM /**< Positioned to the bottom edge. */
};

/** @brief Shows text. Font, color, and alignments are controllable. */
class Label : public View
{
public:
    Font font; /**< Font the text is drawn with. Defaults to the global font. */
    Color color; /**< Text fill color. Defaults to black-ish or white, depending on the theme. */
    int hAlignment; /**< Determines how the text is positioned on the X-axis within the view bounds. */
    int vAlignment; /**< Determines how the text is positioned on the Y-axis within the view bounds. */

    /** @brief Default constructor. */
    Label(void);

    /**
     * @brief Parameterized constructor. Constructs a label with default values and an automatic size.
     * @param text Text to be drawn.
     */
    Label(const string& text);

    /** @copydoc View::Load() */
    virtual void Load(void) override;

    /** @copydoc View::Draw() */
    virtual void Draw(void) override;

    /** @copydoc View::Resize(int, int) */
    virtual void Resize(int width, int height) override;

    /** @brief Calculates the width and height of the view by matching the text's. Uses the assigned font. */
    virtual void Autosize(void);

    /**
     * @brief Gets the string the label is set to show.
     * @return The shown text.
     */
    string GetText(void) const;

    /**
     * @brief Sets the string the label should show.
     * @param text Text to show.
     * @param fontSizePtr [Optional] Pointer to an integer assigned with the font size to use. This is effectively the
     * height of the drawn string.
     */
    void Set(const string& text, const int* fontSizePtr = nullptr);

private:
    string _text; /**< Text to be drawn. */
    int _fontSize; /**< Font size used at draw time such that the drawn text fits in this view's bounds. */
    Vector2 _textSize; /**< Dimensions of the text as drawn with the current font and font size. */
};

/** @brief Bit flags that identify virtual buttons, plus one for mouse movement. */
enum
{
    INPUT_PROMPT_FLAG_NONE = 0, /**< None of the below. Should only be used for initialization. */
    INPUT_PROMPT_FLAG_UP = 1 << 0, /**< Equivalent to an up D-pad button or up arrow key. */
    INPUT_PROMPT_FLAG_RIGHT = 1 << 1, /**< Equivalent to a right D-pad button or right arrow key. */
    INPUT_PROMPT_FLAG_DOWN = 1 << 2, /**< Equivalent to a down D-pad button or down arrow key. */
    INPUT_PROMPT_FLAG_LEFT = 1 << 3, /**< Equivalent to a left D-pad button or left arrow key. */
    INPUT_PROMPT_FLAG_ACTION = 1 << 4, /**< Generic, affirmative action keyboard key or gamepad button. */
    INPUT_PROMPT_FLAG_CANCEL = 1 << 5, /**< Cancel keyboard key or gamepad button. */
    INPUT_PROMPT_FLAG_MENU = 1 << 6, /**< "Open the menu" keyboard key or gamepad button. */
    INPUT_PROMPT_FLAG_CHALLENGE = 1 << 7 /**< "Challenge to a card game" keyboard key or gamepad button. */
};

/**
 * @brief Visual indicator of which input(s) are consumed by some control.
 *
 * @details Shows 1+ icons that identify a keyboard key, gamepad button, or mouse button (or even mouse movement). These
 * icons tell a user which keys or buttons will lead to an action. For example, if the keyboard's 'D' key is configured
 * for the virtual challenge button, it may be displayed above an NPC to indicate pressing 'D' will challenge the NPC to
 * a card game.
 */
class InputPrompt : public View
{
public:
    /** @brief Default constructor. */
    InputPrompt(void);

    /** @copydoc View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, int) */
    void Translate(int dx, int dy) override;

    /** @brief Automatically sizes the view and its icon/label contents. */
    void Autosize(void);

    /**
     * @brief Adds a line to this input prompt view for a single prompt.
     * 
     * @details Adds one line with N input prompt icons and an adjacent label. This results in, for example, a D-pad up
     * button icon shown next to a label saying "NORTH" with the icon on the left and label on the right.
     * 
     * @param flags 0+ input prompt flags indicating which button/key perform an action.
     * @param description The description of the action performed with this input. As short as possible.
     */
    void Add(int flags, const string& description);

    /** @brief Clears all input prompts added with Add(). */
    void Clear(void);

private:
    /** @brief Information and Label for a single line within an InputPrompt. */
    typedef struct
    {
        int flags; /**< Bit flags indicating which form(s) of input cause some event. */
        Vector2i position; /**< (X, Y) position of the whole line. Corresponds to the top-left corner. */
        Label label; /**< Graphical text telling the user what action the input(s) cause, like "SELECT." */
    } InputPromptData;

    Frame _frame; /**< Bordered frame that the icons are placed in. */
    vector<InputPromptData> _prompts; /**< Lines that associate input(s) with some action. Ordered. */
};

/**
 * @brief Child of Control and View resulting in something that both has visuals and consumes input.
 *
 * @details Instances of this class are both controllable and visual. As a result, there's an opportunity for them to
 * suggest which keys or buttons can be used to control them. The purpose of this class is to implement some functions
 * related to input prompts, which provide those suggestions.
 */
class Widget : public Control, public View
{
public:
    InputPrompt inputPrompt; /**< Visual indication of which inputs will affect this widget. */
    bool isInputPromptEnabled; /**< `true` allows the input prompt to be drawn while `false` hides it. */

    /** @brief Default constructor. */
    Widget(void);

    /** @copydoc View::Load() */
    virtual void Load(void) override;

    /** @copydoc View::Draw() */
    virtual void Draw(void) override;

    /** @copydoc View::Translate(int, int) */
    virtual void Translate(int dx, int dy) override;

protected:
    /**
     * @brief Sets the input prompts flags and automatically sizes and moves it adjacent to this widget.
     *
     * @details Performs the setting, sizing, and positioning logic common to multiple child widgets. This will set the
     * input prompt's flags and automatically size it. It will then be moved to one of five possible positions depending
     * on where it ultimately fits. In order of priority, the input prompts will be position to left of this widget with
     * a vertical orientation, right as vertical, above as horizontal, below as horizontal, or inside this widget's
     * bounds in the bottom-right corner.
     */
    void _MoveInputPromptCommon(void);
};

/**
 * @brief Displays text within a frame.
 *
 * @details Looks something like:
 *     ______________
 *   //——————————————\\
 *   ||              ||
 *   ||     text     ||
 *   ||              ||
 *   \\——————————————//
 *     ‾‾‾‾‾‾‾‾‾‾‾‾‾‾
 * Not to be confused with the 2D-in-3D graphical element also called a "billboard."
 */
class Billboard : public View
{
public:
    /** @brief Default constructor. */
    Billboard(void);

    /** @brief View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, int) */
    void Translate(int dx, int dy) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

    /**
     * @brief Sets the text shown in the billboard.
     *
     * @details Sets the text displayed in the billboard's frame, automatically resizes to fit the text, and places it
     * at the bottom (or optionally top) of the screen. Uses no more height than needed but uses the whole width
     * available within the UI rectangle.
     *
     * @param text Text to show.
     * @param isOnTop [Optional] When `true`, causes the billboard to be placed at the top of the screen.
     * @param uiRectPtr [Optional] Overrides the global UI rectangle. Meant for development only.
     * @param fontPtr [Optional] Font the text should be drawn with.
     */
    void Set(const string& text, bool isOnTop = false, const Rectanglei* uiRectPtr = nullptr,
        const Font* fontPtr = nullptr);

private:
    Frame _frame; /**< Frame the text is inside. */
    vector<Label> _labels; /**< Labels that display each line of text. The number of lines depends on their widths. */
    Font _font; /**< Font the text is drawn with. */
    bool _isOnTop; /**< `true` means the billboard should be at the top of the screen, `false` means bottom. */
    Rectanglei _uiRect; /**< Rectangle of the screen, or region, is within. */
};

/**
 * @brief Wrapper around an image meant to be used as a cursor. Points at various things. Sometimes flashes.
 *
 * @details This cursor looks like:
 *    ■ ■
 *    ■ ■ ■
 *    ■ ■ ■ ■
 *    ■ ■ ■ ■ ■
 *    ■ ■ ■ ■
 *    ■ ■ ■
 *    ■ ■
 */
class Cursor : public View
{
public:
    bool isAnimated; /**< `true` if the cursor should do a simple flashing animation. */

    /** @brief Default constructor. */
    Cursor(void);

    /** @copydoc View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, int) */
    void Translate(int dx, int dy) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

    /**
     * @brief Points the cursor at the center of the given rectangle.
     * @param rect Rectangle to point at.
     * @param direction [Optional] Direction the cursor points. Also determines where the cursor is placed relative to
     * the rectangle. For example, a cursor pointing east is placed to the left of the rectangle and a cursor pointing
     * west is placed to the right of the rectangle.
     */
    void PointAt(const Rectanglei& rect, int direction = DIRECTION_EAST);

    /**
     * @brief Points the cursor at the given point (pixel).
     * @param point Point to point at.
     * @param direction [Optional] Direction the cursor points. Also determines where the cursor is placed relative to
     * the point. For example, a cursor pointing east is placed to the left of the rectangle and a cursor pointing west
     * is placed to the right of the rectangle.
     */
    void PointAt(const Vector2i& point, int direction = DIRECTION_EAST);

    /**
     * @brief Gets the direction the cursor is set to point.
     * @return Enumeration value indicating which of the four directions the cursor is pointing.
     */
    int GetDirection(void) const;

    /**
     * @brief Sets the direction the cursor points.
     * @param direction Enumeration value indicating which of the four directions the cursor should point.
     */
    void SetDirection(int direction);

private:
    int _direction; /**< Direction the cursor is pointing. South, east, north, or west. */
    Rectangle _sourceRect; /**< Region from within the texture to be drawn. */
    Rectangle _destRect; /**< Rectangle the cursor is drawn to. */
};

/** @brief Child of Label with two callbacks for "on click" and "on hover" events. */
class Button : public Label, public Control
{
public:
    function<void(void)> onClick; /**< Function to call when the user clicks the button, or otherwise selects it. */
    function<void(void)> onHover; /**< Function to call when the mouse begins to hover over the button. */

    /** @brief Default constructor. */
    Button(void);

    /**
     * @brief Parameterized constructor.
     * @param text Text to be shown as the button.
     * @param onClick [Optional] Function to call when the user clicks the button, or otherwise selects it.
     * @param onHover [Optional] Function to call when the mouse begins to hover over the button.
     */
    Button(const string& text, const function<void(void)>& onClick = nullptr,
        const function<void(void)>& onHover = nullptr);

    /** @copydoc Control::Respond(Input) */
    bool Respond(const Input& input) override;

private:
    bool _isMouseInside; /**< Remembers if the mouse is currently inside. Used to determine if the "on hover" callback
                              should be called or not. */
};

/**
 * @brief An individual item, usually a button, in a menu.
 *
 * @details Represents a single item to be added to a Menu. These items basically have two modes. The more common mode
 * involves a single string/label being drawn. The item is something like a button in this mode. The other mode involves
 * name-value pairs with a name string/label and a collection of values that a user can cycle through. Some UI libraries
 * call this a "spinner."
 */
class MenuItem : public Control, public View
{
public:
    function<void(void)> onClick; /**< Function to call when the user clicks this item, or otherwise selects it. */
    function<void(void)> onHover; /**< Function to call when the mouse begins to hover over this item. */
    function<void(int)> onSelect; /**< Function to call when a new value is selected. Only for the setting mode. */

    /** @brief Default constructor. */
    MenuItem(void);

    /**
     * @brief Parameterized constructor. Constructs a button-mode item.
     * @param text Text to be shawn as the item/button.
     */
    MenuItem(const string& text);

    /**
     * @brief Parameterized constructor. Constructs a setting-mode item.
     * @param name Name for all name-value pairs to be shown at all times.
     * @param valuePairs Collection of string-integer pairs used for the values.
     * @param initialString First value, as identified by its string, to be shown.
     */
    MenuItem(const string& name, const vector<pair<string, int>>& valuePairs, const string& initialString);

    /**
     * @brief Parameterized constructor. Constructs a setting-mode item.
     * @param name Name for all name-value pairs to be shown at all times.
     * @param valuePairs Collection of string-integer pairs used for the values.
     * @param initialValue First value, as identified by its code, to be shown.
     */
    MenuItem(const string& name, const vector<pair<string, int>>& valuePairs, int initialValue);

    /** @copydoc Control::Respond(Input) */
    bool Respond(const Input& input) override;

    /** @copydoc View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, int) */
    void Translate(int dx, int dy) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

    /**
     * @brief Automatically sets the dimensions of this item.
     *
     * @details Sets the dimensions of this item such that it fits its contents. For button-mode items, this behaves like
     * a Label by matching the text. For name-value items, this fits the height of any text but sets width to match the
     * maximum width of the possible name-value pairs.
     */
    void Autosize(void);

    /**
     * @brief Gets the text, or name.
     * @return Text used as this item, for button mode, or the name component of name-value pair, for setting mode.
     */
    string GetName(void) const;

    /**
     * @brief Gets the currently-selected value as its code.
     * @return Code associated with the value that is currently selected.
     */
    int GetSelected(void) const;

    /**
     * @brief Sets the selected value as identified by its string.
     * @param value Text component of the value that should be set.
     * @param shouldInvoke [Optional] `true` if the "on select" callback should be called along with this function.
     */
    void SetSelected(const string& value, bool shouldInvoke = true);

    /**
     * @brief Sets the selected value as identified by its code.
     * @param code Code/integer component of the value that should be set.
     * @param shouldInvoke [Optional] `true` if the "on select" callback should be called along with this function.
     */
    void SetSelected(int code, bool shouldInvoke = true);

private:
    bool _isSetting; /**< `true` if this item uses the setting (name-value) mode, `false` if it uses button mode. */
    bool _isMouseInside; /**< Remembers if the mouse is currently inside. Used to determine if the "on hover" callback
                              should be called or not. */
    Label _nameLabel; /**< Shows the name text. Used by both modes. Left-aligned. */
    Label _stringLabel; /**< Shows the current value text. Only used for setting-mode items. Right-aligned. */
    vector<pair<string, int>> _stringValuePairs; /**< String-value pairs that form the values of a setting-mode item.
                                                      The string is the text drawn while the (integer) value is passed
                                                      to the "on select" callback when that value is selected. */
    int _index; /**< Current index in the string-value pairs collection. */

    /** @brief Selects the next value where "next" is <current index> + 1. Wraps around if at the last index. */
    void _CycleRight(void);

    /**
     * @brief Selects the previous value where "previous" is <current index> - 1. Wraps around if at the first index.
     */
    void _CycleLeft(void);
};

/**
 * @brief Shows a series of items that can be selected.
 *
 * @details A Nenu looks something like:
 *     ____________
 *   //————————————\\
 *   || >  ITEM 1  ||
 *   ||    ITEM 2  ||
 *   ||    ITEM 3  ||
 *   \\————————————//
 *     ‾‾‾‾‾‾‾‾‾‾‾‾
 * Items may be buttons or settings.
 * The former is just text and may have an "on click" callback associated with it.
 * The latter looks like a name-value pair with values a user can cycle through. For example, an item that enables or
 * disables animations may look like "ANIMATIONS    ON" or "ANIMATIONS   OFF" depending on the user's selection. These
 * items may have an associated "on select" callback.
 */
class Menu : public Widget
{
public:
    function<void(void)> onExit; /**< Function to call when the user wants to leave the menu. */

    /** @brief Default constructor. */
    Menu(void);

    /** @copydoc Control::Respond(Input) */
    bool Respond(const Input& input) override;

    /** @copydoc View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, int) */
    void Translate(int dx, int dy) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

    /**
     * @brief Automatically sets the dimensions of the menu to fit its items.
     *
     * @details Sets the width and height of the menu to fit its items. Width is set to the greatest width of items.
     * Height is set to the sum of items' heights if this height allows all items to be shown within the screen at once.
     * If the items' total height exceeds the height available to the UI, the menu will overflow meaning only a subset
     * of items will be shown at once requiring the user to navigate/scroll up or down to view the others.
     *
     * @param maxHeightPtr [Optional] Pointer to an integer a ssigned with the maximum height allowed for the menu. If
     * not given, the UI rectangle's height is used.
     */
    void Autosize(const int* maxHeightPtr = nullptr);

    /**
     * @brief Adds a single item as a button.
     *
     * @details Adds a single button item to the menu with the given text to be displayed as the item. In contrast to a
     * setting item, a button item is composed of just this text without any value spinner.
     *
     * @param text The text to be shown as the menu item.
     * @param onClick  Function to be called when the item is clicked, by the mouse or the action button.
     * @param onHover [Optional] Function to be called when the mouse hovers over, but does not click, the menu item.
     */
    void AddButton(const string& text, function<void(void)> onClick, function<void(void)> onHover = nullptr);

    /**
     * @brief Adds a single item as a setting.
     *
     * @details Adds a single setting item to the menu with the given name, values, and initial value. In contrast to a
     * button item, a setting item is composed of a name-value pair with the value actually being a spinner. This means
     * "NAME   VALUE 1" can be spun to "NAME   VALUE 2" or "NAME   VALUE 3".
     *
     * @param name The text to be shown as the name of a name-value pair.
     * @param valuePairs Collection of possible values and associated codes.
     * @param initialString The string of the string-value pair to be shown initially.
     * @param onSelect Function to be called when the value changes. The integer passed to this callback is the code
     * associated with the value.
     * @param onHover [Optional] Function to be called when the mouse hovers over, but does not click, this item.
     */
    void AddSetting(const string& name, const vector<pair<string, int>>& stringValuePairs, const string& initialString,
        function<void(int)> onSelect, function<void(void)> onHover = nullptr);

    /**
     * @brief Adds a single item as a setting.
     *
     * @details Adds a single setting item to the menu with the given name, values, and initial value. In contrast to a
     * button item, a setting item is composed of a name-value pair with the value actually being a spinner. This means
     * "NAME   VALUE 1" can be spun to "NAME   VALUE 2" or "NAME   VALUE 3".
     *
     * @param name The text to be shown as the name of a name-value pair.
     * @param valuePairs Collection of possible values and associated codes.
     * @param initialValue The value of the string-value pair to be shown initially.
     * @param onSelect Function to be called when the value changes. The integer passed to this callback is the code
     * associated with the value.
     * @param onHover [Optional] Function to be called when the mouse hovers over, but does not click, this item.
     */
    void AddSetting(const string& name, const vector<pair<string, int>>& stringValuePairs, int initialValue,
        function<void(int)> onSelect, function<void(void)> onHover = nullptr);

    /** @brief Removes all items. */
    void Clear(void);

    /**
     * @brief Gets the index of the item the cursor is currently hovering over/pointing at.
     * @return Typically, the 0+ index of the hovered item. If empty, -1.
     */
    int GetHoveredIndex(void) const;

    /**
     * @brief Sets the index of the item the cursor will hover over/point at.
     * 
     * @details Sets the index of the item the cursor will hover over and changes the cursor's position to visually
     * point at that item. This function technically accepts any value but the cursor will be hidden if the index is out
     * of range where the range is [0, N], N being the last item in the menu.
     * 
     * @param index Index of the item the cursor will hover over. The cursor will be hidden if the index doesn't exist.
     */
    void SetHoveredIndex(int index);

    /**
     * @brief Sets the selected value, as identified by its code, for a setting item.
     * @param name Name of the setting item to change. Like "ANIMATIONS" in an item showing "ANIMATIONS   ON".
     * @param code The integer code associated with one of the item's selectable values.
     */
    void SetSelected(const string& name, int code);

private:
    Frame _frame; /**< Graphical container that surrounds the menu. This frame's bounds are the menu's bounds. */
    Cursor _cursor; /**< Cursor that hovers over the current item. */
    vector<MenuItem> _items; /**< All items, buttons and settings, within the menu. Ordered by Y position. */
    int _hoveredIndex; /**< Index of the item the cursor is currently hovering over, or pointing at. */
    bool _isCursorDrawn; /**< Flag set to `true` to enable cursor draws. Also requires focus. */

    /* Overflow management. */
    bool _hasMoreItems[2]; /**< `true` indicates there are more items above or below those that are shown. One index for
                                items above and one for items below. */
    Cursor _overflowCursors[2]; /**< Cursors that point up and down to indicate more items above or below. */
    vector<int> _visibleIndices; /**< Indices within the '_items' collection that should be drawn. */

    /**
     * @brief Adds a single item to the menu. Visually, this appends the item to the bottom of the menu.
     * @param item The MenuItem to be added to the end of the menu.
     */
    void _Add(MenuItem& item);

    /**
     * @brief Updates which item(s) of the menu are actually drawn depending on the hovered index and bounds.
     *
     * @details Checks the currently-hovered index and bounds of each item and (inner) bounds of the menu in order to
     * determine which items may be visible. In simple terms, this means the hovered item will always be drawn and items
     * that are far from it may be hidden if they don't fit.
     */
    void _UpdateVisibleIndices(void);

    /**
     * @brief Sets, sizes, and positions the input prompt.
     *
     * @details Sets the acceptable inputs of the input prompt, automatically sizes it, and automatically positions it.
     * The acceptable inputs are determined based on the presence or abscnce of 1+ setting item(s); left and right D-pad
     * input is acceptable if present.
     */
    void _SetInputPrompt(bool hasSettingItem);
};

/** @brief Contains a count as an integer that the user can increment and decrement allowing for input of a number. */
class Counter : public Widget
{
public:
    function<void(int)> onSelect; /**< Function to call when "DONE" is selected. */
    function<void(void)> onExit; /**< Function to call when the user wants to leave the counter. */

    /** @brief Default constructor. */
    Counter(void);

    /** @copydoc Control::Respond(Input) */
    bool Respond(const Input& input) override;

    /** @copydoc View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, int) */
    void Translate(int dx, int dy) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

    /** @brief Automatically sets the dimensions of the counter to use the minimum amount of space. */
    void Autosize(void);

    /**
     * @brief Sets the minimum and maximum values the counter can count from or to.
     * @param min Minimum value.
     * @param max Maximum value.
     */
    void SetRange(int min, int max);

    /**
     * @brief Gets the current count the user has entered.
     * @return The number currently shown by the counter as chosen by the user.
     */
    int GetCount(void) const;

    /**
     * @brief Returns the counter to a state where it allows the user to choose a number.
     *
     * @details Resets the counter such that "is done" is `false` and the counter, as opposed to the "DONE" button, is
     * hovered by the cursor. This does not modify the range nor the current count.
     */
    void Reset(void);

private:
    Frame _frame; /**< Frame surrounding the other parts of the counter. */
    Cursor _cursor; /**< Cursor that hovers over the active componentt, the count or the "DONE" button. */
    Label _countLabel; /**< Shows the count as text with a "x000" format. */
    Label _doneLabel; /**< Shows "DONE" (or equivalent) in the same manner as a menu item. */
    int _hoveredIndex; /**< Index of the component the cursor is currently hovering over, or pointing at. */
    int _min; /**< Mininum value that may be chosen. */
    int _max; /**< Maximum value that may be chosen. */
    int _count; /**< Currently-chosen value as an integer. */

    /**
     * @brief Sets the index the cursor hovers over: the count or the "DONE" button.
     * @param index Index to hover over. 0 for the count and 1 for the "DONE" button.
     */
    void _SetHoveredIndex(int index);

    /**
     * @brief Sets the current count of this counter to the given value, or the nearest value in the current range.
     * @param count Value, between the minimum and maximum values, to be set as the current count.
     */
    void _SetCount(int count);

    /**
     * @brief Gets the greatest number of digits this counter may show. For example, 3 for 100, 2 for 50, 1 for 3.
     * @return The number of digits in the maximum value the counter is current set for.
     */
    int _GetMaxDigits(void) const;
};

/** @brief Shows text, or a series of texts (dialogues), at the bottom (or top) of the screen. */
class SpeechBubble : public Widget
{
public:
    Font font; /**< Font used to draw all dialogues. */
    function<void(void)> onExit; /**< Function to call when this speech bubble has finished showing all dialogue. */

    /**
     * @brief Default constructor.
     */
    SpeechBubble(void);

    /** @copydoc Control::Respond(Input) */
    bool Respond(const Input& input) override;

    /** @copydoc Control::SetFocus(bool) */
    void SetFocus(bool isFocused) override;

    /** @copydoc View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, int) */
    void Translate(int dx, int dy) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

    /**
     * @brief Positions the speech bubble at the top or bottom of the UI rectangle, given or global.
     * @param isOnTop [Optional] When `true`, causes the billboard to be placed at the top of the screen.
     * @param uiRectPtr [Optional] Overrides the global UI rectangle. Meant for development only.
     * @param fontPtr [Optional] Font the text should be drawn with.
     */
    void Orient(bool isOnTop = false, const Rectanglei* uiRectPtr = nullptr, const Font* fontPtr = nullptr);

    /**
     * @brief Adds a message to be displayed all at once within the speech bubble.
     * @param dialogue A non-empty string whose text will be shown as one of N pages.
     */
    void AddDialogue(string dialogue);

    /**
     * @brief Adds a single item to the speech bubble's options menu as a button.
     *
     * @details Adds a single button item to the speech bubble's options menu that optionally appears with the last
     * dialogue. If no options are added, the options menu will not appear.
     *
     * @param text The text to be shown as the menu item.
     * @param onClick  Function to be called when the item is clicked, by the mouse or the action button.
     */
    void AddOption(const string& text , function<void(void)> onClick);

    /** @brief Removes all dialogues and options. */
    void Clear(void);

private:
    Billboard _billboard; /**< A frame with some text. Its text is set with this speech bubble's dialogue(s). */
    Menu _optionsMenu; /**< If there are options, shows them with the last page of dialogue. */
    bool _hasOptions; /**< `true` when options have been added and should (eventually) be shown. */
    bool _areOptionsDrawn; /**< `true` if there are options and they should currently be shown. */
    vector<string> _dialogues; /**< Collection of dialogues. Each dialogue (string) will be one page. */
    int _dialoguesIndex; /**< 0+ index in the dialogues vector, or -1 if there is no dialogue. */
    bool _isOnTop; /**< When `true`, indicates the speech bubble should appear at the top of the screen. */

    /**
     * @brief Sets the bubble's text with the next dialogue. If there are options and on the last dialogue, shows them.
     */
    void _NextDialogue(void);

    /**
     * @brief Sets the current text of the speech bubble and positions it at the top or bottom of the screen.
     * @param isOnTop [Optional] When `true`, causes the billboard to be placed at the top of the screen.
     * @param uiRectPtr [Optional] Overrides the global UI rectangle. Meant for development only.
     * @param fontPtr [Optional] Font the text should be drawn with.
     */
    void _Set(const string& text, bool isOnTop = false, const Rectanglei* uiRectPtr = nullptr,
        const Font* fontPtr = nullptr);

    /**
     * @brief Moves the active input prompt to a position near an edge of the bubble or its options.
     *
     * @details Moves one of two possible input prompts immediately above or below the bubble or the options menu. There
     * are two input prompts available to this speech bubble: the bubble's and the option menu's. The option menu's is
     * moved when the option menu is drawn. For both cases, that active input prompt is positioned above the bubble or
     * option menu when the speech bubble is on bottom or positioned below when on top. It is position as close to the
     * edge of the bubble/menu as possible, allowing for padding.
     */
    void _MoveInputPrompt(void);
};

/**
 * @brief Shows a message in the center of the screen and waits for input to be dismissed.
 *
 * @details This is visually different from other UI components in order to suggest to the user that it is something
 * separate from gameplay, something uncanny. The message is inside a rounded rectangle, no pixels visible.
 */
class AlertDialog : public Control, public View
{
public:
    function<void(void)> onExit; /**< Function to call when the user dismisses the alert. */

    /** @brief Default constructor. */
    AlertDialog(void);

    /** @copydoc Control::Respond(Input) */
    bool Respond(const Input& input) override;

    /** @copydoc View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, int) */
    void Translate(int dx, int dy) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

    /**
     * @brief Sets the text, or message, for the dialog to show. Also automatically sizes as needed.
     * @param text Message to be shown to the user in an attention-getting way.
     */
    void Set(const string& text);

private:
    Rectangle _destRect; /**< Destination rectangle the alert is drawn to. */
    vector<Label> _labels; /**< The alert message as labels. One label per line. */
    string _text; /**< The message to be displayed, as a string. */
};

/**
 * @brief Shows key-value pairs in a frame.
 *
 * @details When used for the player's current status, this view basically looks like:
 *  useSeparateLines = true                    useSeparateLines = false
 *       _____________                          _______________________
 *     //—————————————\\                      //———————————————————————\\
 *     ||             ||                      ||                       ||
 *     ||  PLAY TIME  ||                      ||  PLAY TIME   8:57:03  ||
 *     ||    8:57:03  ||          or          ||  WINS            101  ||
 *     ||  WINS       ||                      ||  LOSSES            5  ||
 *     ||        101  ||                      ||  CARDS           256  ||
 *     ||  LOSSES     ||                      ||                       ||
 *     ||          5  ||                      \\———————————————————————//
 *     ||  CARDS      ||                        ‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾
 *     ||        256  ||
 *     ||             ||
 *     \\—————————————//
 *       ‾‾‾‾‾‾‾‾‾‾‾‾‾
 * Taking play time as an example, "PLAY TIME" is the key and "8:57:03" is the value.
 */
class KeyValuePairs : public View
{
public:
    bool useSeparateLines; /**< When `true`, indicates the key-value pairs should be shown on separate lines. */

    /** @brief Default constructor. */
    KeyValuePairs(void);

    /**
     * @brief Parameterized constructor.
     * @param pairs Key-value pairs to be shown.
     */
    KeyValuePairs(const vector<pair<string, string>>& pairs);

    /** @copydoc View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, int) */
    void Translate(int dx, int dy) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

    /**
     * @brief Automatically sets the dimensions of the view to fit the key-value pairs shown.
     *
     * @details Automatically sets the width and height of the view. The height is set equal to the total height used by
     * all pairs. The width is set equal to the greatest width of a single key-value pair, plus some padding, and other
     * pairs have their width's set to match.
     */
    void Autosize(void);

    /**
     * @brief Sets the pairs of keys and values to show.
     * @param pairs Key-value pairs to be shown.
     */
    void Set(const vector<pair<string, string>>& pairs);

private:
    vector<pair<string, string>> _pairs;
    Frame _frame; /**< Graphical container that surrounds the key-value pairs. Its bounds are the view's bounds. */
    vector<Label> _labels; /**< Collection of labels that show the keys and values. */

    /**
     * @brief Moves the labels so that they appear above or below one another.
     */
    void _MoveLabels(void);
};

/**
 * @brief Shows instructors' permissions earned by the player in a 4x2 grid.
 *
 * @details Looks something like:
 *     _________________
 *   //—————————————————\\
 *   ||  1   2   3   4  ||
 *   ||   〇  〇  〇  ✕ ||
 *   ||  5   6   7   8  ||
 *   ||   ✕   ✕  ✕  ✕ ||
 *   \\—————————————————//
 *     ‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾
 * The 〇 is a "maru" and the ✕ is a "batsu." These symbols are used in Japan to indicate yes/correct and no/incorrect,
 * respectively. So 〇 means the player earned the permission while ✕ means it has yet to be earned.
 */
class PermissionsView : public View
{
public:
    /** @brief Default constructor. */
    PermissionsView(void);

    /** @copydoc View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, int) */
    void Translate(int dx, int dy) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

    /**
     * @brief Set the save object used to determine the permissions to show.
     * @param save Save indicating which permissions the player has earned.
     */
    void Set(const Save& save);

private:
    Frame _frame; /**< Graphical container that surrounds the permissions. Its bounds are the view's bounds. */
    Label _numberLabels[NUM_PERMISSIONS]; /**< Labels adjacent to each permission that show the permission's number. */
    Rectangle _sourceRects[NUM_PERMISSIONS]; /**< Regions from within the permissions texture to be drawn. */
    Rectangle _permissionDestRects[NUM_PERMISSIONS]; /**< Where the permissions are drawn to. */
    Rectangle _numberDestRects[NUM_PERMISSIONS]; /**< Backgrounds of the number labels. */
    Rectangle _numberShadowDestRects[NUM_PERMISSIONS]; /**< Shadows drawn behind the number labels' backgrounds. */
    Color _permissionColors[NUM_PERMISSIONS]; /**< Color to draw the permission with. */
};

/**
 * @brief Codes for the possible modes the saves dialog supports.
 */
enum
{
    SAVES_DIALOG_MODE_NONE = 0, /**< Lack of a mode. The saves dialog cannot load, save, nor delete saves. */
    SAVES_DIALOG_MODE_LOAD, /**< Load mode. List all saves, including autosave, so the user may choose one to load. */
    SAVES_DIALOG_MODE_SAVE, /**< Save mode. The user may write a save to disk, on top of old ones or in a new slot. */
    SAVES_DIALOG_MODE_DELETE /**< Delete mode. Selecting a save provides an option to delete it. */
};

/** @brief Lists save files. Depending on mode, offers the ability to load, save, or delete save files. */
class SavesDialog : public Control, public View
{
public:
    function<void(void)> onExit; /**< Function to call when the user wants to leave this dialog. */
    function<void(int)> onSelect; /**< Function to call when a save is selected in any mode. */

    /** @brief Default constructor. */
    SavesDialog(void);

    /** @copydoc Control::Respond(Input) */
    bool Respond(const Input& input) override;

    /** @copydoc Control::SetFocus(bool) */
    void SetFocus(bool isFocused) override;

    /** @copydoc View::Load() */
    void Load(void) override;

    /** @copydoc View::Draw() */
    void Draw(void) override;

    /** @copydoc View::Move(int, int) */
    void Move(int x, int y) override;

    /** @copydoc View::Translate(int, int) */
    void Translate(int dx, int dy) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

    /**
     * @brief Rebuilds the saves dialog to include saves/buttons befitting the given mode.
     * @param mode One of the supported modes. Load, save, or delete.
     */
    void Reset(int mode);

private:
    int _state; /**< Internal state that affects what input does and what gets drawn. */
    int _mode; /**< Code indicating what operations the saves dialog is currently set to suport. */
    Menu _menu; /* Lists the existing save files, "BACK" button, and potentially a "NEW SLOT" option. */
    KeyValuePairs _details; /* Shows the save's detail, like timestamp, chapter, play time, and whatever else. */
    SpeechBubble _speechBubble; /* Asks "ARE YOU SURE?" before deleting a save file. */
    vector<int> _slots; /* Slot numbers currently listed. */
    bool _areDetailsShown; /* Flag indicating, when `true`, that the details (key-value pairs) should be drawn. */
    int _selectedSlot; /* For the delete mode, the would-be selected slot. Will be fully selected after confirmation. */

    /** @brief Function called when the "BACK" button is clicked. Calls the "on exit" callback. */
    void _OnBackClicked(void);

    /**
     * @brief Function called when a save is selected.
     *
     * @details Called when any of the listed save slots is selected with the parameter identifying the slot. If set for
     * delete mode, the dialog will ask "ARE YOU SURE?" before calling the "on select" callback. If any other mode, the
     * callback will be called immediately.
     *
     * @param slot Slot number of the selected save.
     */
    void _OnSlotClicked(int slot);

    /**
     * @brief Function called when the cursor or mouse begins to hover over a listed save.
     * @param slot Slot number of the hovered save.
     */
    void _OnSlotHovered(int slot);

    /**
     * @brief Moves the input prompt to an appropriate position, avoiding the (potential) details.
     *
     * @details Following the same reasoning as Widget, moves the input prompt above, below, left of, or right of the
     * whole dialog. However, the fallback position differs.
     */
    void _MoveInputPrompt(void);
};

#endif /* _UI_HPP_ */
