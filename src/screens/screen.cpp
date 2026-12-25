/**
 * @file screen.cpp
 * @brief Base, common implementation of the abstract screen class.
 */

#include "screen.hpp"

#include "input.hpp"

Screen::Screen(void)
{
    this->_nextScreenId = SCREEN_NONE;
}

Screen::~Screen(void)
{
}

void Screen::Step(void)
{
}

void Screen::Respond(const Input& /* input */)
{
}

void Screen::DrawLoRes(void)
{
}

void Screen::DrawHiRes(void)
{
}

void Screen::Load(void)
{
}

void Screen::Unload(void)
{
}

void Screen::Enter(int /* fromScreenId */)
{
}

void Screen::Exit(int /* toScreenId */)
{
}

int Screen::GetTransition(void)
{
    const int nextScreenId = this->_nextScreenId;
    this->_nextScreenId = SCREEN_NONE;
    return nextScreenId;
}

void Screen::_TransitionToScreen(int toScreenId)
{
    this->_nextScreenId = toScreenId;
}
