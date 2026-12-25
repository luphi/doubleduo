/**
 * @file common.cpp
 * @brief Implementation of common, unorganized functions and types.
 */

#include "common.hpp"

#include <algorithm> /* std::min() */
#include <climits> /* INT_MIN */
#include <cmath> /* fabsf(), fmod(), fmodf(), PI, roundf() */
#include <cstdio> /* snprintf(), sscanf() */
#include <cstddef> /* size_t */
#include <cstdlib> /* strtol() */
#include <cstring> /* strcmp(), strlen() */
#include <ctime> /* localtime(), strftime(), tm */
#include <iomanip> /* std::setfill(), std::setw() */
#include <sstream> /* std::stringstream */
#include <string> /* std::string, std::to_string() */
#include <utility> /* std::make_pair(), std::pair */
#include <vector> /* std::vector */

using std::make_pair;
using std::min;
using std::pair;
using std::setfill;
using std::setw;
using std::string;
using std::stringstream;
using std::to_string;
using std::vector;

#include "raylib.h"

#include "card.hpp"
#include "constants.hpp"
#include "globals.hpp"

bool operator==(const Color& lhs, const Color& rhs)
{
    return lhs.r == rhs.r && lhs.g == rhs.g && lhs.b == rhs.b && lhs.a == rhs.a;
}

bool operator!=(const Color& lhs, const Color& rhs)
{
    return lhs.r != rhs.r || lhs.g != rhs.g || lhs.b != rhs.b || lhs.a != rhs.a;
}

bool operator==(const Vector2& lhs, const Vector2& rhs)
{
    return fabsf(lhs.x - rhs.x) < FLOAT_EPSILON && fabsf(lhs.y - rhs.y) < FLOAT_EPSILON;
}

bool operator!=(const Vector2& lhs, const Vector2& rhs)
{
    return fabsf(lhs.x - rhs.x) > FLOAT_EPSILON || fabsf(lhs.y - rhs.y) > FLOAT_EPSILON;
}

bool operator<(const Vector2& lhs, const Vector2& rhs)
{
    if (fabsf(lhs.x - rhs.x) < FLOAT_EPSILON)
        return lhs.y < rhs.y;
    return lhs.x < rhs.x;
}

bool operator==(const Vector2i& lhs, const Vector2i& rhs)
{
    return lhs.x == rhs.x && lhs.y == rhs.y;
}

bool operator!=(const Vector2i& lhs, const Vector2i& rhs)
{
    return lhs.x != rhs.x || lhs.y != rhs.y;
}

bool operator<(const Vector2i& lhs, const Vector2i& rhs)
{
    if (lhs.x == rhs.x)
        return lhs.y < rhs.y;
    return lhs.x < rhs.x;
}

bool operator==(const Rectangle& lhs, const Rectangle& rhs)
{
    return fabsf(lhs.x - rhs.x) < FLOAT_EPSILON && fabsf(lhs.y - rhs.y) < FLOAT_EPSILON &&
           fabsf(lhs.width - rhs.width) < FLOAT_EPSILON && fabsf(lhs.height - rhs.height) < FLOAT_EPSILON;
}

bool operator!=(const Rectangle& lhs, const Rectangle& rhs)
{
    return fabsf(lhs.x - rhs.x) > FLOAT_EPSILON || fabsf(lhs.y - rhs.y) > FLOAT_EPSILON ||
           fabsf(lhs.width - rhs.height) > FLOAT_EPSILON || fabsf(lhs.height - rhs.height) > FLOAT_EPSILON;
}

bool operator==(const Rectanglei& lhs, const Rectanglei& rhs)
{
    return lhs.x == rhs.x && lhs.y == rhs.y && lhs.width == rhs.width && lhs.height == rhs.height;
}

bool operator!=(const Rectanglei& lhs, const Rectanglei& rhs)
{
    return lhs.x != rhs.x || lhs.y != rhs.y || lhs.width != rhs.height || lhs.height != rhs.height;
}

Condition::Condition(void)
{
    this->isDefault = true;
    this->_logical = CONDITION_LOGICAL_OPERATOR_NONE;
}

Condition::Condition(int var, int op, int val, const int* varValPtr /* = nullptr */)
{
    this->isDefault = false;
    const int varVal = varValPtr ? *varValPtr : -1;
    this->_expressions = { {/* var: */ var, /* op: */ op, /* val: */ val, /* varVal: */ varVal} };
    this->_logical = CONDITION_LOGICAL_OPERATOR_NONE;
}

Condition::Condition(const string& str)
{
    this->isDefault = false;

    if (str.empty())
        TraceLog(LOG_WARNING, "DD: Tried to construct a Condition from an empty string");
    else if (str == CONDITION_DEFAULT)  /* If the string is the one chosen to represent a default condition. */
        this->isDefault = true;
    else if (str.find("&&") != string::npos && str.find("||") != string::npos)
    {
        /* If the condition string contains both && and || logical operators. */

        /* It's not impossible to support both in combination with parentheses, but it requires extra development */
        /* and there's no expectation that it would be needed. */
        TraceLog(LOG_WARNING, "DD: Condition string \"%s\" contains both logical operators (&& and ||) - this is not "
            "supported", str.c_str());
    }
    else
    {
        const size_t length = str.length();
        size_t start = 0;
        int loopSafety = 0;

        while (start < length)
        {
            if (loopSafety > 10)
            {
                TraceLog(LOG_WARNING, "DD: Parsing condition string \"%s\" led to an excessive number of loops",
                    str.c_str());
                break;
            }
            loopSafety += 1;

            const size_t varStart = start;
            const size_t varEnd   = str.find_first_of(" ", varStart);
            const size_t opStart  = str.find_first_not_of(" ", varEnd);
            const size_t opEnd    = str.find_first_of(" ", opStart);
            const size_t valStart = str.find_first_not_of(" ", opEnd);
            const size_t valEnd   = str.find_first_of(" \0", valStart);

            if (varEnd > length || opEnd > length)
            {
                TraceLog(LOG_WARNING, "DD: Condition string \"%s\" contains an expression that does not fit the "
                    "<variable> <operator> <value> format", str.c_str());
                break;
            }

            const string varString = str.substr(varStart, varEnd - varStart);
            const string opString  = str.substr(opStart, opEnd - opStart);
            const string valString = str.substr(valStart, valEnd == string::npos ? length - valStart :
                                                                                   valEnd - valStart);
            ConditionExpression expression = CONDITIONEXPRESSION_INIT;

            if (varString == "random1in10")
                expression.var = CONDITION_VARIABLE_RANDOM_1_IN_10;
            else if (varString == "chapter")
                expression.var = CONDITION_VARIABLE_CHAPTER;
            else if (varString == "hotDogChapter")
                expression.var = CONDITION_VARIABLE_HOT_DOG_CHAPTER;
            else if (varString == "pigtailChapter")
                expression.var = CONDITION_VARIABLE_PIGTAIL_CHAPTER;
            else if (varString == "cardClubChapter")
                expression.var = CONDITION_VARIABLE_CARD_CLUB_CHAPTER;
            else if (varString == "playTimeInSeconds")
                expression.var = CONDITION_VARIABLE_PLAY_TIME_IN_SECONDS;
            else if (varString == "numWins")
                expression.var = CONDITION_VARIABLE_NUMBER_OF_WINS;
            else if (varString == "numLosses")
                expression.var = CONDITION_VARIABLE_NUMBER_OF_LOSSES;
            else if (varString == "numCards") /* If "numCards". No more, no less. But a similar case is below. */
                expression.var = CONDITION_VARIABLE_NUMBER_OF_CARDS;
            else if (varString.rfind("numCard") == 0) /* If the variable string begins with "numCard". */
            {
                expression.var = CONDITION_VARIABLE_NUMBER_OF_CARD_N;
                /* We're looking for e.g. "numCard25" or "numCard111" where the trailing number is a card ID. If the */
                /* variable name is no longer than the longest possible one (three digits) and sscanf succeeded. */
                int id; /* Output parameter. */
                if (varString.length() <= strlen("numCard000") && sscanf(varString.c_str(), "numCard%d", &id))
                {
                    if (IsValidCardId(id))
                        expression.varVal = id;
                    else
                    {
                        TraceLog(LOG_WARNING, "DD: Condition string \"%s\" has a \"numCardN\" variable with an invalid "
                            "card ID (%d)", str.c_str(), id);
                        break;
                    }
                }
            }
            else
            {
                TraceLog(LOG_WARNING, "DD: Condition string \"%s\" contains an unrecognized variable (\"%s\")",
                    str.c_str(), varString.c_str());
                break;
            }

            if (opString == "==")
                expression.op = CONDITION_OPERATOR_EQUAL;
            else if (opString == "!=")
                expression.op = CONDITION_OPERATOR_NOT_EQUAL;
            else if (opString == "<")
                expression.op = CONDITION_OPERATOR_LESS_THAN;
            else if (opString == "<=")
                expression.op = CONDITION_OPERATOR_LESS_THAN_OR_EQUAL;
            else if (opString == ">")
                expression.op = CONDITION_OPERATOR_GREATER_THAN;
            else if (opString == ">=")
                expression.op = CONDITION_OPERATOR_GREATER_THAN_OR_EQUAL;
            else
            {
                TraceLog(LOG_WARNING, "DD: Condition string \"%s\" contains an unrecognized comparison operator "
                    "(\"%s\")", str.c_str(), opString.c_str());
                break;
            }

            expression.val = StringToInt(valString.c_str());
            if (expression.val < 0) /* If interpreting the value string an integer failed. */
            {
                TraceLog(LOG_WARNING, "DD: Condition value string \"%s\" was expected to be an integer but could not "
                    "be interpreted", valString.c_str());
                break;
            }

            /* The variable, operator, and value have been parsed. This expression is ready. */
            this->_expressions.push_back(expression);

            const size_t andStart = str.find("&&", valEnd);
            const size_t orStart  = str.find("||", valEnd);
            if (andStart != string::npos || orStart != string::npos) /* If "&&" or "||" followed. */
            {
                /* Set the (single) logical operator for the whole expression. */
                this->_logical = andStart < orStart ? CONDITION_LOGICAL_OPERATOR_AND : CONDITION_LOGICAL_OPERATOR_OR;
                /* Move the next expression's start index to the first non-space character after the "&&" or "||". */
                start = min(andStart, orStart) + 2;
                start = str.find_first_not_of(" ", start);
            }
            else /* If this is the last or the only expression in the condition. */
                start = length; /* Exit the loop. */
        }
    }
}

Condition::Condition(vector<ConditionExpression> expressions, int logical)
{
    this->isDefault = false;
    this->_expressions = expressions;
    this->_logical = logical;
}

bool Condition::Evaluate(void) const
{
    if (this->isDefault) /* If this is a default, fallback condition that is only `true` when all others are `false`. */
        return false;

    if (this->_expressions.size() == 0) /* If, somehow, there are no conditions to evaluate (and this isn't default). */
    {
        TraceLog(LOG_WARNING, "DD: Failed to evaluate a condition due to a lack of expressions");
        return false;
    }

    bool result = false;
    for (size_t i = 0; i < this->_expressions.size(); i++)
    {
        const ConditionExpression& expression = this->_expressions[i];
        bool expressionResult = false;
        int variable = 0;

        switch (expression.var)
        {
        case CONDITION_VARIABLE_RANDOM_1_IN_10:       variable = GetRandomValue(1, 10);    break;
        case CONDITION_VARIABLE_CHAPTER:              variable = gSave.chapter;            break;
        case CONDITION_VARIABLE_HOT_DOG_CHAPTER:      variable = gSave.hotDogChapter;      break;
        case CONDITION_VARIABLE_PIGTAIL_CHAPTER:      variable = gSave.pigtailChapter;     break;
        case CONDITION_VARIABLE_CARD_CLUB_CHAPTER:    variable = gSave.cardClubChapter;    break;
        case CONDITION_VARIABLE_PLAY_TIME_IN_SECONDS: variable = gSave.playTimeInSeconds;  break;
        case CONDITION_VARIABLE_NUMBER_OF_WINS:       variable = gSave.numWins;            break;
        case CONDITION_VARIABLE_NUMBER_OF_LOSSES:     variable = gSave.numLosses;          break;
        case CONDITION_VARIABLE_NUMBER_OF_CARDS:      variable = gSave.GetNumberOfCards(); break;
        case CONDITION_VARIABLE_NUMBER_OF_CARD_N:
            if (IsValidCardId(expression.varVal)) /* Bounds check. */
                variable = gSave.deck[expression.varVal];
            else
            {
                TraceLog(LOG_WARNING, "DD: Failed to evaluate a condition due to a \"number of cards N\" variable with "
                    "an invalid card ID (%d)", expression.varVal);
                return false;
            }
        break;
        default:
            TraceLog(LOG_WARNING, "DD: Failed to evaluate a condition due to an unrecognized variable (%d)",
                expression.var);
            return false;
        }

        switch (expression.op)
        {
        case CONDITION_OPERATOR_EQUAL:                 expressionResult = variable == expression.val; break;
        case CONDITION_OPERATOR_NOT_EQUAL:             expressionResult = variable != expression.val; break;
        case CONDITION_OPERATOR_LESS_THAN:             expressionResult = variable <  expression.val; break;
        case CONDITION_OPERATOR_LESS_THAN_OR_EQUAL:    expressionResult = variable <= expression.val; break;
        case CONDITION_OPERATOR_GREATER_THAN:          expressionResult = variable >  expression.val; break;
        case CONDITION_OPERATOR_GREATER_THAN_OR_EQUAL: expressionResult = variable >= expression.val; break;
        default:
            TraceLog(LOG_WARNING, "DD: Failed to evalulate a condition due to an unrecognized comparison operator (%d)",
                expression.op);
            return false;
        }

        if (i == 0) /* If the first or the only expression. */
            result = expressionResult;
        else /* If a subsequent expression. */
        {
            switch (this->_logical)
            {
            case CONDITION_LOGICAL_OPERATOR_AND: result = result && expressionResult; break;
            case CONDITION_LOGICAL_OPERATOR_OR:  result = result || expressionResult; break;
            default:
                TraceLog(LOG_WARNING, "DD: Failed to evaluate a condition due to an unrecognized logical operator (%d) "
                    "with multiple (%lu) expressions", this->_logical, (unsigned long)this->_expressions.size());
                return false;
            }
        }
    }

    return result;
}

string Condition::GetString(void) const
{
    string str = "";

    for (ConditionExpression expression : this->_expressions)
    {
        switch (expression.var)
        {
        case CONDITION_VARIABLE_RANDOM_1_IN_10:       str += "random1in10";                            break;
        case CONDITION_VARIABLE_CHAPTER:              str += "chapter";                                break;
        case CONDITION_VARIABLE_HOT_DOG_CHAPTER:      str += "hotDogChapter";                          break;
        case CONDITION_VARIABLE_PIGTAIL_CHAPTER:      str += "pigtailChapter";                         break;
        case CONDITION_VARIABLE_CARD_CLUB_CHAPTER:    str += "cardClubChapter";                        break;
        case CONDITION_VARIABLE_PLAY_TIME_IN_SECONDS: str += "playTimeInSeconds";                      break;
        case CONDITION_VARIABLE_NUMBER_OF_WINS:       str += "numWins";                                break;
        case CONDITION_VARIABLE_NUMBER_OF_LOSSES:     str += "numLosses";                              break;
        case CONDITION_VARIABLE_NUMBER_OF_CARDS:      str += "numCards";                               break;
        case CONDITION_VARIABLE_NUMBER_OF_CARD_N:     str += "numCard" + to_string(expression.varVal); break;
        }

        switch (expression.op)
        {
        case CONDITION_OPERATOR_EQUAL:                 str += " == "; break;
        case CONDITION_OPERATOR_NOT_EQUAL:             str += " != "; break;
        case CONDITION_OPERATOR_LESS_THAN:             str += " < ";  break;
        case CONDITION_OPERATOR_LESS_THAN_OR_EQUAL:    str += " <= "; break;
        case CONDITION_OPERATOR_GREATER_THAN:          str += " > ";  break;
        case CONDITION_OPERATOR_GREATER_THAN_OR_EQUAL: str += " >= "; break;
        }

        str += to_string(expression.val);

        if (this->_logical == CONDITION_LOGICAL_OPERATOR_AND)
            str += " && ";
        else if (this->_logical == CONDITION_LOGICAL_OPERATOR_OR)
            str += " || ";
        else
            break;
    }

    return str;
}

/* static */ Condition Condition::Default(void)
{
    /* This is function produces a Condition identical to the default constructor. Unnecessary but more readable. */
    Condition condition;
    condition.isDefault = true;
    return condition;
}

Color GetColorFromDjb2(const string& str)
{
    unsigned int hash = 5381;
    for (char c : str)
        hash = ((hash << 5) + hash) + c;

    return
    {
        /* r: */ (unsigned char)((hash >> 16) & 0xFF),
        /* g: */ (unsigned char)((hash >> 8)  & 0xFF),
        /* b: */ (unsigned char)((hash >> 0)  & 0xFF),
        /* a: */ 255
    };
}

bool IsDirection(int direction)
{
    switch (direction)
    {
    case DIRECTION_SOUTH: /* Fall through. */
    case DIRECTION_EAST:  /* Fall through. */
    case DIRECTION_NORTH: /* Fall through. */
    case DIRECTION_WEST:  return true;
    default:              return false;
    }
}

int GetDirectionFromString(const char* str)
{
    if (str) /* Null check. */
    {
        if (strcmp(str, "east") == 0)
            return DIRECTION_EAST;
        else if (strcmp(str, "north") == 0)
            return DIRECTION_NORTH;
        else if (strcmp(str, "west") == 0)
            return DIRECTION_WEST;
        else if (strcmp(str, "south") == 0)
            return DIRECTION_SOUTH;
    }

    return DIRECTION_NONE; /* If returning here, the string was null or didn't match one of the four above. */
}

int GetOppositeDirection(int direction)
{
    switch (direction)
    {
    case DIRECTION_SOUTH: return DIRECTION_NORTH;
    case DIRECTION_EAST:  return DIRECTION_WEST;
    case DIRECTION_NORTH: return DIRECTION_SOUTH;
    case DIRECTION_WEST:  return DIRECTION_EAST;
    default:              return DIRECTION_NONE;
    }
}

int GetDirectionFromRadians(float theta)
{
    theta = (float)fmod((double)theta, 2.0 * PI); /* Equivalent to theta %= 2.0 * PI. Normalizes to [-2PI, +2PI]. */
    if (theta < 0.0) /* If negative. */
        theta += 2.0f * PI; /* Increment to the positive coterminal angle. */

    if (theta < PI / 4.0f || theta > 7.0f * PI / 4.0f)
        return DIRECTION_EAST;
    else if (theta >= PI / 4.0f && theta <= 3.0f * PI / 4.0f)
        return DIRECTION_NORTH;
    else if (theta > 3.0f * PI / 4.0f && theta < 5.0f * PI / 4.0f)
        return DIRECTION_WEST;
    else
        return DIRECTION_SOUTH;
}

int GetDirectionFromVector2(const Vector2& vector)
{
    if (vector.x == 0.0f && vector.y == 0.0f)
        return DIRECTION_NONE; /* The vector doesn't have a direction. */

    return GetDirectionFromRadians(atan2f(-vector.y, vector.x));
}

int GetDirectionFromVector2i(const Vector2i& vector)
{
    if (vector.x == 0 && vector.y == 0)
        return DIRECTION_NONE; /* The vector doesn't have a direction. */

    return GetDirectionFromRadians(atan2f((float)-vector.y, (float)vector.x));
}

int GetDirectionFromVector2is(const Vector2i& from, const Vector2i& to)
{
    return GetDirectionFromVector2i({/* x: */ to.x - from.x, /* y: */ to.y - from.y});
}

Vector2i GetScreenToWorld2Di(const Vector2i& position, const Camera2D& camera)
{
    /* Get an equivalent floating-point vector. */
    const Vector2 screenPointf =  {/* x: */ (float)position.x, /* y: */ (float)position.y};
    /* Get the world space position for this screen space position. */
    const Vector2 worldPointf = GetScreenToWorld2D(screenPointf, camera);
    /* Return an integer equilvant position of the floating-point world space position. */
    return {/* x: */ (int)roundf(worldPointf.x), /* y: */ (int)roundf(worldPointf.y)};
}

Vector2i GetWorldToScreen2Di(const Vector2i& position, const Camera2D& camera)
{
    /* Get an equivalent floating-point vector. */
    const Vector2 worldPointf = {/* x: */ (float)position.x, /* y: */ (float)position.y};
    /* Get the screen space position for this world space position. */
    const Vector2 screenPointf = GetWorldToScreen2D(worldPointf, camera);
    /* Return an integer equilvant position of the floating-point screen space position. */
    return {/* x: */ (int)roundf(screenPointf.x), /* y: */ (int)roundf(screenPointf.y)};
}

Rectangle GetWorldToScreen2DRec(const Rectangle& rect, const Camera2D& camera)
{
    Vector2 topLeftPoint    =  {/* x: */ rect.x,              /* y: */ rect.y};
    Vector2 topRightPoint   =  {/* x: */ rect.x + rect.width, /* y: */ rect.y};
    Vector2 bottomLeftPoint =  {/* x: */ rect.x,              /* y: */ rect.y + rect.height};

    topLeftPoint    = GetWorldToScreen2D(topLeftPoint, camera);
    topRightPoint   = GetWorldToScreen2D(topRightPoint, camera);
    bottomLeftPoint = GetWorldToScreen2D(bottomLeftPoint, camera);

    return
    {
        /* x: */ topLeftPoint.x,
        /* y: */ topLeftPoint.y,
        /* width: */ topRightPoint.x - topLeftPoint.x,
        /* height: */ bottomLeftPoint.y - topLeftPoint.y
    };
}

Rectanglei GetWorldToScreen2DReci(const Rectanglei& rect, const Camera2D& camera)
{
    return RectangleToRectanglei(GetWorldToScreen2DRec(RectangleiToRectangle(rect), camera));
}

Rectangle GetInnerRect(const Rectangle& rect, float aspectRatio)
{
    Rectangle innerRect = RECTANGLE_INIT;
    if (fabsf(rect.width) < FLOAT_EPSILON || fabsf(rect.height) < FLOAT_EPSILON)
        return innerRect;

    if (rect.width / rect.height >= aspectRatio) /* If the inner rectangle will be constrained by height. */
    {
        innerRect.width  = rect.height * aspectRatio;
        innerRect.height = rect.height;
        innerRect.x = rect.x + (rect.width / 2.0f) - (innerRect.width / 2.0f);
        innerRect.y = rect.y;
    }
    else /* If the inner rectange will be constrained by width. */
    {
        innerRect.width  = rect.width;
        innerRect.height = rect.width / aspectRatio;
        innerRect.x = rect.x;
        innerRect.y = rect.y + (rect.height / 2.0f) - (innerRect.height / 2.0f);
    }

    return innerRect;
}

Rectanglei GetInnerRecti(const Rectanglei& rect, float aspectRatio)
{
    return RectangleToRectanglei(GetInnerRect(RectangleiToRectangle(rect), aspectRatio));
}

Rectangle GetIntegerScaledInnerRect(const Rectangle& rect, int nativeWidth, int nativeHeight)
{
    if (rect.width <= 0.0f || rect.height <= 0.0f || nativeWidth <= 0 || nativeHeight <= 0)
        return RECTANGLE_INIT;

    /* Start by getting some numbers that will act as constraints. */
    const float maxInnerWidth   = floorf((float)rect.width);
    const float maxInnerHeight  = floorf((float)rect.height);
    const float denominator     = maxInnerHeight == 0.0f ? 1.0f : maxInnerHeight; /* Avoid division by zero. */
    const float rectAspectRatio = maxInnerWidth / denominator;

    /* Determine which dimension should be used for scaling. Both dimensions must be scaled (multiplied) by the same */
    /* number. If, for example, the bounding rectangle only has enough width for a 3x scale but enough height for a */
    /* 10x scale, then the width will be the limiting factor. */
    const float nativeAspectRatio = (float)nativeWidth / (float)nativeHeight;
    const int scale = rectAspectRatio > nativeAspectRatio ? (int)maxInnerHeight / nativeHeight :
                                                            (int)maxInnerWidth  / nativeWidth;

    /* Calculate the integer-scaled dimensions and use them to get the inner rectangle. */
    const float scaledWidth  = (float)(scale * nativeWidth);
    const float scaledHeight = (float)(scale * nativeHeight);
    return
    {
        /* x: */ roundf(GetRectCenterX(rect) - (scaledWidth  / 2.0f)),
        /* y: */ roundf(GetRectCenterY(rect) - (scaledHeight / 2.0f)),
        /* width: */ scaledWidth,
        /* height: */ scaledHeight
    };
}

Rectanglei GetIntegerScaledInnerRecti(const Rectanglei& rect, int nativeWidth, int nativeHeight)
{
    if (rect.width <= 0 || rect.height <= 0 || nativeWidth <= 0 || nativeHeight <= 0)
        return RECTANGLEI_INIT;

    /* Determine which dimension should be used for scaling. Both dimensions must be scaled (multiplied) by the same */
    /* number. If, for example, the bounding rectangle only has enough width for a 3x scale but enough height for a */
    /* 10x scale, then the width will be the limiting factor. */
    const float rectAspectRatio   = (float)rect.width  / (float)rect.height;
    const float nativeAspectRatio = (float)nativeWidth / (float)nativeHeight;
    const int scale = rectAspectRatio > nativeAspectRatio ? rect.height / nativeHeight : rect.width / nativeWidth;

    /* Calculate the integer-scaled dimensions and use them to get the inner rectangle. */
    const int scaledWidth  = scale * nativeWidth;
    const int scaledHeight = scale * nativeHeight;
    return
    {
        /* x: */ GetRectCenterXi(rect) - (scaledWidth / 2),
        /* y: */ GetRectCenterYi(rect) - (scaledHeight / 2),
        /* width: */ scaledWidth,
        /* height: */ scaledHeight
    };
}

float GetRectCenterX(const Rectangle& rect)
{
    return rect.x + (rect.width / 2.0f);
}

int GetRectCenterXi(const Rectanglei& rect)
{
    return rect.x + (rect.width / 2);
}

float GetRectCenterY(const Rectangle& rect)
{
    return rect.y + (rect.height / 2.0f);
}

int GetRectCenterYi(const Rectanglei& rect)
{
    return rect.y + (rect.height / 2);
}

Vector2 GetRectCenterPoint(const Rectangle& rect)
{
    return { /* x: */ GetRectCenterX(rect), /* y: */ GetRectCenterY(rect) };
}

Vector2i GetRectCenterPointi(const Rectanglei& rect)
{
    return { /* x: */ GetRectCenterXi(rect), /* y: */ GetRectCenterYi(rect) };
}

float GetRectLeftEdgeX(const Rectangle& rect)
{
    return rect.x;
}

int GetRectLeftEdgeXi(const Rectanglei& rect)
{
    return rect.x;
}

float GetRectRightEdgeX(const Rectangle& rect)
{
    return rect.x + rect.width;
}

int GetRectRightEdgeXi(const Rectanglei& rect)
{
    return rect.x + rect.width;
}

float GetRectTopEdgeY(const Rectangle& rect)
{
    return rect.y;
}

int GetRectTopEdgeYi(const Rectanglei& rect)
{
    return rect.y;
}

float GetRectBottomEdgeY(const Rectangle& rect)
{
    return rect.y + rect.height;
}

int GetRectBottomEdgeYi(const Rectanglei& rect)
{
    return rect.y + rect.height;
}

Rectangle GetPaddedRect(const Rectangle& rect, const float* paddingPtr /* = nullptr */)
{
    const float padding = paddingPtr ? *paddingPtr : (float)PADDING_IN_PIXELS;
    return
    {
        /* x: */ rect.x + padding,
        /* y: */ rect.y + padding,
        /* width: */ rect.width - (2.0f * padding),
        /* height: */ rect.height - (2.0f * padding)
    };
}

Rectanglei GetPaddedRecti(const Rectanglei& rect, const int* paddingPtr /* = nullptr */)
{
    const int padding = paddingPtr ? *paddingPtr : PADDING_IN_PIXELS;
    return
    {
        /* x: */ rect.x + padding,
        /* y: */ rect.y + padding,
        /* width: */ rect.width - (2 * padding),
        /* height: */ rect.height - (2 * padding)
    };
}

Vector2 Vector2iToVector2(const Vector2i& vector)
{
    return {/* x: */ (float)vector.x, /* y: */ (float)vector.y};
}

Vector2i Vector2ToVector2i(const Vector2& vector)
{
    return {/* x: */ (int)roundf(vector.x), /* y: */ (int)roundf(vector.y)};
}

Rectangle RectangleiToRectangle(const Rectanglei& rect)
{
    return
    {
        /* x: */ (float)rect.x,
        /* y: */ (float)rect.y,
        /* width: */ (float)rect.width,
        /* height: */ (float)rect.height
    };
}

Rectanglei RectangleToRectanglei(const Rectangle& rect)
{
    return
    {
        /* x: */ (int)roundf(rect.x),
        /* y: */ (int)roundf(rect.y),
        /* width: */ (int)roundf(rect.width),
        /* height: */ (int)roundf(rect.height)
    };
}

string DirectionToString(int direction)
{
    switch (direction)
    {
    case DIRECTION_NONE:  return "none";
    case DIRECTION_SOUTH: return "south";
    case DIRECTION_EAST:  return "east";
    case DIRECTION_NORTH: return "north";
    case DIRECTION_WEST:  return "west";
    default:              return "unknown (" + to_string(direction) + ")";
    }
}

string ParticipantToString(int participant)
{
    switch (participant)
    {
    case PARTICIPANT_PLAYER:   return "player";
    case PARTICIPANT_OPPONENT: return "opponent";
    default:                   return "neither";
    }
}

string CountToString(int count, const int* digitsPtr /* = nullptr */)
{
    const int digits = digitsPtr ? *digitsPtr : 3; /* Default to three digits if not provided. */

    /* Format the count string. The string will be prepended with an 'x' like "x005" as a way to imply a count. */
    stringstream stream;
    stream << setw(digits) << setfill('0') << count;

    return string("x") + stream.str();
}

string Vector2ToString(const Vector2& vector)
{
    /* This result will look like: "(0.0000, 0.0000)". */
    return "(" + to_string(vector.x) + ", " + to_string(vector.y) + ")";
}

string Vector2iToString(const Vector2i& vector)
{
    /* The result will look like: "(0, 0)". */
    return "(" + to_string(vector.x) + ", " + to_string(vector.y) + ")";
}

string RectangleToString(const Rectangle& rect)
{
    /* The result will look like: "(214.0000, 540.0000, 16.0000 x 16.0000)". */
    return "(" + to_string(rect.x) + ", " + to_string(rect.y) + ", " + to_string(rect.width) + " x " +
        to_string(rect.height) + ")";
}

string RectangleiToString(const Rectanglei& rect)
{
    /* The result will look like: "(214, 540, 16 x 16)". */
    return "(" + to_string(rect.x) + ", " + to_string(rect.y) + ", " + to_string(rect.width) + " x " +
        to_string(rect.height) + ")";
}

string ColorToString(const Color& color)
{
    /* The result will look like: "(255, 0, 0, 255)". */
    return "(" + to_string(color.r) + ", " + to_string(color.g) + ", " + to_string(color.b) + ", " +
        to_string(color.a) + ")";
}

string SecondsToTimeString(float seconds)
{
    char str[32] = {'\0'};

    if (seconds < 0.0f) /* We treat negative time as unset. Display an asterisk to indicate the time that. */
    {
        (void)snprintf(str, 32, "*");
        return str;
    }

    /* Use strftime() to format the time as a string with a format like "10:20:30". */
    const time_t time = (time_t)seconds; /* time_t is a signed integer so casting from a float is all we need to do. */
    struct tm* tmPtr  = gmtime(&time); /* To avoid any timezone nonsense, use gmtime() in place of localtime(). */
    if (tmPtr) /* Null check. */
        (void)strftime(str, 32, "%H:%M:%S", tmPtr);

    return string(str);
}

pair<string, string> UnixTimeToDateAndTimeString(time_t time)
{
    char dateString[32] = {'\0'};
    char timeString[32] = {'\0'};

    /* Use strftime() to format the date and time of day as trings with a locale-dependent formats but likely similar */
    /* to "12/31/99" and "10:20:30" (for Americans, anyway). */
    const struct tm* tmPtr = localtime(&time);
    if (tmPtr) /* Null check. */
    {
        (void)strftime(dateString, 32, "%x", tmPtr);
        (void)strftime(timeString, 32, "%X", tmPtr);
    }

    return make_pair(dateString, timeString);
}

string GetQuestHint(int chapter)
{
    switch (chapter)
    {
    case CHAPTER_NEW_GAME:
        /* When "NEW GAME" is selected, the overworld screen _should_ start off with the player on his/her seat in */
        /* southwest classroom and trigger a cutscene as a result. In case this somehow failed... */
        return "SIT IN YOUR SEAT IN THE SOUTHWEST CLASSROOM.";
    case CHAPTER_POST_INTRO:
    case CHAPTER_GIVEN_INITIAL_DECK:
        return "TALK TO THE HEADMASTER ON THE THIRD FLOOR.";
    case CHAPTER_BOSS_CLASSROOM_INSTRUCTOR:
        return "TALK TO THE INSTRUCTOR IN THE CLASSROOM NEAREST THE BALLROOM.";
    case CHAPTER_BOSS_CHEF:
        return "TALK TO THE CHEF IN THE CAFETERIA IN THE NORTHWEST OF THE FIRST FLOOR.";
    case CHAPTER_BOSS_COMMITTEE_HEAD:
        return "TALK TO THE HEAD OF THE FESTIVAL COMMITEE IN THE QUAD ON THE WEST OF THE FIRST FLOOR.";
    case CHAPTER_BOSS_RESIDENT_ASSISTANT:
        return "TALK TO THE RESIDENT ASSISTANT IN THE DORMITORY ON THE NORTH OF THE FIRST FLOOR.";
    case CHAPTER_BOSS_NURSE:
        return "TALK TO THE NURSE IN THE INFIRMARY IN THE SOUTHWEST OF THE FIRST FLOOR.";
    case CHAPTER_BOSS_LIBRARIAN:
        return "TALK TO THE LIBRARIAN IN THE LIBRARY IN THE SOUTHEAST ON THE FIRST FLOOR.";
    case CHAPTER_BOSS_GATE_GUARD:
        return "TALK TO THE SECURITY GUARD AT THE FRONT GATE.";
    case CHAPTER_BOSS_HEADMASTER:
        return "TALK TO THE HEADMASTER AGAIN IN HIS OFFICE ON THE THIRD FLOOR.";
    case CHAPTER_FINISHED:
        return "EXPLORE THE BASEMENT.";
    }

    TraceLog(LOG_WARNING, "DD: Tried to get a main quest hint for unrecognized chapter %d", chapter);
    return "";
}

Vector2 GetVelocityVectorFromDirection(int direction, bool isRun)
{
    const float length = isRun ? RUN_SPEED_IN_PIXELS_PER_SECOND : WALK_SPEED_IN_PIXELS_PER_SECOND;

    switch (direction)
    {
    case DIRECTION_SOUTH: return {/* x: */ 0.0f,    /* y: */ length};
    case DIRECTION_EAST:  return {/* x: */ length,  /* y: */ 0.0f};
    case DIRECTION_NORTH: return {/* x: */ 0.0f,    /* y: */ -length};
    case DIRECTION_WEST:  return {/* x: */ -length, /* y: */ 0.0f};
    default:              return VECTOR2_INIT;
    }
}

float Sign(float value)
{
    if (fabsf(value) < FLOAT_EPSILON) /* Effectively 'if (value == 0.0f)'. */
        return 0.0f;

    return value >= 0.0f ? 1.0f : -1.0f;
}

int Sign(int value)
{
    if (value == 0)
        return 0;

    return value >= 0 ? 1 : -1;
}

int StringToInt(const char* str)
{
    if (!str) /* Null check. */
        return INT_MIN;

    char* end = (char*)str;
    int value = strtol(str, &end, 10); /* Try to interpret the string as base 10. */

    if (end == str) /* If strtol() could not interpret the string as an integer. */
        return INT_MIN;

    return value;
}

float TriangleWavef(float x)
{
    const float period = 2.0f * PI;
    x = fmodf(x, period); /* Normalize the angle. This will result in a value in the [-PI, +PI] range. */
    if (x < 0.0f) /* If the angle is negative. */
        x += period; /* Get the positive equivalent. */

    const float amplitude  = 1.0f;
    const float halfPeriod = period / 2.0f;
    return x < halfPeriod ? (+2.0f * amplitude / halfPeriod) * x - amplitude :
                            (-2.0f * amplitude / halfPeriod) * (x - halfPeriod) + amplitude;
}

bool CheckCollisionPointReci(const Vector2i& point, const Rectanglei& rec)
{
    if (point.x < rec.x)
        return false;
    else if (point.x > rec.x + rec.width)
        return false;
    else if (point.y < rec.y)
        return false;
    else if (point.y > rec.y + rec.height)
        return false;
    return true;
}

bool CheckCollisionRecsi(const Rectanglei& rec1, const Rectanglei& rec2)
{
    if (rec1.x > rec2.x + rec2.width)
        return false;
    else if (rec1.x + rec1.width < rec2.x)
        return false;
    else if (rec1.y > rec2.y + rec2.height)
        return false;
    else if (rec1.y + rec1.height < rec2.y)
        return false;
    return true;
}

bool CheckCollisionRecsi2D(const Rectanglei& screenRec, const Rectanglei& worldRec, const Camera2D& camera)
{
    return CheckCollisionRecsi(screenRec, GetWorldToScreen2DReci(worldRec, camera));
}
