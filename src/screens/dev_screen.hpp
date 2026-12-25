/**
 * @file dev_screen.hpp
 * @brief Declaration of the developer screen.
 */

#ifndef _DEV_SCREEN_HPP_
#define _DEV_SCREEN_HPP_

#include <string> /* std::string */

using std::string;

#include "raylib.h"

#include "card.hpp"
#include "character.hpp"
#include "config.hpp"
#include "cutscene.hpp"
#include "input.hpp"
#include "screen.hpp"
#include "ui.hpp"

/** @brief Developer screen intended for running tests of parts of this program that are in-development. */
class DevScreen : public Screen
{
public:
    /** @brief Default constructor. */
    DevScreen(void);

    /** @copydoc Screen::Step() */
    void Step(void) override;

    /** @copydoc Screen::Respond(Input) */
    void Respond(const Input& input) override;

    /** @copydoc Screen::DrawHiRes() */
    void DrawHiRes(void) override;

    /** @copydoc Screen::Load() */
    void Load(void) override;

    /** @copydoc Screen::Unload() */
    void Unload(void) override;

    /** @copydoc Screen::Enter(int) */
    void Enter(int fromScreenId) override;

    /** @copydoc Screen::Exit(int) */
    void Exit(int toScreenId) override;

private:
    Rectanglei _displayRect; /**< Empty area dedicated to drawing various things. */
    int _control; /**< Code indicating which control is active: menu, speech bubble, etc. */
    Menu _menu; /**< Standard menu. Tests overflow due to excessive items and height constraining. */
    Label _emptyLabel; /**< Displayed below the menu. */

    CardView _cardViews[3]; /**< Randomized card view that, hopefully, encompass every possible drawing combination. */
    bool _areCardsDrawn; /**< `true` if the card view configured during Load() should be drawn. */
    bool _isCardFlipped; /**< `true` if the left card's flip animation has been triggered. */
    bool _isCardHighlighted; /**< `true` if the right card's highlight animation has been triggered. */
    float _cardsDrawTime; /**< The time that the card views have been drawn. */

    InputPrompt _inputPrompts[3]; /**< Input prompts used to display many (all?) input prompt icons */
    bool _areInputPromptsDrawn; /**< `true` if the input prompts should be drawn. */
    float _inputPromptsDrawTime; /**< The time that the input prompt have been drawn. */

    Label _hashLabels[4]; /**< Colored labels used to test the djb2 implementation. */
    bool _areHashLabelsDrawn; /**< `true` if the hash labels should be drawn. */
    float _hashLabelsDrawTime; /**< The time that the hash labels have been drawn. */

    SpeechBubble _speechBubble; /**< Speech bubble used to show/ask various things. */
    bool _isSpeechBubbleDrawn; /**< `true` if the speech bubble should be drawn. */

    Counter _counter; /**< Counter widget with arbitrary limits. */
    bool _isCounterDrawn; /**< `true` if the counter should be drawn. */

    Font _jpFont; /**< Font capable of displaying Japanese glyphs, may or may not be the default font. */
    Label _unicodeLabel; /**< A label containing Japanese text, requires a font with Japanese glyphs. */
    bool _isUnicodeDrawn; /**< `true` if the Unicode label should be drawn. */
    float _unicodeDrawTime; /**< The time that the Unicode label has been drawn. */
    int _unicodeIndex; /**< Cyclical index number that determines which Unicode string to be made into a label. */

    Cursor _cursors[4]; /**< Four cursors pointing in the first cardinal directions. */
    Rectangle _cursorRects[4]; /**< Rectangles for the cursors to point at. */
    bool _areCursorsDrawn; /**< `true` if the cursors and their pointed-at rectangles should be drawn. */
    float _cursorsDrawTime; /**< The time that the cursors have been drawn. */

    Menu _localizationsMenu; /**< Secondary menu that lists the known localizations (see locale.hpp) and offers to
                                  generate a list of codepoints for them. Meant to help localize to new languages. */
    bool _isLocalizationsMenuDrawn; /**< `true` if the localization menu should be drawn. */

    bool _isMusicPlaying; /**< `true` if music was toggled on, `false` if it's off. */

    void _OnCodepointsClicked(void);
    void _OnOverworldScreenClicked(void);
    void _OnOverworldChapterClicked(int chapter);
    void _OnCardsScreenClicked(void);
    void _OnTutorialCutsceneClicked(void);
    void _OnWriteConfigClicked(void);
    void _OnReadSaveClicked(void);
    void _OnWriteSaveClicked(void);
    void _OnDrawCardsClicked(void);
    void _OnDrawInputPromptsClicked(void);
    void _OnDrawHashColorsClicked(void);
    void _OnDrawCursorsClicked(void);
    void _OnSpeechBubbleClicked(int id);
    void _OnSpeechBubbleExit(void);
    void _OnCounterClicked(void);
    void _OnCounterSelect(int count);
    void _OnCounterExit(void);
    void _OnUnicodeClicked(void);
    void _OnBackgroundDelegateClicked(void);
    void _OnToggleMusicClicked(void);
    void _OnAlertClicked(void);
    void _OnBackClicked(void);
    void _OnLocalizationTagClicked(const string& tag);
    void _OnLocalizationsBackClicked(void);
};

#endif /* _DEV_SCREEN_HPP_ */
