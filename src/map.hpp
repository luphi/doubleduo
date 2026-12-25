/**
 * @file map.hpp
 * @brief Declarations of maps and related types.
 */

#ifndef _MAP_HPP_
#define _MAP_HPP_

#include <deque> /* std::deque */
#include <functional> /* std::function */
#include <map> /* std::map */
#include <string> /* std::string */
#include <vector> /* std::vector */

using std::deque;
using std::function;
using std::map;
using std::string;
using std::vector;

#include "raylib.h"
#include "raytmx.h"

#include "character.hpp"
#include "common.hpp"
#include "ui.hpp"

/** @brief Initializate map utilities. To be called when the program is starting up. */
extern void InitMaps(void);

/** @brief Load select map graphics. To be called when the program is starting up. Requires an OpenGL context. */
extern void LoadMaps(void);

/** @brief Unload select map graphics. To be called when the program is shutting down. Requires an OpenGL context. */
extern void UnloadMaps(void);

/** @brief Codes indicating when a portal is considered entered. */
enum
{
    PORTAL_ENTRY_TYPE_NONE = 0, /**< The portal can't be entered. It can only be an exit. */
    PORTAL_ENTRY_TYPE_ARRIVAL, /**< Player teleports when he/she has fully stepped on the portal. */
    PORTAL_ENTRY_TYPE_INTENT /**< Player teleports when there is an intent to walk on the portal. Before walking. */
};

/** @brief Codes indicating how the player will exit a portal. */
enum
{
    PORTAL_EXIT_TYPE_IMMEDIATE = 0, /**< Player is placed on the portal and control immediately returns to the user. */
    PORTAL_EXIT_TYPE_WALK_ONE /**< Player is placed on the portal, then walks one tile away. */
};

/** @brief Types of objects in a map the player may interact with. */
enum
{
    INTERACTABLE_TYPE_NONE = 0, /**</ Not an interactable. Should only be used for initialization. */
    INTERACTABLE_TYPE_SIGN, /**< A message for the player. */
    INTERACTABLE_TYPE_CUTSCENE, /**< Plays a cutscene. The value is the name of said cutscene. */
    INTERACTABLE_TYPE_NPC_PROXY, /**< An object that acts as an NPC where the actual NPC is on another, nearby tile. */
    INTERACTABLE_TYPE_ELEVATOR, /**< Elevator control buttons. */
    INTERACTABLE_TYPE_FAST_TRAVEL /**< The big sign in the center of the 1F hall. Opens a fast travel map. */
};

/** @brief Represents a single portal on a single tile. Defines how and where the portal begins and ends. */
typedef struct
{
    string name; /**< ID and brief description of the portal. */
    string toMapName; /**< Name of the map the portal exits in. May be the same map the portal's in. */
    string toPortalName; /**< Name of the portal this portal exits at. */
    int entryType; /**< Specifies when, if ever, the portal's entry is triggered. */
    int exitType; /**< Specifies how the player should behave immediately upon exiting through this portal. */
    int direction; /**< The direction the player should face and/or walk when exiting through this portal. */
    Vector2i tile; /**< The tile (column and row) within the map this individual portal is on. */
} Portal;
#define PORTAL_INIT {/* name: */ "", /* toMapName: */ "", /* toPortalName: */ "", \
    /* entryType: */ PORTAL_ENTRY_TYPE_NONE, /* exitType: */ PORTAL_EXIT_TYPE_IMMEDIATE, \
    /* direction: */ DIRECTION_SOUTH, /* tile: */ VECTOR2I_INIT}

/** @brief Represents a single, interactable object on a single tile. */
typedef struct
{
    string name; /**< ID and brief description of the object. */
    Condition condition; /**< Conditions under which the player may interact with this object. */
    int type; /**< Details about what the object is and what it does. */
    Vector2i tile; /**< The tile (column and row) within the map this individual object is on. */
} Interactable;
#define INTERACTABLE_INIT {/* name: */ "", /* condition: */ Condition::Default(), /* type: */ INTERACTABLE_TYPE_NONE, \
    /* tile: */ VECTOR2I_INIT}

/** @brief Represents an item in a map the player can pick up. */
typedef struct
{
    string name; /**< ID and brief description of the item. */
    int id; /**< ID of the card the player gets when picking up the item. */
    Vector2i tile; /**< The tile (column and row) within the map the item is on. */
} Item;
#define ITEM_INIT {/* name: */ "", /* id: */ -1, /* tile: */ VECTOR2I_INIT}

/**
 * @brief Represents a single trap on a single tile. A trap is just a means of triggering a cutscene at the right time.
 */
typedef struct
{
    string name; /**< Name of the trap and the cutscene it may trigger. */
    Condition condition; /**< Conditions under wich the trap may be triggered. */
    Vector2i tile; /**< The tile (column and row) within the map this individual trap is on. */
} Trap;
#define TRAP_INIT {/* name: */ "", /* condition: */ Condition::Default(), /* tile: */ VECTOR2I_INIT}

class Character; /* Forward declaration. */
class NonPlayerCharacter; /* Forward declaration. */

/** @brief Model of a map. Derived from a TMX tilemap with custom properties for characters and such. */
class Map
{
public:
    string name; /**< Name of the map in the form of the base file name of the TMX (e.g. "1f_hall.tmx"). */
    TmxMap* tmxPtr; /**< Pointer to the (raytmx) TMX instance this map model is derived from. */
    int widthInTiles; /**< Width of the map in tiles, not pixels. */
    int heightInTiles; /**< Height of the map in tiles, not pixels. */
    int widthOfTile; /**< Width of each and every tile in pixels. */
    int heightOfTile; /**< Height of each and every tile in pixels. */
    int minCardLevel; /**< Minimum level of cards available to non-player characters (NPCs) in the map. */
    int maxCardLevel; /**< Maximum level of cards available to non-player characters (NPCs) in the map. */
    string musicFileName; /**< Base file name of music in the audio directory to play. Empty indicate no music. */
    map<string, NonPlayerCharacter> npcs; /**< Maps a non-player character's (NPC's) name to an instance of that NPC. */
    vector<Item> items; /**< Items the play can pick up. One per tile. Act as walls until picked up. */

    /** @brief Default constructor. Constructs an empty map. */
    Map(void);

    /**
     * @brief Parameterized and primary constructor. Constructors a map from the given TMX.
     * @param tmxPtr Pointer to a raytmx TmxMap instance as returned by LoadTMXFromMemory().
     * @param name Name of the map (e.g. "1f_cave.tmx").
     */
    Map(TmxMap* tmxPtr, const string& name);

    /**
     * @brief Performs time-based updates including smoothly walking a character or initiating NPC behavior.
     * @param isLimited [Optional] `true` limits the step to just performing walks while `false` also steps NPCs.
     * @return `true` if someonething within the map changed during this step, `false` if nothing happened.
     */
    bool Step(bool isLimited = false);

    /**
     * @brief Determines if the given tile is empty and such that a character can be placed on it.
     * @param tile Column (X) and row (Y) of the tile to check.
     * @return `true` if the tile is within the map, not a wall, and not occupied by a charcter.
     */
    bool IsEmpty(const Vector2i& tile) const;

    /**
     * @brief Determiens if the given tile is occupied by a/any character.
     * @param tile Column (X) and row (Y) of the tile to check.
     * @return `true` if the tile is in-bounds and occupied.
     */
    bool IsOccupied(const Vector2i& tile) const;

    /**
     * @brief Determines if the given tile is occupied by the given character, as identified by a pointer.
     * @param tile Column (X) and row (Y) of the tile to check.
     * @param characterPtr Pointer to a Character instance that may be occupying this tile.
     * @return `true` if hte tile is in-bounds, the character pointer is non-null, and the character occupies the tile.
     */
    bool IsOccupiedBy(const Vector2i& tile, Character* characterPtr) const;

    /**
     * @brief Determines if the given tile is a wall such that a character cannot be placed on it.
     *
     * @details Determines if the given tile is a where a wall is any tile that a character cannot occupy. Walls are
     * explicitly defined for in-bound tiles. Out-of-bounds tiles are treated as implicit walls.
     *
     * @param tile Column (X) and row (Y) of the tile to check.
     * @return `true` if the tile is out-of-bounds or identified as a wall.
     */
    bool IsWall(const Vector2i& tile) const;

    /**
     * @brief Determines if the given character is allowed to move to, or otherwise occupy, the given tile.
     *
     * @details Determines if the given character can move to or occupy the given tile. This is similar to the IsEmpty()
     * function but differs in that this function will return `true` for an occupied tile iff the tile is occupied by
     * the given character.
     *
     * @param characterPtr Pointer to a Character instance that wishes to move to some tile.
     * @param tile Column (X) and row (Y) of the tile to check.
     * @return `true` if the given character is allowed to move to the given tile.
     */
    bool CanMoveTo(Character* characterPtr, const Vector2i& tile) const;

    /**
     * @brief Determines if the two given tiles are immediately next to one another.
     * @return `true` if both tiles are in-bounds and their distance is exactly 1.0.
     */
    bool IsAdjacent(const Vector2i& tile1, const Vector2i& tile2) const;

    /**
     * @brief Gets the (floating-point) rectangle matching the position and dimensions of the given tile.
     * @param tile Column (X) and row (Y) of the tile whose rectangle should be retrieved.
     * @return Rectangle overlapping the given tile.
     */
    Rectangle GetTileRect(const Vector2i& tile) const;

    /**
     * @brief Gets the (integer) rectangle matching the postiion and dimensions of the given tile.
     * @param tile Column (X) and row (Y) of the tile whose rectangle should be retrieved.
     * @return Rectanglei overlapping the given tile.
     */
    Rectanglei GetTileRecti(const Vector2i& tile) const;

    /**
     * @brief Gets the (X, Y) position of the tile immediately next to the given tile in the given direction.
     * @param tile Column (X) and row (Y) of the origin tile.
     * @param direction Enumeration value indicating the direction from the origin tile.
     * @return (X, Y) position of a tile that is above, below, right of, or left of the given tile.
     */
    Vector2i GetAdjacentTile(const Vector2i& tile, int direction) const;

    /**
     * @brief Gets a human-readable name for the given map (file) name.
     * @param name Name of the map as used to identify it (e.g. "1f_hall.tmx").
     * @return A human-readable name describing the identified map (e.g. "1F HALL"), or "UNKONWN MAP" if not recognized.
     */
    static string GetReadableMapName(const string& name);

    /**
     * @brief Attempts to get message(s) of the sign of the given name.
     *
     * @details Attempts to get the 1+ message(s) of the sign with the given name. This function does not perform any
     * localization meaning the message(s) returned will be English.
     *
     * @param name Name of the sign.
     * @param[out] outDialoguesPtr Pointer to a vector of strings to be assigned with the message(s).
     * @return `true` if the sign is recognized and its message(s) were output.
     */
    static bool TryGetSignMessages(const string& name, vector<string>* outDialoguesPtr);

    /**
     * @brief Attempts to get the portal with the given name.
     * @param name Name of the portal to get.
     * @param[out] outPortalPtr Pointer to a Portal instance to be assigned with the values of the named portal.
     * @return `true` if the portal is recognized and assigned to the output parameter.
     */
    bool TryGetPortalByName(const string& name, Portal* outPortalPtr) const;

    /**
     * @brief Attempts to get a portal at the given tile.
     * @param tile Column (X) and row (Y) of the tile that may have a portal.
     * @param[out] outPortalPtr Pointer to a Portal instance to be assigned with the values of the portal.
     * @return `true` if there is a portal at the given tile and it was assigned to the output parameter.
     */
    bool TryGetPortalAt(const Vector2i& tile, Portal* outPortalPtr) const;

    /**
     * @brief Attempts to get a trap at the given tile.
     * @param tile Column (X) and row (Y) of the tile that may have a trap.
     * @param[out] outTrapPtr Pointer to a Trap instance to be assigned with the values of the trap.
     * @return `true` if there is a trap at the given tile and it was assigned to the output parameter.
     */
    bool TryGetTrapAt(const Vector2i& tile, Trap* outTrapPtr) const;

    /**
     * @brief Attempts to get a Non-Player Character (NPC) with the given name.
     * @param name Name of the NPC.
     * @param[out] outNpcPtr Pointer to a NonPlayerCharacter instance to copy the NPC to.
     * @return `true` if the NPC is recognized and it was assigned to the output parameter.
     */
    bool TryGetNpcByName(const string& name, NonPlayerCharacter* outNpcPtr) const;

    /**
     * @brief Attempts to get a Non-Player Character (NPC) at the given tile.
     * @param tile Column (X) and row (Y) of the tile that may have an NPC.
     * @param[out] outNpcPtr Pointer to a NonPlayerCharacter instance to copy the NPC to.
     * @return `true` if there is an NPC at the given tile and it was assigned to the output parameter.
     */
    bool TryGetNpcAt(const Vector2i& tile, NonPlayerCharacter* outNpcPtr) const;

    /**
     * @brief Attempts to get an interactable at the given tile.
     * @param tile Column (X) and row (Y) of the tile that may have an interactable.
     * @param[out] outInteractablePtr Pointer to an Interactable instance to be assigned with the values of the
     * interactable.
     * @return `true` if there is an interactable at hte given tile and it was assigned to the output parameter.
     */
    bool TryGetInteractableAt(const Vector2i& tile, Interactable* outInteractablePtr) const;

    /**
     * @brief Attempts to get the equivalent tile, as column and row, at the given world coordinate point.
     * @param point A point, or pixel, in world coordinates that may overlap with a tile.
     * @param[out] outTilePtr Pointer to a Vector2i instance to be assigned with the values of the tile.
     * @return `true` if the world point overlaps with a tile in the map.
     */
    bool TryGetTileAtPoint(const Vector2i& point, Vector2i* outTilePtr) const;

    /**
     * @brief Attempts to get a canvas with the given name.
     * @param name Name of the canvas.
     * @param[out] outCanvasPtr Pointer to a Rectanglei instance to be assigned with the values of the canvas.
     * @return `true` if the canvas is recognized and it was assigned to the output parameter.
     */
    bool TryGetCanvasByName(const string& name, Rectanglei* outCanvasPtr) const;

    /**
     * @brief Attempts to get a target (point) with the given name.
     * @param name Name of the target.
     * @param[out] outTargetPtr Pointer to a Vector2 instance to be assigned with the values of the target.
     * @return `true` if the target is recognized and it was assigned to the output parameter.
     */
    bool TryGetTargetByName(const string& name, Vector2* outTargetPtr) const;

    /**
     * @brief Flags the given tile as being occupied by the given Character instance. Pass null ot free the tile.
     * @param tile Column (X) and row (Y) of the tile to be marked as occupied.
     * @param characterPtr Pointer to the Character that will occupy the tile or null if marking it as unoccupied.
     */
    void SetOccupiedBy(const Vector2i& tile, Character* characterPtr);

    /**
     * @brief Gets the name of the map that the reserved elevator exit portal leads to.
     * @return Name of a map (e.g. "1f_hall.tmx") that the elevator map exits to or an empty string if the elevator exit
     * does not exist in the map.
     */
    string GetElevatorExit(void) const;

    /**
     * @brief Sets the name of the map that the reserved elevator exit portal leads to.
     * @param toMapName Name of a map (e.g. "1f_hall.tmx") that the elevator map should exit to.
     */
    void SetElevatorExit(const string& toMapName);

    /**
     * @brief Attempts to set the direction that the given Non-Player Character (NPC) faces.
     * @param name Name of the NPC.
     * @param direction Enumeration value indicating the direction the NPC will face.
     * @return `true` if the NPC is in the map and had its direction changed.
     */
    bool TrySetNpcDirection(const string& name, int direction);

    /**
     * @brief Attempts to place the given Non-Player Character (NPC) at the given tile with the given parameters.
     *
     * @details Attempts to add or move the NPC with the given name to the map on/to the given tile. NPCs that are not
     * currently in the map are added while NPCs that are already in the map are moved to the new tile. For both cases,
     * the other parameters are applied to hte NPC.
     *
     * @param name Name of the NPC to be added or moved.
     * @param tile Column (X) and row (Y) of the tile the NPC should be placed on.
     * @param direction [Optional] Initial direction the NPC will face. Defaults to south.
     * @param isRoaming [Optional] `true` if the NPC will occasionally walk to other tiles. Defaults to `false`.
     * @param isTurning [Optional] `true` if the NPC will occasionally face new directions. Defaults to `false`.
     * @param roamDistanceInTiles [Optional] If set to roam, the number of tiles away from the home tile ('tile') that
     * the NPC may walk. Defaults to zero.
     * @return `true` if the NPC is recognized and was spawned on or moved to the given tile.
     */
    bool TrySpawnNpcOnTile(const string& name, const Vector2i& tile, int direction = DIRECTION_SOUTH,
        bool isRoaming = false, bool isTurning = false, int roamDistanceInTiles = 0);

    /**
     * @brief Attempts to remove the given Non-Player Character (NPC) from the map.
     * @param name Name of the NPC.
     * @return `true` if the NPC was recognized and was present in the map (until now).
     */
    bool TryDespawnNpc(const string& name);

    /**
     * @brief Attempts to begin a walk of the given character to the given tile.
     *
     * @details Attempts to begin a walk of the given character, as a pointer to an instance of a Character or child
     * type, to the given destination tile. The walk will be continued and eventually completed by Step(). When the walk
     * has finished and 'onDone' is not null, it will be called with the character's final tile.
     *
     * @param characterPtr Pointer to a Character instance that will be walked.
     * @param tile Column (X) and row (Y) of the tile the character should be walked to.
     * @param onDone [Optional] Function to call when the character has finished walking to the destination tile.
     * @return `true` if a path from the character's current tile to the destination tile could be found and the walk
     * has started.
     */
    bool TryWalkCharacterTo(Character* characterPtr, const Vector2i& tile, function<void(Vector2i)> onDone = nullptr);

    /**
     * @brief Attempts to begin a walk of the give Non-Player Character (NPC) to the given tile.
     *
     * @details Attempts to begin a walk of the given NPC, identified by its name, to the given destination tile. The
     * walk will be continued and eventually completed by Step(). When the walk has finished and 'onDone' is not null,
     * it will be called with the NPC's final tile.
     *
     * @param name Name of the NPC.
     * @param tile Column (X) and row (Y) of the tile the NPC will walk to.
     * @param onDone [Optional] Function to call when the NPC has finished walking to the destination tile.
     * @return `true` if the NPC is recognized, is in the map, a path from its current tile to the destination tile
     * could be found, and the walk has started.
     */
    bool TryWalkNpcTo(const string& name, const Vector2i& tile, function<void(Vector2i)> onDone = nullptr);

    /**
     * @brief Moves a character (passed by pointer) to a given tile. May fail.
     *
     * @details Given a character, try to position and size it on the given tile within this map. If the character
     * pointer is null, the tile is out-of-bounds, or the tile is occupied, this will fail.
     *
     * @param characterPtr Pointer to the character to be placed.
     * @param tile The destination tile.
     * @return `true` if the character was successfully placed on the tile, `false` otherwise.
     */
    bool TryPlaceCharacterOnTile(Character* characterPtr, const Vector2i& tile);

    /**
     * @brief Determines if there is an item sitting on the given tile.
     * @param tile Column (X) and row (Y) of the tile that may or may not have an item.
     * @return `true` if an item is on the tile.
     */
    bool HasItem(const Vector2i& tile) const;

    /**
     * @brief Attempts to get an item on the given tile.
     * @param tile Column (X) and row (Y) of the tile that may or may not have an item.
     * @param[out] outItemPtr Pointer to an Item instance to be assigned with the values of the item.
     * @return `true` if the item is in the map and it was assigned to the output parameter.
     */
    bool TryGetItemAt(const Vector2i& tile, Item* outItemPtr);

    /**
     * @brief Attempts to remove an interactable item (card) from the map and make the given tile walkable.
     * @param tile Column (X) and row (Y) of the tile the item is on.
     * @return `true` if the item was remove from the map and the tile is now walkable.
     */
    bool TryRemoveItem(const Vector2i& tile);

    /**
     * @brief Load the (TMX) map with the given base file name as a model. May fail.
     * @param name Base file name of the TMX to load as both a TMX and Map model.
     * @param[out] outMapPtr Pointer to a Map instance to be assigned with a copy of the map, if successful.
     * @return `true` if the TMX and model were successfully loaded, `false` if loading failed.
     */
    static bool TryLoad(const string& name, Map* outMapPtr);

    /**
     * @brief Unload the given map by freeing resources from RAM and VRAM. The given map will be modified.
     * @param mapPtr Pointer to the Map instance whose resources should be freed.
     */
    static void Unload(Map* mapPtr);

private:
    /**
     * @brief Data describing a path in a map a character will walk on, and what to do when the path has been walked.
     */
    typedef struct
    {
        deque<Vector2i> path; /**< Tiles to walk to in the order they should be walked. */
        function<void(Vector2i)> onDone; /**< Function to call when walking is done. May be null. */
    } WalkData;

    vector<Portal> _portals; /**< Portals within the map. One per tile. (These teleport the player.) */
    vector<Trap> _traps; /**< Traps within the map. One per tile. (These trigger cutscenes.) */
    vector<Interactable> _interactables; /**< Interactable objects. One per tile. (These do various things.) */
    map<string, Rectanglei> _canvases; /**< Generic regions in world coordinates. Meant for certain UI components. */
    map<string, Vector2> _targets; /**< Generic points in world coordinates. Inteded for use as camera targets. */
    /** 2D collection with dimensions equal to the map's meaning each entry is a tile. Entries that are `true` mean the
     *  equivalent tile is a wall and cannot be walked on under any circumstances. */
    vector<vector<bool>> _isWallGrid;
    /** 2D collection with dimensiosn equal to the map's meaning each entry is a tile. Entries are either null or point
     *  to a character instance. When not null, the entry indicates the character is occupying the tile and the tile
     *  cannot be walked on by another character. Can also be thought of as a reservation. */
    vector<vector<Character*>> _occupiedByGrid;
    map<Character*, WalkData> _walksMap; /**< Maps a pointer (to a character) to an object with the path it will walk
                                              and a function to call when it reaches its destination. */

    /**
     * @brief Constructs (in the sense of a constructor) the Map by parsing the given TMX.
     *
     * @details Performs the majority of construction for an instance of a Map class by deriving values, lists, etc.
     * from the given TMX map. The TMX is expected to have specific properties, object layers, tile layer groups, and
     * other things this game looks for.
     *
     * @param tmxPointer Pointer to a TmxMap instance. Expected to have properties and layers specific to this game.
     * @param name Name of the map (its base file name).
     */
    void _ConstructFromTmx(TmxMap* tmxPtr, const string& name);

    /**
     * @brief Determines if the given tile is within the bounds of the map.
     * @param tile Column (X) and row (Y) of the tile to check.
     * @return `true` if the tile between the top-left tile, (0, 0), and the bottom-right tile (width -1, height -1).
     */
    bool _IsTileInMap(const Vector2i& tile) const;

    /**
     * @brief Constructs a Rectangle equal to the bounds of the given TMX object.
     * @param object Any object from a TMX map.
     * @return A Rectangle with a position and dimensions equal to those of the object.
     */
    Rectanglei _ConstructRectFromObject(const TmxObject& object) const;

    /**
     * @brief Attempts to populate a collection of tiles that the given object overlaps.
     * @param object Any object from a TMX map.
     * @param[out] outTilesPtr Pointer to a Vector2i collection to be populated with tiles.
     * @return `true` if the tiles could be calculated from the given object and added to the output parameter. If the
     * object has a width or height equal to zero, this also returns `true`.
     */
    bool _TryConstructTilesFromObject(const TmxObject& object, vector<Vector2i>* outTilesPtr) const;

    /**
     * @brief Attempts to populate a collection of portals from the given object.
     * @param object A TMX object expected to have properties of a portal.
     * @param[out] outPortalsPtr Pointer to a Portal collection to be populated with portals, one per tile.
     * @return `true` if the portals could be constructed from the given object and added to the output parameter.
     */
    bool _TryConstructPortalsFromObject(const TmxObject& object, vector<Portal>* outPortalsPtr) const;

    /**
     * @brief Attempts to construct a Non-Player Characters (NPCs) from the given object.
     * @param object A TMX object expected to have properties of an NPC.
     * @param[out] outNpcPtr Pointer to a NonPlayerCharacter instance to be assigned with values of the NPC.
     * @return `true` if the NPC could be constructed from the given object and assigned to the output parameter.
     */
    bool _TryConstructNpcFromObject(const TmxObject& object, NonPlayerCharacter* outNpcPtr) const;

    /**
     * @brief Attempts to populate a collection of interactables from the given object.
     * @param object A TMX object expected to have properties of an interactable.
     * @param[out] outInteractablesPtr Pointer to an Interectable collection to be populated with interactables, one per
     * tile.
     * @return `true` if the interactables could be constructed from the given object and added to the output parameter.
     */
    bool _TryConstructInteractablesFromObject(const TmxObject& object, vector<Interactable>* outInteractablesPtr) const;

    /**
     * @brief Attemtps to construct an Item (in other words, a card) from the given object.
     * @param object A TMX object expected to have properties of an item.
     * @param[out] outItemPtr Pointer to an Item instance to be be assigned with values of the item.
     * @return `true` if the item could be constructed form the given object and assigned to the output parameter.
     */
    bool _TryConstructItemFromObject(const TmxObject& object, Item* outItemPtr) const;

    /**
     * @brief Attempts to populate a collection of traps from the given object.
     * @param object A TMX object expected to have properties of a trap.
     * @param[out] outTrapsPtr Pointer to a Trap collection to be populated with traps, one per tile.
     * @param return `true` if the trps could be constructed from the given object and added to the output parameter.
     */
    bool _TryConstructTrapsFromObject(const TmxObject& object, vector<Trap>* outTrapsPtr) const;

    /**
     * @brief Attempts to get a contiguous path of tiles from one tile to another.
     *
     * @details Attempts to get a series of adjacent tiles to form a path from one tile to another tile. This is an
     * implementation of the A* algorithm. The resulting path will not contain the origin tile, 'from'.
     *
     * @param from The tile the path will begin at.
     * @param to The tile the path will end at. The destination tile.
     * @param[out] outPathPtr Pointer to a Vector2i queue to be populated with the series of tiles.
     * @return `true` if the path between the two tiles was found, not empty, and assigned to the output parameter.
     */
    bool _TryGetPath(const Vector2i& from, const Vector2i& to, deque<Vector2i>* outPathPtr) const;

    /**
     * @brief Performs the pixel-by-pixel steps of walking from one tile to another for 0+ characters currently walking.
     */
    void _WalkStep(void);
};

class CharacterView; /* Forward declaration. */

/** @brief Visual represetation of a map and the NPCs in it. */
class MapView
{
public:
    /** @brief Default constructor. Constructors a view that displays nothing. */
    MapView(void);

    /**
     * @brief Parameterized constructor. Constructs the view and syncs it with the model.
     * @param model Map model for this view to visually represent.
     */
    MapView(const Map& model);

    /**
     * @brief Draws a single layer within the map or, if no parameter is given, the whole map.
     * @param layerNamePtr [Optional] Pointer to a string with the name of a single layer to draw. If not provided,
     * all layers are drawn.
     * @param tintPtr [Optional] Pointer to a Color assigned with the tint to apply to the drawn layer.
     */
    void Draw(const string* layerNamePtr = nullptr, const Color* tintPtr = nullptr);

    /** @brief Draws the views of non-player characters (NPCs) in the map. */
    void DrawNpcs(void);

    /** @brief Draws the items scattered throughout the map. */
    void DrawItems(void) const;

    /**
     * @brief Updates animated tiles. Should only be called once per frame.
     * 
     * @details Progresses animated tiles to their next frames by tracking draw time. This works by adding the previous
     * frame duration each call and must be called only once per frame. If called e.g. four times per frame then
     * animations would occur at four times their intended speed. This is why it's a separate function.
     */
    void Animate(void);

    /**
     * @brief Updates this view such that it shows the given model.
     * @param model Map model for this view to visually represent.
     */
    void Sync(const Map& model);

private:
    /** @brief Identifiers/codes for specific layers expected to be in maps. */
    enum
    {
        MAP_LAYER_BACKGROUND = 0, /**< The primary "background" layer (group). The only tile layer. */
        MAP_LAYER_WALLS, /**< Object layer indicating tiles where the player cannot walk. */
        MAP_LAYER_ENTRANCES, /**< Object layer containing portals that teleport to, not from, other maps. */
        MAP_LAYER_INTERACTABLES, /**< Object layer with things the player can interact with. */
        MAP_LAYER_LENGTH /**< Not a layer. This is the length of this enumeration. */
    };

    TmxMap* _tmxPtr; /**< Pointer to the raytmx TmxMap the model is derived from. */
    TmxLayer* _layers[MAP_LAYER_LENGTH]; /** Layers to be drawn. But in most cases, only one of these is drawn. */
    map<string, CharacterView> _npcViews; /**< Views of non-player characters (NPCs) in the map. */
    vector<Rectangle> _items; /**< Destination rectangles of items in the map. */
    Rectangle _itemSourceRect; /**< Region in the item texture to be drawn for all items. */

    /**
     * @brief Gets a single layer from the TMX map by name. May fail and return null.
     * @param name Name of the layer as it's defined in the TMX.
     * @return Pointer to layer or null if the layer wasn't found.
     */
    TmxLayer* _GetLayerByName(const string& name) const;
};

#endif /* _MAP_HPP_ */
