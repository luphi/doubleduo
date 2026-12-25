/**
 * @file dev_screen.cpp
 * @brief Implementation of the developer screen.
 */

#include "dev_screen.hpp"

#include <chrono> /* std::chrono::milliseconds */
#include <set> /* std::set */
#include <string> /* std::string */
#include <thread> /* std::this_thread::sleep_for() */

using std::chrono::milliseconds;
using std::set;
using std::string;
using std::this_thread::sleep_for;

#include "raylib.h"

#include "audio.hpp"
#include "card.hpp"
#include "common.hpp"
#include "config.hpp"
#include "constants.hpp"
#include "filesystem.hpp"
#include "globals.hpp"
#include "input.hpp"
#include "locale.hpp"
#include "save.hpp"
#include "screen.hpp"
#include "ui.hpp"

/** @brief Codes identifying the possible controls, or consumers of input events, of the developer screen. */
enum
{
    DEV_CONTROL_MENU = 0, /**< Input is forwarded to the menu. */
    DEV_CONTROL_SPEECH_BUBBLE, /**< Input is forwarded to a speech bubble. */
    DEV_CONTROL_COUNTER, /**< Input is forwarded to a counter. */
    DEV_CONTROL_LOCALIZATIONS /**< Input is forwarded to the localizations menu. */
};

/** @brief Array indices of specific card views. */
enum
{
    CARD_INDEX_RIGHT = 0, /**< Right-most card view. */
    CARD_INDEX_CENTER, /**< Card view between the two others. */
    CARD_INDEX_LEFT /**< Left-most card view. */
};

/** @brief Array of indices of specific input prompts. */
enum
{
    INPUT_PROMPT_INDEX_TOP = 0, /**< Input prompt along the top edge. */
    INPUT_PROMPT_INDEX_CENTER, /**< Input prompt centered in the display rectangle. */
    INPUT_PROMPT_INDEX_BOTTOM, /**< Input prompt along the bottom edge. */
};

DevScreen::DevScreen(void) : Screen()
{
    this->_displayRect = RECTANGLEI_INIT;
    this->_control = DEV_CONTROL_MENU;
    this->_areCardsDrawn = false;
    this->_isCardFlipped = false;
    this->_isCardHighlighted = false;
    this->_cardsDrawTime = 0.0f;
    this->_areInputPromptsDrawn = false;
    this->_inputPromptsDrawTime = 0.0f;
    this->_areHashLabelsDrawn = false;
    this->_hashLabelsDrawTime = 0.0f;
    this->_isSpeechBubbleDrawn = false;
    this->_isCounterDrawn = false;
    this->_jpFont = FONT_INIT;
    this->_isUnicodeDrawn = false;
    this->_unicodeDrawTime = 0.0f;
    this->_unicodeIndex = 0;
    for (int i = 0; i < 4; i++)
        this->_cursorRects[i] = RECTANGLE_INIT;
    this->_areCursorsDrawn = false;
    this->_cursorsDrawTime = 0.0f;
    this->_isLocalizationsMenuDrawn = false;
    this->_isMusicPlaying = false;

    this->_menu.onExit = [this](void) { this->_OnBackClicked(); };
    this->_counter.onSelect = [this](int count) { this->_OnCounterSelect(count); };
    this->_counter.onExit = [this](void) { this->_OnCounterExit(); };
    this->_unicodeLabel.color = MAROON;
    this->_localizationsMenu.onExit = [this](void) { this->_OnLocalizationsBackClicked(); };
}

void DevScreen::Step(void)
{
    if (this->_areCardsDrawn)
    {
        this->_cardsDrawTime += GAME_LOOP_TIME_STEP_IN_SECONDS;

        if (this->_cardsDrawTime >= 1.0f && !this->_isCardFlipped)
        {
            this->_cardViews[CARD_INDEX_LEFT].AnimateFlip();
            this->_isCardFlipped = true;
        }

        if (this->_cardsDrawTime >= 2.0f + CARD_FLIP_ANIMATION_DURATION_IN_SECONDS)
            this->_areCardsDrawn = false;
    }

    if (this->_areInputPromptsDrawn)
    {
        this->_inputPromptsDrawTime += GAME_LOOP_TIME_STEP_IN_SECONDS;
        if (this->_inputPromptsDrawTime >= 3.0f) /* If the input prompts have been drawn for three seconds. */
            this->_areInputPromptsDrawn = false;
    }

    if (this->_areHashLabelsDrawn)
    {
        this->_hashLabelsDrawTime += GAME_LOOP_TIME_STEP_IN_SECONDS;
        if (this->_hashLabelsDrawTime >= 3.0f) /* If the specially-colored labels have been drawn for three seconds. */
            this->_areHashLabelsDrawn = false;
    }

    if (this->_isUnicodeDrawn)
    {
        this->_unicodeDrawTime += GAME_LOOP_TIME_STEP_IN_SECONDS;
        if (this->_unicodeDrawTime >= 3.0f) /* If the Unicode label has been drawn for three seconds. */
            this->_isUnicodeDrawn = false;
    }

    if (this->_areCursorsDrawn)
    {
        this->_cursorsDrawTime += GAME_LOOP_TIME_STEP_IN_SECONDS;
        if (this->_cursorsDrawTime >= 3.0f) /* If the four cursors have been drawn for three seconds. */
            this->_areCursorsDrawn = false;
    }
}

void DevScreen::Respond(const Input& input)
{
    switch (this->_control)
    {
    case DEV_CONTROL_MENU:          (void)this->_menu.Respond(input);              break;
    case DEV_CONTROL_SPEECH_BUBBLE: (void)this->_speechBubble.Respond(input);      break;
    case DEV_CONTROL_COUNTER:       (void)this->_counter.Respond(input);           break;
    case DEV_CONTROL_LOCALIZATIONS: (void)this->_localizationsMenu.Respond(input); break;
    default:
        TraceLog(LOG_WARNING, "DD: Ignoring input due to unrecognized control (%d) in dev screen", this->_control);
    break;
    }
}

void DevScreen::DrawHiRes(void)
{
    DrawRectangleRec(RectangleiToRectangle(this->_displayRect), DARKGRAY);

    this->_emptyLabel.Draw();
    this->_menu.Draw();

    if (this->_areCardsDrawn)
    {
        for (int i = 0; i < 3; i++)
            this->_cardViews[i].Draw();
    }

    if (this->_areInputPromptsDrawn)
    {
        for (int i = 0; i < 3; i++)
            this->_inputPrompts[i].Draw();
    }

    if (this->_areHashLabelsDrawn)
    {
        for (int i = 0; i < 4; i++)
            this->_hashLabels[i].Draw();
    }


    if (this->_isSpeechBubbleDrawn)
        this->_speechBubble.Draw();

    if (this->_isCounterDrawn)
        this->_counter.Draw();

    if (this->_isUnicodeDrawn)
    {
        DrawRectangleRec(RectangleiToRectangle(this->_unicodeLabel.rect), LIGHTGRAY);
        this->_unicodeLabel.Draw();
    }

    if (this->_areCursorsDrawn)
    {
        for (int i = 0; i < 4; i++)
        {
            this->_cursors[i].Draw();
            DrawRectangleRec(this->_cursorRects[i], RED);
        }
    }

    if (this->_isLocalizationsMenuDrawn)
        this->_localizationsMenu.Draw();
}

void DevScreen::Load(void)
{
    this->_menu.Load();
    this->_emptyLabel.Load();
    for (int i = 0; i < 3; i++)
        this->_inputPrompts[i].Load();
    for (int i = 0; i < 4; i++)
        this->_hashLabels[i].Load();
    this->_speechBubble.Load();
    this->_counter.Load();
    this->_unicodeLabel.Load();
    for (int i = 0; i < 4; i++)
        this->_cursors[i].Load();
    this->_localizationsMenu.Load();

    /* Rectangle representing the screen. Unlike the UI rectangle, this matches the screen's aspect ratio. */
    const Rectanglei paddedScreenRect = GetPaddedRecti(gRenderParams.screenRect);

    this->_emptyLabel.Set("INTENTIONALLY EMPTY");
    this->_emptyLabel.Autosize();

    /* Populate the menu with whatever items a developer needs. */
    this->_menu.AddButton("CODEPOINTS", [this](void) { this->_OnCodepointsClicked(); });
    this->_menu.AddButton("OVERWORLD SCREEN", [this](void) { this->_OnOverworldScreenClicked(); });
    this->_menu.AddButton("CARDS SCREEN", [this](void) { this->_OnCardsScreenClicked(); });
    this->_menu.AddButton("TUTORIAL CUTSCENE", [this](void) { this->_OnTutorialCutsceneClicked(); });
    this->_menu.AddButton("WRITE CONFIG", [this](void) { this->_OnWriteConfigClicked(); });
    this->_menu.AddButton("READ SAVE", [this](void) { this->_OnReadSaveClicked(); });
    this->_menu.AddButton("WRITE SAVE", [this](void) { this->_OnWriteSaveClicked(); });
    this->_menu.AddButton("DRAW CARDS", [this](void) { this->_OnDrawCardsClicked(); });
    this->_menu.AddButton("DRAW INPUT PROMPTS", [this](void) { this->_OnDrawInputPromptsClicked(); });
    this->_menu.AddButton("DRAW HASH COLORS", [this](void) { this->_OnDrawHashColorsClicked(); });
    this->_menu.AddButton("DRAW CURSORS", [this](void) { this->_OnDrawCursorsClicked(); });
    this->_menu.AddButton("SPEECH BUBBLE 1", [this](void) { this->_OnSpeechBubbleClicked(0); });
    this->_menu.AddButton("SPEECH BUBBLE 2", [this](void) { this->_OnSpeechBubbleClicked(1); });
    this->_menu.AddButton("SPEECH BUBBLE 3", [this](void) { this->_OnSpeechBubbleClicked(2); });
    this->_menu.AddButton("COUNTER", [this](void) {  this->_OnCounterClicked(); });
    this->_menu.AddButton("UNICODE", [this](void) { this->_OnUnicodeClicked(); });
    this->_menu.AddButton("BACKGROUND DELEGATE", [this](void) { this->_OnBackgroundDelegateClicked(); });
    this->_menu.AddButton("TOGGLE MUSIC", [this](void) { this->_OnToggleMusicClicked(); });
    this->_menu.AddButton("ALERT", [this](void) { this->_OnAlertClicked(); });
    this->_menu.AddButton("BACK", [this](void) { this->_OnBackClicked(); });
    /* Automatically side the menu so that it uses however much width it needs but is constrainted, height-wise, by */
    /* the space available between the screen and the "intentionally empty" label. Then place it in the upper-right. */
    const int maxHeight = gRenderParams.screenRect.height - this->_emptyLabel.rect.height - PADDING_IN_PIXELS;
    this->_menu.Autosize(&maxHeight);
    this->_menu.Move(GetRectRightEdgeXi(paddedScreenRect) - this->_menu.rect.width, GetRectTopEdgeYi(paddedScreenRect));

    this->_emptyLabel.Move(GetRectCenterXi(this->_menu.rect) - (this->_emptyLabel.rect.width / 2),
        GetRectBottomEdgeYi(paddedScreenRect) - this->_emptyLabel.rect.height);

    /* Calculate a region on the left side of the screen for things to be displayed in. This will use basically all */
    /* space not allotted to the menu or padding. */
    this->_displayRect = paddedScreenRect;
    this->_displayRect.width -= this->_menu.rect.width + PADDING_IN_PIXELS;

    /* Position and size the cards. There are three and we want them to be lined up horizontally in the center of the */
    /* padded rect, with padding between them. */
    const int cardWidth  = 2 * CARD_WIDTH_IN_PIXELS;
    const int cardHeight = 2 * CARD_HEIGHT_IN_PIXELS;
    this->_cardViews[CARD_INDEX_CENTER].Resize(cardWidth, cardHeight);
    this->_cardViews[CARD_INDEX_CENTER].Move(GetRectCenterXi(this->_displayRect) - (cardWidth / 2),
        GetRectCenterYi(this->_displayRect) - (cardHeight / 2));
    this->_cardViews[CARD_INDEX_LEFT].Resize(cardWidth, cardHeight);
    this->_cardViews[CARD_INDEX_LEFT].Move(
        this->_cardViews[CARD_INDEX_CENTER].rect.x - cardWidth - (2 * PADDING_IN_PIXELS),
        this->_cardViews[CARD_INDEX_CENTER].rect.y);
    this->_cardViews[CARD_INDEX_RIGHT].Resize(cardWidth, cardHeight);
    this->_cardViews[CARD_INDEX_RIGHT].Move(
        this->_cardViews[CARD_INDEX_CENTER].rect.x + cardWidth + (2 * PADDING_IN_PIXELS),
        this->_cardViews[CARD_INDEX_CENTER].rect.y);
    this->_cardViews[CARD_INDEX_CENTER].isFaceUp = false; /* The center card should be displayed as face down. */

    this->_jpFont = GetFont("ja"); /* Get the Japanese font. We wouldn't have the necessary glyphs without it. */
    /* Configure the Unicode label. It will be much larger than the text it displays in order to test horizontal and */
    /* vertical positioning (of text). */
    this->_unicodeLabel.font = this->_jpFont;
    this->_unicodeLabel.Resize(this->_displayRect.width / 2, this->_displayRect.height / 2);
    this->_unicodeLabel.Move(GetRectCenterXi(this->_displayRect) - (this->_unicodeLabel.rect.width / 2),
        GetRectCenterYi(this->_displayRect) - (this->_unicodeLabel.rect.height / 2));

    /* Configure four cursors such that each points a different direction and evenly space them out. */
    Rectanglei cursorRect =
    {
        /* x: */ 0, /* Will be reassigned in each case of the loop below. */
        /* y: */ 0, /* Will be reassigned in each case of the loop below. */
        /* width: */ 4, /* Four pixels wide. */
        /* height: */ 4 /* Four pixels tall. */
    };
    for (int i = 0; i < 4; i++)
    {
        switch (i)
        {
        case 0: /* Top-left cursor. Points up/north. */
            cursorRect.x = GetRectLeftEdgeXi(this->_displayRect) + (this->_displayRect.width / 4) -
                (cursorRect.width / 2);
            cursorRect.y = GetRectTopEdgeYi(this->_displayRect) + (this->_displayRect.height / 4) -
                (cursorRect.height / 2);
            this->_cursors[i].PointAt(cursorRect, DIRECTION_NORTH);
        break;
        case 1: /* Top-right cursor. Points right/east. */
            cursorRect.x = GetRectRightEdgeXi(this->_displayRect) - (this->_displayRect.width / 4) -
                (cursorRect.width / 2);
            cursorRect.y = GetRectTopEdgeYi(this->_displayRect) + (this->_displayRect.height / 4) -
                (cursorRect.height / 2);
            this->_cursors[i].PointAt(cursorRect, DIRECTION_EAST);
        break;
        case 2: /* Bottom-right cursor. Points down/south. */
            cursorRect.x = GetRectRightEdgeXi(this->_displayRect) - (this->_displayRect.width / 4) -
                (cursorRect.width / 2);
            cursorRect.y = GetRectBottomEdgeYi(this->_displayRect) - (this->_displayRect.height / 4) -
                (cursorRect.height / 2);
            this->_cursors[i].PointAt(cursorRect, DIRECTION_SOUTH);
        break;
        case 3: /* Bottom-left cursor. Points left/west. */
            cursorRect.x = GetRectLeftEdgeXi(this->_displayRect) + (this->_displayRect.width / 4) -
                (cursorRect.width / 2);
            cursorRect.y = GetRectBottomEdgeYi(this->_displayRect) - (this->_displayRect.height / 4) -
                (cursorRect.height / 2);
            this->_cursors[i].PointAt(cursorRect, DIRECTION_WEST);
        break;
        }
        this->_cursorRects[i] = RectangleiToRectangle(cursorRect); /* 'cursorRect' uses ints. Get one with floats. */
    }
}

void DevScreen::Unload(void)
{
    this->_menu.Clear();
    for (int i = 0; i < 3; i++)
        this->_inputPrompts[i].Clear();
    this->_speechBubble.Clear();
}

void DevScreen::Enter(int /* fromScreenId */)
{
    this->_control = DEV_CONTROL_MENU;
    this->_menu.SetFocus(true);
    this->_speechBubble.SetFocus(false);
    this->_localizationsMenu.Clear();
}

void DevScreen::Exit(int /* toScreenId */)
{
    if (this->_isMusicPlaying) /* If the "TOGGLE MUSIC" button was clicked once and music is, therefore, playing. */
        StopMusic();
}

void DevScreen::_OnCodepointsClicked(void)
{
    InitLocale(); /* Reinitialize localization stuff in case a new file was added while this program was running. */
    this->_localizationsMenu.Clear();
    /* Populate the localizations menu that lists the localizations and offers to generat codepoints for them. */
    const set<string> languageTags = GetLanguageTags();
    for (const string& tag : languageTags)
    {
        this->_localizationsMenu.AddButton("GENERATE CODEPOINTS FOR \"" + tag + "\"",
            [this, tag](void) { this->_OnLocalizationTagClicked(tag); });
    }
    this->_localizationsMenu.AddButton(GetString("BACK"), [this](void) { this->_OnLocalizationsBackClicked(); });
    /* Automatically size the menu and center it in the screen. */
    this->_localizationsMenu.Autosize();
    this->_localizationsMenu.Move(GetRectCenterXi(gRenderParams.uiRect) - (this->_localizationsMenu.rect.width / 2),
        GetRectCenterYi(gRenderParams.uiRect) - (this->_localizationsMenu.rect.height / 2));

    this->_control = DEV_CONTROL_LOCALIZATIONS;
    this->_isLocalizationsMenuDrawn = true;
    this->_menu.SetFocus(false);
    this->_localizationsMenu.SetFocus(true);
}

void DevScreen::_OnOverworldScreenClicked(void)
{
    this->_control = DEV_CONTROL_SPEECH_BUBBLE;
    this->_isSpeechBubbleDrawn = true;

    this->_speechBubble.font = gFont;
    this->_speechBubble.onExit = [this](void)
    {
        /* Return control to the menu, focus it, and hide the speech bubble. */
        this->_control = DEV_CONTROL_MENU;
        this->_menu.SetFocus(true);
        this->_speechBubble.SetFocus(false);
        this->_isSpeechBubbleDrawn = false;
    };
    this->_speechBubble.Orient(false); /* Ensure the speech bubble is on the bottom. */
    this->_speechBubble.Clear();
    this->_speechBubble.AddDialogue("Which chapter?");
    this->_speechBubble.AddOption("NEW_GAME", [this](void) { this->_OnOverworldChapterClicked(CHAPTER_NEW_GAME); });
    this->_speechBubble.AddOption("POST_INTRO", [this](void) { this->_OnOverworldChapterClicked(CHAPTER_POST_INTRO); });
    this->_speechBubble.AddOption("GIVEN_INITIAL_DECK",
        [this](void) { this->_OnOverworldChapterClicked(CHAPTER_GIVEN_INITIAL_DECK); });
    this->_speechBubble.AddOption("CLASSROOM_INSTRUCTOR",
        [this](void) { this->_OnOverworldChapterClicked(CHAPTER_BOSS_CLASSROOM_INSTRUCTOR); });
    this->_speechBubble.AddOption("CHEF", [this](void) { this->_OnOverworldChapterClicked(CHAPTER_BOSS_CHEF); });
    this->_speechBubble.AddOption("COMMITTEE_HEAD",
        [this](void) { this->_OnOverworldChapterClicked(CHAPTER_BOSS_COMMITTEE_HEAD); });
    this->_speechBubble.AddOption("RESIDENT_ASSISTANT",
        [this](void) { this->_OnOverworldChapterClicked(CHAPTER_BOSS_RESIDENT_ASSISTANT); });
    this->_speechBubble.AddOption("NURSE", [this](void) { this->_OnOverworldChapterClicked(CHAPTER_BOSS_NURSE); });
    this->_speechBubble.AddOption("LIBRARIAN",
        [this](void) { this->_OnOverworldChapterClicked(CHAPTER_BOSS_LIBRARIAN); });
    this->_speechBubble.AddOption("GATE_GUARD",
        [this](void) { this->_OnOverworldChapterClicked(CHAPTER_BOSS_GATE_GUARD); });
    this->_speechBubble.AddOption("HEADMASTER",
        [this](void) { this->_OnOverworldChapterClicked(CHAPTER_BOSS_HEADMASTER); });
    this->_speechBubble.AddOption("FINISHED", [this](void) { this->_OnOverworldChapterClicked(CHAPTER_FINISHED); });
    this->_menu.SetFocus(false);
    this->_speechBubble.SetFocus(true);
}

void DevScreen::_OnOverworldChapterClicked(int chapter)
{
    /* Determine which main quest chapter was selected and transition to the overworld using that chapter. */
    if (chapter >= CHAPTER_NEW_GAME && chapter <= CHAPTER_FINISHED)
    {
        TraceLog(LOG_DEBUG, "DD: Transitioning to overworld screen with dev flag and chapter %d...", chapter);
        /* Get a save useful for development. This basically just means it's set to the given main quest chapter and */
        /* has a fairly large deck of cards. */
        gSave = Save::GetDevSave(chapter);
        /* Set overworld parameters that place the player in the dev room and that enable the developer menu. */
        gOverworldParams              = OverworldParameters();
        gOverworldParams.isDev        = true; /* Set the developer flag. Enables a menu item in the overworld menu. */
        gOverworldParams.toMapName    = MAP_DEV_NAME; /* Spawn in the dev room. */
        gOverworldParams.toPortalName = PORTAL_SPAWN_NAME;
        this->_TransitionToScreen(SCREEN_OVERWORLD);
    }
    else
        TraceLog(LOG_WARNING, "DD: DevScreen::_OnOverworldChapterClicked called with unrecognized chapter %d", chapter);

    if (this->_speechBubble.onExit) /* Null check. */
        this->_speechBubble.onExit();
}

void DevScreen::_OnCardsScreenClicked(void)
{
    TraceLog(LOG_DEBUG, "DD: Transitioning to cards screen with dev flag...");
    gCardParams       = CardParameters();
    gCardParams.isDev = true; /* Set the developer flag. The cards screen will generate parameters as a result. */
    this->_TransitionToScreen(SCREEN_CARDS);
}

void DevScreen::_OnTutorialCutsceneClicked(void)
{
    TraceLog(LOG_DEBUG, "DD: Transitioning to the cards screen in order to play the tutorial cutscene...");
    gCardParams = GetTutorialCutsceneCardParameters();
    this->_TransitionToScreen(SCREEN_CARDS);
}

void DevScreen::_OnWriteConfigClicked(void)
{
    TraceLog(LOG_DEBUG, "DD: Writing config file...");
    (void)Config::TryWrite(gConfig);
}

void DevScreen::_OnReadSaveClicked(void)
{
    TraceLog(LOG_DEBUG, "DD: Reading save file...");
    InitSaves(); /* Re-read the save files on disk. */
    /* Assign the first save to the global model by iterating through every save file loaded from disk and just */
    /* breaking on the first iteration. */
    for (const Save& save : Save::GetSaves())
    {
        gSave = save;
        break;
    }
}

void DevScreen::_OnWriteSaveClicked(void)
{
    TraceLog(LOG_DEBUG, "DD: Writing save file...");
    (void)Save::TryWrite(gSave, gSave.slot);
}

void DevScreen::_OnDrawCardsClicked(void)
{
    TraceLog(LOG_DEBUG, "DD: Drawing cards...");
    this->_areCardsDrawn     = true;
    this->_isCardFlipped     = false;
    this->_isCardHighlighted = false;
    this->_cardsDrawTime     = 0.0f;

    /* Randomize the left and right cards' ownership and IDs. Leave the center one alone because it's face down. */
    int randomId = GetRandomValue(0, NUM_CARDS - 1);
    this->_cardViews[CARD_INDEX_LEFT].isPlayerOwned = (bool)GetRandomValue(0, 1);
    this->_cardViews[CARD_INDEX_LEFT].SetId(randomId);
    this->_cardViews[CARD_INDEX_RIGHT].isPlayerOwned = (bool)GetRandomValue(0, 1);
    randomId = GetRandomValue(0, NUM_CARDS - 1);
    this->_cardViews[CARD_INDEX_RIGHT].SetId(randomId);
    this->_cardViews[CARD_INDEX_RIGHT].SetModifier((bool)GetRandomValue(0, 1) ? 1 : -1);
    TraceLog(LOG_DEBUG, "DD: Drawing left card with ID %d and right card with ID %d...",
        this->_cardViews[CARD_INDEX_LEFT].id, this->_cardViews[CARD_INDEX_RIGHT].id);
}

void DevScreen::_OnDrawInputPromptsClicked(void)
{
    TraceLog(LOG_DEBUG, "DD: Drawing input prompts...");
    this->_areInputPromptsDrawn = true;
    this->_inputPromptsDrawTime = 0.0f;

    InputPrompt& tPrompt = this->_inputPrompts[INPUT_PROMPT_INDEX_TOP]; /* Alias. */
    tPrompt.Clear();
    tPrompt.Add(INPUT_PROMPT_FLAG_MENU | INPUT_PROMPT_FLAG_CHALLENGE, GetString("CARD LEVELS"));
    tPrompt.Autosize();
    tPrompt.Move(GetRectCenterXi(this->_displayRect) - (tPrompt.rect.width / 2),
        GetRectTopEdgeYi(this->_displayRect) + PADDING_IN_PIXELS);

    InputPrompt& cPrompt = this->_inputPrompts[INPUT_PROMPT_INDEX_CENTER]; /* Alias. */
    cPrompt.Clear();
    cPrompt.Add(INPUT_PROMPT_FLAG_ACTION | INPUT_PROMPT_FLAG_CANCEL, GetString("MOVE"));
    cPrompt.Add(INPUT_PROMPT_FLAG_MENU, GetString("MENU"));
    cPrompt.Autosize();
    cPrompt.Move(GetRectCenterXi(this->_displayRect) - (cPrompt.rect.width / 2),
        GetRectTopEdgeYi(this->_displayRect) + (this->_displayRect.height / 2) - (cPrompt.rect.height / 2));

    InputPrompt& bPrompt = this->_inputPrompts[INPUT_PROMPT_INDEX_BOTTOM]; /* Alias. */
    bPrompt.Clear();
    bPrompt.Add(INPUT_PROMPT_FLAG_UP | INPUT_PROMPT_FLAG_RIGHT | INPUT_PROMPT_FLAG_DOWN | INPUT_PROMPT_FLAG_LEFT,
        GetString("HINT"));
    bPrompt.Autosize();
    bPrompt.Move(GetRectCenterXi(this->_displayRect) - (bPrompt.rect.width / 2),
        GetRectBottomEdgeYi(this->_displayRect) - bPrompt.rect.height - PADDING_IN_PIXELS);
}

void DevScreen::_OnDrawHashColorsClicked(void)
{
    TraceLog(LOG_DEBUG, "DD: Drawing labels with colors derived from hashed strings...");
    this->_areHashLabelsDrawn = true;
    this->_hashLabelsDrawTime = 0.0f;

    this->_hashLabels[0].Set("headmaster");
    this->_hashLabels[0].color = GetColorFromDjb2(this->_hashLabels[0].GetText());
    this->_hashLabels[0].Autosize();
    const Rectanglei& dr = this->_displayRect; /* Alias. */
    this->_hashLabels[0].Move(GetRectLeftEdgeXi(dr) + (dr.width / 4) - (this->_hashLabels[0].rect.width / 2),
        GetRectTopEdgeYi(dr) + (dr.height / 4) - (this->_hashLabels[0].rect.height / 2));

    this->_hashLabels[1].Set("red");
    this->_hashLabels[1].color = GetColorFromDjb2(this->_hashLabels[1].GetText());
    this->_hashLabels[1].Autosize();
    this->_hashLabels[1].Move(GetRectRightEdgeXi(dr) - (dr.width / 4) - (this->_hashLabels[1].rect.width / 2),
        GetRectTopEdgeYi(dr) + (dr.height / 4) - (this->_hashLabels[1].rect.height / 2));

    this->_hashLabels[2].Set("pigtailBoy");
    this->_hashLabels[2].color = GetColorFromDjb2(this->_hashLabels[2].GetText());
    this->_hashLabels[2].Autosize();
    this->_hashLabels[2].Move(GetRectLeftEdgeXi(dr) + (dr.width / 4) - (this->_hashLabels[2].rect.width / 2),
        GetRectBottomEdgeYi(dr) - (dr.height / 4) - (this->_hashLabels[2].rect.height / 2));

    this->_hashLabels[3].Set("pigtailGirl");
    this->_hashLabels[3].color = GetColorFromDjb2(this->_hashLabels[3].GetText());
    this->_hashLabels[3].Autosize();
    this->_hashLabels[3].Move(GetRectRightEdgeXi(dr) - (dr.width / 4) - (this->_hashLabels[3].rect.width / 2),
        GetRectBottomEdgeYi(dr) - (dr.height / 4) - (this->_hashLabels[3].rect.height / 2));
}

void DevScreen::_OnDrawCursorsClicked(void)
{
    this->_areCursorsDrawn = true;
    this->_cursorsDrawTime = 0.0f;
}

void DevScreen::_OnSpeechBubbleClicked(int id)
{
    this->_control = DEV_CONTROL_SPEECH_BUBBLE;
    this->_isSpeechBubbleDrawn = true;

    this->_speechBubble.Clear();
    bool isExitAllowed = true;
    switch (id)
    {
    case 0:
        TraceLog(LOG_DEBUG, "DD: Displaying English speech bubble...");
        this->_speechBubble.font = gFont;
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue("This is the first dialogue.");
        this->_speechBubble.AddDialogue("Second dialogue.");
        this->_speechBubble.AddDialogue("Here's an especially long third dialogue to test wrapping thereby creating "
                "additional labels. In contrast to speech bubble 2, this one is delimited with spaces.");
    break;
    case 1:
        TraceLog(LOG_DEBUG, "DD: Displaying Japanese speech bubble...");
        this->_speechBubble.font = this->_jpFont;
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue(u8"古くから、12世紀以降の武家社会の中で武芸十八般と言われた武士の合戦時の技芸である武"
                u8"芸が成立し、戦国時代が終わって江戸時代にその中から武術の一つとして柔術が発展した。");
    break;
    case 2:
        TraceLog(LOG_DEBUG, "DD: Displaying speech bubble with options...");
        this->_speechBubble.font = gFont;
        this->_speechBubble.Clear();
        this->_speechBubble.AddDialogue("This first page should not display the options.");
        this->_speechBubble.AddDialogue("This second page _should_ display the options.");
        this->_speechBubble.AddOption("FIRST", [this](void)
        {
            TraceLog(LOG_DEBUG, "DD: Selected speech bubble option \"FIRST\"");
            this->_OnSpeechBubbleExit();
        });
        this->_speechBubble.AddOption("SECOND", [this](void)
        {
            TraceLog(LOG_DEBUG, "DD: Selected speech bubble option \"SECOND\"");
            this->_OnSpeechBubbleExit();
        });
        this->_speechBubble.AddOption("THIRD", [this](void)
        {
            TraceLog(LOG_DEBUG, "DD: Selected speech bubble option \"THIRD\"");
            this->_OnSpeechBubbleExit();
        });
        isExitAllowed = false; /* Prevent the cancel button from calling 'onExit'. */
    break;
    }
    this->_speechBubble.Orient((bool)GetRandomValue(0, 1), &(this->_displayRect));
    this->_menu.SetFocus(false);
    this->_speechBubble.SetFocus(true);
    this->_speechBubble.onExit = [this, isExitAllowed](void)
    {
        if (isExitAllowed)
            this->_OnSpeechBubbleExit();
        else
            TraceLog(LOG_DEBUG, "DD: Denied speech bubble exit");
    };
}

void DevScreen::_OnSpeechBubbleExit(void)
{
    TraceLog(LOG_DEBUG, "DD: Speech bubble exited");
    this->_control = DEV_CONTROL_MENU;
    this->_isSpeechBubbleDrawn = false;
    this->_menu.SetFocus(true);
    this->_speechBubble.SetFocus(false);
}

void DevScreen::_OnCounterClicked(void)
{
    this->_control = DEV_CONTROL_COUNTER;
    this->_isCounterDrawn = true;
    this->_counter.Reset();
    this->_counter.SetRange(0, GetRandomValue(5, 10));
    this->_counter.Autosize();
    this->_counter.Move(GetRectCenterXi(this->_displayRect) - (this->_counter.rect.width  / 2),
        GetRectCenterYi(this->_displayRect) - (this->_counter.rect.height / 2));
    this->_menu.SetFocus(false);
    this->_counter.SetFocus(true);
}

void DevScreen::_OnCounterSelect(int count)
{
    TraceLog(LOG_DEBUG, "DD: Counter done with count %d", count);
}

void DevScreen::_OnCounterExit(void)
{
    TraceLog(LOG_DEBUG, "DD: Couner exited");
    this->_control = DEV_CONTROL_MENU;
    this->_isCounterDrawn = false;
    this->_menu.SetFocus(true);
    this->_counter.SetFocus(false);
}

void DevScreen::_OnUnicodeClicked(void)
{
    this->_isUnicodeDrawn = true;
    this->_unicodeDrawTime = 0.0f;
    switch (this->_unicodeIndex)
    {
    case 0:
    default:
        /* Romaji using glyphs common to ASCII. */
        this->_unicodeLabel.Set("tsuzuku");
        this->_unicodeLabel.hAlignment = H_ALIGNMENT_LEFT;
        this->_unicodeLabel.vAlignment = V_ALIGNMENT_TOP;
    break;
    case 1:
        /* Hiragana requiring Japanese glyphs and explicitly encoded as UTF-8. */
        this->_unicodeLabel.Set(u8"つづく");
        this->_unicodeLabel.hAlignment = H_ALIGNMENT_RIGHT;
        this->_unicodeLabel.vAlignment = V_ALIGNMENT_BOTTOM;
    break;
    case 2:
        /* This one will be loaded from a (UTF-8) file on disk and retrieved with the localization utility. */
        this->_unicodeLabel.Set(GetString("ja", "DEV MENU"));
        this->_unicodeLabel.hAlignment = H_ALIGNMENT_CENTER;
        this->_unicodeLabel.vAlignment = V_ALIGNMENT_CENTER;
    break;
    case 3:
        /* Kanji requiring some additional Japanese glyphs. */
        this->_unicodeLabel.Set(u8"柔道");
        this->_unicodeLabel.hAlignment = H_ALIGNMENT_CENTER;
        this->_unicodeLabel.vAlignment = V_ALIGNMENT_CENTER;
    break;
    }

    this->_unicodeIndex += 1;
    if (this->_unicodeIndex < 0 || this->_unicodeIndex > 3)
        this->_unicodeIndex = 0;
}

void DevScreen::_OnBackgroundDelegateClicked(void)
{
    double time = GetTime(); /* Time elapsed since InitWindow(). */
    QueueForBackgroundThread([time](void)
    {
        TraceLog(LOG_DEBUG, "DD: Executing on the background thread...");
        sleep_for(milliseconds(1000));
        TraceLog(LOG_DEBUG, "DD: ...done executing in the background thread...");

        QueueForMainThread([time](void)
        {
            TraceLog(LOG_DEBUG, "DD: Executing on foreground thread [%g]", GetTime() - time);
        });
    });
}

void DevScreen::_OnToggleMusicClicked(void)
{
    if (this->_isMusicPlaying)
    {
        TraceLog(LOG_DEBUG, "DD: Stopping music");
        StopMusic();
    }
    else
    {
        const string musicFileName = "Amethyst 1.ogg";
        TraceLog(LOG_DEBUG, "DD: Playing music \"%s\"", musicFileName.c_str());
        PlayMusic(musicFileName.c_str());
    }

    this->_isMusicPlaying = !this->_isMusicPlaying;
}

void DevScreen::_OnAlertClicked(void)
{
    const std::string alert1 = "THIS IS AN ALERT MESSAGE. AFTER DISMISSING THIS ALERT, A SECOND WILL BE SHOWN.";
    const std::string alert2 = "THIS IS A SECOND ALERT MESSAGE. THE SCREEN WILL NOW TRANSITION BACK TO THE MAIN MENU.";
    TraceLog(LOG_DEBUG, "DD: Displaying \"%s\" and \"%s\" in an alert dialog", alert1.c_str(), alert2.c_str());
    Alert(alert1);
    Alert(alert2, [this](void) { this->_TransitionToScreen(SCREEN_MAIN_MENU); });
}

void DevScreen::_OnBackClicked(void)
{
    this->_TransitionToScreen(SCREEN_MAIN_MENU);
}

void DevScreen::_OnLocalizationTagClicked(const string& tag)
{
    QueueForBackgroundThread([tag](void)
    {
        const set<int> codepoints = GetCodepointsSet(tag);
        const string path = PathAppend(GetLocaleDirectory(), tag + "_codepoints.txt");
        string line = "\xEF\xBB\xBF"; /* Prepend the UTF-8 BOM to explicitly mark the file as UTF-8. */

        for (int codepoint : codepoints) /* Iterate through each codepoint. */
        {
            if (codepoint == ' ' || codepoint == '\t') /* If one of the common whitespaces. */
                continue; /* Skip it. raylib similarly skips these two in its draw functions. */

            /* Encode the codepoint as UTF-8. (The codepoint is the unencoded number whereas the resulting file */
            /* is expected to use some form of text encoding with UTF-8 being de facto.) */
            int length = 0; /* Output parameter. */
            const char* encoded = CodepointToUTF8(codepoint, &length);
            if (encoded) /* Null check. */
            {
                /* These codepoints should ultimately go in a JSON document. To allow someone to copy and paste them */
                /* without needing to know JSON's syntax, we'll escape specific characters. */
                if (codepoint == '"' || codepoint == '\\') /* If the character needs to be escaped. */
                    line += "\\"; /* Place a backslash before the character to escape it. */

                line += encoded; /* Append it to the string. */
            }
        }

        if (SaveFileText(path.c_str(), line.c_str())) /* If the line was successfully written to a file. */
        {
            TraceLog(LOG_INFO, "Wrote %d codepoint(s) to \"%s\"", (int)codepoints.size(), path.c_str());
            Alert(GetString("WROTE CODEPOINTS TO: ") + "\"" + path + "\"");
        }
        else /* If writing the line to disk failed. */
        {
            TraceLog(LOG_ERROR, "DD: Generated %d codepoint(s) but failed to write them to \"%s\"",
                (int)codepoints.size(), path.c_str());
            Alert(GetString("FAILED TO WRITE CODEPOINTS. UNABLE TO SAVE TO FILE: ") + "\"" + path + "\"");
        }
    });
}

void DevScreen::_OnLocalizationsBackClicked(void)
{
    this->_control = DEV_CONTROL_MENU;
    this->_isLocalizationsMenuDrawn = false;
    this->_menu.SetFocus(true);
    this->_localizationsMenu.SetFocus(false);
}
