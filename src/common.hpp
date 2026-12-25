/**
 * @file common.hpp
 * @brief Declaration of common, unorganized functions and types.
 */

#ifndef _COMMON_HPP_
#define _COMMON_HPP_

#include <ctime> /* time_t */
#include <string> /* std::string */
#include <utility> /* std::pair */
#include <vector> /* std::vector */

using std::pair;
using std::string;
using std::vector;

#include "raylib.h"

/** @brief Cardinal, but not ordinal, directions. */
enum
{
    DIRECTION_NONE = -1, /**< Lack of a direction. Should only be used for initialization. */
    /* NOTE: these values are used as array indices in some places so south must be zero, east must be one, etc. */
    DIRECTION_SOUTH = 0, /**< South or down. */
    DIRECTION_EAST, /**< East or right. */
    DIRECTION_NORTH, /**< North or up. */
    DIRECTION_WEST /**< West or left. */
};

/** @brief Identifies one of the two participants in a card game, or neither. */
enum
{
    PARTICIPANT_NEITHER = 0, /**< Neither the player nor the opponent. */
    PARTICIPANT_PLAYER, /**< The player, controlled by the user. */
    PARTICIPANT_OPPONENT /**< The opponent, controlled by an algorithm. */
};

/** @brief IDs for variables that may be used for comparisons with Conditions. */
enum
{
    CONDITION_VARIABLE_NONE = 0, /**< Lack of a variable. Should only be used for initialization. */
    CONDITION_VARIABLE_RANDOM_1_IN_10, /**< Random number in the [1, 10] range. */
    CONDITION_VARIABLE_CHAPTER, /**< Current chapter in the main quest. */
    CONDITION_VARIABLE_HOT_DOG_CHAPTER, /**< Current chapter in the hot dog side quest. */
    CONDITION_VARIABLE_PIGTAIL_CHAPTER, /**< Current chapter in the pigtail side quest. */
    CONDITION_VARIABLE_CARD_CLUB_CHAPTER, /**< Current chapter in the card club side quest. */
    CONDITION_VARIABLE_PLAY_TIME_IN_SECONDS, /**< Current time spent in-game (overworld or cards sreens) in seconds. */
    CONDITION_VARIABLE_NUMBER_OF_WINS, /**< Number of games the player has won. */
    CONDITION_VARIABLE_NUMBER_OF_LOSSES, /**< Number of games the player has lost. */
    CONDITION_VARIABLE_NUMBER_OF_CARDS, /**< Total number of cards in the players deck. */
    CONDITION_VARIABLE_NUMBER_OF_CARD_N /**< Number of copies of a particular card with a given ID. */
};

/** @brief IDs corresponding to comparison operations. ==, !=, <, <=, etc. operators. */
enum
{
    CONDITION_OPERATOR_NONE = 0, /**< Lack of an operator. Should only be used for initialization. */
    CONDITION_OPERATOR_EQUAL, /**< "Equal to" corresponding to the == operator. */
    CONDITION_OPERATOR_NOT_EQUAL, /**< "Not equal" corresponding to the != operator. */
    CONDITION_OPERATOR_LESS_THAN, /**< "Less than" corresponding to the < operator. */
    CONDITION_OPERATOR_LESS_THAN_OR_EQUAL, /**< "Less than or equal to" corresponding to the <= operator. */
    CONDITION_OPERATOR_GREATER_THAN, /**< "Greater than" corresponding to the > operator. */
    CONDITION_OPERATOR_GREATER_THAN_OR_EQUAL /**< "Greater than or equal to" corresponding to the >= operator. */
};

/** @brief IDs corresponding to logical operations. && and ||. */
enum
{
    CONDITION_LOGICAL_OPERATOR_NONE = 0, /* Lack of an operator. */
    CONDITION_LOGICAL_OPERATOR_AND, /* && operator. Applies a logical AND to the 2+ expressions. */
    CONDITION_LOGICAL_OPERATOR_OR /* || operator. Applies a logical OR to the 2+ expressions. */
};

/** @brief Integer variant of Vector2. */
typedef struct
{
    int x; /**< X component. For maps or the card board, this could also be called "column." */
    int y; /**< Y component. For maps or the card board, this could also be called "row." */
} Vector2i;
#define VECTOR2I_INIT {/* x: */ 0, /* y: */ 0}

/** @brief Integer variant of Rectangle. */
typedef struct
{
    int x; /**< Top-left corner's X position. */
    int y; /**< Top-left corner's Y position. */
    int width; /**< Width (horizontal measurement) of the rectangle. */
    int height; /**< Height (vertical measurement) of the rectangle. */
} Rectanglei;
#define RECTANGLEI_INIT {/* x: */ 0, /* y: */ 0, /* width: */ 0, /* height: */ 0}

/* These are comparison operator overrides. I'm sorry but I'm not writing Doxygen comments for them. */
extern bool operator==(const Color& lhs, const Color& rhs);
extern bool operator!=(const Color& lhs, const Color& rhs);
extern bool operator==(const Vector2& lhs, const Vector2& rhs);
extern bool operator!=(const Vector2& lhs, const Vector2& rhs);
extern bool operator<(const Vector2& lhs, const Vector2& rhs);
extern bool operator==(const Vector2i& lhs, const Vector2i& rhs);
extern bool operator!=(const Vector2i& lhs, const Vector2i& rhs);
extern bool operator<(const Vector2i& lhs, const Vector2i& rhs);
extern bool operator==(const Rectangle& lhs, const Rectangle& rhs);
extern bool operator!=(const Rectangle& lhs, const Rectangle& rhs);
extern bool operator==(const Rectanglei& lhs, const Rectanglei& rhs);
extern bool operator!=(const Rectanglei& lhs, const Rectanglei& rhs);

/** @brief Rudimentary representation of conditional statements. */
class Condition
{
public:
    /** @brief A single conditional expression (e.g. chapter > 10) with a structure similar to a CPU instruction. */
    typedef struct
    {
        int var; /**< The variable being compared. For example, the current chapter or number of cards. */
        int op; /**< Operator that defines the relationship between the variable and value. */
        int val; /**< The value being compared against. */
        int varVal; /**< Supplemental value related to the variable (e.g. a card ID). */
    } ConditionExpression;
    #define CONDITIONEXPRESSION_INIT {/* var: */ 0, /* op: */ 0, /* val: */ -1, /* varVal: */ -1}

    bool isDefault; /**< When `true`, indicates whatever is associated with this Condition is the default or fallback
                         that should be used when all other Conditions evaluate to `false`. */

    /** @brief Empty constructor. Constructs a default Condition. */
    Condition(void);

    /**
     * @brief Parameterized constructor. Constructs a condition with one expression from its components.
     * @param var Variable being compared.
     * @param op Comparison operation.
     * @param val Value being compared against.
     * @param varValPtr [Optional] Pointer to an integer with a upplemental value.
     */
    Condition(int var, int op, int val, const int* varValPtr = nullptr);

    /**
     * @brief Parameterized constructor. Constructs a condition from an equivalent string.
     * @param str Well-formed expression(s) as a string (e.g. "chapter > 10").
     */
    Condition(const string& str);

    /**
     * @brief Parameterized constructor. Constructions a condition with two or more expressions.
     * @param expressions Two or more expressions.
     * @param logical Logical operator used when evaluating the expressions.
     */
    Condition(vector<ConditionExpression> expressions, int logical);

    /**
     * @brief Determines if the condition is true at the time of the call.
     * @return The current result of the expression(s).
     */
    bool Evaluate(void) const;

    /**
     * @brief Gets the conditional as a string.
     * @return Condition in the form of a string as it would be used to construct a Condition.
     */
    string GetString(void) const;

    /**
     * @brief Gets a copy of a default/fallback condition.
     *
     * @details This function is effectively the same as the empty constructor in more steps in that both return a
     * default Condition. This function, then, exists largely for readability.
     *
     * @return A Condition with 'isDefault' assigned to `true`.
     */
    static Condition Default(void);

private:
    vector<ConditionExpression> _expressions; /** One or more expressions to evaluate, or empty if default. */
    int _logical; /**< Logical operator like && or ||. May also be "none" indicating a single expression. */
};

/**
 * @brief Gets a raylib Color from the given string. Different strings produce different colors. Determinstic.
 *
 * @details Gets a raylib Color, a structure with RGBA values, by deterministically hashing the string. The hash is
 * calculated using the djb2 algorithm and used to determine the red, green, and blue components. Alpha is always 255.
 *
 * @param str A string to (deterministically) convert into a color.
 * @return A Color with red, green, and blue components derived from the given string.
 */
extern Color GetColorFromDjb2(const string& str);

/**
 * @brief Determines if the given integer is one of the four cardinal direction enum values.
 * @param direction Possible direction as an integer.
 * @returns `true` if the direction is recognized as north, south, east, or west. The "none" value returns `false`.
 */
extern bool IsDirection(int direction);

/**
 * @brief Gets a direction, as an integer, from the given string.
 * @param str Direction as a string: "south", "east", "north", or "west".
 * @return Enum value indicating a direction, or the "none" value if the string is not recognized.
 */
extern int GetDirectionFromString(const char* str);

/**
 * @brief Gets the direction opposite the given direction (e.g. south -> north, east -> west).
 * @param direction Enumeration value indicating the direction from the original direction.
 * @return The direction opposite the given one, or "none" if not given a valid direction.
 */
extern int GetOppositeDirection(int direction);

/**
 * @brief Gets the cardinal direction nearest the given angle in radians where 0=east, PI/2=north.
 * @param theta An angle in radians.
 * @return The direction that the angle is closest to, as seen on the unit circle.
 */
extern int GetDirectionFromRadians(float theta);

/**
 * @brief Gets the cardinal direction nearest the given (floating-point) vector.
 * @param vector A vector with X and Y components.
 * @return The direction nearest the angle of the given vector, or "none" if the vector has no length.
 */
extern int GetDirectionFromVector2(const Vector2& vector);

/**
 * @brief Gets the cardinal direction nearest the given (integer) vector.
 * @param vector A vector with X and Y components.
 * @return The direction nearest the angle of the given vector, or "none" if the vector has no length.
 */
extern int GetDirectionFromVector2i(const Vector2i& vector);

/**
 * @brief Gets the cardinal direction nearest the vector formed by the given points.
 * @param from The source point that forms the vector.
 * @param to The destination point that forms the vector.
 * @return The direction nearest the angle of the vector produced by subtracting 'from' from 'to', or "none" if the two
 * points overlap.
 */
extern int GetDirectionFromVector2is(const Vector2i& from, const Vector2i& to);

/**
 * @brief GetScreenToWorld2D() for integer vectors.
 * @param position A vector in screen space.
 * @param camera 2D camera whose zoom and focus will be used to determine the world space equivalent.
 * @return A world space vector equivalent to the given screen space vector.
 */
extern Vector2i GetScreenToWorld2Di(const Vector2i& position, const Camera2D& camera);

/**
 * @brief GetWorldToScreen2D() for integer vectors.
 * @param position A vector in world space.
 * @param camera 2D camera whose zoom and focus will be used to determine the screen space equivalent.
 * @return A screen space vector equivalent to the given world space vector.
 */
extern Vector2i GetWorldToScreen2Di(const Vector2i& position, const Camera2D& camera);

/**
 * @brief GetWorldToScreen2D() for Rectangle.
 *
 * @details Get the screen space Rectangle equivalent to the given world space Rectangle viewed through the given
 * camera. This is intentionally similar in purpose and name to raylib's GetWorldToScreen2D().
 *
 * @param rect Rectangle in world space.
 * @param camera 2D camera whose zoom and focus will be used to determine the screen space equivalent.
 * @return A screen space rectangle equivalent to the given world space rectangle.
 */
extern Rectangle GetWorldToScreen2DRec(const Rectangle& rect, const Camera2D& camera);

/**
 * @brief GetWorldToScreen2D() for Rectanglei. Integer variant of GetWorldToScreen2DRec().
 *
 * @details Get the screen space Rectanglei equivalent to the given world space Rectanglei viewed through the given
 * camera. This is intentionally similar in purpose and name to raylib's GetWorldToScreen2D().
 *
 * @param rect Rectanglei in world space.
 * @param camera 2D camera whose zoom and focus will be used to determine the screen space equivalent.
 * @return A screen space Rectanglei equivalent to the world space Rectanglei.
 */
extern Rectanglei GetWorldToScreen2DReci(const Rectanglei& rect, const Camera2D& camera);

/**
 * @brief Gets the largest possible rectangle with the given aspect ratio that fits inside the given rectangle.
 * @param rect The outer rectangle with any aspect ratio.
 * @param aspectRatio The aspect ratio to enforce for the inner rectangle.
 * @return A rectangle centered inside the given one with the given aspect ratio.
 */
extern Rectangle GetInnerRect(const Rectangle& rect, float aspectRatio);

/**
 * @brief Gets the largest possible rectangle with the given aspect ratio that fits inside the given rectangle.
 * @param rect The outer rectangle with any aspect ratio.
 * @param aspectRatio The aspect ratio to enforce for the inner rectangle.
 * @return A rectangle centered inside the given one with the given aspect ratio.
 */
extern Rectanglei GetInnerRecti(const Rectanglei& rect, float aspectRatio);

/**
 * @brief Gets an integer-scaled rectangle inside the given rectangle with the given native dimensions.
 * @param rect The outer rectangle.
 * @param nativeWidth Width to be scaled up. Smaller than the given rectangle's width.
 * @param nativeHeight Height to be scaped up. Smaller than the given rectangle's height.
 * @return A rectangle inside the given rectangle whose width and height are integer multiples of the given native width
 * and height.
 */
extern Rectangle GetIntegerScaledInnerRect(const Rectangle& rect, int nativeWidth, int nativeHeight);

/**
 * @brief Gets an integer-scaled rectangle inside the given rectangle with the given native dimensions.
 * @param rect The outer rectangle.
 * @param nativeWidth Width to be scaled up. Smaller than the given rectangle's width.
 * @param nativeHeight Height to be scaped up. Smaller than the given rectangle's height.
 * @return A rectangle inside the given rectangle whose width and height are integer multiples of the given native width
 * and height.
 */
extern Rectanglei GetIntegerScaledInnerRecti(const Rectanglei& rect, int nativeWidth, int nativeHeight);

/**
 * @brief Gets the center X position of the given rectangle.
 * @param rect A rectangle. Must have positive dimensions.
 * @return The X component of the given rectangle's center point.
 */
extern float GetRectCenterX(const Rectangle& rect);

/**
 * @brief Gets the center X position of the given rectangle.
 * @param rect A rectangle. Must have positive dimensions.
 * @return The X component of the given rectangle's center point.
 */
extern int GetRectCenterXi(const Rectanglei& rect);

/**
 * @brief Gets the center Y position of the given rectangle.
 * @param rect A rectangle. Must have positive dimensions.
 * @return The Y component of the given rectangle's center point.
 */
extern float GetRectCenterY(const Rectangle& rect);

/**
 * @brief Gets the center Y position of the given rectangle.
 * @param rect A rectangle. Must have positive dimensions.
 * @return The Y component of the given rectangle's center point.
 */
extern int GetRectCenterYi(const Rectanglei& rect);

/**
 * @brief Gets the position at the center of the given rectangle.
 * @param rect A rectangle. Must have positive dimensions.
 * @return The (X, Y) point at the center of the given rectangle.
 */
extern Vector2 GetRectCenterPoint(const Rectangle& rect);

/**
 * @brief Gets the position at the center of the given rectangle.
 * @param rect A rectangle. Must have positive dimensions.
 * @return The (X, Y) point at the center of the given rectangle.
 */
extern Vector2i GetRectCenterPointi(const Rectanglei& rect);

/**
 * @brief Gets the left-most X-axis point occupied by the given rectangle.
 * @param rect A rectangle.
 * @return The X-axis position of the left edge of the given rectangle.
 */
extern float GetRectLeftEdgeX(const Rectangle& rect);

/**
 * @brief Gets the left-most X-axis value occupied by the given rectangle.
 * @param rect A rectangle.
 * @return The X-axis position of the left edge of the given rectangle.
 */
extern int GetRectLeftEdgeXi(const Rectanglei& rect);

/**
 * @brief Gets the right-most X-axis value occupied by the given rectangle.
 * @param rect A rectangle.
 * @return The X-axis position of the right edge of the given rectangle.
 */
extern float GetRectRightEdgeX(const Rectangle& rect);

/**
 * @brief Gets the right-most X-axis value occupied by the given rectangle.
 * @param rect A rectangle.
 * @return The X-axis position of the right edge of the given rectangle.
 */
extern int GetRectRightEdgeXi(const Rectanglei& rect);

/**
 * @brief Gets the top-most Y-axis value occupied by the given rectangle.
 * @param rect A rectangle.
 * @return The Y-axis position of the top edge of the given rectangle.
 */
extern float GetRectTopEdgeY(const Rectangle& rect);

/**
 * @brief Gets the top-most Y-axis value occupied by the given rectangle.
 * @param rect A rectangle.
 * @return The Y-axis position of the top edge of the given rectangle.
 */
extern int GetRectTopEdgeYi(const Rectanglei& rect);

/**
 * @brief Gets teh bottom-most Y-axis value occupied by the given rectangle.
 * @param rect A rectangle.
 * @return The Y-axis position of the bottom edge of the given rectangle.
 */
extern float GetRectBottomEdgeY(const Rectangle& rect);

/**
 * @brief Gets teh bottom-most Y-axis value occupied by the given rectangle.
 * @param rect A rectangle.
 * @return The Y-axis position of the bottom edge of the given rectangle.
 */
extern int GetRectBottomEdgeYi(const Rectanglei& rect);

/**
 * @brief Gets a smaller rectangle inside the given rectangle whose edges are X pixels away from the larger's edges.
 * @param rect The outer rectangle.
 * @param paddingPtr [Optional] Pointer to a float assigned with padding, in pixels, to apply such that the inner
 * rectangles edges are this many pixels from the equivalent edge of the outer rectangle.
 * @return A rectangle inside the given rectangle whose edges are some pixels from the outer rectangle's.
 */
extern Rectangle GetPaddedRect(const Rectangle& rect, const float* paddingPtr = nullptr);

/**
 * @brief Gets a smaller rectangle inside the given rectangle whose edges are X pixels away from the larger's edges.
 * @param rect The outer rectangle.
 * @param paddingPtr [Optional] Pointer to an integer assigned with padding, in pixels, to apply such that the inner
 * rectangles edges are 'padding' pixels from the equivalent edge of the outer rectangle.
 * @return A rectangle inside the given rectangle whose edges are 'padding' pixels from the outer rectangle's.
 */
extern Rectanglei GetPaddedRecti(const Rectanglei& rect, const int* padding = nullptr);

/**
 * @brief Gets the floating-point vector equal to the given integer vector.
 * @param vector An integer, 2D vector.
 * @return A floating-point vector whose components are equal to the given integer vector's.
 */
extern Vector2 Vector2iToVector2(const Vector2i& vector);

/**
 * @brief Gets the integer vector equivalent to the given floating-point vector. Uses traditional rounding.
 * @param vector A floating-point, 2D vector.
 * @return An integer vector whose components are (rounded) equivalents to the given floating-point vector's
 */
extern Vector2i Vector2ToVector2i(const Vector2& vector);

/**
 * @brief Gets the floating-point rectangle equal to the given integer rectangle.
 * @param rect An integer rectangle.
 * @return A float-point rectangle whose values are equal to the given integer rectangle's.
 */
extern Rectangle RectangleiToRectangle(const Rectanglei& rect);

/**
 * @brief Gets the integer rectangle equivalent to the given floating-point rectangle. Uses traditional rounding.
 * @param rect A floating-point rectangle.
 * !@return An integer rectangle whose values are (rounded) equivalents to the given floating-point rectangle's.
 */
extern Rectanglei RectangleToRectanglei(const Rectangle& rect);

/**
 * @brief Gets a human-readable string describing the given direction.
 * @param direction Enumeration value indicating the direction.
 * @return A string like "north" or "west" describing the given (integer) direction.
 */
extern string DirectionToString(int direction);

/**
 * @brief Gets a human-readable string describing the given participant identifier.
 * @param participant Enumeration value identifying the participant in a card game, or lack thereof.
 * @return A string like "player" or "opponent" describing the given (integer) participant.
 */
extern string ParticipantToString(int participant);

/**
 * @brief Gets a string with a format like "x000" or "x111" showing the given count with the given digits.
 * @param count 0+ count to be formatted as a string.
 * @param digitsPtr [Optional] Pointer to an integer assigned with the number of digits to place in the formatted
 * string for a total length of 'digits' + 1.
 * @return Formatted string showing the count like "x123".
 */
extern string CountToString(int count, const int* digitsPtr = nullptr);

/**
 * @brief Gets a human-readable string for the given vector (e.g. "(1.0, 2.0)").
 * @param vector A 2D vector.
 * @return A string like "(1.2, 3.4)" with the X and Y components of the vector, respectively.
 */
extern string Vector2ToString(const Vector2& vector);

/**
 * @brief Gets a human-readable string for the given vector (e.g. "(1, 2)").
 * @param vector A 2D vector.
 * @return A string like "(3, 4)" with the X and Y components of the vector, respectively.
 */
extern string Vector2iToString(const Vector2i& vector);

/**
 * @brief Gets a human-readable string for the given rectangle (e.g. "(1.0, 2.0, 3.0 x 4.0)").
 * @param rect A rectangle.
 * @return A string like "(1.2, 3.4, 5.6 x 7.8)" with the X, Y, width, and height values of the rectangle, respectively.
 */
extern string RectangleToString(const Rectangle& rect);

/**
 * @brief Gets a human-readable string for the given rectangle (e.g. "(1, 2, 3 x 4)").
 * @param rect A rectangle.
 * @return A string like "(5, 6, 7 x 8)" with the X, Y, width, and height values of the rectangle, respectively.
 */
extern string RectangleiToString(const Rectanglei& rect);

/**
 * @brief Gets a human-readable string for the given color as RGBA values (e.g. "(16, 32, 48, 255)").
 * @param color A raylib Color object.
 * @return A string like "(255, 0, 0, 255)" with the red, green, blue, and alpha values of hte color, respectively.
 */
extern string ColorToString(const Color& color);

/**
 * @brief Gets a string with hours, minutes, and seconds for the given number of seconds.
 * @param seconds A count of seconds.
 * @return A string with a form like "11:22:33" (hours:minutes:seconds) for the given total seconds.
 */
extern string SecondsToTimeString(float seconds);

/**
 * @brief Gets formatted strings for the date and time of day of the given number of seconds (Unix time).
 * @param time A count of seconds as a time_t.
 * @return Two strings where the first is a date formatted as "12/31/1969", or locale-appropriate equivalent, and the
 * second is a time of day formatted like "11:22:33" (hours:minutes:seconds).
 */
extern pair<string, string> UnixTimeToDateAndTimeString(time_t time);

/**
 * @brief Gets a human-readable, English string giving a suggestion to the user for the given chapter.
 * @param chapter A 0+ chapter number for the main quest.
 * @return An English message telling the user their goal during the given chapter.
 */
extern string GetQuestHint(int chapter);

/**
 * @brief Gets a velocity vector for the player character given the direction and if the player is running or walking.
 * @param direction Enumeration value indicating the player character's direction of movement.
 * @param isRun `true` if the player is running (faster) or `false` if the player is walking (slower).
 * @return A vector, restricted to one axis, whose length is the player character's speed and whose angle matches the
 * given direction.
 */
extern Vector2 GetVelocityVectorFromDirection(int direction, bool isRun);

/**
 * @brief Gets the sign of the given number as +1.0f (positive) or -1.0f (negative).
 * @param value Any finite number.
 * @return -1.0f if the given value is negative or +1.0f if the given value is positive, or zero.
 */
extern float Sign(float value);

/**
 * @brief Gets the sign of the given number as +1 (positive) or -1 (negative).
 * @param value A number.
 * @return -1 if the given value is negative or +1 if the given value is positive, or zero.
 */
extern int Sign(int value);

/**
 * @brief Parses the given string as a positive integer in a safe manner.
 * @param str Pointer to the string to be interpreted.
 * @return The 0+ integer value corresponding to the string, or INT_MIN if not parsable.
 */
extern int StringToInt(const char* str);

/**
 * @brief Floating-point triangle wave function.
 * @param x Angle in radians.
 * @return Periodic value in the [-1.0f, 1.0f] range.
 */
extern float TriangleWavef(float x);

/**
 * @brief Check if a point is inside a rectangle.
 *
 * @details Determines if the given point is overlapping with the given rectangle. This is equivalent to raylib's
 * CheckCollisionPointRec() using two integer types in place of the original floating-point types.
 *
 * @param point A point that will be compared to a rectangle.
 * @param rec A rectangle that will be compared to a point.
 * @return `true` if the point is overlapping, inside, colliding with, etc. the rectangle, or `false` if not.
 */
extern bool CheckCollisionPointReci(const Vector2i& point, const Rectanglei& rec);

/**
 * @brief Check for a collision between two rectangles.
 *
 * @details Determines if the given rectangles are overlapping/colliding. This is equivalent to raylib's
 * CheckCollisionsRecs() using an integer type in place of the origin floating-point type.
 *
 * @param rec1 First rectangle.
 * @param rec2 Second rectangle.
 * @return `true` if the two rectangles are colliding, `false` if not.
 */
extern bool CheckCollisionRecsi(const Rectanglei& rec1, const Rectanglei& rec2);

/**
 * @brief Check for a collision between two rectangles. The first is in screen space and the latter is in world space.
 * @param screenRec First rectangle. In screen space.
 * @param worldRec Second rectangle. In world space.
 * @param camera 2D camera whose zoom and focus will be used to normalize the rectangles.
 * @return `true` if the two rectangle are colliding, `false` if not.
 */
extern bool CheckCollisionRecsi2D(const Rectanglei& screenRec, const Rectanglei& worldRec, const Camera2D& camera);

/***** Aggregate initializer macros for raylib types.  *****/
#define RECTANGLE_INIT { /* x: */ 0.0f, /* y: */ 0.0f, /* width: */ 0.0f, /* height: */ 0.0f}
#define TEXTURE2D_INIT {/* id: */ 0, /* width: */ 0, /* height: */ 0, /* mipmaps: */ 0, /* format: */ 0}
#define RENDERTEXTURE2D_INIT {/* id: */ 0, /* texture: */ TEXTURE2D_INIT, /* depth: */ TEXTURE2D_INIT}
#define FONT_INIT {/* baseSize: */ 0, /* glyphCount: */ 0, /* glyphPadding: */ 0, /* texture: */ TEXTURE2D_INIT, \
    /* recs: */ nullptr, /* glyphs: */ nullptr}
#define VECTOR2_INIT {/* x: */ 0.0f, /* y: */ 0.0f}
#define CAMERA2D_INIT {/* offset: */ VECTOR2_INIT, /* target: */ VECTOR2_INIT, /* rotation: */ 0.0f, /* zoom: */ 0.0f}
#define AUDIOSTREAM_INIT {/* buffer: */ nullptr, /* processor: */ nullptr, /* sampleRate: */ 0, /* sampleSize: */ 0, \
    /* channels: */ 0}
#define MUSIC_INIT {/* stream: */ AUDIOSTREAM_INIT, /* frameCount: */ 0, /* looping: */ false, /* ctxType: */ 0, \
    /* ctxData: */ nullptr}
#define SOUND_INIT {/* stream: */ AUDIOSTREAM_INIT, /* frameCount: */ 0}

#endif /* _COMMON_HPP_ */
