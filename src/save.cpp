/**
 * @file save.cpp
 * @brief Implementation of a serializable game save.
 */

#include "save.hpp"

#include <cstddef> /* size_t */
#include <cstdio> /* remove() */
#include <cstring> /* strcmp(), strlen() */
#include <ctime> /* time(), time_t */
#include <map> /* std::map */
#include <string> /* std::string, std::to_string() */
#include <utility> /* std::pair */
#include <vector> /* std::vector */

using std::map;
using std::pair;
using std::string;
using std::to_string;
using std::vector;

#include "raylib.h"
#include "hojson.h"

#include "common.hpp"
#include "constants.hpp"
#include "globals.hpp"
#include "filesystem.hpp"

/** All known saves read from disk. This maps the slot number to a copy of the Save model. */
map<int, Save> sSaves;

static bool _TryReadSave(const char* fileName, Save* outSavePtr); /* Forward declaration. */

void InitSaves(void)
{
    /* Clear past saves. We're about to read every save file on disk so this has the effect of forgetting saves that */
    /* were deleted and prevently duplications. */
    sSaves.clear();

    /* Get a list of all files in the saved games directory with a specific file extension (e.g. ".sav"). */
    FilePathList pathList = LoadDirectoryFilesEx(GetSavesDirectory().c_str(), SAVE_FILE_EXTENSION, false);

    if (pathList.count > 0) /* If there's at least one save file in the saved games directory. */
    {
        /* Cycle through each file and try to parse them as save files. */
        for (unsigned int i = 0; i < pathList.count; i++)
        {
            Save save;
            if (_TryReadSave(pathList.paths[i], &save)) /* If parsing the save file succeeded. */
            {
                if (sSaves.count(save.slot))
                {
                    /* If a save with this one's slot was previously loaded and stored in the map. */

                    TraceLog(LOG_WARNING, "DD: A save with slot %d was already loaded - subsequent saves with this "
                        "slot number will be tossed", save.slot);
                }
                else /* If the save is new and should be stored in the map. */
                {
                    /* Remember the save, making it available if the player chooses to continue it. */
                    sSaves[save.slot] = save;
                }
            }
        }
    }
    else /* If there are no save files in the saved games directory. */
    {
        TraceLog(LOG_INFO, "DD: The saved games directory \"%s\" does not contain any save files",
            GetSavesDirectory().c_str());
    }

    UnloadDirectoryFiles(pathList);
}

Save::Save(void)
{
    this->fileName = "";
    this->timestamp = 0;
    /* Set the slot to an invalid, negative number. This is a Save but it has not been written to a slot. */
    this->slot = -1;

    this->map = "classroom_sw.tmx"; /* A new game starts in the southwest classroom. */
    this->previousMap = ""; /* No previous map for a new game. It only affects the elevator anyway. */
    this->tile = {/* x: */ 4, /* y: */ 5}; /* A new game starts on this tile, which triggers a cutscene. */

    /* Zero the chapters. This mean's the player hasn't completed any parts of any quests. */
    this->chapter = CHAPTER_NEW_GAME;
    this->hotDogChapter = HOT_DOG_CHAPTER_UNSTARTED;
    this->pigtailChapter = PIGTAIL_CHAPTER_UNSTARTED;
    this->cardClubChapter = CARD_CLUB_CHAPTER_UNSTARTED;
    /* this->cutscenes = {}; */
    /* this->items = {}; */

    this->playTimeInSeconds = 0.0f;
    this->numWins = 0;
    this->numLosses = 0;
    /* Zero the card counts. This means the player has no copies of any cards. For now. */
    for (int i = 0; i < NUM_CARDS; i++)
        this->deck[i] = 0;
}

int Save::GetNumberOfPermissions(void) const
{
    switch (this->chapter)
    {
    case CHAPTER_NEW_GAME:
    case CHAPTER_POST_INTRO:
    case CHAPTER_GIVEN_INITIAL_DECK:
    case CHAPTER_BOSS_CLASSROOM_INSTRUCTOR:
    default:
        return 0;
    case CHAPTER_BOSS_CHEF:
        return 1;
    case CHAPTER_BOSS_COMMITTEE_HEAD:
        return 2;
    case CHAPTER_BOSS_RESIDENT_ASSISTANT:
        return 3;
    case CHAPTER_BOSS_NURSE:
        return 4;
    case CHAPTER_BOSS_LIBRARIAN:
        return 5;
    case CHAPTER_BOSS_GATE_GUARD:
        return 6;
    case CHAPTER_BOSS_HEADMASTER:
        return 7;
    case CHAPTER_FINISHED:
        return 8;
    }
}

int Save::GetNumberOfCards(void) const
{
    int numCards = 0;
    for (int i = 0; i < NUM_CARDS; i++)
        numCards += this->deck[i];
    return numCards;
}

void Save::RecordCutscene(const string& name)
{
    for (const string& recordedName : this->cutscenes)
    {
        if (name == recordedName) /* If the cutscene's name has already been recorded in the save. */
        {
            TraceLog(LOG_WARNING, "DD: Attempted to record cutscene \"%s\" in save slot %d a second time", name.c_str(),
                this->slot);
            return; /* Stop here so it's not recorded a second time. */
        }
    }

    this->cutscenes.push_back(name);
}

bool Save::HasCutscenePlayed(const string& name) const
{
    for (const string& recordedName : this->cutscenes)
    {
        if (name == recordedName) /* If the cutscene's name has been recorded in the save. */
            return true; /* It has been played. */
    }

    return false; /* The cutscene's name wasn't found. It has not been played. */
}

bool Save::HasPickedUpItem(const string& name) const
{
    for (const string& recordedName : this->items)
    {
        if (name == recordedName) /* If this item's name has been recorded in the save. */
            return true; /* It has already been picked up. */
    }

    return false;
}

void Save::RecordItem(const string& name)
{
    for (const string& recordedName : this->items)
    {
        if (name == recordedName) /* If the item's name has already been recorded in the save. */
        {
            TraceLog(LOG_WARNING, "DD: Attempted to record item \"%s\" in save slot %d a second time", name.c_str(),
                this->slot);
            return; /* Stop here so it's not recorded a second time. */
        }
    }

    this->items.push_back(name);
}

/* static */ bool Save::TryGetSave(int slot, Save* outSavePtr)
{
    if (!outSavePtr) /* Null check. */
        return false;
    *outSavePtr = Save(); /* Assign an empty NPC to the output so it isn't based on random memory. */

    if (sSaves.count(slot)) /* If the slot exists (as a key in the map of saves). */
    {
        *outSavePtr = sSaves[slot];
        return true;
    }

    return false;
}

/* static */ bool Save::IsSaveSlotUsed(int slot)
{
    /* Simply look up the count. If it exists, it's one and evaluates to `true`. If it doesn't, `false`. */
    return sSaves.count(slot);
}

/* static */ vector<Save> Save::GetSaves(void)
{
    vector<Save> saves;

    for (const pair<const int, Save>& pair : sSaves)
        saves.push_back(pair.second);

    return saves;
}

/* static */ int Save::GetSavesCount(void)
{
    return (int)sSaves.size();
}

/* static */ int Save::GetNewSaveSlotNumber(void)
{
    int slot = 1;

    for (const pair<const int, Save>& pair : sSaves)
    {
        if (pair.first == slot)
            slot += 1;
    }

    return slot;
}

/* static */ Save Save::GetDevSave(int chapter)
{
    Save save; /* Constructed with default values. */
    save.chapter = chapter;

    if (chapter >= CHAPTER_GIVEN_INITIAL_DECK)
    {
        for (int id = 0; id < 7 * NUM_CARDS_PER_LEVEL; id++) /* For the first seven card levels. */
        {
            if (!IsUniqueCardId(id)) /* If this isn't a unique, one-of-a-kind card. */
                save.deck[id] = 5; /* Add copies to the deck. */
            /* Note: Unique cards are omitted because they relate to some cutscenes and stuff that need to be tested. */
        }
    }

    return save;
}

/* static */ bool Save::TryWrite(Save save, int slot)
{
    if (slot < 0) /* If the slot number is less than the lowest acceptable one. (Slots are 0+.) */
    {
        TraceLog(LOG_WARNING, "DD: Tried to write a save file with invalid slot number %d", save.slot);
        return false;
    }
    else if (save.map.empty()) /* If the name of the current map is empty. */
    {
        TraceLog(LOG_WARNING, "DD: Declining to write a save file due to no map being named");
        return false;
    }
    else if (save.tile.x < 0 || save.tile.y < 0) /* If the tile's X or Y position is impossible. */
    {
        TraceLog(LOG_WARNING, "DD: Declining to write a save file because the player's tile %s is out-of-bounds",
            Vector2iToString(save.tile).c_str());
        return false;
    }
    else if (save.chapter < CHAPTER_NEW_GAME || save.chapter > CHAPTER_FINISHED)
    {
        TraceLog(LOG_WARNING, "DD: Declining to write a save file due to its main quest chapter (%d) being "
            "out-of-bounds [%d, %d]", save.chapter, CHAPTER_NEW_GAME, CHAPTER_FINISHED);
        return false;
    }
    else if (save.hotDogChapter < HOT_DOG_CHAPTER_UNSTARTED || save.hotDogChapter > HOT_DOG_CHAPTER_FINISHED)
    {
        TraceLog(LOG_WARNING, "DD: Declining to write a save file due to its hot dog side quest chapter (%d) being "
            "out-of-bounds [%d, %d]", save.hotDogChapter, HOT_DOG_CHAPTER_UNSTARTED, HOT_DOG_CHAPTER_FINISHED);
        return false;
    }
    else if (save.pigtailChapter < PIGTAIL_CHAPTER_UNSTARTED || save.pigtailChapter > PIGTAIL_CHAPTER_FINISHED)
    {
        TraceLog(LOG_WARNING, "DD: Declining to write a save file due to its pigtail side quest chapter (%d) being "
            "out-of-bounds [%d, %d]", save.pigtailChapter, PIGTAIL_CHAPTER_UNSTARTED, PIGTAIL_CHAPTER_FINISHED);
        return false;
    }
    else if (save.cardClubChapter < CARD_CLUB_CHAPTER_UNSTARTED || save.cardClubChapter > CARD_CLUB_CHAPTER_FINISHED)
    {
        TraceLog(LOG_WARNING, "DD: Declining to write a save file due to its card club side quest chapter (%d) being "
            "out-of-bounds [%d, %d]", save.cardClubChapter, CARD_CLUB_CHAPTER_UNSTARTED, CARD_CLUB_CHAPTER_FINISHED);
        return false;
    }
    else if (save.playTimeInSeconds < 0.0f)
    {
        TraceLog(LOG_WARNING, "DD: Declining to write a save file because the play time (%f s) is negative",
            save.playTimeInSeconds);
        return false;
    }
    else if (save.numWins < 0)
    {
        TraceLog(LOG_WARNING, "DD: Declining to write a save file due to the number of wins (%d) being negative",
            save.numWins);
        return false;
    }
    else if (save.numLosses < 0)
    {
        TraceLog(LOG_WARNING, "DD: Declining to write a save file due to the number of losses (%d) being negative",
            save.numLosses);
        return false;
    }

    for (int id = 0; id < NUM_CARDS; id++)
    {
        if (save.deck[id] < 0)
        {
            TraceLog(LOG_WARNING, "DD: Declining to write a save file due to the counter of card ID %d in the deck "
                "being negative (%d)", id, save.deck[id]);
            return false;
        }
        else if (IsUniqueCardId(id) && save.deck[id] > 1)
        {
            TraceLog(LOG_WARNING, "DD: Declining to write a save file due to the counter of one-of-a-kind card ID %d "
                "in the deck being greater than one (%d)", id, save.deck[id]);
            return false;
        }
    }

    save.timestamp = time(nullptr); /* Record the time, as in date and time of day, that the save was written. */
    save.slot = slot; /* Assign the slot to the model just to be safe. */

    /* Try to get the saves directory as a string. This _may_ fail if the system environment is missing info. */
    const string savesDirectory = GetSavesDirectory();
    if (savesDirectory.empty())
    {
        TraceLog(LOG_WARNING, "DD: Could not determine the saved games directory");
        return false;
    }

    if (!DirectoryExists(savesDirectory.c_str())) /* If the directory to write the save file to does not exist. */
    {
        TraceLog(LOG_INFO, "DD: Creating saved games directory \"%s\"...", savesDirectory.c_str());
        if (MakeDirectory(savesDirectory.c_str()) != 0) /* If making the directory failed. */
        {
            TraceLog(LOG_WARNING, "DD: Failed to create the saved games directory");
            return false ;
        }
    }

    /* Create the content of the save file as one big string with values taken from the given save object. */
    string content = "";
    content += "{\n";
    content += "  \"timestamp\" : " + to_string(save.timestamp) + ",\n";
    content += "  \"slot\" : " + to_string(save.slot) + ",\n";
    content += "  \"scene\" :\n"; /* Begin "scene". */
    content += "  {\n";
    content += "    \"map\" : \"" + save.map + "\",\n";
    content += "    \"previousMap\" : \"" + save.previousMap + "\",\n";
    content += "    \"tile\" :\n"; /* Begin "tile". */
    content += "    {\n";
    content += "      \"x\" : " + to_string(save.tile.x) + ",\n";
    content += "      \"y\" : " + to_string(save.tile.y) + "\n";
    content += "    }\n"; /* End "tile". */
    content += "  },\n"; /* End "scene". */
    content += "  \"progress\" :\n"; /* Begin "progress". */
    content += "  {\n";
    content += "    \"chapter\" : " + to_string(save.chapter) + ",\n";
    content += "    \"hotDogChapter\" : " + to_string(save.hotDogChapter) + ",\n";
    content += "    \"pigtailChapter\" : " + to_string(save.pigtailChapter) + ",\n";
    content += "    \"cardClubChapter\" : " + to_string(save.cardClubChapter) + ",\n";
    content += "    \"cutscenes\" :\n"; /* Begin "cutscenes". */
    content += "    [\n";
    if (!save.cutscenes.empty()) /* If there's at least one cutscene recorded. */
    {
        content += "      "; /* Apply an indent to the cutscene names. */
        for (size_t i = 0; i < save.cutscenes.size(); i++)
        {
            if (i > 0)
                content +=  ",";
            content += "\"" + save.cutscenes[i] + "\"";
        }
    }
    content += "\n    ],\n"; /* End "cutscenes". */
    content += "    \"items\" :\n"; /* Begin "items". */
    content += "    [\n";
    if (!save.items.empty()) /* If there's at least one item recorded. */
    {
        content += "      "; /* Apply an indent to the item names. */
        for (size_t i = 0; i < save.items.size(); i++)
        {
            if (i > 0)
                content +=  ",";
            content += "\"" + save.items[i] + "\"";
        }
    }
    content += "\n    ]\n"; /* End "items". */
    content += "  },\n"; /* End "progress". */
    content += "  \"player\" :\n"; /* Begin "player". */
    content += "  {\n";
    content += "    \"playTimeInSeconds\" : " + to_string(save.playTimeInSeconds) + ",\n";
    content += "    \"numWins\" : " + to_string(save.numWins) + ",\n";
    content += "    \"numLosses\" : " + to_string(save.numLosses) + ",\n";
    content += "    \"deck\" :\n"; /* Begin "deck". */
    content += "    [\n      "; /* The space after the newline applies an indent to the following card counts. */
    for (int i = 0; i < NUM_CARDS; i++)
    {
        if (i > 0)
            content +=  ",";
        content += to_string(save.deck[i]);
    }
    content += "\n    ]\n"; /* End "deck". */
    content += "  }\n"; /* End "player". */
    content += "}\n";

    const string baseFileName = save.slot == 0 ? AUTOSAVE_FILE_NAME : /* Slot 0 is dedicated to autosaves. */
                                                 "slot" + to_string(save.slot) + SAVE_FILE_EXTENSION;
    const string path = PathAppend(savesDirectory, baseFileName);
    /* Try to write the content of the would-be save file to disk. */
    if (!SaveFileText(path.c_str(), content.c_str()))
    {
        TraceLog(LOG_WARNING, "DD: Could not write save file to \"%s\"", path.c_str());
        return false;
    }

    sSaves[slot] = save; /* Keep the cache of saves up-to-date. */
    return true;
}

/* static */ void Save::Autosave(void)
{
    if (gConfig.isDev)
    {
        /* (The global save is often modified for testing purposes and could easily result in something nonsensical.) */
        TraceLog(LOG_DEBUG, "DD: Skipping autosave due to developer flag");
    }
    else /* If not running as a developer. */
    {
        const Save save = gSave; /* Local copy of the global save to be passed to the background thread. */
        QueueForBackgroundThread([save](void)
        {
            TraceLog(LOG_INFO, "DD: Autosaving...");
            (void)Save::TryWrite(save, AUTOSAVE_SLOT_NUMBER);
        });
    }
}

/* static */ bool Save::TryDelete(int slot)
{
    if (sSaves.count(slot))
    {
        const Save& save = sSaves[slot]; /* Alias. */
        if (remove(save.fileName.c_str()) == 0) /* If the save file was successfully removed. */
        {
            TraceLog(LOG_INFO, "DD: Deleted save \"%s\" (slot %d)", save.fileName.c_str(), slot);
            (void)sSaves.erase(slot);
            return true;
        }

        TraceLog(LOG_ERROR, "DD: Failed to remove save file \"%s\"", save.fileName.c_str());
    }

    TraceLog(LOG_WARNING, "DD: Attempted to delete save slot %d but the slot is not recognized", slot);
    return false;
}

/** @brief Codes for objects expected in the JSON of the save file. */
enum
{
    SAVE_NONE = 0, /**< No JSON detected yet, not even a root object. */
    SAVE_ROOT, /**< Root object. Expected to contain the "scene", "cards", etc. objects. */
    SAVE_SCENE, /**< "scene" object. Expected to contain key-value pairs like "map" and a "tile" object. */
    SAVE_SCENE_TILE, /**< "tile" object within "scene". Expected to contain "x" and "y" key-value pairs. */
    SAVE_PROGRESS, /**< "progress" object. Expected to contain "chapter", "hotDogChapter", etc. key-value pairs. */
    SAVE_PROGRESS_CUTSCENES, /**< "cutscenes" array within "progress". May contain cutscene names as string values. */
    SAVE_PROGRESS_ITEMS, /**< "items" array within "progress". May contain item names as string values. */
    SAVE_PLAYER, /**< "player" object. Expected to contain key-value pairs like "numWins" and a "deck" array. */
    SAVE_PLAYER_DECK /**< "deck" array within "player". Expected to contain integer values. */
};

/**
 * @brief Reads the save by loading and parsing the file with the given (absolute) file name.
 * @param fileName Absolute path to the JSON file containing the save state.
 * @param[out] outSavePtr Pointer to a Save to be assiged with a copy of the cutscene model, if found.
 * @return `true` if reading the save file was successful, `false` if not.
 */
static bool _TryReadSave(const char* fileName, Save* outSavePtr)
{
    if (!outSavePtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to _TryReadSave()");
        return false;
    }

    if (!fileName) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null file name was passed to _TryReadSave()");
        return false;
    }

    Save save; /* Constructed with default values. */
    save.fileName = fileName;
    bool isError = false; /* Flag indicating if parsing has run into an error. */

    char* content = LoadFileText(fileName);
    if (!content)
    {
        TraceLog(LOG_WARNING, "DD: Could not read save file \"%s\"", fileName);
        *outSavePtr = Save(); /* Assign an empty object to the output just so it's not based on random memory. */
        return false;
    }

    hojson_context_t json = {};
    int phase = SAVE_NONE; /* Indicates which object in the file is currently being parsed. */
    int index = 0; /* Current index in one of two arrays: permissions or deck. */
    size_t contentLength = strlen(content);
    size_t bufferLength = contentLength;
    char* buffer = new char[bufferLength];
    hojson_init(&json, buffer, bufferLength);

    hojson_code_t code = HOJSON_NO_OP;
    while ((code = hojson_parse(&json, content, contentLength)) != HOJSON_END_OF_DOCUMENT && !isError)
    {
        switch (code)
        {
        case HOJSON_ERROR_INVALID_INPUT:
        case HOJSON_ERROR_INTERNAL:
        case HOJSON_ERROR_UNEXPECTED_EOF:
        case HOJSON_ERROR_TOKEN_MISMATCH:
        case HOJSON_ERROR_SYNTAX:
        {
            /* Error case. Maybe someone edited the file manually, it was corrupted, etc. These can't be recovered. */
            TraceLog(LOG_ERROR, "DD: Ran into an error parsing save file \"%s\" at line %d, column %d", fileName,
                json.line, json.column);
            save = Save(); /* Overwrite any values that were parsed with default ones. */
            isError = true;
        }
        break;

        case HOJSON_ERROR_INSUFFICIENT_MEMORY:
        {
            /* This error is recoverable. Just enlarge the buffer and continue. */
            bufferLength *= 2;
            char* newBuffer = new char[bufferLength];
            hojson_realloc(&json, newBuffer, bufferLength);
            delete[] buffer;
            buffer = newBuffer;
        }
        break;

        case HOJSON_OBJECT_BEGIN:
        case HOJSON_ARRAY_BEGIN:
            switch (phase)
            {
            case SAVE_NONE:
                phase = SAVE_ROOT; /* Entered the root, nameless object. */
            break;
            case SAVE_ROOT:
                if (json.name) /* Null check. */
                {
                    if (strcmp(json.name, "scene") == 0)
                        phase = SAVE_SCENE; /* Entered the "scene" { ... } object. */
                    else if (strcmp(json.name, "progress") == 0)
                        phase = SAVE_PROGRESS; /* Entered the "progress" { ... } object. */
                    else if (strcmp(json.name, "player") == 0)
                        phase = SAVE_PLAYER; /* Entered the "player" { ... } object. */
                }
            break;
            case SAVE_SCENE:
                if (json.name && strcmp(json.name, "tile") == 0)
                    phase = SAVE_SCENE_TILE; /* Entered the "tile" { ... } object within "scene". */
            break;
            case SAVE_PROGRESS:
                if (json.name && strcmp(json.name, "cutscenes") == 0)
                    phase = SAVE_PROGRESS_CUTSCENES; /* Entered the "cutscenes" [ ... ] array in "progress". */
                else if (json.name && strcmp(json.name, "items") == 0)
                    phase = SAVE_PROGRESS_ITEMS; /* Entered the "items" [ ... ] array in "progress". */
            break;
            case SAVE_PLAYER:
                if (json.name && strcmp(json.name, "deck") == 0)
                {
                    phase = SAVE_PLAYER_DECK; /* Entered the "deck" [ ... ] array within "player". */
                    index = 0; /* Reset the index variable. It will be incremented for each array value. */
                }
            break;
            }
        break;

        case HOJSON_OBJECT_END:
        case HOJSON_ARRAY_END:
            switch (phase)
            {
            case SAVE_ROOT:
                phase = SAVE_NONE;
            break;
            case SAVE_SCENE:
            case SAVE_PROGRESS:
            case SAVE_PLAYER:
            default:
                phase = SAVE_ROOT;
            break;
            case SAVE_SCENE_TILE:
                phase = SAVE_SCENE;
            break;
            case SAVE_PROGRESS_CUTSCENES:
            case SAVE_PROGRESS_ITEMS:
                phase = SAVE_PROGRESS;
            break;
            case SAVE_PLAYER_DECK:
                phase = SAVE_PLAYER;
            break;
            }
        break;

        case HOJSON_VALUE:
            switch (phase)
            {
            case SAVE_ROOT:
                if (json.name) /* Null check. */
                {
                    if (strcmp(json.name, "timestamp") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                        save.timestamp = (time_t)json.integer_value;
                    else if (strcmp(json.name, "slot") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                    {
                        if (json.integer_value >= 0)
                            save.slot = json.integer_value;
                        else
                        {
                            TraceLog(LOG_WARNING, "DD: The slot number of save file \"%s\" was an invalid, "
                                "less-than-zero value (%d)", fileName, json.integer_value);
                        }
                    }
                }
            break;

            case SAVE_SCENE:
                if (json.name) /* Null check. */
                {
                    if (strcmp(json.name, "map") == 0 && json.value_type == HOJSON_TYPE_STRING && json.string_value)
                        save.map = json.string_value;
                    else if (strcmp(json.name, "previousMap") == 0 && json.value_type == HOJSON_TYPE_STRING &&
                        json.string_value)
                    {
                        save.previousMap = json.string_value;
                    }
                }
            break;

            case SAVE_SCENE_TILE:
                if (json.name) /* Null check. */
                {
                    if (strcmp(json.name, "x") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                        save.tile.x = json.integer_value;
                    else if (strcmp(json.name, "y") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                        save.tile.y = json.integer_value;
                }
            break;

            case SAVE_PROGRESS:
                if (json.name) /* Null check. */
                {
                    if (strcmp(json.name, "chapter") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                    {
                        if (json.integer_value < CHAPTER_NEW_GAME || json.integer_value > CHAPTER_FINISHED)
                        {
                            TraceLog(LOG_WARNING, "DD: The main quest chapter of save file \"%s\" (%d) is unrecognized "
                                "and the quest will default/return to chapter %d", fileName, json.integer_value,
                                save.chapter);
                        }
                        else
                            save.chapter = json.integer_value;
                    }
                    else if (strcmp(json.name, "hotDogChapter") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                    {
                        if (json.integer_value < HOT_DOG_CHAPTER_UNSTARTED ||
                            json.integer_value > HOT_DOG_CHAPTER_FINISHED)
                        {
                            TraceLog(LOG_WARNING, "DD: The hot dog side quest chapter of save file \"%s\" (%d) is "
                                "unrecognized and the side quest will default/return to chapter %d", fileName,
                                json.integer_value, save.hotDogChapter);
                        }
                        else
                            save.hotDogChapter = json.integer_value;
                    }
                    else if (strcmp(json.name, "pigtailChapter") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                    {
                        if (json.integer_value < PIGTAIL_CHAPTER_UNSTARTED ||
                            json.integer_value > PIGTAIL_CHAPTER_FINISHED)
                        {
                            TraceLog(LOG_WARNING, "DD: The pigtail side quest chapter of save file \"%s\" (%d) is "
                                "unrecognized and the side quest will default/return to chapter %d", fileName,
                                json.integer_value, save.pigtailChapter);
                        }
                        else
                            save.pigtailChapter = json.integer_value;
                    }
                    else if (strcmp(json.name, "cardClubChapter") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                    {
                        if (json.integer_value < CARD_CLUB_CHAPTER_UNSTARTED ||
                            json.integer_value > CARD_CLUB_CHAPTER_FINISHED)
                        {
                            TraceLog(LOG_WARNING, "DD: The card club side quest chapter of save file \"%s\" (%d) is "
                                "unrecognized and the side quest will default/return to chapter %d", fileName,
                                json.integer_value, save.cardClubChapter);
                        }
                        else
                            save.cardClubChapter = json.integer_value;
                    }
                }
            break;

            case SAVE_PROGRESS_CUTSCENES:
                if (json.value_type == HOJSON_TYPE_STRING && json.string_value) /* Type and null checks. */
                {
                    if (!save.HasCutscenePlayed(json.string_value)) /* If the cutscene hasn't already been added. */
                        save.cutscenes.push_back(json.string_value);
                    else /* If the cutscene was already added (because the JSON array contains duplicates). */
                    {
                        TraceLog(LOG_WARNING, "DD: Cutscene \"%s\" is recorded in save file \"%s\" more than once",
                            json.string_value, fileName);
                    }
                }
            break;

            case SAVE_PROGRESS_ITEMS:
                if (json.value_type == HOJSON_TYPE_STRING && json.string_value) /* Type and null checks. */
                {
                    if (!save.HasPickedUpItem(json.string_value)) /* If the item hasn't already been added. */
                        save.items.push_back(json.string_value);
                    else /* If the item was already added (because the JSON array contains duplicates). */
                    {
                        TraceLog(LOG_WARNING, "DD: Item \"%s\" is recorded in save file \"%s\" more than once",
                            json.string_value, fileName);
                    }
                }
            break;

            case SAVE_PLAYER:
                if (json.name) /* Null check. */
                {
                    if (strcmp(json.name, "playTimeInSeconds") == 0 && json.value_type == HOJSON_TYPE_FLOAT)
                    {
                        if (json.float_value < 0.0f)
                        {
                            TraceLog(LOG_WARNING, "DD: The play time of save file \"%s\" (%g) was negative and will "
                                "default to %g", fileName, json.float_value, save.playTimeInSeconds);
                        }
                        else
                            save.playTimeInSeconds = json.float_value;
                    }
                    else if (strcmp(json.name, "numWins") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                    {
                        if (json.integer_value < 0)
                        {
                            TraceLog(LOG_WARNING, "DD: The number of wins of save file \"%s\" (%g) was negative and "
                                "will default to %d", fileName, json.integer_value, save.numWins);
                        }
                        else
                            save.numWins = json.integer_value;
                    }
                    else if (strcmp(json.name, "numLosses") == 0 && json.value_type == HOJSON_TYPE_INTEGER)
                    {
                        if (json.integer_value < 0)
                        {
                            TraceLog(LOG_WARNING, "DD: The number of losses of save file \"%s\" (%g) was negative and "
                                "will default to %d", fileName, json.integer_value, save.numLosses);
                        }
                        else
                            save.numLosses = json.integer_value;
                    }
                }
                
            break;

            case SAVE_PLAYER_DECK:
            {
                if (index >= NUM_CARDS) /* Error check. Maybe someone edited the file and added too many cards. */
                {
                    TraceLog(LOG_WARNING, "DD: The 'deck' array of save file \"%s\" contains more indices than the "
                        "number of recognized cards (%d) and latter indices are being ignored", fileName, NUM_CARDS);
                    continue;
                }

                /* Get the number of copies of this card and ensure it's 0+. */
                int count = (int)json.integer_value;
                if (count < 0)
                {
                    TraceLog(LOG_WARNING, "DD: Save file \"%s\" contains a negative count of card ID %d (%d)", fileName,
                        index, count);
                    count = 0;
                }
                if (count > NUM_CARD_COUNT_MAX)
                {
                    TraceLog(LOG_WARNING, "DD: Save file \"%s\" contains a count of card ID %d (%d) that exceeds the "
                        "maximum count (%d)", fileName, index, count, NUM_CARD_COUNT_MAX);
                    count = NUM_CARD_COUNT_MAX;
                }

                /* The index in the array is the ID of the card. Construct a Card model for a card of that ID. */
                Card card(index);
                /* If below level eight, which allows N copies, or there's at most one copy. */
                if (card.level < 8 || count <= 1)
                    save.deck[index] = count; /* Add N copies of this card to the player's deck. */
                else /* If there are 2+ copies of a one-of-a-kind card. */
                {
                    TraceLog(LOG_WARNING, "DD: Save file \"%s\" contains more than one copy (%d) of a one-of-a-kind "
                        "card (ID %d)", fileName, count, index);
                    /* The count of this card was initialized as zero. And that's where it will stay. Nice try. */
                }

                index += 1; /* Proceed to the next index. In other words, the next card ID. */
            }
            break;

            default: break;
            }
        break;

        default: break;
        }
    }

    delete[] buffer;
    buffer = nullptr;
    UnloadFileText(content);
    content = nullptr;

    *outSavePtr = save; /* Assign a value to the output parameter successful or not. */
    return !isError; /* Return `true` to indicate a successful load or `false` if anything failed. */
}
