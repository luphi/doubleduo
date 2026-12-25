/**
 * @file card.hpp
 * @brief Declaration of card models, views, and functions for performing card game logic.
 */

#ifndef _CARD_HPP_
#define _CARD_HPP_

#include <set> /* std::set */
#include <string> /* std::string */
#include <vector> /* std::vector */

using std::set;
using std::string;
using std::vector;

#include "raylib.h"

#include "common.hpp"
#include "constants.hpp"
#include "input.hpp"
#include "save.hpp"
#include "ui.hpp"

/** @brief Possible elements for cards and slots on the board, including a "none" element. */
enum
{
    CARD_ELEMENT_NONE = 0, /**< Lack of an element. */
    CARD_ELEMENT_EARTH, /**< Earth element. */
    CARD_ELEMENT_FIRE, /**< Fire element. */
    CARD_ELEMENT_WATER, /**< Water element. */
    CARD_ELEMENT_POISON, /**< Poison element. */
    CARD_ELEMENT_HOLY, /**< Holy element. */
    CARD_ELEMENT_LIGHTNING, /**< Lightning element. */
    CARD_ELEMENT_WIND, /**< Wind element. */
    CARD_ELEMENT_ICE, /**< Ice element. */
    CARD_ELEMENT_LENGTH /**< Not an element. Indicates the length of this enumeration of elements. */
};

/**
 * @brief Bit flags for rules that affect card games. Rules can be enabled in any combination and have varying effects.
 */
enum
{
    CARD_RULE_BIT_FLAG_NONE = 0, /**< No flags, no rules. */
    CARD_RULE_BIT_FLAG_OPEN = 1 << 0, /**< Open rule bit flag. */
    CARD_RULE_BIT_FLAG_SAME = 1 << 1, /**< Same rule bit flag. */
    CARD_RULE_BIT_FLAG_SAME_WALL = 1 << 2, /**< Same Wall rule bit flag. */
    CARD_RULE_BIT_FLAG_SUDDEN_DEATH = 1 << 3, /**< Sudden Death rule big flag. */
    CARD_RULE_BIT_FLAG_RANDOM = 1 << 4, /**< Random rule bit flag. */
    CARD_RULE_BIT_FLAG_PLUS = 1 << 5, /**< Plus rule bit flag. */
    CARD_RULE_BIT_FLAG_COMBO = 1 << 6, /**< Combo rule bit flag. */
    CARD_RULE_BIT_FLAG_ELEMENTAL = 1 << 7 /**< Elemental rule bit flag. */
};

/** @brief Difficulty levels. Determines the simulated intelligence of the opponent. */
enum
{
    CARD_DIFFICULTY_VIZZINI = 0, /**< Lowest difficulty. Inconceivably dumb. Chooses the worst move. */
    CARD_DIFFICULTY_TESLA, /**< Middle difficulty. Random. Sometimes brilliant, sometimes insane. */
    CARD_DIFFICULTY_EULER /**< Highest difficulty. Impossibly smart. Chooses the best possible move. */
};

/** @brief Object returned by the board when a card is played with the changes in the player's and opponent's scores. */
typedef struct
{
    int playerScoreDelta; /**< The change in the player's score for this turn. */
    int opponentScoreDelta; /**< The change in the opponent's score for this turn. */
    vector<set<Vector2i>> flippedSlots; /**< Ordered list of slots that were flipped this turn. */
} CardResult;
#define CARDRESULT_INIT {/* playerScoreDelta: */ 0, /* opponentScoreDelta: */ 0, /* flippedSlots: */ {}}

/** @brief Load card graphics. To be called when the program is starting up. Requires an OpenGL context. */
extern void LoadCards(void);

/** @brief Unload card graphics. To be called when the program is shutting down. Requires an OpenGL context. */
extern void UnloadCards(void);

/**
 * @brief Determine if the given card ID identifies a card.
 * @param id A card ID.
 * @return `true` if the ID is valid, `false` otherwise.
 */
extern bool IsValidCardId(int id);

/**
 * @brief Determine if a card ID represents a one-of-a-kind card.
 *
 * @details Determine if the given ID identifies a card that should only have one copy game-wide. Note that this
 * function does not perform any validity check.
 * 
 * @param id A card ID.
 * @return `true` if the ID is of for which at most one copy should exist, `false` if multiple copies are allowed.
 */
extern bool IsUniqueCardId(int id);

/**
 * @brief Determines if the open card game rule is on (`true`) or off (`false`).
 * @param ruleFlags Integer assigned with zero or more card rule bit flags.
 * @return `true` if open is enabled, `false` if disabled.
 */
extern bool IsOpenEnabled(int ruleFlags);

/**
 * @brief Determines if the same card game rule is on (`true`) or off (`false`).
 * @param ruleFlags Integer assigned with zero or more card rule bit flags.
 * @return `true` if same is enabled, `false` if disabled.
 */
extern bool IsSameEnabled(int ruleFlags);

/**
 * @brief Determines if the same wall card game rule is on (`true`) or off (`false`).
 * @param ruleFlags Integer assigned with zero or more card rule bit flags.
 * @return `true` if same wall is enabled, `false` if disabled.
 */
extern bool IsSameWallEnabled(int ruleFlags);

/**
 * @brief Determines if the sudden death card game rule is on (`true`) or off (`false`).
 * @param ruleFlags Integer assigned with zero or more card rule bit flags.
 * @return `true` if sudden death is enabled, `false` if disabled.
 */
extern bool IsSuddenDeathEnabled(int ruleFlags);

/**
 * @brief Determines if the random card game rule is on (`true`) or off (`false`).
 * @param ruleFlags Integer assigned with zero or more card rule bit flags.
 * @return `true` if random is enabled, `false` if disabled.
 */
extern bool IsRandomEnabled(int ruleFlags);

/**
 * @brief Determines if the plus card game rule is on (`true`) or off (`false`).
 * @param ruleFlags Integer assigned with zero or more card rule bit flags.
 * @return `true` if plus is enabled, `false` if disabled.
 */
extern bool IsPlusEnabled(int ruleFlags);

/**
 * @brief Determines if the combo card game rule is on (`true`) or off (`false`).
 * @param ruleFlags Integer assigned with zero or more card rule bit flags.
 * @return `true` if combo is enabled, `false` if disabled.
 */
extern bool IsComboEnabled(int ruleFlags);

/**
 * @brief Determines if the elemental card game rule is on (`true`) or off (`false`).
 * @param ruleFlags Integer assigned with zero or more card rule bit flags.
 * @return `true` if elemental is enabled, `false` if disabled.
 */
extern bool IsElementalEnabled(int ruleFlags);

/**
 * @brief Model of a single card.
 *
 * @details Models an instance of an individual card. Most properties are determined by the card's ID (level, ranks,
 * element) but the owner of the card is not.
 */
class Card
{
public:
    int id; /**< ID of the card. Cards with the same ID have the same level, ranks, and element. */
    int level; /**< Level of the card where one is lowest, ten is highest, and higher is better. */
    int ranks[4]; /**< The south-, east-, north-, and west-facing values, in that order. */
    int element; /**< Elemental affinity that may raise or lower ranks by one depending on the board. */
    bool isPlayerOwned; /**< When `true`, the player owns the card. When false, the opponent does. */

    /** @brief Default constructor. Constructs an invalid card. */
    Card(void);

    /**
     * @brief Parameterized and primary constructor.
     * @param id ID of the card to be constructed.
     */
    Card(int id);

    /**
     * @brief Apply values derived from the given card ID. This includes level, the four ranks, and element.
     * @param id A valid card ID.
     */
    virtual void SetId(int id);
};

/** @brief Model of a group of five cards usable during a card game. */
class CardHand
{
public:
    bool isPlayerOwned; /**< When `true`, the player owns the card. When `false`, the opponent does. */
    unsigned int numCards; /**< Number of cards remaining in the hand. Up to five. */
    Card cards[5]; /**< Cards in available to be played. A card with an invalid ID means the slot is empty. */

    /** @brief Default constructor. Constructs a hand with only invalid cards. */
    CardHand(void);

    /**
     * @brief Resets the hand to an initial state.
     * @param isPlayerOwned `true` if this is the hand of belonging to the player, `false` if the opponent's.
     * @param id1 ID of the first card in the hand.
     * @param id2 ID of the second card in the hand.
     * @param id3 ID of the third card in the hand.
     * @param id4 ID of the fourth card in the hand.
     * @param id5 ID of the fifth card in the hand.
     */
    virtual void Reset(bool isPlayerOwned, int id1, int id2, int id3, int id4, int id5);

    /**
     * @brief Determine if an index is currently filled/occupied.
     *
     * @details Determine if the given index in the [0, 4] range is currently occupied by a card. For out-of-bounds
     * indices, this returns `false`.
     *
     * @param slot An index in the hand.
     * @return `true` if the index is in-bounds and occupied by a card, `false` otherwise.
     */
    bool IsIndexOccupied(int index) const;

    /**
     * @brief Get a copy of the card at the given index. May fail.
     *
     * @details Try to get, but do not remove, the card at the given index from this hand and assign its values to the
     * Card instance at the given pointer, if not null.
     *
     * @param index An index, 0 to 4, in the hand from which to get a card.
     * @param[out] outCardPtr Pointer to a Card to be assigned with a copy of the card model, if found.
     * @return `true` if the card at the given index and was retrieved, `false` if retrieval failed for any reason.
     */
    bool TryGetAt(int index, Card* outCardPtr) const;

    /**
     * @brief Remove the card at the given index and get a copy. May fail.
     *
     * @details Try to remove the card at the given index from this hand and assign its values to the Card instance at
     * the given pointer, if not null.
     *
     * @param index An index, 0 to 4, in the hand from which to remove a card.
     * @param[out] outCardPtr Pointer to a Card to be assigned with a copy of the card model removed, if removed.
     * @return `true` if the card at the given index and was removed, `false` if removal failed for any reason.
     */
    bool TryRemoveAt(int index, Card* outCardPtr);
};

/**
 * @brief Model of the 3x3 board cards are placed on. Manages the logic for applying rules and flipping cards.
 *
 * @details Card board, not cardboard. A 3x3 array of slots for cards to be placed in. A card added to a slot has its
 * ranks, its four values, compared to those of cards in adjacent slots potentially leading to those adjacent cards
 * being taken by the owner of the added card. Slots are organized like:
 *      |     |     
 *  0,0 | 1,0 | 2,0 
 *      |     |     
 * -----------------
 *      |     |     
 *  0,1 | 1,1 | 2,1 
 *      |     |     
 * -----------------
 *      |     |     
 *  0,2 | 1,2 | 2,2 
 *      |     |     
 */
class CardBoard
{
public:
    Card cards[3][3]; /**< 2D array of cards that act as slots where cards are or may be placed. */
    int elements[3][3]; /**< 2D array of elements, or lack thereof, whose indices correspond with those of 'cards'. */
    unsigned int numCards; /**< Number of cards placed on the board. Up to nine. */

    /** @brief Default constructor. Constructs an empty board. */
    CardBoard(void);

    /**
     * @brief Determine if a slot is currently empty/unoccupied.
     *
     * @details Determine if the given slot (column and row) is both a valid slot in the board and currently unoccupied
     * by a card. For out-of-bounds slots, this returns `false`.
     *
     * @param slot A slot in the board.
     * @return `true` if the slot is in-bounds and unoccupied, `false` otherwise.
     */
    bool IsSlotEmpty(const Vector2i& slot) const;

    /**
     * @brief Determine if a slot is currently filled/occupied.
     *
     * @details Determine if the given slot (column and row) is currently occupied by a card. For out-of-bounds slots,
     * this returns `false`.
     *
     * @param slot A slot in the board.
     * @return `true` if the slot is in-bounds and occupied by a card, `false` otherwise.
     */
    bool IsSlotOccupied(const Vector2i& slot) const;

    /**
     * @brief Play a card. This places it on the board and may flip adjacent cards. May fail.
     *
     * @details Add a card to the board and apply the various rules to adjacent cards, potentially resulting in them
     * being taken by the owner of the card being played. If the combo rule is applied, this repeats for every card
     * flipped.
     *
     * @param card The card being played. Added to the board.
     * @param slot The slot (column and row) in the board at which the card is being played.
     * @param[out] outResultPtr Object containing the results of the play. Includes the changes to player and opponent
     *                          scores and a collection of slots whose cards were flipped.
     * @return `true` if the card was successfully played on this board, `false` otherwise.
     */
    virtual bool TryPlayCard(const Card& card, const Vector2i& slot, CardResult* outResultPtr);

    /**
     * @brief Remove all cards from the board and assign elements to slots.
     * @param e00 Element of the top-left slot, (0, 0).
     * @param e10 Element of the top-center slot, (1, 0).
     * @param e20 Element of the top-right slot, (2, 0).
     * @param e01 Element of the center-left slot, (0, 1).
     * @param e11 Element of the center slot, (1, 1).
     * @param e21 Element of the center-right slot, (2, 1).
     * @param e02 Element of the bottom-left slot, (0, 2).
     * @param e12 Element of the bottom-center slot, (1, 2).
     * @param e22 Element of the bottom-right slot, (2, 2).
     */
    virtual void Reset(int e00, int e10, int e20, int e01, int e11, int e21, int e02, int e12, int e22);

private:
    /**
     * @brief Apply a card play. Assumes the card has been added to the board at the given slot. May fail.
     *
     * @details Applies the various rules to adjacent cards for a card previously added to the board at the given slot
     * in a sort- of dry run. The board is not modified but the would-be results of the play are output.
     *
     * @param board A copy of the board in which the card is being played.
     * @param slot The slot (column and row) in the board at which the card is being played.
     * @param[out] outResultPtr An object with the results of playing this card: differences in score and a list of
     * cards flipped.
     * @return `true` if the card was successfully played in the given board, `false` otherwise.
     */
    static bool _TryPlayCard(const CardBoard& board, const Vector2i& slot, CardResult* outResultPtr);

    /**
     * @brief Apply the mandatory "bigger number wins" rank rule.
     * @param board A copy of the board in which the card is being played.
     * @param slot The slot (column and row) in the board at which the card is being played.
     * @param[out] outBoardPtr An updated copy of the passed board with the played card and other cards flipped as a
     * result of the rank rule.
     * @return `true` if the rank rule was successfully applied, `false` otherwise.
     */
    static bool _TryApplyRankRule(CardBoard board, const Vector2i& slot, CardBoard* outBoardPtr);

    /**
     * @brief Apply the plus, same, and/or same wall rules.
     * @param board A copy of the board in which the card is being played.
     * @param slot The slot (column and row) in the board at which the card is being played.
     * @param[out] outBoardPtr An updated copy of the passed board with the played card and other cards flipped as a
     * result of the plus, same, or same wall rules.
     * @return `true` if the rules were successfully applied, `false` otherwise.
     */
    static bool _TryApplyPlusOrSameOrSameWallRules(CardBoard board, const Vector2i& slot, CardBoard* outBoardPtr);
};

/** @brief Visual representation of a card. */
class CardView : public Card
{
public:
    bool isFaceUp; /**< When `true`, the card's front side with ranks is shown. When `false`, the back shows. */
    bool isAnimating; /**< `true` if the view is currently animating something. Lowered when an animation finishes. */
    int modifier; /**< -1, 0, or +1. This is used when elements match or clash. */
    Rectangle rect; /**< Destination range. The card as drawn is actually kept to a constant aspect ratio inside. */

    /** @brief Default constructor. */
    CardView(void);

    /**
     * @brief Parameterized constructor.
     * @param id ID of the card to be constructed.
     */
    CardView(int id);

    /** @brief Renders the card to the screen or other surface. */
    void Draw(void);

    /**
     * @brief Positions the card with its top-left corner being the given X and Y components.
     * @param x The X-axis, horizontal component of the position.
     * @param y The Y-axis, vertical component of the position.
     */
    void Move(float x, float y);

    /**
     * @brief Repositions the card by moving it by an amount equal to the given X and Y deltas.
     * @param dx The X-axis, horizontal delta.
     * @param dy The Y-axis, veritcal delta.
     */
    void Translate(float dx, float dy);

    /**
     * @brief Sizes the card with integer scaling up to the given dimensions.
     *
     * @details Changes the dimensions of the view to the given values. This applies to the outer bounding box. The card
     * inside this view's bounds is integer scaled such that the width and height of the actual card in the view is 2x,
     * 3x, 4x, etc. the dimensions of the native ones.
     *
     * @param width The X-axis, horizontal dimension.
     * @param height The Y-axis, vertical dimension.
     */
    void Resize(float width, float height);

    /** @copydoc Card::SetId(int) */
    void SetId(int id) override;

    /**
     * @brief Sets the rank modifier and visually shows the increase or decrease to ranks.
     *
     * @details Sets the rank modifier that results from elements of board slots and shows an icon in the corner of the
     * card if the modifier is not zero. The modifier is clamped to the [-1, 1] range.
     *
     * @param modifier The cards new modifier. Should be -1, 0, or 1.
     */
    void SetModifier(int modifier);

    /**
     * @brief Begin a flip animation and apply a change in ownership.
     *
     * @details Animate, and apply, the card's change in ownership by showing a quick series of flashes. This function
     * begins the animation and sets 'isAnimating' to `true`. 'isAnimating' will be set to `false` when the animation
     * has finished.
     */
    void AnimateFlip(void);

private:
    bool _isDrawn; /**< Flag determing if the view is drawn. `true` to draw, `false` to hide. */
    Rectangle _innerRect; /**< Inner rectangle with a constant aspect ratio. The true rectangle the view is drawn to. */
    Rectangle _sourceRect; /**< Region from within the texture containing all cards to be drawn. */
    Rectangle _elementDestRect; /**< Rectangle the element icon, if any, is drawn to. */
    Rectangle _elementSourceRect; /**< Region from within the texture containing all elements to draw. */
    Rectangle _modifierDestRect; /**< Rectangle the modifier icon, if any, isdrawn to. */
    Rectangle _modifierSourceRect; /**< Region from within the texture containing both modifiers to draw. */

    /* Animation-related variables. */
    int _flashCount; /**< Number of times the view has flashed during the current animation. */
    float _drawTimeInSeconds; /**< Counter used to determine when the card should flash during an animation. */
};

/** @brief Base class for the two actual card hand widgets that provides their common implementation. */
class CardHandWidgetBase : public CardHand, public Widget
{
public:
    function<void(void)> onExit; /**< Function to call when the user wants to leave the card hand widget. */
    function<void(int)> onHover; /**< Function to call when the cursor hovers over a new card in the hand. */
    function<void(int)> onSelect; /**< Function to call when a card has been selected. */
    bool isFaceUp; /**< When `true`, the cards are drawn face up. This is always `true` for the player and `true` for
                        the opponent when the open rule is enabled. */
    bool isMirrored; /**< When `true`, the cursor and cards switch sides causing the cursor to be to the right of the
                          cards. When `false`, the cursor is to the left of the cards it points at. */
    bool hasSelected; /**< `true` if a card has been selected to be played on the board, `false` until then. */

    /**
     * @brief Default constructor. Constructs a hand with five empty slots.
     * @param isMirrored `true` causes this widget to horizontally flip the cursor and cards. `false`, the default
     * value, will cause this widget to use the more typical cursor-on-the-left layout. */
    CardHandWidgetBase(bool isMirrored = false);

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
     * @brief Resets the hand to an initial state.
     * @param isPlayerOwned `true` if this is the hand of belonging to the player, `false` if the opponent's.
     * @param id1 ID of the first card in the hand.
     * @param id2 ID of the second card in the hand.
     * @param id3 ID of the third card in the hand.
     * @param id4 ID of the fourth card in the hand.
     * @param id5 ID of the fifth card in the hand.
     */
    void Reset(bool isPlayerOwned, int id1, int id2, int id3, int id4, int id5) override;

    /** @brief Hovers the cursor over the first index occupied with a card. */
    void HoverFirst(void);

    /**
     * @brief Sets the index within the hand that the cursor will hover over/point at.
     * @param index The index to place the cursor at.
     */
    void SetHoveredIndex(int index);

    /**
     * @brief Gets the index the cursor is hovering over/pointing at.
     * @return Index the cursor is hovering over.
     */
    int GetHoveredIndex(void) const;

    /**
     * @brief Attempts to get the index of the card the user selected.
     * @param[out] outIndexPtr Pointer to an integer to be assigned with the index of the selected card.
     * @return `true` if a card was selected and its index was assigned to the output parameter.
     */
    bool TryGetSelectedIndex(int* outIndexPtr) const;

    /**
     * @brief Attempts to remove and output the card at the given index in the hand.
     * @param index Index in the [0, 4] range of the card to be removed.
     * @param[out] outCardPtr Pointer to a CardView to be assigned with the removed card.
     * @return `true` if the card was removed and copied to the output parameter.
     */
    bool TryRemoveAt(int index, CardView* outCardPtr);

    /**
     * @brief Attempts to remove the selected card and output it. May fail.
     *
     * @details Tries to remove and output the selected card, if there is one, from the hand and copy it to the output
     * parameter.
     *
     * @param[out] outCardPtr Pointer to a CardView to copy the selected card to, or null if unwanted.
     * @return `true` if the removal was successful. `false` if the removal failed for any reason.
     */
    bool TryRemoveSelected(CardView* outCardPtr);

protected:
    CardView _cardViews[5]; /**< Cards, as models and views, available for selection. These mirror the pure-model cards of
                             the base CardHand class. A card with an invalid ID indicates an empty slot. */
    Cursor _cursor; /**< Hovers over, or points at, a card if there is one. Not shown when a card is selected. */
    int _hoveredIndex; /**< Index of the card the player (or opponent) is hovering over, or -1 if none. */
    int _selectedIndex; /**< Index of the card the player (or opponent) has selected to be played, or -1 if none. */

    /**
     * @brief Flags the card at the given index as selected and calls the "on select" function.
     * @param index Index to be set as selected by the user.
     */
    void _SetSelectedIndex(int index);

    /** @brief Moves the input prompt to a position appropriate for the hand widget's orientation. */
    virtual void _MoveInputPrompt(void);
};

/** @brief Card hand widget that lays cards out vertically, from top (first) to bottom (last). */
class VerticalCardHandWidget : public CardHandWidgetBase
{
public:
    /**
     * @brief Default constructor. Constructs a vertical hand with five empty slots.
     * @param isMirrored [Optional] `true` causes this widget to horizontally flip the cursor and cards. `false`, the
     * default value, will cause this widget to use the more typical cursor-on-the-left layout. */
    VerticalCardHandWidget(bool isMirrored = false);

    /** @copydoc Control::Respond(Input) */
    bool Respond(const Input& input) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

protected:
    /** @copydoc CardHandWidgetBase::_MoveInputPrompt() */
    void _MoveInputPrompt(void) override;
};

/** @brief Card hand widget that lays cards out horizontally, from left (firsT) to right (last). */
class HorizontalCardHandWidget : public CardHandWidgetBase
{
public:
    /**
     * @brief Default constructor. Constructs a horizontal hand with five empty slots.
     * @param isMirrored [Optional] `true` causes this widget to horizontally flip the cursor and cards. `false`, the
     * default value, will cause this widget to use the more typical cursor-on-the-left layout. */
    HorizontalCardHandWidget(bool isMirrored = false);

    /** @copydoc Control::Respond(Input) */
    bool Respond(const Input& input) override;

    /** @copydoc View::Resize(int, int) */
    void Resize(int width, int height) override;

protected:
    /** @copydoc CardHandWidgetBase::_MoveInputPrompt() */
    void _MoveInputPrompt(void) override;
};

/** @brief Visual representation of a card board. Consumes input to select slots in which to play cards. */
class CardBoardWidget : public CardBoard, public Widget
{
public:
    function<void(void)> onExit; /**< Function to call when the user wants to leave the board widget. */
    function<void(Vector2i)> onSelect; /**< Function to call when a slot has been selected. */
    bool hasSelected; /**< `true` if the user has selected a slot in the board to play a card at. */
    bool isAnimating; /**< `true` while the widget is performing an animation, `false` when it is idle. */

    /** @brief Default constructor. */
    CardBoardWidget(void);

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
     * @brief Plays a card. This places it on the board and may flip adjacent cards. May fail.
     *
     * @details Adds a card to the board and apply the various rules to adjacent cards, potentially resulting in them
     * being taken by the owner of the card being played. If the combo rule is applied, this repeats for every card
     * flipped.
     *
     * @param card The card being played. Added to the board.
     * @param slot The slot (column and row) in the board at which the card is being played.
     * @param[out] outResultPtr Pointer to an object the results can be copied to.
     * @return `true` if the card was successfully played on this board, `false` otherwise.
     */
    bool TryPlayCard(const Card& card, const Vector2i& slot, CardResult* outResultPtr) override;

    /**
     * @brief Remove all cards from the board and assign elements to slots.
     * @param e00 Element of the top-left slot, (0, 0).
     * @param e10 Element of the top-center slot, (1, 0).
     * @param e20 Element of the top-right slot, (2, 0).
     * @param e01 Element of the center-left slot, (0, 1).
     * @param e11 Element of the center slot, (1, 1).
     * @param e21 Element of the center-right slot, (2, 1).
     * @param e02 Element of the bottom-left slot, (0, 2).
     * @param e12 Element of the bottom-center slot, (1, 2).
     * @param e22 Element of the bottom-right slot, (2, 2).
     */
    void Reset(int e00, int e10, int e20, int e01, int e11, int e21, int e02, int e12, int e22) override;

    /** @brief Have the cursor hover over the center slot. */
    void HoverCenter(void);

    /**
     * @brief Attempts to get the rectangle of the given slot in the board.
     * @param slot The slot (column and row) in the board whose rectangle, region, bounds, etc. is sought.
     * @param[out] outRectPtr Pointer to a Rectangle to be assigned with the values of the slot's rectangle.
     * @return `true` if the slot is in-bounds and the slot's rectangle was assigned to the output parameter.
     */
    bool TryGetSlotRect(const Vector2i& slot, Rectangle* outRectPtr) const;

    /**
     * @brief Attempts to get the slot the user has selected/chosen to play a card at.
     * @param[out] outSlotPtr Pointer to a Vector2i to assign with the column and row of the selected slot.
     * @return `true` if there is a selected slot and it was assigned to the output parameter.
     */
    bool TryGetSelectedSlot(Vector2i* outSlotPtr) const;

private:
    CardView _cardViews[3][3]; /**< Visual repsentations of the cards in the board. */
    Rectangle _elementDestRects[3][3]; /**< Rectangles the element icons, if any, are drawn to. */
    Rectangle _elementSourceRects[3][3]; /**< Regions from within the texture containing all elements to draw. */
    Cursor _cursor; /**< Cursor that hovers over one slot at a time depending on input. May be hidden. */
    Vector2i _hoveredSlot; /**< Column and row the cursor is hovering over and user is considering. */
    Vector2i _selectedSlot; /**< Column and row selected for a card play. */
    vector<set<Vector2i>> _slotsToFlip; /**< Multilayer collection of slots to show flip animations for. */

    /**
     * @brief Sets which slot the cursor hovers over to the given slot.
     * @param slot The slot (column and row) in the board the cusor will be placed on.
     */
    void _SetHoveredSlot(const Vector2i& slot);

    /**
     * @brief Sets the given slot as the selected one, if it's empty, and calls the "on select" function.
     * @param slot The slot (column and row) that will be flagged as selected for a play.
     */
    void _SetSelectedSlot(const Vector2i& slot);

    /**
     * @brief Begins an animation in which cards visually change ownership.
     *
     * @details Begins an animation that shows cards change ownership. 'isAnimating' is initially set to `true` and will
     * be set to `false` when the animation has finished.
     *
     * @param result The results of a card being played in the board whose flipped slots will be used for the animation.
     */
    void _AnimateFlips(const CardResult& result);

    /** @brief Moves the board's input prompt above or below the board, horizontally centered. */
    void _MoveInputPrompt(void);
};

/**
 * @brief Lists cards currently ownbed by the player. Allows the user to hover over cards by ID and displays them.
 *
 * @details This deck widget shows all possible cards, by ID, whether the player has a copy or not. It looks like:
 *   --------------------------------------------------------------
 *   |   ------------   ■   ■   ■   ■   ■   ■   ■   ■   ■   ■   ■ |
 *   |   |          |   ■   ■   ■   ■   ■   ■   □   □   □   □   □ |
 *   |   |          |   □ > ■   □   ■   □   □   □   □   □   □   □ |
 *   |   |          |   □   □   □   □   □   □   □   □   □   □   □ |
 *   |   |          |   □   □   □   □   □   □   □   □   □   □   □ |
 *   |   |          |   □   □   □   □   □   □   □   □   □   □   □ |
 *   |   ------------   □   □   □   □   □   □   □   □   □   □   □ |
 *   |       x003                                            BACK |
 *   --------------------------------------------------------------
 * Each card ID gets its own box. If the player has at least one copy, it's filled in. If not, it's empty. The card is
 * shown on the left with the number the player own's below it.
 */
class CardDeckWidget : public Widget
{
public:
    function<void(void)> onExit; /**< Function to call when the user wants to leave the deck widget. */
    function<void(int)> onSelect; /**< Function to call when a card (ID) has been selected. */

    /** @brief Default constructor. */
    CardDeckWidget(void);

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
     * @brief Sets the counts of cards shown in the widget to those in the given deck.
     * @param deck An array whose indices are [0, NUM_CARDS - 1] card IDs and whose values are counts.
     */
    void SetDeck(const int deck[NUM_CARDS]);

    /**
     * @brief Gets the current count of the card, as shown by this widget, of the card with the given ID.
     * @param id A valid card ID.
     * @return The number of card ID 'id' currently shown by the widget.
     */
    int GetCount(int id) const;

    /**
     * @brief Adds N copies of the given card ID to the widget.
     * @param id ID of the card to have copies added.
     * @param count A 0+ number of copies to add to the current count of the card.
     */
    void Add(int id, int count);

    /**
     * @brief Attempts to remove N copies of the given ID from the widget. May fail if the count is too large.
     * @param id ID of the card whose copies should be removed.
     * @param count The number of copies of the card to remove from the widget.
     * @return `true` if the given number of copies of the card with the given ID was removed, or `false` if the ID is
     * invalid or the count exceeded the number of copies currently known to the widget.
     */
    bool TryRemove(int id, int count);

private:
    Frame _frame; /**< Graphical container that surrounds this widget. This frame's bounds are the widget's bounds. */
    Cursor _cursor; /**< Cursor that hovers over the current box. */
    CardView _card; /**< Shows the card of the box the cursor is hovering over. */
    Label _countLabel; /**< Displays e.g. "x000" or "x010" or "x123" below the card to show the number of copies. */
    Label _backLabel; /**< "BACK" label that acts like a button. */
    Rectangle _cells[NUM_CARDS_PER_LEVEL][NUM_CARD_LEVELS]; /**< Grid of rectangles representing the cells the boxes are
                                                                 within. These have no spacing. Used for collisions. */
    Rectangle _boxes[NUM_CARDS_PER_LEVEL][NUM_CARD_LEVELS]; /**< Grid of squares either drawn as filled or empty. */
    Vector2i _hoveredCell; /**< Indices of the cursor. X = card level, Y = index in level. {-1, -1} = back button. */
    int _counts[NUM_CARDS]; /**< Array of the number of cards owned by the player where the index is a card ID. */

    /**
     * @brief Sets the cell (column and row) the cursor hovers over/points at.
     * @param cell Column and row the cursor should point at. If out-of-bounds, points at the back button.
     */
    void _SetHoveredCell(const Vector2i& cell);

    /**
     * @brief Sets the count shown by the label below the preview. The format is like: "x000", "x123", "x999".
     * @param count The 0+ number of copies of some card.
     */
    void _SetLabelCount(int count);

    /** @brief Moves the input prompt above or below the deck widget, prioritizing above. */
    void _MoveInputPrompt(void);

    /**
     * @brief Gets the ID of a card from knowing the given column and row of its cell.
     * @param column Column in the deck widget's grid of cells.
     * @param row Row in the deck widget's grid of cells.
     * @return A valid card ID the cell corresponds to if in-bounds, or -1 if out-of-bounds.
     */
    static int _GetIdFromColumnRow(int column, int row);
};

/** @brief Animatable grahpic showing a coin being flipped. */
class CoinView
{
public:
    Rectangle rect; /**< Destination rectangle the coin is drawn to. */

    /** @brief Default constructor. */
    CoinView(void);

    /** @brief Performs initialization that requires an OpenGL context. */
    void Load(void);

    /** @brief Renders the coin to hte screen or other surface. */
    void Draw(void);

    /**
     * @brief Positions the coin with its top-left corner being the given X and Y components.
     * @param x The X-axis, horizontal component of the position.
     * @param y The Y-axis, vertical component of the position.
     */
    void Move(float x, float y);

    /**
     * @brief Repositions the coin by moving it by an amount equal to the given X and Y deltas.
     * @param dx The X-axis, horizontal delta.
     * @param dy The Y-axis, veritcal delta.
     */
    void Translate (float dx, float dy);

    /**
     * @brief Sizes the coin to match the given width and height.
     * @param width The X-axis, horizontal dimension.
     * @param height The Y-axis, vertical dimension.
     */
    void Resize(float width, float height);

private:
    int _frame; /**< Index of the current but cyclical frame in the animation. */
    float _frameTimeInSeconds; /**< Tracks the count of seconds the current frame has been shown. */
    Rectangle _sourceRect; /**< Region within the sprite sheet to be drawn. Selects the frame. */
    Rectangle _innerRect; /**< Integer scaled destination rectangle where the coin is actually drawn. */
};

/**
 * @brief Gets an appropriate index of a card to remove and slot to play it at.
 * @param hand Hand containing 1+ cards that may be removed and played on the board.
 * @param board Board with 1+ empty slots to play the card in.
 * @param difficulty Difficulty level affecting how this function chooses the index and slot.
 * @param outHandIndexPtr[out] Pointer to an integer to assign the chosen index to.
 * @param outBoardSlotPtr[out] Pointer to a vector to assign the chosen slot to.
 * @return `true` if an index and slot could be chosen, `false` if something failed.
 */
extern bool TryGetRandomPlay(const CardHand& hand, const CardBoard& board, int* outHandIndexPtr,
    Vector2i* outBoardSlotPtr);

/**
 * @brief Chooses a play for the opponent by simulating all possible plays.
 *
 * @details Performs all possible combinations of plays as a series of dry runs. The play resulting in the lowest number
 * of points earned is chosen for the Vizzini (easy) diffulcty. The highest for the Euler (hard) difficulty. Due to the
 * potential time required to perform these simulations, these simulations are run on the background thread but then
 * runs the "on done" callback on the main thread.
 *
 * @param hand Hand containing 1+ cards that may be played.
 * @param board Board containing 1+ empty slots.
 * @param difficulty Difficulty level affecting how this function chooses the appropriate play.
 * @param onDone Function to call (on the main thread) when a play has been chosen. Has index and slot parameters.
 */
extern void SimulatePlays(const CardHand& hand, const CardBoard& board, int difficulty,
    function<void(int, Vector2i)> onDone);

#endif /* _CARD_HPP_ */
