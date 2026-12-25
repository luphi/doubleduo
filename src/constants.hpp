/**
 * @file constants.hpp
 * @brief Constant, build time values as preprocessors.
 */

#ifndef _CONSTANTS_HPP_
#define _CONSTANTS_HPP_

#include "raylib.h"

/** Rate, in hertz, of headless steps. Put another way, this is the number of times each second a screen is asked to
 * perform non-graphical updates. */
#define GAME_LOOP_FREQUENCY_IN_HERTZ 50.0f
/** Period, in seconds, between each step. */
#define GAME_LOOP_TIME_STEP_IN_SECONDS 1.0f / GAME_LOOP_FREQUENCY_IN_HERTZ

/** Rate, in pixels-per-second, that characters move in the overworld while walking, as opposed to running. */
#define WALK_SPEED_IN_PIXELS_PER_SECOND 64.0f
/** Rate, in pixels-per-second, that characters move in the overworld while running, as opposed to walking. */
#define RUN_SPEED_IN_PIXELS_PER_SECOND 128.0f

/** Greatest number of alert messages that can be enqueued at once. */
#define MAX_QUEUED_ALERTS 3

/** Arbitrary delta used when comparing floating-point numbers for equality. So for delta D, if |A - B| <= D then we
 * consider the values equal. That means, for example, 3.001 and 3.0 are equal. */
#define FLOAT_EPSILON 0.01f

/** Width, in pixels, of the internal resolution that most visuals are drawn at or relative to. */
#define LO_RES_WIDTH_IN_PIXELS 160
/** Height, in pixels, of the internal resolution that most visuals are drawn at or relative to. */
#define LO_RES_HEIGHT_IN_PIXELS 144
/** Aspect ratio (W/H) of the internal resolution. Regardless of the actual screen resolution and its aspect ratio, this
 * aspect ratio is retained for select things. */
#define LO_RES_ASPECT_RATIO ((float)LO_RES_WIDTH_IN_PIXELS / (float)LO_RES_HEIGHT_IN_PIXELS)

/* ------------------------------------------------------------------------------------------------------------------ */
/* Animations                                                                                                         */

/** Number of animation frames in the coin's sprite sheet. */
#define COIN_FRAME_COUNT 4
/** Duration, in seconds, that each animation frame will be shown. */
#define COIN_FRAME_TIME_IN_SECONDS 0.05f
/** Time spent translating the camera from one part of the card room to another. */
#define CARD_CAMERA_PAN_DURATION_IN_SECONDS 0.75f

/** Total duration, in seconds, of a card's flip animation in which it changes ownership. */
#define CARD_FLIP_ANIMATION_DURATION_IN_SECONDS 0.67f
/** Number of times the card disappears and reappears during a flip animation. */
#define CARD_FLIP_ANIMATION_NUMBER_OF_FLASHES 3
/** Duration of a single show and single hide of a flip animation. */
#define CARD_FLIP_ANIMATION_PERIOD_IN_SECONDS (CARD_FLIP_ANIMATION_DURATION_IN_SECONDS / \
                                              (float)CARD_FLIP_ANIMATION_NUMBER_OF_FLASHES)
/** Percentage of a single flash period that the card should be shown during a flip animation. */
#define CARD_FLIP_ANIMATION_DUTY_CYCLE 0.5f

/** Duration of a "coin flip" at the start of a card game in which the first turn is chosen. */
#define CARD_COIN_FLIP_ANIMATION_DURATION_IN_SECONDS 1.5f

/** Time, in seconds, "YOU WIN" or "YOU LOSE" or "DRAW" is shown to the user at the end of a card game. */
#define CARD_WIN_LOSE_DRAW_ANIMATION_DURATION_IN_SECONDS 1.5f
/** Maximum time spent displaying a card that was taken, either won or lost, after a card game. */
#define CARD_TAKEN_SHOW_DURATION_IN_SECONDS 2.0f

/** Mininimum velocity, in pixels per second, that a flying card is translated at. */
#define CARD_FLY_IN_OUT_VELOCITY_IN_PIXELS_PER_SECOND 800.0f
/** Duration in seconds of a single phase of a card fly-in or fly-out. In cases where a card flies, for example,
 * off-screen, pauses, and flies back on-screen, this duration applies to each of those three steps. */
#define CARD_FLY_IN_OUT_DURATION_IN_SECONDS 0.2f

/** Duration in seconds of a frame of a characters' walking animation. */
#define CHARACTER_FRAME_TIME_IN_SECONDS 0.15f

/** The cursor is just a small, triangular graphic. The texture shows it pointing to the right. */
#define CURSOR_PERIOD_IN_SECONDS 0.85f /* Duration, in seconds, of one full blinking animation cycle. */
#define CURSOR_DUTY_CYCLE_IN_PERCENT 65.0f /* The time within the animation that the cursor is shown (vs. not shown). */

/** Duration, in seconds, of a single "frame" in the fast travel map's water animation. */
#define FAST_TRAVEL_MAP_WATER_FRAME_TIME_IN_SECONDS 0.5f

/** Duration, in seconds, of the up-and-down camera shake indicating vibration from the elevator movement. */
#define ELEVATOR_CAMERA_SHAKE_ANIMATION_TIME_IN_SECONDS 0.75f
/** The amount the camera translates above and below its origin, in pixels. */
#define ELEVATOR_CAMERA_SHAKE_ANIMATION_AMPLITUDE_IN_PIXELS 1.0f
/** The number of up-and-down cycles (triangle wave periods) that should be performed. */
#define ELEVATOR_CAMERA_SHAKE_ANIMATION_PERIODS 16

/* ------------------------------------------------------------------------------------------------------------------ */
/* Audio                                                                                                              */

/** Base file name of the UI select/confirm sound. */
#define SOUND_SELECT_FILE_NAME "Menu Confirm.ogg"
/** Base file name of the UI focus/move sound. */
#define SOUND_FOCUS_FILE_NAME "Menu Move.ogg"

/* ------------------------------------------------------------------------------------------------------------------ */
/* Cards                                                                                                              */

/** Number of levels of cards where cards of a given level have rouhgly the same sum of ranks. */
#define NUM_CARD_LEVELS 10
/** Number of cards in each level of cards. */
#define NUM_CARDS_PER_LEVEL 11
/** Total number of cards. */
#define NUM_CARDS (NUM_CARD_LEVELS * NUM_CARDS_PER_LEVEL)
/** Number of cards the player, and opponent, must bring into a card game. */
#define NUM_CARDS_PER_HAND 5
/** Maximum number of copies of a single card, as identified by its ID, that the player can own. */
#define NUM_CARD_COUNT_MAX 999

/** The minimum, or first, card level. Cards of this level have the lowest sum of ranks. */
#define MINIMUM_CARD_LEVEL 1
/** The maximum, or last, card level. Cards of this level have the greatest sum of ranks. */
#define MAXIMUM_CARD_LEVEL 10
/** Card level at which only one copy of the card may exist within the game. */
#define UNIQUE_CARD_LEVEL 8

/** Width, in pixels, of a single card. */
#define CARD_WIDTH_IN_PIXELS 12
/** Height, in pixels, of a single card. */
#define CARD_HEIGHT_IN_PIXELS 19
/** Width, in pixels, of a single rank (0, 1, 2, ..., A) as it would appear on a card. */
#define CARD_RANK_WIDTH_IN_PIXELS 4
/** Height, in pixels of a single rank (0, 1, 2, ..., A) as it would appear on a card. */
#define CARD_RANK_HEIGHT_IN_PIXELS 5
/** Distance, in pixels, from the edge of a card. Applies to east and west ranks. */
#define CARD_RANK_HORIZONTAL_PADDING_IN_PIXELS 1
/** Distance, in pixels, from the edge of a card. Applies to north and south ranks. */
#define CARD_RANK_VERTICAL_PADDING_IN_PIXELS 1
/** Base file name of the image with decorations selectively drawn on some cards, like elements and modifiers. */
#define CARD_DECORATIONS_TEXTUE_FILE_NAME "decorations.png"

/** Base file name of the image used as the coin's sprite sheet. */
#define COIN_TEXTURE_FILE_NAME "coin.png"
/** Width, in pixels, of a single frame in the coin's sprite sheet. */
#define COIN_FRAME_WIDTH_IN_PIXELS 16
/** Height, in pixels, of a single frame in the coin's sprite sheet. */
#define COIN_FRAME_HEIGHT_IN_PIXELS 16

/** Width, in pixels, of an individual element or modifier graphic within the card decorations sprite sheet. */
#define CARD_DECORATION_GRAPHIC_WIDTH_IN_PIXELS 96
/** Height, in pixels, of an individual element or modifier graphic within the card decorations sprite sheet. */
#define CARD_DECORATION_GRAPHIC_HEIGHT_IN_PIXELS 96
/** Index of the modifier graphic within the card decorations sprite sheet. */
#define CARD_DECORATION_INDEX_MODIFIER 8

/** Denominator of the probability fraction that determines if a slot on a board will have an element. For example, a
 * value of five means the chance a slot has an element will be one in five (20%). This assumes the elemental rule is
 * applied. */
#define CARD_BOARD_SLOT_ELEMENT_PROBABILITY_DENOMINATOR 5

/** Artificial delay, in seconds, applied to an opponent's turn in a card game or an opponent's post-game selection of
 * a card to take from the player. This is meant to suggest the opponent is thinking.
 * With the easy and hard difficulties, the opponent actually does "think" in that all possible plays will be simulated
 * and that isn't instant. However, realistically, it will tank substantial less time than this artificial delay. */
#define OPPONENT_THINKING_DELAY_IN_SECONDS 1.0f

/* ------------------------------------------------------------------------------------------------------------------ */
/* Characters                                                                                                         */

/** Base file name of the image with all characters' sprite sheets. An atlas of atlases, basically. */
#define CHARACTERS_TEXTURE_FILE_NAME "characters.png"
/** Number of character sprite sheets per row in the characters texture. This is separate from the number of columns in
 * each of those sprite sheets. */
#define CHARACTERS_TEXTURE_NUM_COLUMNS 8
/** 0. Index of the development NPC's sprite sheet in the characters texture. */
#define DEV_CHARACTER_TEXTURE_INDEX 0
/** 1. Index of the player character's sprite sheet in the characters texture. */
#define PLAYER_CHARACTER_TEXTURE_INDEX (DEV_CHARACTER_TEXTURE_INDEX + 1)
/** 2. Index of the rival character's sprite sheet in the characters texture. */
#define BLUE_CHARACTER_TEXTURE_INDEX (PLAYER_CHARACTER_TEXTURE_INDEX + 1)
/** 3. Index of the superboss character's sprite sheet in the characters texture. */
#define RED_CHARACTER_TEXTURE_INDEX (BLUE_CHARACTER_TEXTURE_INDEX + 1)
/** 4. Index of the headmaster character's sprite sheet in the characters texture. */
#define HEADMASTER_CHARACTER_TEXTURE_INDEX (RED_CHARACTER_TEXTURE_INDEX + 1)
/** 5. Index of the generic "child 0" character's sprite sheet in the characters texture. */
#define CHILD_0_CHARACTER_TEXTURE_INDEX (HEADMASTER_CHARACTER_TEXTURE_INDEX + 1)
/** 6. Index of the generic "child 1" character's sprite sheet in the characters texture. */
#define CHILD_1_CHARACTER_TEXTURE_INDEX (CHILD_0_CHARACTER_TEXTURE_INDEX + 1)
/** 7. Index of the generic "child 2" character's sprite sheet in the characters texture. */
#define CHILD_2_CHARACTER_TEXTURE_INDEX (CHILD_1_CHARACTER_TEXTURE_INDEX + 1)
/** 8. Index of the generic "female 0" character's sprite sheet in the characters texture. */
#define FEMALE_0_CHARACTER_TEXTURE_INDEX (CHILD_2_CHARACTER_TEXTURE_INDEX + 1)
/** 9. Index of the generic "female 1" character's sprite sheet in the characters texture. */
#define FEMALE_1_CHARACTER_TEXTURE_INDEX (FEMALE_0_CHARACTER_TEXTURE_INDEX + 1)
/** 10. Index of the generic "female 2" character's sprite sheet in the characters texture. */
#define FEMALE_2_CHARACTER_TEXTURE_INDEX (FEMALE_1_CHARACTER_TEXTURE_INDEX + 1)
/** 11. Index of the generic "female 3" character's sprite sheet in the characters texture. */
#define FEMALE_3_CHARACTER_TEXTURE_INDEX (FEMALE_2_CHARACTER_TEXTURE_INDEX + 1)
/** 12. Index of the generic "female 4" character's sprite sheet in the characters texture. */
#define FEMALE_4_CHARACTER_TEXTURE_INDEX (FEMALE_3_CHARACTER_TEXTURE_INDEX + 1)
/** 13. Index of the generic "female 5" character's sprite sheet in the characters texture. */
#define FEMALE_5_CHARACTER_TEXTURE_INDEX (FEMALE_4_CHARACTER_TEXTURE_INDEX + 1)
/** 14. Index of the generic "female 6" character's sprite sheet in the characters texture. */
#define FEMALE_6_CHARACTER_TEXTURE_INDEX (FEMALE_5_CHARACTER_TEXTURE_INDEX + 1)
/** 15. Index of the generic "female 7" character's sprite sheet in the characters texture. */
#define FEMALE_7_CHARACTER_TEXTURE_INDEX (FEMALE_6_CHARACTER_TEXTURE_INDEX + 1)
/** 16. Index of the generic "female 8" character's sprite sheet in the characters texture. */
#define FEMALE_8_CHARACTER_TEXTURE_INDEX (FEMALE_7_CHARACTER_TEXTURE_INDEX + 1)
/** 17. Index of the generic "female 9" character's sprite sheet in the characters texture. */
#define FEMALE_9_CHARACTER_TEXTURE_INDEX (FEMALE_8_CHARACTER_TEXTURE_INDEX + 1)
/** 18. Index of the generic "female 10" character's sprite sheet in the characters texture. */
#define FEMALE_10_CHARACTER_TEXTURE_INDEX (FEMALE_9_CHARACTER_TEXTURE_INDEX + 1)
/** 19. Index of the generic "female 11" character's sprite sheet in the characters texture. */
#define FEMALE_11_CHARACTER_TEXTURE_INDEX (FEMALE_10_CHARACTER_TEXTURE_INDEX + 1)
/** 20. Index of the generic "male 0" character's sprite sheet in the characters texture. */
#define MALE_0_CHARACTER_TEXTURE_INDEX (FEMALE_11_CHARACTER_TEXTURE_INDEX + 1)
/** 21. Index of the generic "male 1" character's sprite sheet in the characters texture. */
#define MALE_1_CHARACTER_TEXTURE_INDEX (MALE_0_CHARACTER_TEXTURE_INDEX + 1)
/** 22. Index of the generic "male 2" character's sprite sheet in the characters texture. */
#define MALE_2_CHARACTER_TEXTURE_INDEX (MALE_1_CHARACTER_TEXTURE_INDEX + 1)
/** 23. Index of the generic "male 3" character's sprite sheet in the characters texture. */
#define MALE_3_CHARACTER_TEXTURE_INDEX (MALE_2_CHARACTER_TEXTURE_INDEX + 1)
/** 24. Index of the generic "male 4" character's sprite sheet in the characters texture. */
#define MALE_4_CHARACTER_TEXTURE_INDEX (MALE_3_CHARACTER_TEXTURE_INDEX + 1)
/** 25. Index of the generic "male 5" character's sprite sheet in the characters texture. */
#define MALE_5_CHARACTER_TEXTURE_INDEX (MALE_4_CHARACTER_TEXTURE_INDEX + 1)
/** 26. Index of the generic "male 6" character's sprite sheet in the characters texture. */
#define MALE_6_CHARACTER_TEXTURE_INDEX (MALE_5_CHARACTER_TEXTURE_INDEX + 1)
/** 27. Index of the generic "male 7" character's sprite sheet in the characters texture. */
#define MALE_7_CHARACTER_TEXTURE_INDEX (MALE_6_CHARACTER_TEXTURE_INDEX + 1)
/** 28. Index of the generic "male 8" character's sprite sheet in the characters texture. */
#define MALE_8_CHARACTER_TEXTURE_INDEX (MALE_7_CHARACTER_TEXTURE_INDEX + 1)
/** 29. Index of the generic "male 9" character's sprite sheet in the characters texture. */
#define MALE_9_CHARACTER_TEXTURE_INDEX (MALE_8_CHARACTER_TEXTURE_INDEX + 1)
/** 30. Index of the generic "male 10" character's sprite sheet in the characters texture. */
#define MALE_10_CHARACTER_TEXTURE_INDEX (MALE_9_CHARACTER_TEXTURE_INDEX + 1)
/** 31. Index of the generic "male 11" character's sprite sheet in the characters texture. */
#define MALE_11_CHARACTER_TEXTURE_INDEX (MALE_10_CHARACTER_TEXTURE_INDEX + 1)
/** 32. The number of character sprite sheets in the characters texture. */
#define CHARACTERS_TEXTURE_INDEX_LENGTH (MALE_11_CHARACTER_TEXTURE_INDEX + 1)

/** Width, in pixels, of a single character's graphic. */
#define CHARACTER_FRAME_WIDTH_IN_PIXELS 16
/** Height, in pixels, of a single character's graphic */
#define CHARACTER_FRAME_HEIGHT_IN_PIXELS 16

/** Minimum time, in seconds, between a randomized Non-Player Characer (NPC) action and the next. */
#define NON_PLAYER_CHARACTER_MINIMUM_ACTION_INTERVAL_IN_SECONDS 4
/** Maximum time, in seconds, between a randomized Non-Player Characer (NPC) action and the next. */
#define NON_PLAYER_CHARACTER_MAXIMUM_ACTION_INTERVAL_IN_SECONDS 9

/* ------------------------------------------------------------------------------------------------------------------ */
/* Conditions                                                                                                         */

/** String used in place of e.g. "asdf > 0" statements to indicate a fallback. */
#define CONDITION_DEFAULT "default"

/* ------------------------------------------------------------------------------------------------------------------ */
/* Configurations                                                                                                     */

/** Base name of the configuration file. Placed in the configuration directory. */
#define CONFIG_FILE_NAME "config.cfg"

/** Smallest allowable screen width, in pixels, in a configuration. */
#define SCREEN_WIDTH_MINIMUM LO_RES_WIDTH_IN_PIXELS
/** Screen width, in pixels, of a default configuration. */
#define SCREEN_WIDTH_DEFAULT 640
/** Greatest allowable screen width, in pixels, in a configuration. (This is the width of a "16K" resolution.) */
#define SCREEN_WIDTH_MAXIMUM 15360

/** Smallest allowable screen height, in pixels, in a configuration. */
#define SCREEN_HEIGHT_MINIMUM LO_RES_HEIGHT_IN_PIXELS
/** Screen height, in pixels, of a default configuration. */
#define SCREEN_HEIGHT_DEFAULT 480
/** Greatest allowable screen height, in pixels, in a configuration. (This is the height of a "16K" resolution.) */
#define SCREEN_HEIGHT_MAXIMUM 8640

/** Smallest allowable framerate, in frames-per-second, in a configuration. (Zero, as a rate, isn't possible but is used
 *  to indicate the framerate is not limited [AKA "uncapped"].) */
#define TARGET_FPS_MINIMUM 0
/** Framerate, in frames-per-second, of a default configuration. */
#define TARGET_FPS_DEFAULT 60
/** Greatest allowable framerate, in frames-per-second, in a configuration. */
#define TARGET_FPS_MAXIMUM 1000

/** Smallest allowable glyph size, in pixels, in a configuration. */
#define FONT_GLYPH_SIZE_MINIMUM 16
/** Glyph size, in pixels, of a default configuration. */
#define FONT_GLYPH_SIZE_DEFAULT 48
/** Greatest allowable glyph size, in pixels, in a configuration. */
#define FONT_GLYPH_SIZE_MAXIMUM 128

/** Smallest allowable font size (text height), in pixels, in a configuration. */
#define FONT_SIZE_MINIMUM 5
/** Font size (text height), in pixels, of a default configuration. */
#define FONT_SIZE_DEFAULT 9
/** Greatest allowable font size (text height), in pixels, in a configuration. */
#define FONT_SIZE_MAXIMUM 14

/** Smallest allowable audio volume, as a percentage, in a configuration. */
#define VOLUME_PERCENTAGE_MINIMUM 0
/** Audio volume, as a percentage, of a default configuration. */
#define VOLUME_PERCENTAGE_DEFAULT 25
/** Greatest allowable audio volume, as a percentage, in a configuration. */
#define VOLUME_PERCENTAGE_MAXIMUM 100

/* ------------------------------------------------------------------------------------------------------------------ */
/* Controls                                                                                                           */

/** Minimum tilt required for a joystick to be recognized as actuated. This assumes tilt values are in a [0.0f, 1.0f]
 * range. This means, for example, a minimum/threshold value of 0.1f corresponds to a joystick tilted 10%. */
#define JOYSTICK_THRESHOLD 0.1f

/* ------------------------------------------------------------------------------------------------------------------ */
/* Cutscenes                                                                                                          */

/** Maximum time, in seconds, for certain actions within cutscenes. These actions may involve a delay due to an
 * animation or intentional pause. This timeout is a fallback in case they mistakenly continue longer than planned. */
#define CUTSCENE_ACTION_TIMEOUT_IN_SECONDS 5.0f

/** ID of the first card of the player's hand in the tutorial cutscene. */
#define TUTORIAL_CUTSCENE_PLAYER_CARD_ID_0 0
/** ID of the second card of the player's hand in the tutorial cutscene. */
#define TUTORIAL_CUTSCENE_PLAYER_CARD_ID_1 1
/** ID of the third card of the player's hand in the tutorial cutscene. */
#define TUTORIAL_CUTSCENE_PLAYER_CARD_ID_2 2
/** ID of the fourth card of the player's hand in the tutorial cutscene. */
#define TUTORIAL_CUTSCENE_PLAYER_CARD_ID_3 3
/** ID of the fifth card of the player's hand in the tutorial cutscene. */
#define TUTORIAL_CUTSCENE_PLAYER_CARD_ID_4 4
/** ID of the first card of the opponent's hand in the tutorial cutscene. */
#define TUTORIAL_CUTSCENE_OPPONENT_CARD_ID_0 5
/** ID of the second card of the opponent's hand in the tutorial cutscene. */
#define TUTORIAL_CUTSCENE_OPPONENT_CARD_ID_1 6
/** ID of the third card of the opponent's hand in the tutorial cutscene. */
#define TUTORIAL_CUTSCENE_OPPONENT_CARD_ID_2 47
/** ID of the fourth card of the opponent's hand in the tutorial cutscene. */
#define TUTORIAL_CUTSCENE_OPPONENT_CARD_ID_3 8
/** ID of the fifth card of the opponent's hand in the tutorial cutscene. */
#define TUTORIAL_CUTSCENE_OPPONENT_CARD_ID_4 9

/* ------------------------------------------------------------------------------------------------------------------ */
/* Fonts                                                                                                              */

/** Base file name of the JSON file containing key-value pairs for fonts. IETF language tags as keys and base file names
 * of (TTF) fonts as values. */
#define FONTS_FILE_NAME "fonts.json"

/* ------------------------------------------------------------------------------------------------------------------ */
/* Input                                                                                                              */

/** Length of the circular buffer used to enqueue input events for processing. */
#define INPUT_BUFFER_LENGTH 16

/** The time, in seconds, after a button has been pressed at which it will be automatically and periodically repeated.
 * So, if the action button is held for e.g. 0.5 seconds, an action input event will repeat every N seconds where N is
 * the next constant. */
#define HELD_BUTTON_DELAY_IN_SECONDS 0.5f

/** The time, in seconds, between repeated button down events. Related to the previous constant. */
#define HELD_BUTTON_PERIOD_IN_SECONDS 0.1f

/** The time window, in seconds, during which a user can press a keyboard key or gamepad button in order to bind it to
 * a virtual button in the keyboard or gamepad settings screen. */
#define INPUT_BINDING_TIMEOUT_IN_SECONDS 3.0f

/** A delay, in seconds, applied to input binding in the keyboard and gamepad settings screens. */
#define INPUT_BINDING_DEBOUNCE_TIME_IN_SECONDS 0.15f

/** Time, in seconds, that must pass without any input before an input is considered idle. This is intended for use with
 * input prompts where suggests, meaning buttons a user may press and their corresponding actions, are suggested if the
 * user has not provided any input for this amount of time. */
#define INPUT_IDLE_TIME_IN_SECONDS 2.5f

/* ------------------------------------------------------------------------------------------------------------------ */
/* Localization                                                                                                       */

/** File extension for localization files. They're just JSON documents. */
#define LOCALIZATION_FILE_EXTENSION ".json"

/* ------------------------------------------------------------------------------------------------------------------ */
/* Maps                                                                                                               */

/** Greatest number of times we'll look for a tile for an NPC to walk/roam to. */
#define MAXIMUM_ROAM_ATTEMPTS 10

/** TMX layer name. Objects of this layer indicate which tiles canNOT be occupied by a character. */
#define WALLS_LAYER_NAME "_Walls"
/** TMX layer name. Objects of this layer are portals leading to other portals and maps. */
#define ENTRANCES_LAYER_NAME "_PortalEntrances"
/** TMX layer name. Objects of this layer are portals from other portals and maps. */
#define EXITS_LAYER_NAME "_PortalExits"
/** TMX layer name. Objects of this layer are non-player characters (NPCs). The object's name is the NPC's name. */
#define NPCS_LAYER_NAME "_NPCs"
/** TMX layer name. Objects of this layer are things like signs, elevator controls, etc. */
#define INTERACTABLES_LAYER_NAME "_Interactables"
/** TMX layer name. Objects of this layer are items (cards) the player may find and pick up. */
#define ITEMS_LAYER_NAME "_Items"
/** TMX layer name. Objects of this layer mark tiles that may trigger a cutscene if its condition, also a property of
 * the objects, is met. */
#define TRAPS_LAYER_NAME "_Traps"
/** TMX layer name. Objects of this layer are camera targets. Or, rather, their centers are targets. */
#define TARGETS_LAYER_NAME "_Targets"
/** TMX layer name. Objects of this layer are world space bounds for UI elements. In other words, this layer has regions
 * that determine the positions and sizes of interface stuff. */
#define CANVASES_LAYER_NAME "_Canvases"
/** TMX group layer name. Reserved for tile layers to be drawn before (behind) characters. */
#define BACKGROUND_LAYER_NAME "_Background"

/** TMX map property name. Values of this property, integers, determine the lowest level of cards that may be used by
 * non-player characters (NPCs) found in the map. */
#define MINIMUM_CARD_LEVEL_PROPERTY "minCardLevel"
/** TMX map property name. Values of this property, integers, determine the greastest level of cards that may be used by
 * non-player characters (NPCs) found in the map. */
#define MAXIMUM_CARD_LEVEL_PROPERTY "maxCardLevel"
/** TMX map property name. Values of this property are base file names of music in the music directory to play. */
#define MUSIC_PROPERTY "music"

/** TMX property name. For use with portal objects. Values are "north", "east", "south", or "west".*/
#define PORTAL_DIRECTION_PROPERTY "direction"
/** TMX property name. For use with portal objects. Identifies the other portal this one leads to. */
#define PORTAL_TO_PORTAL_PROPERTY "to portal"
/** TMX property name. For use with portal objects. Identifies the map the other portal is in. */
#define PORTAL_TO_MAP_PROPERTY "to map"
/** TMX property name. For use with (entrance) portals. Values are "none", "arrival", or "intent". */
#define PORTAL_ENTRY_TYPE_PROPERTY "entry type"
/** TMX property name. For use with (exit) portals. Values are "immediate" and "walk one". */
#define PORTAL_EXIT_TYPE_PROPERTY "exit type"
/** Duration, in seconds, the player is paused after exiting a portal. */
#define PORTAL_MOVE_PAUSE_IN_SECONDS (1.0f / 5.0f)

/** TMX property name. For use with NPC objects. Determines if the NPC should appear in a map or not. This condition is
 * evaulated when the map is loaded, which can also be seen as the time the player enters it. */
#define NPC_CONDITION_PROPERTY "condition"
/** TMX property name. For use with NPC objects. Specifies the direction the NPC is initially facing. */
#define NPC_DIRECTION_PROPERTY "direction"
/** TMX property name. For use with NPC objects. Determiens if the NPC walks around. Boolean values. */
#define NPC_IS_ROAMING_PROPERTY "is roaming"
/** TMX property name. For use with NPC objects. Determines if the NPC looks around. Boolean values. */
#define NPC_IS_TURNING_PROPERTY "is turning"
/** TMX property name. For use with NPC objects. Deterimines the greatest distance, in tiles, the NPC may walk from its
 * home tile. */
#define NPC_ROAM_DISTANCE_PROPERTY "roam distance"

/** TMX property name. For use with interactable objects. Determines if the interactable, in spite of its name, may be
 * interacted with by the player at the time the user requests it. */
#define INTERACTABLE_CONDITION_PROPERTY "condition"
/** TMX property name. For use with interactable objects. Values like "sign", "npc proxy", "elevator" etc. */
#define INTERACTABLE_TYPE_PROPERTY "type"

/** TMX property name. For use with item objects. Identifies an integer that corresponds to a card ID. */
#define ITEM_ID_PROPERTY "id"

/** TMX property name. For use with trap objects. Determines if the trap is triggered at the time the player steps on
 * its tile. */
#define TRAP_CONDITION_PROPERTY "condition"

/** Base TMX file name. This is the first floor of the somewhat-hidden cave. */
#define MAP_1F_CAVE_NAME "1f_cave.tmx"
/** Base TMX file name. This is the first floor hall, the main thoroughfare and hub connecting all other maps. */
#define MAP_1F_HALL_NAME "1f_hall.tmx"
/** Base TMX file name. This is the second floor of the somewhat-hidden cave. */
#define MAP_2F_CAVE_NAME "2f_cave.tmx"
/** Base TMX file name. This is the second floor hall, the hub for classrooms. */
#define MAP_2F_HALL_NAME "2f_hall.tmx"
/** Base TMX file name. This is the third floor of the somewhat-hidden cave. */
#define MAP_3F_CAVE_NAME "3f_cave.tmx"
/** Base TMX file name. This is the headmaster's office on the third floor and the entire third floor. */
#define MAP_3F_OFFICE_NAME "3f_office.tmx"
/** Base TMX file name. This is the ballroom on the north end of the second floor hall. */
#define MAP_BALLROOM_NAME "ballroom.tmx"
/** Base TMX file name. This is the basement, known as "B1F" in the elevator and only accessible with it. */
#define MAP_BASEMENT_NAME "basement.tmx"
/** Base TMX file name. This is the cafeteria in the northwest of the first floor hall. */
#define MAP_CAFETERIA_NAME "cafeteria.tmx"
/** Base TMX file name. This is an in-between map that connects the first floor hall and the cafeteria. */
#define MAP_CAFETERIA_PATH_NAME "cafeteria_path.tmx"
/** Base TMX file name. This is the world card games occur in. Or, rather, the landscape version of that world. */
#define MAP_CARDS_ROOM_HORIZONTAL_NAME "cards_room_horizontal.tmx"
/** Base TMX file name. This is the world cards game occur in. Or, rather, the portrait version of that world. */
#define MAP_CARDS_ROOM_VERTICAL_NAME "cards_room_vertical.tmx"
/** Base TMX file name. This is thenortheastern classroom on the second floor. */
#define MAP_CLASSROOM_NORTHEAST_NAME "classroom_ne.tmx"
/** Base TMX file name. This is the northwestern classroom on the second floor. */
#define MAP_CLASSROOM_NORTHWEST_NAME "classroom_nw.tmx"
/** Base TMX file name. This is the southeastern classroom on the second floor. */
#define MAP_CLASSROOM_SOUTHEAST_NAME "classroom_se.tmx"
/** Base TMX file name. This is the southwestern classroom on the second floor. */
#define MAP_CLASSROOM_SOUTHWEST_NAME "classroom_sw.tmx"
/** Base TMX file name. This map exists for development and contains various things that must be tested. */
#define MAP_DEV_NAME "dev.tmx"
/** Base TMX file name. This is the dormitory in the north of the first floor. */
#define MAP_DORMITORY_NAME "dormitory.tmx"
/** Base TMX file name. This is an in-between map that connects the first floor hall and the dormitory. */
#define MAP_DORMITORY_PATH_NAME "dormitory_path.tmx"
/** Base TMX file name. This is the northeastern dormitory room. */
#define MAP_DORMITORY_ROOM_NORTHEAST_NAME "dormitory_room_ne.tmx"
/** Base TMX file name. This is the northwestern dormitory room. */
#define MAP_DORMITORY_ROOM_NORTHWEST_NAME "dormitory_room_nw.tmx"
/** Base TMX file name. This is the hidden-ish room accessed via the dormitory map's southwestern corner. */
#define MAP_DORMITORY_SECRET_NAME "dormitory_secret.tmx"
/** Base TMX file name. This is the elevator, a map that connects the four floors. Its exit is set programatically. */
#define MAP_ELEVATOR_NAME "elevator.tmx"
/** Base TMX file name. This is the front gate, the southern-most map south of the pomenade. */
#define MAP_FRONT_GATE_NAME "front_gate.tmx"
/** Base TMX file name. This is the infirmary in the southwest of the first floor hall. */
#define MAP_INFIRMARY_NAME "infirmary.tmx"
/** Base TMX file name. This is an in-between map that connects the first floor hall and the infirmary. */
#define MAP_INFIRMARY_PATH_NAME "infirmary_path.tmx"
/** Base TMX file name. This is the northeastern infirmary room. */
#define MAP_INFIRMARY_ROOM_NORTHEAST "infirmary_room_ne.tmx"
/** Base TMX file name. This is the northwestern infirmary room. */
#define MAP_INFIRMARY_ROOM_NORTHWEST "infirmary_room_nw.tmx"
/** Base TMX file name. This is the library in the southeast of the first floor hall. */
#define MAP_LIBRARY_NAME "library.tmx"
/** Base TMX file name. This is an in-between map that connects the first floor hall and the library. */
#define MAP_LIBRARY_PATH_NAME "library_path.tmx"
/** Base TMX file name. This is the training center in the east of the first floor hall. */
#define MAP_TRAINING_NAME "training.tmx"
/** Base TMX file name. This is the training center's deck, at its end opposite the first floor hall. */
#define MAP_TRAINING_DECK_NAME "training_deck.tmx"
/** Base TMX file name. This is an in-between map that connects the first floor hall and the training center. */
#define MAP_TRAINING_PATH_NAME "training_path.tmx"
/** Base TMX file name. This is the parking lot in the northeast of the first floor hall. */
#define MAP_PARKING_NAME "parking.tmx"
/** Base TMX file name. This is an in-between map that connects the first floor hall and the parking lot. */
#define MAP_PARKING_PATH_NAME "parking_path.tmx"
/** Base TMX file name. This is a pathway between the reception gate, to the north, and the front gate, to the south. */
#define MAP_PROMENADE_NAME "promenade.tmx"
/** Base TMX file name. This is the quad, an outdoor space in the west of the first floor hall. */
#define MAP_QUAD_NAME "quad.tmx"
/** Base TMX file name. This is an in-between map thay connects the first floor hall and the quad. */
#define MAP_QUAD_PATH_NAME "quad_path.tmx"
/** Base TMX file name. This is the reception gate in the south of the first floor hall between it and the promenade. */
#define MAP_RECEPTION_NAME "reception.tmx"
/** Base TMX file name. This is effectively the end-game dungeon where the champion awaits. */
#define MAP_SILVER_NAME "silver.tmx"
/** Base TMX file name. This is a sort-of entrance to "silver." */
#define MAP_SILVER_LOBBY_NAME "silver_lobby.tmx"

/** Reserved portal name. This serves as a fallback exit portal and all maps will have an instance of it. */
#define PORTAL_SPAWN_NAME "spawn"
/** Reserved portal name. This serves as the entrance to and exit of the elevator. Found in several maps. */
#define PORTAL_ELEVATOR_ENTRANCE_NAME "elevator"
/** Reserved portal name. This is th exit of the elevator, alhough it's technically an entrance portal in that the
 * player enters the portal through it. Its destination is reassigned programatically with the elevator menu. */
#define PORTAL_ELEVATOR_EXIT_NAME "dynamic exit"
/** Reserved portal name. Tis is where the player is first placed when a new game is started. */
#define PORTAL_MAIN_QUEST_START_NAME "main quest start"

/** TMX target object name. This is the target of the camera during a card pre-game. */
#define TARGET_CARDS_PREGAME_NAME "pre-game"
/** TMX target object name. This is the target of the camera during a card game while in its in-game state. */
#define TARGET_CARDS_INGAME_NAME "in-game"
/** TMX target object name. This is the target of the camera during a card post-game. */
#define TARGET_CARDS_POSTGAME_NAME "post-game"

/** TMX canvas object name. This region is where selected cards go during a pre-game. */
#define CANVAS_CARDS_PREGAME_TABLE "pre-game table"
/** TMX canvas object name. This region is where the card deck (widget) listing the player's cards will go. */
#define CANVAS_CARDS_DECK "deck"
/** TMX canvas object name. This region is where the board goes, in the in-game state, and where cards are played. */
#define CANVAS_CARDS_INGAME_BOARD "in-game board"
/** TMX canvas object name. This region is where the flipped coin, of the coin flip animation, is placed initially. */
#define CANVAS_CARDS_COIN_FLIP_ORIGIN "coin flip origin"
/** TMX canvas object name. This region is where the opponent's score (number) goes. */
#define CANVAS_CARDS_OPPONENT_SCORE "opponent score"
/** TMX canvas object name. This region is where the player's score (number) goes. */
#define CANVAS_CARDS_PLAYER_SCORE "player score"
/** TMX canvas object name. This region is where the opponent's hand of five cards goes. */
#define CANVAS_CARDS_OPPONENT_HAND "opponent hand"
/** TMX canvas object name. This region is where the player's hand of five cards goes. */
#define CANVAS_CARDS_PLAYER_HAND "player hand"
/** TMX canvas object name. This region is where the opponent character goes. */
#define CANVAS_CARDS_OPPONENT_AVATAR "opponent avatar"
/** TMX canvas object name. This region is where the player character goes. */
#define CANVAS_CARDS_PLAYER_AVATAR "player avatar"
/** TMX canvas object name. This region is where the opponent's cards are placed in the post-game. */
#define CANVAS_CARDS_OPPONENT_TABLE "opponent table"
/** TMX canvas object name. This region is where the player's cards are placed in the post-game. */
#define CANVAS_CARDS_PLAYER_TABLE "player table"

/** Width, in pixels, of the graphic representing an item sitting on the ground in a map. */
#define ITEM_WIDTH_IN_PIXELS 12
/** Height, in pixels, of the graphic representing an item sitting on the ground in a map. */
#define ITEM_HEIGHT_IN_PIXELS 12

/* ------------------------------------------------------------------------------------------------------------------ */
/* Quests                                                                                                             */

/***** Main quest. *****/

/** 0. The initial chapter immediately after beginning a new game. The player should walk towards the elevator. */
#define CHAPTER_NEW_GAME 0
/** 1. The introduction cutscene has played. The player was told he/she needs permission to go on a field trip and to
 * talk to the headmaster. The cutscene ended with the player thinking "I should head to the elevator down the hall." */
#define CHAPTER_POST_INTRO (CHAPTER_NEW_GAME + 1)
/** 2. The NPC by the 2F elevator just lectured the player on playing cards and gave him/her an initial deck of cards.
 * The player should walk into the elevator. */
#define CHAPTER_GIVEN_INITIAL_DECK (CHAPTER_POST_INTRO + 1)
/** 3. The headmaster just finished explaining the need for eight permissions and identified the northeastern classroom
 * instructor as the first one to ask. */
#define CHAPTER_BOSS_CLASSROOM_INSTRUCTOR (CHAPTER_GIVEN_INITIAL_DECK + 1)
/** 4. The first boss, the northeastern classroom instructor, was beaten. The player's next target is the chef in the
 * cafeteria. */
#define CHAPTER_BOSS_CHEF (CHAPTER_BOSS_CLASSROOM_INSTRUCTOR + 1)
/** 5. The second boss, the chef, was beaten. The player's next target is the festival committee head in the quad. */
#define CHAPTER_BOSS_COMMITTEE_HEAD (CHAPTER_BOSS_CHEF + 1)
/** 6. The third boss, the festival commitee head, was beaten. The player's next target is the resident assistant in the
 * dormitory. */
#define CHAPTER_BOSS_RESIDENT_ASSISTANT (CHAPTER_BOSS_COMMITTEE_HEAD + 1)
/** 7. The fourth boss, the resident assistant, was beaten. The player's next target is the nurse in the infirmary. */
#define CHAPTER_BOSS_NURSE (CHAPTER_BOSS_RESIDENT_ASSISTANT + 1)
/** 8. The fifth boss, the nurse, was beaten. The player's next target is the librarian in the library. */
#define CHAPTER_BOSS_LIBRARIAN (CHAPTER_BOSS_NURSE + 1)
/** 9. The sixth boss, the librarian, was beaten. The player's next target is the security guard at the front gate. */
#define CHAPTER_BOSS_GATE_GUARD (CHAPTER_BOSS_LIBRARIAN + 1)
/** 10. The seventh boss, the font gate guard, was beaten. The player's next and final target is the headmaster. */
#define CHAPTER_BOSS_HEADMASTER (CHAPTER_BOSS_GATE_GUARD + 1)
/** 11. The eighth and final boss, the headmaster, was beaten. The main quest has ended and post-game stuff is
 * available. ("Post-game stuff" includes the basement, reachable via the elevator, and the superboss deeper in.) */
#define CHAPTER_FINISHED (CHAPTER_BOSS_HEADMASTER + 1)

/** The chapter at which the first floor hall ("1F") should be available in the elevator menu. */
#define CHAPTER_ELEVATOR_1F_AVAILABLE CHAPTER_BOSS_CHEF
/** The chapter at which the fast travel feature should be availbale in the overworld menu ("FLY"). */
#define CHAPTER_FAST_TRAVEL_AVAILABLE CHAPTER_BOSS_CHEF
/** The chapter at which the basement ("B1F") should be available in the elevator menu. */
#define CHAPTER_ELEVATOR_B1F_AVAILABLE CHAPTER_FINISHED
/** The chapter at which the reception guard will allow the player south of the reception gate. */
#define CHAPTER_RECEPTION_PERMISSION CHAPTER_BOSS_GATE_GUARD

/** Number of permissions/approvals from school staff the player must collect. */
#define NUM_PERMISSIONS 8

/***** Hot dog side quest. *****/

/** 0. The hot dog side quest has not been started yet. */
#define HOT_DOG_CHAPTER_UNSTARTED 0
/** 1. Player passed the first, easy quiz and should talk to the next NPC for the second quiz. */
#define HOT_DOG_CHAPTER_SECOND_QUIZ (HOT_DOG_CHAPTER_UNSTARTED + 1)
/** 2. Player passed the second, medium-difficulty quiz and should talk to the next NPC for the third quiz. */
#define HOT_DOG_CHAPTER_THIRD_QUIZ (HOT_DOG_CHAPTER_SECOND_QUIZ + 1)
/** 3. Player passed the third, hard quiz and should talk to the next NPC for the fourth and final quiz. */
#define HOT_DOG_CHAPTER_FOURTH_QUIZ (HOT_DOG_CHAPTER_THIRD_QUIZ + 1)
/** 4. Player passed the fourth, final, very difficult quiz and the side quest is done. */
#define HOT_DOG_CHAPTER_FINISHED (HOT_DOG_CHAPTER_FOURTH_QUIZ + 1)

/***** Pigtail side quest. *****/

/** 0. The pigtail side quest has not been started yet. */
#define PIGTAIL_CHAPTER_UNSTARTED 0
/** 1. Player was asked by the pigtail girl to deliver the first love letter. */
#define PIGTAIL_CHAPTER_FIRST_SENT (PIGTAIL_CHAPTER_UNSTARTED + 1)
/** 2. Player found the boy (near the directory of the first floor hall) and delivered a letter for the first time. */
#define PIGTAIL_CHAPTER_FIRST_DELIVERED (PIGTAIL_CHAPTER_FIRST_SENT + 1)
/** 3. Player was asked by the pigtail girl to deliver a second love letter. */
#define PIGTAIL_CHAPTER_SECOND_SENT (PIGTAIL_CHAPTER_FIRST_DELIVERED + 1)
/** 4. Player found the boy (in the northwestern dormitory room) and delivered a letter for the second time. */
#define PIGTAIL_CHAPTER_SECOND_DELIVERED (PIGTAIL_CHAPTER_SECOND_SENT + 1)
/** 5. Player was asked by the pigtail girl to deliver a third love letter. */
#define PIGTAIL_CHAPTER_THIRD_SENT (PIGTAIL_CHAPTER_SECOND_DELIVERED + 1)
/** 6. Player found the boy (in the ballroom) and delivered a letter for the third time. */
#define PIGTAIL_CHAPTER_THIRD_DELIVERED (PIGTAIL_CHAPTER_THIRD_SENT + 1)
/** 7. Player was asked by the pigtail girl to deliver a fourth and final love letter.*/
#define PIGTAIL_CHAPTER_FOURTH_SENT (PIGTAIL_CHAPTER_THIRD_DELIVERED + 1)
/** 8. Player found the boy (on the training center deck) and delivered a letter for the fourth and final time. */
#define PIGTAIL_CHAPTER_FOURTH_DELIVERED (PIGTAIL_CHAPTER_FOURTH_SENT + 1)
/** 9. Player has delivered the letter enough times leading the pigtail girl to give the player a card as a reward */
/* and finishing the side quest. */
#define PIGTAIL_CHAPTER_FINISHED (PIGTAIL_CHAPTER_FOURTH_DELIVERED + 1)

/***** Card club side quest. *****/

/** 0. The card club side quest has not been started yet. It will begin when Jack (ccJack) is defeated. Jack is just */
/* southwest of the directory in the 1F hall. */
#define CARD_CLUB_CHAPTER_UNSTARTED 0
/** 1. Player defeated Jack and was told there are seven other card club members that will challenge the player. Next */
/* is Joker (ccJoker) in the center of the training center. */
#define CARD_CLUB_CHAPTER_JOKER (CARD_CLUB_CHAPTER_UNSTARTED + 1)
/** 2. Player defeated Joker. Six remain. Next is Club (ccClub) who is standing halfway between the cafeteria and */
/* quad in the 1F hall. */
#define CARD_CLUB_CHAPTER_CLUB (CARD_CLUB_CHAPTER_JOKER + 1)
/** 3. Player defeated Club. Five remain. Next is Diamond (ccDiamond) who is at the directory in the 1F hall. */
#define CARD_CLUB_CHAPTER_DIAMOND (CARD_CLUB_CHAPTER_CLUB + 1)
/** 4. Player defeated Diamond. Four remain. Next is Spade (ccSpade) who is immediately next to the tutorial guy in */
/* the 2F hall. */
#define CARD_CLUB_CHAPTER_SPADE (CARD_CLUB_CHAPTER_DIAMOND + 1)
/** 5. Player defeated Spade. Three remain. Next is Queen (ccQueen) who is just southeast of the headmaster in the 3F */
/* office. */
#define CARD_CLUB_CHAPTER_QUEEN (CARD_CLUB_CHAPTER_SPADE + 1)
/** 6. Player defeated Queen. Two remain. Next is King (ccKing) who is sitting at the southeastern desk in the */
/* infirmary. */
#define CARD_CLUB_CHAPTER_KING (CARD_CLUB_CHAPTER_QUEEN + 1)
/** 7. Player defeated King. One remains. Next, and last, is Master King (ccMasterKing) who is the instructor in the */
/* northwestern classroom. */
#define CARD_CLUB_CHAPTER_MASTER_KING (CARD_CLUB_CHAPTER_KING + 1)
/** 8. Player defeated Master King and, therefore, every member of the card club. The card club side quest is done. */
#define CARD_CLUB_CHAPTER_FINISHED (CARD_CLUB_CHAPTER_MASTER_KING + 1)

/* ------------------------------------------------------------------------------------------------------------------ */
/* Saves                                                                                                              */

/** File extension for save files. The files themselves are JSON documents. */
#define SAVE_FILE_EXTENSION ".sav"
/** Base name of the reserved, automatically-saved save file. */
#define AUTOSAVE_FILE_NAME "autosave.sav"
/** Reserved save slot number for the autosave. */
#define AUTOSAVE_SLOT_NUMBER 0
/** Amount of time, in seconds, that a "DATA SAVED" message should be shown after saving a game. */
#define SAVED_MESSAGE_DURATION_IN_SECONDS 1.5f

/* ------------------------------------------------------------------------------------------------------------------ */
/* UI                                                                                                                 */

/** Base file name of the fast travel texture. */
#define FAST_TRAVEL_TEXTURE_FILE_NAME "fast_travel.png"
/** Base file name containing all input prompt icons/graphics. */
#define INPUT_PROMPTS_TEXTURE_FILE_NAME "prompts.png"

/** Region, in pixels, within the fast travel texture containing the landmark overlay(s). */
#define FAST_TRAVEL_LANDMARKS_SOURCE_RECT {/* x: */ 0.0f, /* y: */ 0.0f, /* width: */ 160.0f, /* height: */ 144.0f}
/** Region, in pixels, within the fast travel texture containing the routes overlay. */
#define FAST_TRAVEL_ROUTES_SOURCE_RECT {/* x: */ 0.0f, /* y: */ 144.0f, /* width: */ 160.0f, /* height: */ 144.0f}
/** Region, in pixels, within the fast travel texture containing the land overlay. */
#define FAST_TRAVEL_LAND_SOURCE_RECT {/* x: */ 0.0f, /* y: */ 288.0f, /* width: */ 160.0f, /* height: */ 144.0f}
/** Region, in pixels, within the fast travel texture containing the water background. */
#define FAST_TRAVEL_WATER_SOURCE_RECT {/* x: */ 0.0f, /* y: */ 432.0f, /* width: */ 160.0f, /* height: */ 144.0f}
/** Destination rectangle at which the first floor hall landmark ultimately appears. Relative to the drawn fast travel
 * map. This is where the player character is placed when the user wants to remain at the directory. */
#define FAST_TRAVEL_HALL_DEST_RECT {/* x: */ 76.0f, /* y: */ 96.0f, /* width: */ 8.0f, /* height: */ 8.0f}
/** Destination rectangle at which the front gate landmark ultimately appears. Relative to the drawn fast travel map.
 * This is where the player character is placed when the user wants to teleport to the front gate. */
#define FAST_TRAVEL_FRONT_GATE_DEST_RECT {/* x: */ 76.0f, /* y: */ 128.0f, /* width: */ 8.0f, /* height: */ 8.0f}
/** Destination rectangle at which the library landmark ultimately appears. Relative to the drawn fast travel map. This
 * is where the player character is placed when the user wants to teleport to the library. */
#define FAST_TRAVEL_LIBRARY_DEST_RECT {/* x: */ 134.0f, /* y: */ 96.0f, /* width: */ 8.0f, /* height: */ 8.0f}
/** Destination rectangle at which the training center landmark ultimately appears. Relative to the drawn fast travel
 * map. This is where the player character is placed when the user wants to teleport to the training center. */
#define FAST_TRAVEL_TRAINING_DEST_RECT {/* x: */ 134.0f, /* y: */ 76.0f, /* width: */ 8.0f, /* height: */ 8.0f}
/** Destination rectangle at which the parking lot landmark ultimately appears. Relative to the drawn fast travel map.
 * This is where the player character is placed when the user wants to teleport to the parking lot. */
#define FAST_TRAVEL_PARKING_DEST_RECT {/* x: */ 134.0f, /* y: */ 56.0f, /* width: */ 8.0f, /* height: */ 8.0f}
/** Destination rectangle at which the dormitory landmark ultimately appears. Relative to the drawn fast travel map.
 * This is where the player character is placed when the user wants to teleport to the dormitory. */
#define FAST_TRAVEL_DORMITORY_DEST_RECT {/* x: */ 76.0f, /* y: */ 24.0f, /* width: */ 8.0f, /* height: */ 8.0f}
/** Destination rectangle at which the cafeteria landmark ultimately appears. Relative to the drawn fast travel map.
 * This is where the player character is placed when the user wants to teleport to the cafeteria. */
#define FAST_TRAVEL_CAFETERIA_DEST_RECT {/* x: */ 18.0f, /* y: */ 56.0f, /* width: */ 8.0f, /* height: */ 8.0f}
/** Destination rectangle at which the quad landmark ultimately appears. Relative to the drawn fast travel map. This is
 * where the player character is placed when the user wants to teleport to the quad. */
#define FAST_TRAVEL_QUAD_DEST_RECT {/* x: */ 18.0f, /* y: */ 76.0f, /* width: */ 8.0f, /* height: */ 8.0f}
/** Destination rectangle at which the infirmary landmark ultimately appears. Relative to the drawn fast travel map.
 * This is where the player character is placed when the user wants to teleport to the infirmary. */
#define FAST_TRAVEL_INFIRMARY_DEST_RECT {/* x: */ 18.0f, /* y: */ 96.0f, /* width: */ 8.0f, /* height: */ 8.0f}

/** Light variant of the primary color. This is from the "winter-wonderland" palette. */
#define COLOR_PRIMARY_LIGHT {/* r: */ 139, /* g: */ 202, /* b: */ 221, /* a: */ 255}
/** Dark variant of the primary color. This is from the "winter-wonderland" palette. */
#define COLOR_PRIMARY_DARK {/* r: */ 56, /* g: */ 117, /* b: */ 161, /* a: */ 255}
/** Light variant of the secondary color. This is from the "krea-8" palette. */
#define COLOR_SECONDARY_LIGHT {/* r: */ 225, /* g: */ 141, /* b: */ 203, /* a: */ 255}
/** Dark variant of the secondary color. This is from the "krea-8" palette. */
#define COLOR_SECONDARY_DARK {/* r: */ 120, /* g: */ 58, /* b: */ 141, /* a: */ 255}
/** A mostly black color similar to what you would see on an old handheld. */
#define COLOR_GB_BLACK {/* r: */ 24, /* g: */ 24, /* b: */ 24, /* a: */ 255}
/** A gray darker than raylib's DARKGRAY. */
#define COLOR_DARKDARKGRAY {/* r: */ 40, /* g: */ 40, /* b: */ 40, /* a: */ 255}

/** Tint applied to some draws in the overworld appropriate for the light theme. (Being pure white, this light one does
 * not modify the color of what's being drawn whatsoever.) */
#define TINT_LIGHT {/* r: */ 255, /* g: */ 255, /* b: */ 255, /* a: */ 255}
/** Tint applied to some draws in the overworld approriate for the dark theme. This applies a slight dimming to them. */
#define TINT_DARK {/* r: */ 192, /* g: */ 192, /* b: */ 192, /* a: */ 255}

/** The relationship between font size and the (default) text spacing used when drawing text. All this does is make text
 * spacing e.g. 10% (0.1f) of the font size. */
#define TEXT_SPACING_FROM_FONT_SIZE_RATIO 0.1f

/** Padding, in pixels, selectively placed between UI elements. */
#define PADDING_IN_PIXELS 2

/** Unitless factor that determines the radius of rounded corners when drawing rounded rectangles. The smaller this
 * value, the sharper the corner. */
#define RECTANGLE_ROUNDNESS 0.15f
/** Number of segments/points/vertices used to draw each corner of a rounded rectangle. */
#define RECTANGLE_ROUNDED_SEGMENTS 16

/** Thickness, in pixels, of borders for any UI element with them. This primarily applies to the sort-of outlines that
 * surround menus, speech bubbles, etc. */
#define BORDER_THICKNESS_IN_PIXELS 6

/** Native width of the cursor graphic in pixels when pointing east, or west. */
#define CURSOR_WIDTH_IN_PIXELS 5
/** Native height of the cursor graphic in pixels when pointing east, or west. */
#define CURSOR_HEIGHT_IN_PIXELS 7

/** Width, in pixels, of the maru (〇) and batsu (✕) graphics used to indicate if the player has a particular
 * permission or not. */
#define PERMISSION_WIDTH_IN_PIXELS 16
/** Height, in pixels, of the maru (〇) and batsu (✕) graphics used to indicate if the player has a particular
 * permission or not. */
#define PERMISSION_HEIGHT_IN_PIXELS 16

#endif /* _CONSTANTS_HPP_ */
