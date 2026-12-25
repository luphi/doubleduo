/**
 * @file map.cpp
 * @brief Implementations of map and related functions.
 */

#include "map.hpp"

#include <climits> /* INT_MAX */
#include <cmath> /* abs() */
#include <cstddef> /* size_t */
#include <cstring> /* strcmp(), strlen() */
#include <deque> /* std::deque */
#include <map> /* std::map */
#include <set> /* std::set */
#include <string> /* std::string */
#include <utility> /* std::make_pair(), std::pair */
#include <vector> /* std::vector */

using std::deque;
using std::make_pair;
using std::map;
using std::pair;
using std::set;
using std::string;
using std::vector;

#include "raylib.h"
#include "raytmx.h"

#include "character.hpp"
#include "common.hpp"
#include "constants.hpp"
#include "filesystem.hpp"
#include "globals.hpp"
#include "locale.hpp"

/** Messages to be displayed to the user when he or she reads a sign. This map uses the sign's name, or ID, as its key
 * with the value being the sign's message(s) in English. */
static map<string, vector<string>> sSignTexts;

static Texture2D sInputPromptsTexture = TEXTURE2D_INIT; /**< Texture for items (cards) the player may pick up. */

/**
 * @brief Wrapper for LoadTexture() that loads theme-appropriate images in some cases.
 * @param fileName Absolute path to an image to be loaded as a texture.
 * @return Value type object with the texture's ID and properties.
 */
static Texture2D DdLoadTexture(const char* fileName)
{
    if (!fileName) /* Null check. */
        return TEXTURE2D_INIT;

    /* Tilesets are named with a simple scheme akin to "tileset.light.png" or "tileset.dark.png" where the "light" */
    /* file is for the light theme and "dark" for dark. If configured for the dark theme, we want to substitute that */
    /* "light" with "dark" to load the equivalent dark-themed tileset. */

    /* If using the light theme or the file name does not contain "light". */
    if (gConfig.isLightTheme || strstr(fileName, "light") == nullptr)
        return LoadTexture(fileName); /* Return the requested texture, possibly a light-themed one. */

    string darkFileName = fileName; /* Create a modifiable local variable. */
    darkFileName.replace(darkFileName.find("light"), strlen("light"), "dark"); /* Replace "light" with "dark". */
    return LoadTexture(darkFileName.c_str()); /* Return the file name of the dark-themed texture. */
}

static void _PopulateSignTexts(void); /* Forward declaration. */

void InitMaps(void)
{
    SetLoadTextureCallbackTMX(DdLoadTexture); /* Set the texture-loading function called when TMXs are being loaded. */

    _PopulateSignTexts();
}

void LoadMaps(void)
{
    /* Generate the item texture programatically. This textures is small enough that this is reasonable and allows */
    /* at least some map graphics to be usable even if no assets are found on disk. To see what this looks like, */
    /* visually, open item.xcf in the "dev" assets. */
    const Color o = {/* r: */ 47,  /* g: */ 36,  /* b: */ 66,  /* a: */ 255}; /* 'o' for "outline." */
    const Color p = {/* r: */ 96,  /* g: */ 59,  /* b: */ 127, /* a: */ 255}; /* 'p' for "purple." */
    const Color m = {/* r: */ 180, /* g: */ 77,  /* b: */ 183, /* a: */ 255}; /* 'm' for "magenta." */
    const Color w = {/* r: */ 253, /* g: */ 241, /* b: */ 242, /* a: */ 255}; /* 'w' for "white." */
    const Color b = BLANK; /* 'b' for "blank." */
    Color itemData[] =
    {
        /* The upper half of this image is the light theme item. */
        b, b, b, b, o, o, o, o, b, b, b, b,
        b, b, o, o, m, m, m, m, o, o, b, b,
        b, o, m, m, m, m, m, m, m, m, o, b,
        b, o, m, m, m, m, m, m, m, m, o, b,
        o, m, m, m, m, m, m, m, m, m, m, o,
        o, m, m, m, m, m, m, m, m, m, m, o,
        o, w, w, m, m, m, m, m, m, w, w, o,
        o, w, w, w, w, w, w, w, w, w, w, o,
        b, o, w, w, w, w, w, w, w, w, o, b,
        b, o, w, w, w, w, w, w, w, w, o, b,
        b, b, o, o, w, w, w, w, o, o, b, b,
        b, b, b, b, o, o, o, o, b, b, b, b,
        /* The lower half of this image is the dark theme item. Just live the above, but darker colors. */
        b, b, b, b, o, o, o, o, b, b, b, b,
        b, b, o, o, p, p, p, p, o, o, b, b,
        b, o, p, p, p, p, p, p, p, p, o, b,
        b, o, p, p, p, p, p, p, p, p, o, b,
        o, p, p, p, p, p, p, p, p, p, p, o,
        o, p, p, p, p, p, p, p, p, p, p, o,
        o, m, m, p, p, p, p, p, p, m, m, o,
        o, m, m, m, m, m, m, m, m, m, m, o,
        b, o, m, m, m, m, m, m, m, m, o, b,
        b, o, m, m, m, m, m, m, m, m, o, b,
        b, b, o, o, m, m, m, m, o, o, b, b,
        b, b, b, b, o, o, o, o, b, b, b, b
    };
    const Image itemImage =
    {
        /* data: */ itemData,
        /* width: */ 12, /* 12 pixels wide. */
        /* height: */ 24, /* 24 pixels tall. */
        /* mipmaps: */ 1,
        /* format: */ PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 /* Typical RGBA. */
    };
    sInputPromptsTexture = LoadTextureFromImage(itemImage);
    /* Normally, UnloadImage() would be called on an image. However, the image and data here are allocated on the */
    /* stack and will be safely freed when this function exits. */
}

void UnloadMaps(void)
{
    UnloadTexture(sInputPromptsTexture);
}

Map::Map(void)
{
    this->name = "";
    this->tmxPtr = nullptr;
    this->widthInTiles = 0;
    this->heightInTiles = 0;
    this->widthOfTile = 0;
    this->heightOfTile = 0;
    this->minCardLevel = MINIMUM_CARD_LEVEL;
    this->maxCardLevel = MINIMUM_CARD_LEVEL;
    this->musicFileName = "";
}

Map::Map(TmxMap* tmxPtr, const string& name) : Map()
{
    if (tmxPtr) /* Null check. */
    {
        this->name =  name; /* Do this first. This member variable is used for logging during construction. */
        this->_ConstructFromTmx(tmxPtr, name);
    }
    else
        TraceLog(LOG_WARNING, "DD: Tried to create a map from a null TMX pointer");
}

bool Map::Step(bool isLimited /* = false */)
{
    bool isConsumed = false;

    if (!this->_walksMap.empty())
    {
        this->_WalkStep();
        isConsumed = true;
    }

    if (!isLimited) /* If not limited to just performing the walk step. */
    {
        /* Have NPCs update themselves. */
        for (pair<const string, NonPlayerCharacter>& pair : this->npcs)
        {
            /* The NPC's step returns `true` if something changed so this line means 'isConsumed' becomes or remains */
            /* `true` if any NPC's step led to a change. */
            isConsumed = pair.second.Step(this) || isConsumed;
        }
    }

    return isConsumed;
}

bool Map::IsEmpty(const Vector2i& tile) const
{
    /* Return `true` to indicate the tile is empty/open/free/occupiable/etc. if the tile is within the bounds of the */
    /* map, is not a wall, is not occupied by a character, and doesn't have an item sitting on it. */
    return this->_IsTileInMap(tile) && !this->IsWall(tile) && !this->IsOccupied(tile) && !this->HasItem(tile);
}

bool Map::IsOccupied(const Vector2i& tile) const
{
    /* Return `true` if the tile is in-bounds and is currently flagged as occupied. */
    return this->_IsTileInMap(tile) && this->_occupiedByGrid[tile.x][tile.y];
}

bool Map::IsOccupiedBy(const Vector2i& tile, Character* characterPtr) const
{
    /* Return `true` if the tile is in-bounds, the given character pointer is not null, and the tile is currently */
    /* flagged as occupied by said character. */
    return this->_IsTileInMap(tile) && characterPtr && this->_occupiedByGrid[tile.x][tile.y] == characterPtr;
}

bool Map::IsWall(const Vector2i& tile) const
{
    /* Return `true` if the tile is implicitly a wall due to being out-of-bounds or if was explicitly identified as a */
    /* wall in the TMX. */
    return !this->_IsTileInMap(tile) || this->_isWallGrid[tile.x][tile.y];
}

bool Map::CanMoveTo(Character* characterPtr, const Vector2i& tile) const
{
    /* Return `true` if the tile is in-bounds, the character pointer is non-null, the tile is not occupied by another */
    /* character, the tile doesn't have an item on it, and the tile is not identified as a wall. */
    return this->_IsTileInMap(tile) && characterPtr && !this->_isWallGrid[tile.x][tile.y] && !this->HasItem(tile) &&
        (!this->_occupiedByGrid[tile.x][tile.y] || this->_occupiedByGrid[tile.x][tile.y] == characterPtr);
}

bool Map::IsAdjacent(const Vector2i& tile1, const Vector2i& tile2) const
{
    /* Return `true` if both tiles are in the map and the distance between them is exactly one. It may not look like */
    /* it, but this is the Pythagorean theorem. With everything being one, squares and square roots aren't needed. */
    return this->_IsTileInMap(tile1) && this->_IsTileInMap(tile2) &&
        abs(tile1.x - tile2.x) + abs(tile1.y - tile2.y) == 1;
}

Rectangle Map::GetTileRect(const Vector2i& tile) const
{
    return RectangleiToRectangle(this->GetTileRecti(tile));
}

Rectanglei Map::GetTileRecti(const Vector2i& tile) const
{
    if (this->_IsTileInMap(tile)) /* Bounds check */
    {
        return
        {
            /* x: */ tile.x * this->widthOfTile,
            /* y: */ tile.y * this->heightOfTile,
            /* width: */ this->widthOfTile,
            /* height: */ this->heightOfTile
        };
    }

    return RECTANGLEI_INIT;
}

Vector2i Map::GetAdjacentTile(const Vector2i& tile, int direction) const
{
    Vector2i adjacentTile = tile;

    switch (direction)
    {
    case DIRECTION_SOUTH: adjacentTile.y += 1; break;
    case DIRECTION_EAST:  adjacentTile.x += 1; break;
    case DIRECTION_NORTH: adjacentTile.y -= 1; break;
    case DIRECTION_WEST:  adjacentTile.x -= 1; break;
    default: break; /* Return the given tile. */
    }

    return adjacentTile;
}

/* static */ string Map::GetReadableMapName(const string& name)
{
    if (strcmp(MAP_1F_CAVE_NAME, name.c_str()) == 0)
        return "CAVE 1F";
    else if (strcmp(MAP_1F_HALL_NAME, name.c_str()) == 0)
        return "HALL 1F";
    else if (strcmp(MAP_2F_CAVE_NAME, name.c_str()) == 0)
        return "CAVE 2F";
    else if (strcmp(MAP_2F_HALL_NAME, name.c_str()) == 0)
        return "HALL 2F";
    else if (strcmp(MAP_3F_CAVE_NAME, name.c_str()) == 0)
        return "CAVE 3F";
    else if (strcmp(MAP_3F_OFFICE_NAME, name.c_str()) == 0)
        return "OFFICE 3F";
    else if (strcmp(MAP_BALLROOM_NAME, name.c_str()) == 0)
        return "BALLROOM";
    else if (strcmp(MAP_BASEMENT_NAME, name.c_str()) == 0)
        return "BASEMENT";
    else if (strcmp(MAP_CAFETERIA_NAME, name.c_str()) == 0)
        return "CAFETERIA";
    else if (strcmp(MAP_CAFETERIA_PATH_NAME, name.c_str()) == 0)
        return "CAFETERIA PATH";
    else if (strcmp(MAP_CARDS_ROOM_HORIZONTAL_NAME, name.c_str()) == 0 ||
        strcmp(MAP_CARDS_ROOM_VERTICAL_NAME, name.c_str()) == 0)
    {
        return "CARDS ROOM"; /* The cards screen doesn't allow saving. Someone's messing with the save file. */
    }
    else if (strcmp(MAP_CLASSROOM_NORTHEAST_NAME, name.c_str()) == 0)
        return "NE CLASSROOM";
    else if (strcmp(MAP_CLASSROOM_NORTHWEST_NAME, name.c_str()) == 0)
        return "NW CLASSROOM";
    else if (strcmp(MAP_CLASSROOM_SOUTHEAST_NAME, name.c_str()) == 0)
        return "SE CLASSROOM";
    else if (strcmp(MAP_CLASSROOM_SOUTHWEST_NAME, name.c_str()) == 0)
        return "SW CLASSROOM";
    else if (strcmp(MAP_DEV_NAME, name.c_str()) == 0)
        return "DEV ROOM";
    else if (strcmp(MAP_DORMITORY_NAME, name.c_str()) == 0)
        return "DORMITORY";
    else if (strcmp(MAP_DORMITORY_PATH_NAME, name.c_str()) == 0)
        return "DORM PATH";
    else if (strcmp(MAP_DORMITORY_ROOM_NORTHEAST_NAME, name.c_str()) == 0)
        return "E DORM ROOM";
    else if (strcmp(MAP_DORMITORY_ROOM_NORTHWEST_NAME, name.c_str()) == 0)
        return "W DORM ROOM";
    else if (strcmp(MAP_DORMITORY_SECRET_NAME, name.c_str()) == 0)
        return "DORM SECRET";
    else if (strcmp(MAP_ELEVATOR_NAME, name.c_str()) == 0)
        return "ELEVATOR";
    else if (strcmp(MAP_FRONT_GATE_NAME, name.c_str()) == 0)
        return "FRONT GATE";
    else if (strcmp(MAP_INFIRMARY_NAME, name.c_str()) == 0)
        return "INFIRMARY";
    else if (strcmp(MAP_INFIRMARY_PATH_NAME, name.c_str()) == 0)
        return "INFIRMARY PATH";
    else if (strcmp(MAP_INFIRMARY_ROOM_NORTHEAST, name.c_str()) == 0)
        return "E INFIRM ROOM";
    else if (strcmp(MAP_INFIRMARY_ROOM_NORTHWEST, name.c_str()) == 0)
        return "W INFIRM ROOM";
    else if (strcmp(MAP_LIBRARY_NAME, name.c_str()) == 0)
        return "LIBRARY";
    else if (strcmp(MAP_LIBRARY_PATH_NAME, name.c_str()) == 0)
        return "LIBRARY PATH";
    else if (strcmp(MAP_TRAINING_NAME, name.c_str()) == 0)
        return "TRAINING CENTER";
    else if (strcmp(MAP_TRAINING_DECK_NAME, name.c_str()) == 0)
        return "TRAINING DECK";
    else if (strcmp(MAP_TRAINING_PATH_NAME, name.c_str()) == 0)
        return "TRAINING PATH";
    else if (strcmp(MAP_PARKING_NAME, name.c_str()) == 0)
        return "PARKING";
    else if (strcmp(MAP_PARKING_PATH_NAME, name.c_str()) == 0)
        return "PARKING PATH";
    else if (strcmp(MAP_PROMENADE_NAME, name.c_str()) == 0)
        return "PROMENADE";
    else if (strcmp(MAP_QUAD_NAME, name.c_str()) == 0)
        return "QUAD";
    else if (strcmp(MAP_QUAD_PATH_NAME, name.c_str()) == 0)
        return "QUAD PATH";
    else if (strcmp(MAP_RECEPTION_NAME, name.c_str()) == 0)
        return "RECEPTION GATE";
    else if (strcmp(MAP_SILVER_NAME, name.c_str()) == 0)
        return "SILVER";
    else if (strcmp(MAP_SILVER_LOBBY_NAME, name.c_str()) == 0)
        return "SILVER LOBBY";

    return "UNKNOWN MAP";
}

/* static */ bool Map::TryGetSignMessages(const string& name, vector<string>* outDialoguesPtr)
{
    if (!outDialoguesPtr) /* Null check. */
        return false;

    if (!name.empty()) /* If the (sign's) name is not empty. */
    {
        if (sSignTexts.count(name) > 0) /* If this sign name is recognized and mapped to a message. */
        {
            for (const string& text : sSignTexts[name])
                outDialoguesPtr->push_back(text);
            return true;
        }
        else /* If the name isn't mapped to a sign message. */
        {
            TraceLog(LOG_WARNING, "DD: Dialogues of a map sign were requested but the sign's name (\"%s\") was not "
                "recognized", name.c_str());
        }
    }
    else /* If the name is an empty string. (i.e. The map maker forgot to type a 'name' for the property.)*/
        TraceLog(LOG_WARNING, "DD: Dialogues of a sign were requested but the sign's name was empty");

    return false;
}

bool Map::TryGetPortalByName(const string& name, Portal* outPortalPtr) const
{
    if (!outPortalPtr) /* Null check. */
        return false;

    for (const Portal& portal : this->_portals)
    {
        if (portal.name == name)
        {
            *outPortalPtr = portal;
            return true;
        }
    }

    *outPortalPtr = PORTAL_INIT; /* Assign a zeroed portal to the output just so it isn't based on random memory. */
    return false;
}

bool Map::TryGetPortalAt(const Vector2i& tile, Portal* outPortalPtr) const
{
    if (!outPortalPtr) /* Null check. */
        return false;

    for (const Portal& portal : this->_portals)
    {
        if (tile == portal.tile)
        {
            *outPortalPtr = portal;
            return true;
        }
    }

    *outPortalPtr = PORTAL_INIT; /* Assign a zeroed portal to the output just so it isn't based on random memory. */
    return false;
}

bool Map::TryGetNpcByName(const string& name, NonPlayerCharacter* outNpcPtr) const
{
    if (!outNpcPtr) /* Null check. */
        return false;

    if (this->npcs.count(name) > 0) /* If the NPC's name is mapped to an NPC model. (i.e. It's in this map.) */
    {
        *outNpcPtr = this->npcs.at(name);
        return true;
    }

    *outNpcPtr = NonPlayerCharacter(); /* Assign a default model to the output so it isn't based on random memory. */
    return false;
}

bool Map::TryGetNpcAt(const Vector2i& tile, NonPlayerCharacter* outNpcPtr) const
{
    if (!outNpcPtr) /* Null check. */
        return false;

    /* Search for the NPC by its tile. */
    for (const pair<const string, NonPlayerCharacter>& pair : this->npcs)
    {
        const NonPlayerCharacter& npc = pair.second; /* Alias and reference to the instance in 'npcs'. */
        /* If the NPC's tile matches the given tile and the NPC isn't currently moving from one tile to another. */
        if (tile == npc.tile && !npc.IsMoving())
        {
            *outNpcPtr = npc;
            return true;
        }
    }

    *outNpcPtr = NonPlayerCharacter(); /* Assign a default model to the output so it isn't based on random memory. */
    return false;
}

bool Map::TryGetInteractableAt(const Vector2i& tile, Interactable* outInteractablePtr) const
{
    if (!outInteractablePtr) /* Null check. */
        return false;

    for (const Interactable& interactable : this->_interactables)
    {
        if (tile == interactable.tile)
        {
            *outInteractablePtr = interactable;
            return true;
        }
    }

    *outInteractablePtr = INTERACTABLE_INIT; /* Assign a zeroed interactable to the output just in case. */
    return false;
}

bool Map::TryGetTrapAt(const Vector2i& tile, Trap* outTrapPtr) const
{
    if (!outTrapPtr) /* Null check. */
        return false;

    for (const Trap& trap : this->_traps)
    {
        if (tile == trap.tile)
        {
            *outTrapPtr = trap;
            return true;
        }
    }

    *outTrapPtr = TRAP_INIT; /* Assign a zeroed trap to the output just in case. */
    return false;
}

bool Map::TryGetTileAtPoint(const Vector2i& point, Vector2i* outTilePtr) const
{
    if (!outTilePtr || this->widthOfTile <= 0 || this->heightOfTile <= 0) /* Null and division by zero checks. */
        return false;

    /* Make use of integer division to round down to the correct tile. For example, assuming 16x16 tiles, point */
    /* (20, 20) will become (20 / 16, 20 / 16) = (1, 1) which is the equivalent tile. */
    *outTilePtr = {/* x: */ point.x / this->widthOfTile, /* y: */ point.y / this->heightOfTile};

    /* Return `true` if the calculated tile is within the bounds of the map. */
    return this->_IsTileInMap(*outTilePtr);
}

bool Map::TryGetCanvasByName(const string& name, Rectanglei* outCanvasPtr) const
{
    if (!outCanvasPtr) /* Null check. */
        return false;

    if (this->_canvases.count(name)) /* If the name was mapped to a canvas (`true` due to the count not being zero). */
    {
        *outCanvasPtr = this->_canvases.at(name);
        return true;
    }

    *outCanvasPtr = RECTANGLEI_INIT; /* Assign a zeroed value to the output just in case. */
    return false;
}

bool Map::TryGetTargetByName(const string& name, Vector2* outTargetPtr) const
{
    if (!outTargetPtr) /* Null check. */
        return false;

    if (this->_targets.count(name)) /* If the name was mapped to a target (`true` due to the count not being zero). */
    {
        *outTargetPtr = this->_targets.at(name);
        return true;
    }

    *outTargetPtr = VECTOR2_INIT; /* Assign a zeroed value to the output just in case. */
    return false;
}

void Map::SetOccupiedBy(const Vector2i& tile, Character* characterPtr)
{
    if (this->_IsTileInMap(tile)) /* Bounds check. */
        this->_occupiedByGrid[tile.x][tile.y] = characterPtr;
}

string Map::GetElevatorExit(void) const
{
    for (const Portal& portal : this->_portals)
    {
        if (portal.name == PORTAL_ELEVATOR_EXIT_NAME)
            return portal.toMapName;
    }

    return "";
}

void Map::SetElevatorExit(const string& toMapName)
{
    if (this->name != MAP_ELEVATOR_NAME) /* If this isn't the elevator map. */
    {
        /* This isn't necessarily a problem. The loop below would never find the portal leading to no changes. But, */
        /* we expect this method only to be called on the elevator map so let's log a warning and exit early. */
        TraceLog(LOG_WARNING, "DD: Map::SetElevatorExit() called on a map (\"%s\") other than \"%s\" to assign the "
            "elevator's exit to \"%s\"", this->name.c_str(), MAP_ELEVATOR_NAME, toMapName.c_str());
        return;
    }

    bool isSet = false;
    for (Portal& portal : this->_portals)
    {
        if (portal.name == PORTAL_ELEVATOR_EXIT_NAME)
        {
            portal.toMapName = toMapName;
            isSet = true;
            /* Continue looping to look for other matching portals. Although portals are defined with a single object */
            /* in the TMX, the object may span multiple tiles resulting in multiple portals. */
        }
    }

    if (!isSet)
        TraceLog(LOG_WARNING, "DD: Failed to set elevator exit to \"%s\"", toMapName.c_str());
}

bool Map::TrySetNpcDirection(const string& name, int direction)
{
    if (this->npcs.count(name) > 0)
    {
        NonPlayerCharacter& npc = this->npcs[name];
        npc.direction = direction; /* Have the NPC look in the given direciton. */
        /* Rewind the NPC's stopwatch so it doesn't decide to look around or roam any time soon. */
        npc.actionStopwatchInSeconds -= NON_PLAYER_CHARACTER_MINIMUM_ACTION_INTERVAL_IN_SECONDS;
        return true;
    }

    return false;
}

bool Map::TrySpawnNpcOnTile(const string& name, const Vector2i& tile, int direction /* = DIRECTION_SOUTH */,
    bool isRoaming /* = false */, bool isTurning /* = false */, int roamDistanceInTiles /* = 0 */)
{
    if (name.empty())
    {
        TraceLog(LOG_WARNING, "DD: Failed to spawn an NPC on tile %s of map \"%s\" because the NPC's name was empty",
            Vector2iToString(tile).c_str(), this->name.c_str());
        return false;
    }
    /* The tile still needs to be checked to confirm its unoccupied. That will come after getting the NPC model. */

    bool wasInMap = this->npcs.count(name) > 0; /* `true` if the NPC had already been spawned before this call. */
    if (!wasInMap) /* If the NPC is being fully spawn meaning it isn't in this map's std::map of NPCs yet. */
    {
        /* Try to get the NPC from knowing its name. */
        NonPlayerCharacter npc; /* Output parameter. */
        if (!TryGetNpc(name, &npc)) /* If the NPC could not be retrieved. */
        {
            TraceLog(LOG_WARNING, "DD: Failed to spawn NPC \"%s\" on tile %s of map \"%s\"", name.c_str(),
                Vector2iToString(tile).c_str(), this->name.c_str());
            return false;
        }

        this->npcs[name] = npc; /* Add a copy of this NPC to this map's collection of NPCs. */
    }

    /* Point to the instance of the NPC in the NPC collection. This is the in-memory object that matters and the only */
    /* one we should be modifying. */
    NonPlayerCharacter* npcPtr = &(this->npcs[name]); /* 'npcPtr' now points to the instance in the std::map. */

    /* Assign properties to the NPC. */
    npcPtr->direction           = direction;
    npcPtr->isRoaming           = isRoaming;
    npcPtr->isTurning           = isTurning;
    npcPtr->roamDistanceInTiles = roamDistanceInTiles;

    /* If the NPC was already in the map and is being spawned elsewhere, remember where it was before. */
    const Vector2i prevTile = npcPtr->tile;

    if (name.empty())
    {
        TraceLog(LOG_WARNING, "DD: Failed to place an NPC on tile %s of map \"%s\" because the NPC's name was empty",
            Vector2iToString(tile).c_str(), this->name.c_str());
        return false;
    }
    else if (this->npcs.count(name) == 0) /* If the key, the NPC's name, is not mapped. */
    {
        TraceLog(LOG_WARNING, "DD: Unable to place NPC \"%s\" on tile %s because the NPC is not currently in the map "
            "(\"%s\")", name.c_str(), Vector2iToString(tile).c_str(), this->name.c_str());
        return false;
    }

    if (this->TryPlaceCharacterOnTile(&(this->npcs[name]), tile)) /* If the NPC is now on and owns the tile. */
    {
        TraceLog(LOG_DEBUG, "DD: Spawned NPC \"%s\" on tile %s of map \"%s\"", name.c_str(),
            Vector2iToString(tile).c_str(), this->name.c_str());
        npcPtr->home = tile; /* Update the NPC's home tile to this one. If it roams, this tile will be its reference. */
        if (wasInMap && tile != prevTile) /* If the NPC was already in this map and standing on another tile. */
            this->SetOccupiedBy(prevTile, nullptr); /* Unreserve the previous tile. */
        return true;
    }
    else /* If the NPC could not be placed on the tile due to being a wall, occupied, or whatever else. */
    {
        TraceLog(LOG_WARNING, "DD: NPC \"%s\" could not be spawned on tile %s of map \"%s\"", name.c_str(),
            Vector2iToString(tile).c_str(), this->name.c_str());
        if (!wasInMap) /* If the NPC was not in the map before this call. */
            (void)this->TryDespawnNpc(name); /* Remove the NPC. */
        return false;
    }
}

bool Map::TryDespawnNpc(const string& name)
{
    if (this->npcs.count(name) > 0) /* If the map of NPCs has a key with this NPC's name (i.e. the NPC's in the map). */
    {
        const Vector2i tile = this->npcs[name].tile;
        this->SetOccupiedBy(tile, nullptr); /* Mark the NPC's tile as unoccupied. */
        (void)this->npcs.erase(name); /* Remove the NPC from the map (both the collection and the scene). */
        TraceLog(LOG_DEBUG, "DD: Despawned NPC \"%s\" from tile %s of map \"%s\"", name.c_str(),
            Vector2iToString(tile).c_str(), this->name.c_str());
        return true;
    }
    else
    {
        TraceLog(LOG_WARNING, "DD: Unable to despawn NPC \"%s\" from map \"%s\" because the NPC could not be found",
            name.c_str(), this->name.c_str());
        return false;
    }
}

bool Map::TryWalkCharacterTo(Character* characterPtr, const Vector2i& tile,
    function<void(Vector2i)> onDone /* = nullptr */)
{
    if (!characterPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null character pointer was passed to Map::TryWalkCharacterTo()");
        return false;
    }

    if (characterPtr->tile == tile) /* If the character is already on the destination tile. */
    {
        if (onDone)
            onDone(tile);
        return true;
    }

    /* Use pathfinding to get a path to the tile. This function returns a dequeue of contiguous tiles to walk on. */
    deque<Vector2i> path; /* Output parameter. */
    if (!this->_TryGetPath(characterPtr->tile, tile, &path)) /* If no path could be found. */
        return false; /* No logging, just returning. This is expected to fail from time to time. */

    /* NOTE: _TryGetPath() does not output a path containing the origin tile, 'characterPtr->' tile, and it will not */
    /*       return `true` if the path is empty. This means we can skip checks for both cases. */

    /* Store necessary information and let _WalkStep() take it from here. */
    this->_walksMap[characterPtr] = {/* path: */ path, /* onDone: */ onDone};
    return true;
}

bool Map::TryWalkNpcTo(const string& name, const Vector2i& tile, function<void(Vector2i)> onDone /* = nullptr */)
{
    if (name.empty())
    {
        TraceLog(LOG_WARNING, "DD: An empty NPC name (\"%s\") was passed to Map::TryWalkNpcTo()", name.c_str());
        return false;
    }
    else if (this->npcs.count(name) == 0) /* If the NPC with this ID is not in the map. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to walk NPC \"%s\" to tile %s but it is not in map \"%s\"", name.c_str(),
            Vector2iToString(tile).c_str(), this->name.c_str());
        return false;
    }

    /* Borrow the generic method for the rest of the work. */
    return this->TryWalkCharacterTo(&(this->npcs[name]), tile, onDone);
}

bool Map::TryPlaceCharacterOnTile(Character* characterPtr, const Vector2i& tile)
{
    if (!characterPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: Map::TryPlaceCharacterOnTile() called with a null character pointer");
        return false;
    }

    /* If the tile is in-bounds, not a wall, and not occupied by another character. This is also a bounds check. */
    if (!this->IsWall(tile) &&
        (!this->_occupiedByGrid[tile.x][tile.y] || this->_occupiedByGrid[tile.x][tile.y] == characterPtr))
    {
        /* Place the character on the tile by updating its tile and (destination) rectangle properties to match the */
        /* tile's X and Y positions and dimensions, respectively. */
        characterPtr->tile = tile;
        characterPtr->rect = this->GetTileRect(tile);

        this->_occupiedByGrid[tile.x][tile.y] = characterPtr; /* Mark this tile as occupied by this character. */
        return true;
    }
    else if (this->IsWall(tile))
    {
        TraceLog(LOG_WARNING, "DD: Failed to place a character \"%s\" on tile %s of map \"%s\" because the tile is a "
            "wall or out-of-bounds", characterPtr->name.c_str(), Vector2iToString(tile).c_str(), this->name.c_str());
    }
    else if (this->_occupiedByGrid[tile.x][tile.y] && this->_occupiedByGrid[tile.x][tile.y] != characterPtr)
    {
        TraceLog(LOG_WARNING, "DD: Failed to place a character \"%s\" on tile %s of map \"%s\" because the tile is "
            "occupied by another character (\"%s\")", characterPtr->name.c_str(), Vector2iToString(tile).c_str(),
            this->name.c_str(), this->_occupiedByGrid[tile.x][tile.y]->name.c_str());
    }

    return false;
}

bool Map::HasItem(const Vector2i& tile) const
{
    for (const Item& item : this->items)
    {
        if (item.tile == tile)
            return true;
    }

    return false;
}

bool Map::TryGetItemAt(const Vector2i& tile, Item* outItemPtr)
{
    if (!outItemPtr) /* Null check. */
        return false;

    for (const Item& item : this->items)
    {
        if (item.tile == tile)
        {
            *outItemPtr = item;
            return true;
        }
    }

    *outItemPtr = ITEM_INIT;
    return false;
}

bool Map::TryRemoveItem(const Vector2i& tile)
{
    if (!_IsTileInMap(tile)) /* Bounds check. */
    {
        TraceLog(LOG_WARNING, "DD: Attempted to remove an item on out-of-bounds tile %s of map \"%s\"",
            Vector2iToString(tile).c_str(), this->name.c_str());
        return false;
    }

    for (vector<Item>::iterator it = this->items.begin(); it != this->items.end(); it++)
    {
        if (it->tile == tile)
        {
            (void)this->items.erase(it);
            return true;
        }
    }

    return false;
}

/* static */ bool Map::TryLoad(const string& name, Map* outMapPtr)
{
    if (!outMapPtr) /* Null check. */
        return false; /* The caller cannot get the map if there's no variable to assign it to. */

    const string path = PathAppend(GetMapsDirectory(), name);
    TraceLog(LOG_DEBUG, "DD: Loading TMX \"%s\" (%s)", name.c_str(), path.c_str());
    TmxMap* tmxPtr = LoadTMX(path.c_str());

    if (!tmxPtr) /* LoadTMXFromMemory() returns null if loading failed. So, if loading failed. */
    {
        TraceLog(LOG_ERROR, "DD: Failed to load map \"%s\"", name.c_str());
        /* Assign a default (empty) model to the output parameter just so it's not based on random memory. */
        *outMapPtr = Map();
        return false;
    }

    *outMapPtr = Map(tmxPtr, name); /* Construct the model from the TMX and assign it to the output parameter. */
    return true;
}

/* static */ void Map::Unload(Map* mapPtr)
{
    if (!mapPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: Map::Unload() was passed a null pointer");
        return;
    }

    if (!mapPtr->name.empty())
        TraceLog(LOG_DEBUG, "DD: Unloading map \"%s\"", mapPtr->name.c_str());

    if (mapPtr->tmxPtr) /* Null check. */
        UnloadTMX(mapPtr->tmxPtr);

    /* Empty or zero every variable. */
    mapPtr->name = "";
    mapPtr->tmxPtr = nullptr;
    mapPtr->widthInTiles = 0;
    mapPtr->heightInTiles = 0;
    mapPtr->widthOfTile = 0;
    mapPtr->heightOfTile = 0;
    mapPtr->npcs.clear();
    mapPtr->_portals.clear();
    mapPtr->_traps.clear();
    mapPtr->_interactables.clear();
    mapPtr->items.clear();
    mapPtr->_canvases.clear();
    mapPtr->_targets.clear();
    mapPtr->_isWallGrid.clear();
    mapPtr->_occupiedByGrid.clear();
    mapPtr->_walksMap.clear();
}

void Map::_ConstructFromTmx(TmxMap* tmxPtr, const string& name)
{
    if (!tmxPtr) /* Null check. */
        return;

    this->tmxPtr = tmxPtr;
    this->widthInTiles = tmxPtr->width;
    this->heightInTiles = tmxPtr->height;
    this->widthOfTile = tmxPtr->tileWidth;
    this->heightOfTile = tmxPtr->tileHeight;

    /* Create 2D grids for "is occupied" and "is wall" flags. These grids match the dimensions of the map meaning */
    /* each index represents a tile in the map. Each index is initialized to `false`. */
    for (int i = 0; i < this->widthInTiles; i++)
    {
        this->_isWallGrid.push_back(vector<bool>());
        this->_occupiedByGrid.push_back(vector<Character*>());
        for (int j = 0; j < this->heightInTiles; j++)
        {
            this->_isWallGrid[i].push_back(false);
            this->_occupiedByGrid[i].push_back(nullptr);
        }
    }

    /* Check properties that apply the whole map. This includes card levels and music, both are optional. */
    for (uint32_t i = 0; i < tmxPtr->propertiesLength; i++)
    {
        const TmxProperty& property = tmxPtr->properties[i];
        if (property.name) /* Null check. */
        {
            if (strcmp(property.name, MINIMUM_CARD_LEVEL_PROPERTY) == 0 && property.type == PROPERTY_TYPE_INT)
                this->minCardLevel = property.intValue; /* This value is checked, and compared to the max, later. */
            else if (strcmp(property.name, MAXIMUM_CARD_LEVEL_PROPERTY) == 0 && property.type == PROPERTY_TYPE_INT)
                this->maxCardLevel = property.intValue; /* This value is checked, and compared to the min, later. */
            else if (strcmp(property.name, MUSIC_PROPERTY) == 0 && property.type == PROPERTY_TYPE_STRING &&
                property.stringValue) /* If this map property identifies music and its string value is set. */
            {
                this->musicFileName = property.stringValue; /* The string should be a base file name (of music). */
            }
        }
    }

    /* Double-check the card levels that came from the top-level map properties. */
    if (this->minCardLevel > this->maxCardLevel)
    {
        TraceLog(LOG_WARNING, "DD: For map \"%s\", the minimum card level property's (\"%s\") value (%d) exceeded its "
            "maximum card level property's (\"%s\") value (%d)", name.c_str(), MINIMUM_CARD_LEVEL_PROPERTY,
            this->minCardLevel, MAXIMUM_CARD_LEVEL_PROPERTY, this->maxCardLevel);
        this->minCardLevel = MINIMUM_CARD_LEVEL;
        this->maxCardLevel = MINIMUM_CARD_LEVEL;
    }
    if (this->minCardLevel < MINIMUM_CARD_LEVEL)
    {
        TraceLog(LOG_WARNING, "DD: The minimum card level property (\"%s\") (%d) of map \"%s\" is less than the "
            "minimum card level (%d)", MINIMUM_CARD_LEVEL_PROPERTY, this->minCardLevel, name.c_str(),
            MINIMUM_CARD_LEVEL);
        this->minCardLevel = MINIMUM_CARD_LEVEL;
    }
    else if (this->minCardLevel >= UNIQUE_CARD_LEVEL)
    {
        TraceLog(LOG_WARNING, "DD: The minimum card level property (\"%s\") (%d) of map \"%s\" is greater than or "
            "equal to the unique card level (%d)", MINIMUM_CARD_LEVEL_PROPERTY, this->minCardLevel, name.c_str(),
            UNIQUE_CARD_LEVEL);
        this->minCardLevel = MINIMUM_CARD_LEVEL;
    }
    if (this->maxCardLevel < MINIMUM_CARD_LEVEL)
    {
        TraceLog(LOG_WARNING, "DD: The maximum card level property (\"%s\") (%d) of map \"%s\" is less than the "
            "minimum card level (%d)", MAXIMUM_CARD_LEVEL_PROPERTY, this->maxCardLevel, name.c_str(),
            MAXIMUM_CARD_LEVEL);
        this->maxCardLevel = this->minCardLevel;
    }
    else if (this->maxCardLevel >= UNIQUE_CARD_LEVEL)
    {
        TraceLog(LOG_WARNING, "DD: The maximum card level property (\"%s\") (%d) of map \"%s\" is greater than or "
            "equal to the unique card level (%d)", MAXIMUM_CARD_LEVEL_PROPERTY, this->maxCardLevel, name.c_str(),
            UNIQUE_CARD_LEVEL);
        this->maxCardLevel = this->minCardLevel;
    }

    for (uint32_t i = 0; i < tmxPtr->layersLength; i++)
    {
        const TmxLayer& layer = tmxPtr->layers[i]; /* Alias. */

        if (layer.type == LAYER_TYPE_OBJECT_GROUP)
        {
            const TmxObjectGroup& objectGroup = layer.exact.objectGroup;

            if (strcmp(layer.name, WALLS_LAYER_NAME) == 0)
            {
                for (uint32_t j = 0; j < objectGroup.objectsLength; j++)
                {
                    vector<Vector2i> tiles; /* Output parameter. */
                    if (this->_TryConstructTilesFromObject(objectGroup.objects[j], &tiles))
                    {
                        for (const Vector2i& tile : tiles)
                        {
                            if (this->_IsTileInMap(tile)) /* Bounds check. */
                                this->_isWallGrid[tile.x][tile.y] = true; /* Flag this tile as a wall. */
                        }
                    }
                }
            }
            else if (strcmp(layer.name, ENTRANCES_LAYER_NAME) == 0 || strcmp(layer.name, EXITS_LAYER_NAME) == 0)
            {
                for (uint32_t j = 0; j < objectGroup.objectsLength; j++)
                {
                    vector<Portal> portals; /* Output parameter. */
                    if (this->_TryConstructPortalsFromObject(objectGroup.objects[j], &portals))
                    {
                        for (const Portal& portal : portals)
                            this->_portals.push_back(portal);
                    }
                }
            }
            else if (strcmp(layer.name, NPCS_LAYER_NAME) == 0)
            {
                for (uint32_t j = 0; j < objectGroup.objectsLength; j++)
                {
                    NonPlayerCharacter npc; /* Output parameter. */
                    if (this->_TryConstructNpcFromObject(objectGroup.objects[j], &npc) &&
                        (npc.condition.Evaluate() || npc.condition.isDefault))
                    {
                        /* Try to spawn the NPC on its home tile. Unless the map maker messed up, this won't fail. */
                        if (!this->TrySpawnNpcOnTile(npc.name, npc.tile, npc.direction, npc.isRoaming, npc.isTurning,
                            npc.roamDistanceInTiles))
                        {
                            TraceLog(LOG_WARNING, "DD: Unable to place NPC \"%s\" on tile %s of map \"%s\"",
                                npc.name.c_str(), Vector2iToString(npc.tile).c_str(), this->name.c_str());
                        }
                    }
                }
            }
            else if (strcmp(layer.name, INTERACTABLES_LAYER_NAME) == 0)
            {
                for (uint32_t j = 0; j < objectGroup.objectsLength; j++)
                {
                    vector<Interactable> interactables; /* Output parameter. */
                    if (this->_TryConstructInteractablesFromObject(objectGroup.objects[j], &interactables))
                    {
                        for (const Interactable& interactable : interactables)
                            this->_interactables.push_back(interactable);
                    }
                }
            }
            else if (strcmp(layer.name, ITEMS_LAYER_NAME) == 0)
            {
                for (uint32_t j = 0; j < objectGroup.objectsLength; j++)
                {
                    Item item; /* Output parameter. */
                    if (this->_TryConstructItemFromObject(objectGroup.objects[j], &item))
                    {
                        if (!gSave.HasPickedUpItem(item.name.c_str())) /* If the item has not been picked up yet. */
                            this->items.push_back(item);
                    }
                }
            }
            else if (strcmp(layer.name, TRAPS_LAYER_NAME) == 0)
            {
                for (uint32_t j = 0; j < objectGroup.objectsLength; j++)
                {
                    vector<Trap> traps; /* Output parameter. */
                    if (this->_TryConstructTrapsFromObject(objectGroup.objects[j], &traps))
                    {
                        for (const Trap& trap : traps)
                            this->_traps.push_back(trap);
                    }
                }
            }
            else if (strcmp(layer.name, CANVASES_LAYER_NAME) == 0)
            {
                for (uint32_t j = 0; j < objectGroup.objectsLength; j++)
                {
                    this->_canvases.emplace(objectGroup.objects[j].name,
                        this->_ConstructRectFromObject(objectGroup.objects[j]));
                }
            }
            else if (strcmp(layer.name, TARGETS_LAYER_NAME) == 0)
            {
                for (uint32_t j = 0; j < objectGroup.objectsLength; j++)
                {
                    const Rectanglei rect = this->_ConstructRectFromObject(objectGroup.objects[j]);
                    this->_targets.emplace(objectGroup.objects[j].name,
                        GetRectCenterPoint(RectangleiToRectangle(rect)));
                }
            }
        }
    }
}

bool Map::_IsTileInMap(const Vector2i& tile) const
{
    /* Return true if the map has a positive width and height and the tile is within those dimensions. Tiles begin */
    /* at zero and extend up to width - 1 or height - 1, depending on the axis. */
    return this->widthInTiles > 0 && this->heightInTiles > 0 && tile.x >= 0 && tile.x < this->widthInTiles &&
        tile.y >= 0 && tile.y < this->heightInTiles;
}

Rectanglei Map::_ConstructRectFromObject(const TmxObject& object) const
{
    return
    {
        /* x: */ (int)round(object.x),
        /* y: */ (int)round(object.y),
        /* width: */ (int)round(object.width),
        /* height: */ (int)round(object.height)
    };
}

bool Map::_TryConstructTilesFromObject(const TmxObject& object, vector<Vector2i>* outTilesPtr) const
{
    if (!outTilesPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to Map::_TryConstructTilesFromObject()");
        return false;
    }
    *outTilesPtr = vector<Vector2i>(); /* Assign something just so it isn't based on stale memory. */

    if (this->widthOfTile <= 0 || this->heightOfTile <= 0) /* Avoid infinite loops and division by zero. */
    {
        TraceLog(LOG_WARNING, "DD: Failed to construct tiles from an object in map \"%s\" due to the map having "
            "invalid tile dimensions (%dx%d)", this->widthOfTile, this->heightOfTile);
        return false;
    }

    for (double x = object.x; x < object.x + object.width; x += (double)this->widthOfTile)
    {
        for (double y = object.y; y < object.y + object.height; y += (double)this->heightOfTile)
        {
            outTilesPtr->push_back(
            {
                /* x: */ (int)round(x) / this->widthOfTile,
                /* y: */ (int)round(y) / this->heightOfTile
            });
        }
    }

    return true;
}

bool Map::_TryConstructPortalsFromObject(const TmxObject& object, vector<Portal>* outPortalsPtr) const
{
    if (!outPortalsPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to Map::_TryConstructPortalsFromObject()");
        return false;
    }
    *outPortalsPtr = vector<Portal>(); /* Assign something just so it isn't based on stale memroy. */

    if (!object.name || strlen(object.name) == 0) /* If the object's name is null or empty. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to construct a portal, or portals, from an object without a name");
        return false;
    }

    Portal portal = PORTAL_INIT;
    portal.name = object.name;

    for (size_t i = 0; i < object.propertiesLength; i++)
    {
        const TmxProperty& property = object.properties[i]; /* Alias. */
        if (!property.name) /* Null check. */
            continue;

        if (strcmp(property.name, PORTAL_TO_MAP_PROPERTY) == 0 && property.type == PROPERTY_TYPE_STRING)
            portal.toMapName = property.stringValue;
        else if (strcmp(property.name, PORTAL_TO_PORTAL_PROPERTY) == 0 && property.type == PROPERTY_TYPE_STRING)
            portal.toPortalName = property.stringValue;
        else if (strcmp(property.name, PORTAL_DIRECTION_PROPERTY) == 0 && property.type == PROPERTY_TYPE_STRING)
            portal.direction = GetDirectionFromString(property.stringValue);
        else if (strcmp(property.name, PORTAL_ENTRY_TYPE_PROPERTY) == 0 && property.type == PROPERTY_TYPE_STRING)
        {
            if (strcmp(property.stringValue, "none") == 0)
                portal.entryType = PORTAL_ENTRY_TYPE_NONE;
            else if (strcmp(property.stringValue, "arrival") == 0)
                portal.entryType = PORTAL_ENTRY_TYPE_ARRIVAL;
            else if (strcmp(property.stringValue, "intent") == 0)
                portal.entryType = PORTAL_ENTRY_TYPE_INTENT;
            else
            {
                TraceLog(LOG_WARNING, "DD: Portal \"%s\" of map \"%s\" has an unknown value for property \"%s\": "
                    "\"%s\"", object.name, this->name.c_str(), PORTAL_ENTRY_TYPE_PROPERTY, property.stringValue);
                return false;
            }
        }
        else if (strcmp(property.name, PORTAL_EXIT_TYPE_PROPERTY) == 0 && property.type == PROPERTY_TYPE_STRING)
        {
            if (strcmp(property.stringValue, "immediate") == 0)
                portal.exitType = PORTAL_EXIT_TYPE_IMMEDIATE;
            else if (strcmp(property.stringValue, "walk one") == 0)
                portal.exitType = PORTAL_EXIT_TYPE_WALK_ONE;
            else
            {
                TraceLog(LOG_WARNING, "DD: Portal \"%s\" of map \"%s\" has an unknown value for property \"%s\": "
                    "\"%s\"", object.name, this->name.c_str(), PORTAL_EXIT_TYPE_PROPERTY, property.stringValue);
                return false;
            }
        }
        else
        {
            TraceLog(LOG_WARNING, "DD: Portal \"%s\" of map \"%s\" has an unrecognized property (\"%s\")", object.name,
                this->name.c_str(), property.name);
        }
    }

    vector<Vector2i> tiles; /* Output parameter. */
    if (this->_TryConstructTilesFromObject(object, &tiles))
    {
        for (const Vector2i& tile : tiles)
        {
            portal.tile = tile;
            outPortalsPtr->push_back(portal);
        }
    }
    else
    {
        TraceLog(LOG_WARNING, "DD: Failed to construct portal(s) from an object in map \"%s\" because the object's "
            "tiles couldn't be constructed", this->name.c_str());
        return false;
    }

    return true;
}

bool Map::_TryConstructNpcFromObject(const TmxObject& object, NonPlayerCharacter* outNpcPtr) const
{
    if (!outNpcPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to _TryConstructNpcFromObject()");
        return false;
    }
    *outNpcPtr = NonPlayerCharacter::Dummy(); /* Assign something just so it isn't based on stale memory. */

    if (!object.name || strlen(object.name) == 0) /* If the object's name is null or empty. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to construct an NPC from an object without a name");
        return false;
    }

    if (this->widthOfTile <= 0 || this->heightOfTile <= 0) /* Avoid division by zero and other math nonsense. */
    {
        TraceLog(LOG_WARNING, "DD: Failed to construct an NPC from an object in map \"%s\" due to the map having "
            "invalid tile dimensions (%dx%d)", this->widthOfTile, this->heightOfTile);
        return false;
    }

    const Vector2i tile = /* Calculate the NPC's tile from the object's position. */
    {
        /* x: */ (int)lround(object.x) / this->widthOfTile,
        /* y: */ (int)lround(object.y) / this->heightOfTile
    };

    if (!TryGetNpc(object.name, outNpcPtr)) /* Try to get a copy of the NPC model from knowing its name. */
    {
        TraceLog(LOG_WARNING, "DD: Failed to construct NPC \"%s\" on tile %s of map \"%s\"", name.c_str(),
            Vector2iToString(tile).c_str(), this->name.c_str());
        return false;
    }

    /* Get some of the NPC's properties from the object's properties. */
    Condition condition;
    int direction = DIRECTION_SOUTH;
    bool isRoaming = false;
    bool isTurning = false;
    int roamDistanceInTiles = 0;
    for (size_t i = 0; i < object.propertiesLength; i++)
    {
        const TmxProperty& property = object.properties[i]; /* Alias. */
        if (!property.name) /* Null check. */
            continue;

        if (strcmp(property.name, NPC_CONDITION_PROPERTY) == 0 && property.type == PROPERTY_TYPE_STRING)
            condition = Condition(property.stringValue);
        else if (strcmp(property.name, NPC_DIRECTION_PROPERTY) == 0 && property.type == PROPERTY_TYPE_STRING)
            direction = GetDirectionFromString(property.stringValue);
        else if (strcmp(property.name, NPC_IS_ROAMING_PROPERTY) == 0 && property.type == PROPERTY_TYPE_BOOL)
            isRoaming = property.boolValue;
        else if (strcmp(property.name, NPC_IS_TURNING_PROPERTY) == 0 && property.type == PROPERTY_TYPE_BOOL)
            isTurning = property.boolValue;
        else if (strcmp(property.name, NPC_ROAM_DISTANCE_PROPERTY) == 0 && property.type == PROPERTY_TYPE_INT)
            roamDistanceInTiles = property.intValue;
    }

    outNpcPtr->condition = condition;
    outNpcPtr->direction = direction;
    outNpcPtr->isRoaming = isRoaming;
    outNpcPtr->isTurning = isTurning;
    outNpcPtr->roamDistanceInTiles = roamDistanceInTiles;
    outNpcPtr->actionDelayInSeconds = (float)GetRandomValue(NON_PLAYER_CHARACTER_MINIMUM_ACTION_INTERVAL_IN_SECONDS,
        NON_PLAYER_CHARACTER_MAXIMUM_ACTION_INTERVAL_IN_SECONDS);
    outNpcPtr->tile = tile;
    outNpcPtr->home = tile;
    return true;
}

bool Map::_TryConstructInteractablesFromObject(const TmxObject& object, vector<Interactable>* outInteractablesPtr) const
{
    if (!outInteractablesPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to Map::_TryConstructInteractablesFromObject()");
        return false;
    }
    *outInteractablesPtr = vector<Interactable>(); /* Assign something just so it isn't based on stale memory. */

    if (!object.name || strlen(object.name) == 0) /* If the object's name is null or empty. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to construct an interactable, or interactables, from an object without a "
            "name");
        return false;
    }

    Interactable interactable = INTERACTABLE_INIT;
    interactable.name = object.name;

    for (size_t i = 0; i < object.propertiesLength; i++)
    {
        const TmxProperty& property = object.properties[i]; /* Alias. */
        if (!property.name) /* Null check. */
            continue;

        if (strcmp(property.name, INTERACTABLE_CONDITION_PROPERTY) == 0 && property.type == PROPERTY_TYPE_STRING)
            interactable.condition = Condition(property.stringValue);
        else if (strcmp(property.name, INTERACTABLE_TYPE_PROPERTY) == 0 && property.type == PROPERTY_TYPE_STRING)
        {
            if (strcmp(property.stringValue, "sign") == 0)
                interactable.type = INTERACTABLE_TYPE_SIGN;
            else if (strcmp(property.stringValue, "cutscene") == 0)
                interactable.type = INTERACTABLE_TYPE_CUTSCENE;
            else if (strcmp(property.stringValue, "npc proxy") == 0)
                interactable.type = INTERACTABLE_TYPE_NPC_PROXY;
            else if (strcmp(property.stringValue, "elevator") == 0)
                interactable.type = INTERACTABLE_TYPE_ELEVATOR;
            else if (strcmp(property.stringValue, "fast travel") == 0)
                interactable.type = INTERACTABLE_TYPE_FAST_TRAVEL;
            else
            {
                TraceLog(LOG_WARNING, "DD: Interactable \"%s\" of map \"%s\" has an unknown value for property \"%s\": "
                    "\"%s\"", object.name, this->name.c_str(), INTERACTABLE_TYPE_PROPERTY, property.stringValue);
                return false;
            }
        }
    }

    vector<Vector2i> tiles; /* Output parameter. */
    if (this->_TryConstructTilesFromObject(object, &tiles))
    {
        for (const Vector2i& tile : tiles)
        {
            interactable.tile = tile;
            outInteractablesPtr->push_back(interactable);
        }
    }
    else
    {
        TraceLog(LOG_WARNING, "DD: Failed to construct interactables(s) from an object in map \"%s\" because the "
            "object's tiles couldn't be constructed", this->name.c_str());
        return false;
    }

    return true;
}

bool Map::_TryConstructItemFromObject(const TmxObject& object, Item* outItemPtr) const
{
    if (!outItemPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to Map::_TryConstructItemFromObject()");
        return false;
    }
    *outItemPtr = ITEM_INIT; /* Assign something just so it isn't based on stale memory. */

    if (!object.name || strlen(object.name) == 0) /* If the object's name is null or empty. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to construct an item from an object without a name");
        return false;
    }

    const int widthDenominator  = this->widthOfTile  > 0 ? this->widthOfTile  : 16; /* Avoid division by zero. */
    const int heightDenominator = this->heightOfTile > 0 ? this->heightOfTile : 16; /* Avoid division by zero. */
    const Vector2i tile = /* Calculate the NPC's tile from the object's position. */
    {
        /* x: */ (int)lround(object.x) / widthDenominator,
        /* y: */ (int)lround(object.y) / heightDenominator
    };

    /* Check existing items for one with the same name, which should be unique, or one on this tile. */
    for (const Item& item : this->items)
    {
        if (item.name == outItemPtr->name || item.tile == outItemPtr->tile)
        {
            TraceLog(LOG_WARNING, "DD: Failed to construct item \"%s\" on tile %s of map \"%s\"", object.name,
                Vector2iToString(tile).c_str(), this->name.c_str());
            return false;
        }
    }

    for (size_t i = 0; i < object.propertiesLength; i++)
    {
        const TmxProperty& property = object.properties[i]; /* Alias. */
        if (!property.name) /* Null check. */
            continue;

        if (strcmp(property.name, ITEM_ID_PROPERTY) == 0 && property.type == PROPERTY_TYPE_INT)
            outItemPtr->id = property.intValue;
    }

    outItemPtr->name = object.name;
    outItemPtr->tile = tile;
    return true;
}

bool Map::_TryConstructTrapsFromObject(const TmxObject& object, vector<Trap>* outTrapsPtr) const
{
    if (!outTrapsPtr) /* Null check. */
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to Map::_TryConstructTrapsFromObject()");
        return false;
    }
    *outTrapsPtr = vector<Trap>(); /* Assign something just so it isn't based on stale memory. */

    if (!object.name || strlen(object.name) == 0) /* If the object's name is null or empty. */
    {
        TraceLog(LOG_WARNING, "DD: Tried to construct a trap, or traps, from an object without a name");
        return false;
    }

    Trap trap = TRAP_INIT;
    trap.name = object.name;

    for (size_t i = 0; i < object.propertiesLength; i++)
    {
        const TmxProperty& property = object.properties[i]; /* Alias. */
        if (!property.name) /* Null check. */
            continue;

        if (strcmp(property.name, TRAP_CONDITION_PROPERTY) == 0 && property.type == PROPERTY_TYPE_STRING)
            trap.condition = Condition(property.stringValue);
    }

    vector<Vector2i> tiles; /* Output parameter. */
    if (this->_TryConstructTilesFromObject(object, &tiles))
    {
        for (const Vector2i& tile : tiles)
        {
            trap.tile = tile;
            outTrapsPtr->push_back(trap);
        }
    }
    else
    {
        TraceLog(LOG_WARNING, "DD: Failed to construct traps(s) from an object in map \"%s\" because the  object's "
            "tiles couldn't be constructed", this->name.c_str());
        return false;
    }

    return true;
}

/**
 * @brief Gets the tile with the lowest F score.
 *
 * @details Pathfinding helper function. Given a set of "open" tiles and map of known F scores, finds the tile with the
 * lowest F score.
 *
 * @param openTileSet A set of discovered tiles that could still form a path to the destination.
 * @param fScoreMap A tile-to-score map of previously-calculated F scores.
 * @return The tile within the set with the lowest F score, or a zeroed vector if the set is empty.
 */
static Vector2i _GetTileWithLowestF(const set<Vector2i>& openTilesSet, const map<Vector2i, int>& fScoreMap)
{
    if (openTilesSet.empty())
        TraceLog(LOG_WARNING, "DD: _GetTileWithLowestF() called with an empty set");
    else if (fScoreMap.empty())
        TraceLog(LOG_WARNING, "DD: _GetTileWithLowestF() called with an empty F score map");

    Vector2i tileWithLowestF = {/* x: */ -1, /* y: */ -1};
    int lowestF = INT_MAX;

    for (const Vector2i& tile : openTilesSet)
    {
        int f = INT_MAX;
        if (fScoreMap.count(tile))
            f = fScoreMap.at(tile);

        if (f < lowestF)
        {
            tileWithLowestF = tile;
            lowestF = f;
        }
    }

    return tileWithLowestF;
}

/**
 * @brief Gets the squared distance between two tiles.
 *
 * @details Pathfinding helper function. Calculates a relative distance between the two given tiles. The distance
 * returned is only suitable for comparison.
 *
 * @param tile1 A tile in the map.
 * @param tile2 A differnet tile in the map.
 * @return The squared distance from one tile to another.
 */
int _GetTileDistance(const Vector2i& tile1, const Vector2i& tile2)
{
    /* This is the Pythagorean theorem without a square root because sqrt() is slow and this is only for comparison. */
    return abs(tile1.x - tile2.x) + abs(tile1.y - tile2.y);
}

bool Map::_TryGetPath(const Vector2i& from, const Vector2i& to, deque<Vector2i>* outPathPtr) const
{
    if (!outPathPtr) /* Null check. */
        return false; /* Can't get a path without somewhere to put it. */

    deque<Vector2i> path; /* Path to the destination tile. If no path exists, this will remain empty. */
    *outPathPtr = path; /* Assign the empty path to the output. If succesful, this will be reassigned later. */

    const Vector2i neighborOffsets[4] =
    {
        {/* x: */ -1, /* y: */  0},
        {/* x: */  1, /* y: */  0},
        {/* x: */  0, /* y: */ -1},
        {/* x: */  0, /* y: */  1}
    };

    /* If this map has no tiles or either tile is outside this map's bounds. */
    if (this->widthInTiles <= 0 || this->heightInTiles <= 0 || !this->_IsTileInMap(from) || !this->_IsTileInMap(to))
        return false;

    /* -------------------------------------------------------------------------------------------------------------- */
    /* The following is an implementation of the A* algorithm. The code here is largely an implementation of the      */
    /* pseudocode on the "A* search algorithm" Wikipedia article.                                                     */

    set<Vector2i> openTilesSet { from };
    map<Vector2i, Vector2i> cameFromMap;
    map<Vector2i, int> gScoreMap { { from, 0 } };
    map<Vector2i, int> fScoreMap { { from, _GetTileDistance(from, to) } };

    while (!openTilesSet.empty())
    {
        Vector2i currentTile = _GetTileWithLowestF(openTilesSet, fScoreMap);
        if (currentTile.x == -1 || currentTile.y == -1) /* Error check. This tile isn't valid. */
        {
            /* This should be impossible. To prevent an infinite loop, we'll exit here after logging a warning. */
            TraceLog(LOG_WARNING, "DD: _GetTileWithLowestF() failed to find a tile");
            return false;
        }

        if (currentTile == to) /* If the destination tile was reached. */
        {
            /* Construct the path by traversing back from the destination tile to one tile short of the start tile. */
            /* While the current tile maps to a prior tile and it isn't the origin tile. */
            while (cameFromMap.count(currentTile) && (currentTile != from))
            {
                path.push_front(currentTile);
                currentTile = cameFromMap[currentTile];
            }

            break; /* Exit the "while open set is not empty" loop. */
        }

        /* Remove the current tile from the open set. It's been visisted. No need to backtrack.  */
        if (openTilesSet.erase(currentTile) == 0) /* If nothing was erased. */
        {
            TraceLog(LOG_WARNING, "DD: A* failed ot remove the current tile from the open set");
            return false;
        }

        /* Get the neighbor tiles. In other words, the tiles to the right of, left of, above, or below the current */
        /* tile. To be considered a neighbor, the tile must be empty meaning that it can be walked on. */
        vector<Vector2i> neighborTiles;
        for (int i = 0; i < 4; i++)
        {
            const Vector2i tile =
            {
                /* x: */ currentTile.x + neighborOffsets[i].x,
                /* y: */ currentTile.y + neighborOffsets[i].y
            };

            /* If the tile is walkable or effectively walkable due to being the start tile. */
            if ((!this->IsWall(tile) && !this->_occupiedByGrid[tile.x][tile.y]) || tile == from)
                neighborTiles.push_back(tile);
        }

        for (const Vector2i& neighborTile : neighborTiles)
        {
            int tentativeGScore = INT_MAX;
            if (gScoreMap.count(currentTile)) /* If the current tile has been mapped to a G score. */
                tentativeGScore = gScoreMap.at(currentTile) + _GetTileDistance(currentTile, neighborTile);

            int neighborGScore = INT_MAX;
            if (gScoreMap.count(neighborTile)) /* If the neighbor tile has been mapped to a G score. */
                neighborGScore = gScoreMap.at(neighborTile);

            if (tentativeGScore < neighborGScore)
            {
                cameFromMap[neighborTile] = currentTile;
                gScoreMap[neighborTile] = tentativeGScore;
                fScoreMap[neighborTile] = tentativeGScore + _GetTileDistance(neighborTile, to);
                openTilesSet.insert(neighborTile); /* Remember, sets don't allow duplicates. This may be redundant. */
            }
        }
    }

    *outPathPtr = path; /* Assign the path, empty or not, to the output parameter. */
    return !path.empty(); /* Return true to indicate a path was found if the deque of tiles, the path, is not empty. */
}

void Map::_WalkStep(void)
{
    /* Function to call when a walk has finished. This syntax is a bit confusing so, in plain English, this is a */
    /* vector holding N pairs. Each pair has a function and 2D vector. The function's parameter is also a 2D vector. */
    vector<pair<function<void(Vector2i)>, Vector2i>> callbacks;

    for (map<Character*, WalkData>::iterator it = this->_walksMap.begin(); it != this->_walksMap.end();)
    {
        Character* characterPtr = it->first; /* Pointer to the character that will be walking. */
        deque<Vector2i>& path = it->second.path; /* Queue of tiles to walk on/to. In order. */
        bool shouldErase = false; /* Flag indicating the current element should be removed. */

        if (!characterPtr) /* Null check. */
        {
            TraceLog(LOG_WARNING, "DD: A null character pointer was added to the walk data of map \"%s\"",
                this->name.c_str());
            shouldErase = true;
        }
        else if (path.empty())
        {
            TraceLog(LOG_WARNING, "DD: An empty path queue was added to the wlk data of map \"%s\"",
                this->name.c_str());
            shouldErase = true;
        }
        else
        {
            /* Calculate where the character is going and how fast it will be moving towards that destination. */
            const Vector2i destTile = it->second.path.front();
            const Vector2i destPointi = GetRectCenterPointi(this->GetTileRecti(destTile));
            const Vector2 destPoint = Vector2iToVector2(destPointi);
            const Vector2 prevPoint = GetRectCenterPoint(characterPtr->rect);
            const int direction = GetDirectionFromVector2is(characterPtr->tile, destTile);
            const Vector2 velocity = GetVelocityVectorFromDirection(direction, false);

            characterPtr->state = CHARACTER_STATE_WALK;
            characterPtr->direction = direction;
            this->SetOccupiedBy(characterPtr->tile, characterPtr);

            /* Take the step and get the character's new center point for comparison against the destination. */
            characterPtr->rect.x += velocity.x * GAME_LOOP_TIME_STEP_IN_SECONDS;
            characterPtr->rect.y += velocity.y * GAME_LOOP_TIME_STEP_IN_SECONDS;
            const Vector2 currPoint = GetRectCenterPoint(characterPtr->rect);

            /* If this step caused the character to walk to the other side of the destination point. */
            if (Sign(currPoint.x - destPoint.x) != Sign(prevPoint.x - destPoint.x) ||
                Sign(currPoint.y - destPoint.y) != Sign(prevPoint.y - destPoint.y))
            {
                /* Unreserve the character's previous tile. It's no longer occupied. */
                this->SetOccupiedBy(characterPtr->tile, nullptr);
                /* The character's tile is now the destination tile stepped on just now. */
                characterPtr->tile = destTile;

                /* Remove the previous destination tile, the one the character just stepped on, from the queue. */
                path.pop_front();

                /* Figure out where, if anywhere, the character will be going from here. */
                const bool willWalk = !path.empty();
                const Vector2i newDestTile = willWalk ? path.front() : destTile; /* front() on an empty deque is UB. */
                const int newDirection = GetDirectionFromVector2is(characterPtr->tile, newDestTile);
                const bool willTurn = willWalk && characterPtr->direction != newDirection;

                if (!willWalk || willTurn) /* If coming to a stop or walking in another direction. */
                {
                    /* Movement is done in floating point steps so, chances are, the character overshot the tile */
                    /* slightly. Correct that by snapping the character to the tile perfectly. */
                    (void)this->TryPlaceCharacterOnTile(characterPtr, destTile);
                }

                if (willWalk) /* If the character still has more tiles to walk on. */
                {
                    /* Set the direction the character will walk. This assignment may be redundant. */
                    characterPtr->direction = newDirection;
                    /* Reserve the destination tile for the player. It's now (partially) occupied. */
                    this->SetOccupiedBy(newDestTile, characterPtr);
                }
                else /* If the character has reached the final tile and walking is done. */
                {
                    characterPtr->state = CHARACTER_STATE_IDLE;
                    shouldErase = true;

                    if (it->second.onDone) /* If there's an "when finished walking" callback. */
                        callbacks.push_back(make_pair(it->second.onDone, destTile)); /* Queue the callback. */
                }
            }
        }

        if (shouldErase)
            it = this->_walksMap.erase(it); /* Erase this element and get an iterator to the next one. */
        else
            it++; /* Iterate to the next element without modifying the map. */
    }

    /* Call the "when finished walking" callbacks that were queued in the previous loop. */
    for (const pair<function<void(Vector2i)>, Vector2i>& callback : callbacks)
        callback.first(callback.second); /* Call the function ('first') and pass it the destination tile ('second'). */
}

/**
 * @brief Gets a source rectangle specific to the item texture.
 * @return Source rectangle of the theme-appropriate region within the item texture.
 */
static Rectangle _GetItemSourceRect(void)
{
    const float height = (float)sInputPromptsTexture.height / 2.0f;

    return
    {
        /* x: */ 0.0f,
        /* y: */ gConfig.isLightTheme ? 0.0f : height,
        /* width: */ (float)sInputPromptsTexture.width,
        /* height: */ height
    };
}

MapView::MapView(void)
{
    this->_tmxPtr = nullptr;
    for (int i = 0; i < MAP_LAYER_LENGTH; i++)
        this->_layers[i] = nullptr;
    this->_itemSourceRect = _GetItemSourceRect();
}

MapView::MapView(const Map& model) : MapView()
{
    this->Sync(model);

    if (this->_tmxPtr) /* Null check. */
    {
        /* Grab (pointers to) the several layers. The background layer is typically the only one that will be drawn */
        /* but the other may be drawn as a fallback if its texture is missing. */
        this->_layers[MAP_LAYER_BACKGROUND]    = this->_GetLayerByName(BACKGROUND_LAYER_NAME);
        this->_layers[MAP_LAYER_WALLS]         = this->_GetLayerByName(WALLS_LAYER_NAME);
        this->_layers[MAP_LAYER_ENTRANCES]     = this->_GetLayerByName(ENTRANCES_LAYER_NAME);
        this->_layers[MAP_LAYER_INTERACTABLES] = this->_GetLayerByName(INTERACTABLES_LAYER_NAME);
    }
    else /* If the model's pointer to the TmxMap is null. */
        TraceLog(LOG_WARNING, "DD: Constructed a map view from a model with a null TMX pointer");
}

void MapView::Draw(const string* layerNamePtr /* = nullptr */, const Color* tintPtr /* = nullptr */)
{
    if (this->_tmxPtr) /* Null check. */
    {
        const Color tint = tintPtr ? *tintPtr : WHITE;

        if (layerNamePtr) /* Null check. (If a specific layer's name was given.) */
        {
            const string layerName = *layerNamePtr;
            const TmxLayer* layerPtr = this->_GetLayerByName(layerName);
            if (layerPtr) /* Null check. */
                DrawTMXLayers(this->_tmxPtr, nullptr, nullptr, layerPtr, 1, 0, 0, tint);
        }
        else /* If no particular layer name was given. */
        {
            if (this->_layers[MAP_LAYER_BACKGROUND] && /* Null check. */
                this->_tmxPtr->tilesetsLength > 0 && /* Bounds check. */
                IsTextureValid(this->_tmxPtr->tilesets[0].image.texture))
            {
                /* If the TMX has at least one tileset and the first tileset's texture was loaded successfully. */
                /* (Although TMXs aren't inherently limited to just one tileset, those used by this game are.) */

                /* The background layer and its tileset (texture) exist. Draw it. */
                DrawTMXLayers(this->_tmxPtr, nullptr, nullptr, this->_layers[MAP_LAYER_BACKGROUND], 1, 0, 0, WHITE);
            }
            else /* If this map's only (primary?) tileset failed to load. */
            {
                /* This is absolutely not something that should happen. However, there's enough information to draw */
                /* the important parts of the map: walls, entrance portals, and interactables. So, as a */
                /* far-from-ideal fallback, draw those relevant layers so this game is at least playable. */
                for (int i = MAP_LAYER_WALLS; i < MAP_LAYER_LENGTH; i++)
                {
                    if (this->_layers[i]) /* Null check. */
                    {
                        DrawTMXLayers(this->_tmxPtr, nullptr, nullptr, this->_layers[i], 1, 0, 0,
                            tint == BLANK ? WHITE : tint);
                    }
                }
            }
        }
    }
}

void MapView::DrawNpcs(void)
{
    for (pair<const string, CharacterView>& pair : this->_npcViews)
        pair.second.Draw();
}

void MapView::DrawItems(void) const
{
    for (const Rectangle& rect : this->_items)
        DrawTexturePro(sInputPromptsTexture, this->_itemSourceRect, rect, VECTOR2_INIT, 0.0f, WHITE);
}

void MapView::Animate(void)
{
    if (this->_tmxPtr) /* Null check. */
        AnimateTMX(this->_tmxPtr); /* Update animated tiles. */
}

void MapView::Sync(const Map& model)
{
    this->_tmxPtr = model.tmxPtr;

    /* Add NPC views to this map view or update existing views, depending on whether they exist now or not. */
    for (const pair<const string, NonPlayerCharacter>& pair : model.npcs)
    {
        const string& name = pair.first; /* Alias. */
        const NonPlayerCharacter& model = pair.second; /* Alias. */
        if (this->_npcViews.count(name) > 0) /* If this key is currently mapped to a value (an NPC). */
            this->_npcViews[name].Sync(model); /* Update it. */
        else /* If this key, an NPC name, does not currently map to a value (an NPC). */
            this->_npcViews[name] = CharacterView(model); /* Add it. */
    }

    /* Remove NPC views from this map view, depending on whether they still exist in the model. */
    map<string, CharacterView>::iterator it = this->_npcViews.begin();
    while (it != this->_npcViews.end())
    {
        if (model.npcs.count(it->first) == 0) /* If this key, an NPC ID, no longer exists in the model. */
            it = this->_npcViews.erase(it); /* Erase this element and get an iterator to the next one. */
        else
            it++; /* Iterate to the next element without modifying the map. */
    }

    this->_items.clear();
    for (const Item& item : model.items)
    {
        const Rectanglei tileRect = model.GetTileRecti(item.tile); /* Rectangle of the tile the item is on. */

        /* Get the destination rectangle the item texture will be drawn to. Item graphics are smaller than map tiles */
        /* and we want to center that smaller rectangle within the larger tile rectangle. */
        const float width  = (float)ITEM_WIDTH_IN_PIXELS;
        const float height = (float)ITEM_HEIGHT_IN_PIXELS;
        this->_items.push_back(
        {
            /* x: */ (float)GetRectCenterXi(tileRect) - (width  / 2.0f),
            /* y: */ (float)GetRectCenterYi(tileRect) - (height / 2.0f),
            /* width: */ (float)ITEM_WIDTH_IN_PIXELS,
            /* height: */ (float)ITEM_HEIGHT_IN_PIXELS
        });
    }
}

TmxLayer* MapView::_GetLayerByName(const string& name) const
{
    if (this->_tmxPtr && !name.empty())
    {
        for (size_t i = 0; i < this->_tmxPtr->layersLength; i++)
        {
            if (name == this->_tmxPtr->layers[i].name)
                return &(this->_tmxPtr->layers[i]);
        }
    }

    return nullptr;
}

static void _PopulateSignTexts(void)
{
    if (sSignTexts.size() > 0) /* If this population function was called at least once before. */
    {
        TraceLog(LOG_WARNING, "DD: Map sign population called more than once");
        return;
    }

    /* Populate the signs map with (English) strings where the key is the sign's name, an ID. */
    sSignTexts["1fHallCafeteriaSign"] = vector<string>
    {
        "TO CAFETERIA"
    };
    sSignTexts["1fHallInfirmarySign"] = vector<string>
    {
        "TO INFIRMARY"
    };
    sSignTexts["1fHallLibrarySign"] = vector<string>
    {
        "TO LIBRARY"
    };
    sSignTexts["1fHallParkingSign"] = vector<string>
    {
        "TO PARKING"
    };
    sSignTexts["1fHallQuadSign"] = vector<string>
    {
        "TO QUAD"
    };
    sSignTexts["1fHallTrainingCenterSign"] = vector<string>
    {
        "TO TRAINING CENTER"
    };
    sSignTexts["dev"] = vector<string> /* Reserved for dev room. */
    {
        "A DREAM...",
        "IT'S SOMETHING YOU DO FOR YOURSELF, NOT FOR OTHERS."
    };
    sSignTexts["dormSecret"] = vector<string>
    {
        "WHY IS THIS ROOM HERE?",
        "BECAUSE IT EXISTED."
    };
    sSignTexts["caveWarning"] = vector<string>
    {
        "THERE'S NOTHING IN THIS CAVE WORTH DYING FOR! DO NOT GO BEYOND THIS POINT."
    };
    sSignTexts["trashCan0"] = vector<string>
    {
        "A NORMAL TRASH CAN."
    };
    sSignTexts["trashCan1"] = vector<string>
    {
        "IT'S JUST A TRASH CAN."
    };
    sSignTexts["trashCan2"] = vector<string>
    {
        "A PERFECTLY NORMAL TRASH CAN."
    };
    sSignTexts["trashCan3"] = vector<string>
    {
        "NOTHING SPECIAL TO SEE HERE, JUST A TRASH CAN."
    };
    sSignTexts["trainerTip0"] = vector<string>
    {
        "TRAINER TIPS",
        "NO STEALING OF CARDS FROM OTHER STUDENTS!"
    };
    sSignTexts["trainerTip1"] = vector<string>
    {
        "TRAINER TIPS",
        "IF YOU WANT TO AVOID LOSING CARD GAMES, NEVER CHALLENEGE ANYONE!"
    };
    sSignTexts["trainerTip2"] = vector<string>
    {
        "TRAINER TIPS",
        "SOME STUDENTS ARE HERE AT ALL TIMES WHILE OTHERS APPEAR UNDER THE RIGHT CONDITIONS."
    };
    sSignTexts["trainerTip3"] = vector<string>
    {
        "TRAINER TIPS",
        "IF YOU WANT TO WIN CARD GAMES, HAVE A HIGHER SCORE THAN YOUR OPPONENT!"
    };
    sSignTexts["trainerTip4"] = vector<string>
    {
        "TRAINER TIPS",
        "IF YOU LOSE TOO MANY CARDS, LOOK AT THE GROUND.",
        "SOMEONE MAY HAVE DROPPED ONE!"
    };
    sSignTexts["butSeriouslyHowCanItFly"] = vector<string>
    {
        "IT'S LOCKED.",
        "MAYBE IT WILL UNLOCK IF THIS BUILDING BEGINS TO FLY."
    };
    sSignTexts["lore0"] = vector<string>
    {
        "THERE IS A FAMOUS MOVIE THAT INVOLVES A KNIGHT SAVING A SORCERESS FROM A DRAGON.",
        "THIS MOVIE HAS INSPIRED MANY A BOY TO BECOME A SORCERESS' KNIGHT."
    };
    sSignTexts["lore1"] = vector<string>
    {
        "A METHOD EXISTS TO ALLOW ANY PERSON TO USE MAGIC.",
        "HOWEVER, THIS METHOD IS KNOWN TO CAUSE MEMORY LOSS."
    };
    sSignTexts["lore2"] = vector<string>
    {
        "THIS SCHOOL'S CREATION WAS SPURRED ON BY A WARNING FROM A TIME TRAVELER.",
        "THEREFORE, THIS SCHOOL'S EXISTENCE IS A PARADOX."
    };
    sSignTexts["lore3"] = vector<string>
    {
        "THE HEADMASTER HAS RIGHTFULLY BEEN ACCUSED OF NOT CONCERNING HIMSELF WITH PROFITABILITY.",
        "THIS IS BECAUSE HIS GOAL IS SOLELY TO DEFEAT A SORCERESS. IT IS NOT A BUSINESS."
    };
    sSignTexts["lore4"] = vector<string>
    {
        "THE LUNAR WORLD IS A WORLD OF MONSTERS."
    };
    sSignTexts["lore5"] = vector<string>
    {
        "THERE ARE IMMENSELY-POWERFUL DINOSAURS IN THE TRAINING CENTER.",
        "THIS IS BECAUSE ITS DESIGN WAS INSPIRED BY A POPULAR DINOSAUR-THEMED MOVIE."
    };
    sSignTexts["lore6"] = vector<string>
    {
        "THERE IS A BRIDGE THAT CONNECTS TWO CONTINENTS WHERE THEY ARE MOST DISTANT.",
        "DESPITE THIS, A TEENAGE BOY ONCE WALKED THIS ENTIRE DISTANCE WHILE CARRYING HIS GIRLFRIEND."
    };
}
