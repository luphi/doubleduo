/**
 * @file save.hpp
 * @brief Declaration of a serializable game save.
 */

#ifndef _SAVE_HPP_
#define _SAVE_HPP_

#include <ctime> /* time_t */
#include <string> /* std::string */
#include <vector> /* std::vector */

using std::string;
using std::vector;

#include "common.hpp"
#include "constants.hpp"

/** @brief Reads saved game files from disk. To be called when the program is starting up. */
extern void InitSaves(void);

/** @brief Serializable representation of the player's current progress and/or state. */
class Save
{
public:
    string fileName; /**< File name of the save file on disk. Absolute path. */

    /***** File-related metadata. *****/
    time_t timestamp; /**< Time at which the save was written to disk. Unix time. */
    int slot; /**< 0+ slot number, comparable to a memory address. Effectively the save's ID. */

    /***** Scene-related variables. *****/
    string map; /**< The name of the map (e.g. "1f_hall.tmx") the player was in at the time of saving. */
    string previousMap; /**< The name of the most recent map before the current. */
    Vector2i tile; /**< The tile the player was standing on at the time of saving. */

    /***** Progress-related variables. *****/
    int chapter; /**< 0+ value indicating the progress of the main quest. */
    int hotDogChapter; /**< 0+ value indicating the progress of the hot dog side quest. */
    int pigtailChapter; /**< 0+ value indicating the progress of the pigtail girl side quest. */
    int cardClubChapter; /**< 0+ value indicating the progress of the card club side quest. */
    vector<string> cutscenes; /**< Collection of one-off cutscenes that have been played. */
    vector<string> items; /**< Collection of items (cards) the player has found on the ground. */

    /***** Player-related variables. *****/
    float playTimeInSeconds; /**< Total time, in seconds, spent in game. Excludes time spent in the main menu, etc. */
    int numWins; /**< Total number of card games won. */
    int numLosses; /**< Total number of card games lost. */
    int deck[NUM_CARDS]; /**< Array with the index being a card ID and the value being its count. */

    /** @brief Default constructor. */
    Save(void);

    /**
     * @brief Helper function for summing the number of permissions the player has.
     * @return The 0+ total number of permissions currently collected by the player.
     */
    int GetNumberOfPermissions(void) const;

    /**
     * @brief Helper function for summing the player's total number of owned cards.
     * @return The 0+ number of cards currently in the player's deck.
     */
    int GetNumberOfCards(void) const;

    /**
     * @brief Add the given cutscene name to this list of one-off cutscenes that have been played.
     *
     * @details Helper function that adds a cutscene's name to the save's list of one-off, played cutscenes. If the name
     * is already in the list, this function will not make a change.
     *
     * @param name The name of the cutscene to be appended.
     */
    void RecordCutscene(const string& name);

    /**
     * @brief Determines if a one-off cutscene has already played given the cutscene's name.
     *
     * @details Helper function that determines if the save has recorded the one-off cutscene with the given name. In
     * other words, determines if the cutscene has already been played and, therefore, should not be played again.
     *
     * @param name Name of a one-off cutscene.
     * @return `true` if the cutscene has already been played or `false` if it's new (to this playthrough).
     */
    bool HasCutscenePlayed(const string& name) const;

    /**
     * @brief Determines if the player has picked up the given item (card) from the ground.
     *
     * @details Helper function that determines if the save has recorded a particular item being picked up from the
     * ground in some map. The item is a card and identified by its ID number.
     *
     * @param name Name of the item that may or may not have been picked up.
     * @return `true` if the item has already been picked up, `false` if the player can still find it in a map.
     */
    bool HasPickedUpItem(const string& name) const;

    /**
     * @brief Add the given item name to this list of items that the player has picked up.
     *
     * @details Helper function taht adds an item's name to the save's list of picked up items. If the name is already
     * in the list, this function will not make a change.
     *
     * @param name The name of hte item to be appended.
     */
    void RecordItem(const string& name);

    /**
     * @brief Attempt to get a copy of the save file in the given slot.
     * @param slot The slot of the saved game to retrieve.
     * @param[out] outSavePtr Pointer to a Save instance to be assigned with a copy of the save stored in the given
     * slot, if the slot is occupied with a save.
     * @return `true` if the save file was successfully loaded, `false` if loading failed.
     */
    static bool TryGetSave(int slot, Save* outSavePtr);

    /**
     * @brief Determines if the given slot number is used by any save files on disk.
     * @param slot The slot whose existence should be checked.
     * @return `true` if a save file is saved in this slot, `false` if no such save file exists.
     */
    static bool IsSaveSlotUsed(int slot);

    /**
     * @brief Gets copies of all known save slots.
     * @return A vector of Save models, or an empty vector if no save files can be found.
     */
    static vector<Save> GetSaves(void);

    /**
     * @brief Gets the number of save files successfully loaded from disk.
     * @return The 0+ number of save files known.
     */
    static int GetSavesCount(void);

    /**
     * @brief Gets the smallest slot number available for a new save.
     * @return An available, 1+ slot number.
     */
    static int GetNewSaveSlotNumber(void);

    /**
     * @brief Gets a save usable for development.
     * @param chapter Main quest chapter to apply to the save.
     * @return A near-default Save instance useful for testing.
     */
    static Save GetDevSave(int chapter);

    /**
     * @brief Attempts to write a save to disk.
     *
     * @details Attempts to write the save to a file in the saves directory. This may fail for reasons relating to the
     * disk or permissions. May also fail if the save itself is found to be unacceptable due to, for example, the 'tile'
     * within the 'map' being unoccupiable or a chapter variable being out-of-range.
     *
     * @param save Save to be written to disk.
     * @param slot 0+ slot number. Slot 0 is reserved for autosaves. Slots 1+ are for manually-initiated saves.
     * @return `true` if the save was successfully written to disk, `false` if there was an error writing the file or
     * the save is invalid.
     */
    static bool TryWrite(Save save, int slot);

    /**
     * @brief Writes the current global save to disk in a reserved slot. Does nothing to indicate a failure.
     *
     * @details Writes the current global save to a file in the saves directory as slot dedicated to automatic saves
     * (autosaves), slot 0. Autosaves should be written when anything non-trivial happens like a win or loss of a card
     * game, progress in the main quest or a side quest, a one-off cutscene playing, etc. To faciliate the nature of an
     * autosave, this function is a fire-and-forget style that should be called after any of those events but need not
     * be checked for success, nor can it be.
     */
    static void Autosave(void);

    /**
     * @brief Attempts to delete/remove the save file associated with the given slot number.
     * @param slot 0+ slot number of the save file to delete.
     * @return `true` if the slot exists and was successfully deleted. `false` if the slot never existed or the file on
     * disk could not be removed.
     */
    static bool TryDelete(int slot);
};

#endif /* _SAVE_HPP_ */
