# Maps
  
Maps, levels, scenes, or whatever they may be called use the TMX map format, the default format of Tiled.
  
The maps in this directory make use of files in the child directories:
<pre>
├───templates   Object templates with custom properties that define an NPC, trap, etc. (see below)
└───tilesets    Images that tiles are sourced from
</pre>
  
## Object templates
  
Object templates are simple shapes with a list of known properties. They're used to place various things inside a map on
specific tiles.
  
### interactable
  
These are things a player can interact with in various ways. These are used for signs, NPC proxy, elevator control, the "world" map, and other static, generic things of interest.
| Property name | Property type | Description                                                                     |
| ------------- | ------------- | ------------------------------------------------------------------------------- |
| condition     | string        | Conditions under which the interacable is usable, or "default" if always usable |
| type          | string        | "sign", "elevator", etc. that identify the sort of thing the interactable is    |
  
Conditions have a specific syntax and are described in a following section.
  
### npc
  
A non-player character (NPC) where the tile its placed on is its home. The home tile only applies to NPCs that roam, or
possibly those used in a cutscene.
| Property name | Property type | Description                                                                         |
| ------------- | ------------- | ----------------------------------------------------------------------------------- |
| condition     | string        | Conditions under which the NPC will appear, or "default" if it should always appear |
| direction     | string        | Direction the NPC initially faces: "south", "east", "north", or "west"              |
| is roaming    | bool          | **true** if the NPC should walk around, **false** if it should ststand still        |
| is turning    | bool          | **true** if the NPC should look in different directions, or **false** if not        |
| roam distance | int           | The distance, in tiles, that a roaming NPC can walk from its home tile              |
  
The name pf the NPC object is the name of the NPC. All NPCs and their names are defined in *character.cpp*.
  
If roaming, the time and tile are randomized but tiles are limited to those that are unoccupied and within distance. If
roaming and turning, the NPC will do one at a time and which one is chosen at random.
  
### portal
  
A portal connects two tiles, typically in two different maps. Basically, these are doors.
| Property name | Property type | Description                                                                  |
| ------------- | ------------- | ---------------------------------------------------------------------------- |
| direction     | string        | Direction the player faces when exiting: "south", "east", "north", or "west" |
| entry type    | string        | When entry to the portal is triggered: "none", "arrival", or "intent"        |
| exit type     | string        | How the player exits the portal: "immediate" or "walk one"                   |
| to portal     | string        | The name of the portal's exit, in this map or another                        |
| to map        | string        | The name of the map the portal portal's exit is in                           |
  
The name of the portal object is the name of the portal.
  
"entry type" determines when or how the player is teleported by the portal. An "arrival" portal causes a teleportation
when the player has stepped on the portal's tile. An "intent" portal is triggered when the player begins to leave an
adjacent tile to walk to the portal's tile. A "none" portal cannot be entered; it can only be exited.
  
"exit type" affects how the player leaves the portal. An "immediate" portal has the player placed on the portal with
control immediately returning to the user. A "walk one" portal forces the player to walk one tile away from the portal
in the portal's direction.
  
### trap
  
Marks a tile that, when stepped on, may or may not cause a cutscene to play.
| Property name | Property type | Description                                                                   |
| ------------- | ------------- | ----------------------------------------------------------------------------- |
| condition     | string        | Conditions under which the trap is activated, or "default" if always activate |
  
The name of the trap object is the name of the cutscene it should play. ALl cutscenes and their names are defined in
*cutscene.cpp*
  
## Condition statements
  
Condition statements are strings like "chapter > 0 && chapter < 3" that control when an NPC appears in a map, when a
trap is triggered, etc.
  
Condition statements have the format **"\<variable\> \<condition\> \<integer value\>"** where variables and conditions 
are pre-defined. Examples:
```
chapter > 1
numCards < 10
numWins >= 10
```
  
The pre-defined variables are:
```
random1in10         A random number in the [1, 10] range.
chapter             0+ value indicating the progress of the main quest.
hotDogChapter       0+ value indicating the progress of the hot dog side quest.
pigtailChapter      0+ value indicating the progress of the pigtail girl side quest.
cardClubChapter     0+ value indicating the progress of the card club side quest.
playTimeInSeconds   Total time, in seconds, spent in game. Excludes time spent in the root menu, etc.
numWins             Total number of card games won.
numLosses           Total number of card games lost.
numCards            Total number of cards owned by the player.
numCardN            Number of copies of the card with ID N. For example: numCard1, numCard2, numCard3, etc.
```
  
The pre-defined conditions are:
```
<    Less than
<=   Less than or equal to
>    Greater than
>=   Greater than or equal to
==   Equal to
!=   Not equal to
```
  
Integer values may simply be any integer. This means "0" or "100" are acceptable but "zero" or "100.0" are not.  
  
There are also pre-defined logical operators that allow statements to be combined:
```
&&   Logical AND
||   Logical OR
```
  
The string **"default"** is a reserved condition statement and indicates a fallback to be used in the event  no other
condition fits.
