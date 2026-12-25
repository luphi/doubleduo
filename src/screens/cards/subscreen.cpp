/**
 * @file subscreen.cpp
 * @brief Base, common implementation of the abstract subscreen class.
 */

#include "subscreen.hpp"

#include <cmath> /* fabsf() */
#include <string> /* std::string */
#include <utility> /* std::make_pair(), std::pair */
#include <vector> /* std::vector */

using std::make_pair;
using std::pair;
using std::string;
using std::vector;

#include "raylib.h"

#include "card.hpp"
#include "common.hpp"
#include "constants.hpp"
#include "locale.hpp"
#include "map.hpp"
#include "input.hpp"

Subscreen::Subscreen(void)
{
    this->isPaused = false;
    this->_isDemo = false;
    this->_nextSubscreenId = SUBSCREEN_NONE;
}

Subscreen::~Subscreen(void)
{
}

void Subscreen::Step(void)
{
}

void Subscreen::Respond(const Input& /* input */)
{
}

void Subscreen::Draw(void)
{
}

void Subscreen::Load(const Map& /* map */, const Camera2D& /* camera */)
{
}

void Subscreen::Unload(void)
{
}

void Subscreen::Enter(bool isDemo)
{
    this->_isDemo = isDemo;
}

void Subscreen::Exit(void)
{
}

int Subscreen::GetTransition(void)
{
    const int nextSubscreenId = this->_nextSubscreenId;
    this->_nextSubscreenId = SUBSCREEN_NONE;
    return nextSubscreenId;
}

void Subscreen::_TransitionToSubscreen(int toSubscreenId)
{
    this->_nextSubscreenId = toSubscreenId;
}

/* static */ vector<pair<string, string>> Subscreen::_GetRulesPairs(const CardParameters& params)
{
    vector<pair<string, string>> pairs;

    const string on  = GetString("ON");
    const string off = GetString("OFF");
    pairs.push_back(make_pair(GetString("OPEN"),         IsOpenEnabled(params.ruleFlags) ?        on : off));
    pairs.push_back(make_pair(GetString("SAME"),         IsSameEnabled(params.ruleFlags) ?        on : off));
    pairs.push_back(make_pair(GetString("SAME WALL"),    IsSameWallEnabled(params.ruleFlags) ?    on : off));
    pairs.push_back(make_pair(GetString("SUDDEN DEATH"), IsSuddenDeathEnabled(params.ruleFlags) ? on : off));
    pairs.push_back(make_pair(GetString("RANDOM"),       IsRandomEnabled(params.ruleFlags) ?      on : off));
    pairs.push_back(make_pair(GetString("PLUS"),         IsPlusEnabled(params.ruleFlags) ?        on : off));
    pairs.push_back(make_pair(GetString("COMBO"),        IsComboEnabled(params.ruleFlags) ?       on : off));
    pairs.push_back(make_pair(GetString("ELEMENTAL"),    IsElementalEnabled(params.ruleFlags) ?   on : off));

    return pairs;
}

/* static */ float Subscreen::_GetFlyVelocity(float from, float to)
{
    /* Calculate the velocity needed to finish the animation within the constant duration. */
    const float dist           = fabsf(to - from);
    const float sign           = Sign(to - from);
    const float calcedVelocity = dist / CARD_FLY_IN_OUT_DURATION_IN_SECONDS;
    /* Determine the velocity vector got the card's upcoming translations. Choose the greater velocity. */
    return sign * (CARD_FLY_IN_OUT_VELOCITY_IN_PIXELS_PER_SECOND > calcedVelocity ?
           CARD_FLY_IN_OUT_VELOCITY_IN_PIXELS_PER_SECOND : calcedVelocity);
}