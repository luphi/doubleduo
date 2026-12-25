/**
 * @file locale.cpp
 * @brief Implementation of localization functions.
 */

#include "locale.hpp"

#include <algorithm> /* std::copy() */
#include <cstddef> /* size_t */
#include <cstring> /* strcmp(), strlen() */
#include <functional> /* std::less */
#include <map> /* std::map */
#include <set> /* std::set */
#include <string> /* std::string */
#include <utility> /* std::make_pair(), std::pair */

using std::copy;
using std::less;
using std::make_pair;
using std::map;
using std::pair;
using std::set;
using std::string;

#include "hojson.h"
#include "raylib.h"

#include "constants.hpp"
#include "filesystem.hpp"
#include "globals.hpp"

/** @brief Localization/translation data for a particular language. */
typedef struct
{
    string language; /**< IETF language tag (e.g. "en" or "ja") indicating the language translated to. */
    set<int, less<int>> codepoints; /**< Codepoints that are required to draw the text of this localization/language. */
    map<string, string> strings; /**< Maps an English string to a localized, translated equivalent. */
} Localization;
#define LOCALIZATION_INIT {/* language: */ "", /* codepoints: */ {}, /* strings: */ {}}

/** Maps IETF language tags to an object with further maps containing translations of strings. */
static map<string, Localization> sLocalizations;

/** Maps IETF langauge tags to file names of TTF fonts in the fonts directory appropriate for that language. */
static map<string, string> sFontFileNames;

/** Maps IETF langauge tags to raylib font objects appropriate for that language */
static map<string, Font> sFontsMap;

static void _ReadLocalizations(void); /* Forward declaration. */
static void _ReadFontsDictionary(void); /* Forward declaration. */

void InitLocale(void)
{
    /* Clear the existing maps in case this is a REinitialization. */
    sLocalizations.clear();
    sFontFileNames.clear();

    /* Parse the localization documents. These provides translations for the strings used throughout the game. */
    _ReadLocalizations();

    /* Parse the font dictionary that maps language tags to fonts on disk capable of displaying them. */
    _ReadFontsDictionary();
}

void UnloadFonts(void)
{
    for (pair<const string, Font>& pair : sFontsMap)
    {
        if (pair.second.texture.id != GetFontDefault().texture.id) /* If not raylib's default font. */
            UnloadFont(pair.second); /* Free the font's texture from VRAM. */
    }
    sFontsMap.clear();
}

string GetString(const string& str)
{
    return GetString(gConfig.language, str);
}

string GetString(const string& language, const string& str)
{
    /* For the given string, try to find an equivalent string in the given language (IETF tag). */
    if (sLocalizations.count(language) && /* If the language is known. */
        sLocalizations[language].strings.count(str) && /* If the English string is mapped to a translation. */
        !sLocalizations[language].strings[str].empty()) /* If the translation string isn't empty. */
    {
        return sLocalizations[language].strings[str];
    }

    return str; /* No translation could be found. Return the English string exactly as it was passed. */
}

string GetFontFileName(const string& tag)
{
    string primaryTag = GetPrimaryLanguageTag(tag);

    if (sFontFileNames.count(primaryTag))
        return sFontFileNames[primaryTag];

    /* Return an empty string. In combination with other checks, this would lead to the use of raylib's default font. */
    return "";
}

/**
 * @brief Gets the codepoints used by this program for the given language.
 *
 * @details Gets the codepoints that must be included when loading a Font. This first checks for a pre-defined set of
 * codepoints that's expected in this language's localization. Failing that, it tries to generate a set of codepoints.
 * If even that fails, it falls back to a default set that is the subset of ASCII codepoints which have visible glyphs.
 *
 * @param tag An IETF language tag (e.g. "en-br", "ja", etc.).
 * @return A collection of unique and required codepoints that a Font should be loaded with.
 */
static set<int> _GetCodepoints(const string& tag)
{
    set<int> codepoints;

    /* If a localization for this language exists and there is a pre-determined set of codepoints. */
    if (sLocalizations.count(tag) && !sLocalizations[tag].codepoints.empty())
    {
        TraceLog(LOG_DEBUG, "DD: Using pre-determined codepoint set for language \"%s\"", tag.c_str());
        codepoints = sLocalizations[tag].codepoints;
    }

    if (codepoints.empty()) /* If there were no pre-determined codepoints or the localization's were empty. */
    {
        TraceLog(LOG_WARNING, "DD: Falling back to generating codepoints set for language \"%s\"", tag.c_str());
        codepoints = GetCodepointsSet(tag);
    }

    if (tag == "ja" && gConfig.isDev) /* If getting Japanese codepoints and configured to use developer features. */
    {
        /* There are some non-standard strings used in the dev screen that need some additional codepoints. */
        const vector<string> devStrings =
        {
            u8"古くから、12世紀以降の武家社会の中で武芸十八般と言われた武士の合戦時の技芸である武芸が成立し",
            u8"、戦国時代が終わって江戸時代にその中から武術の一つとして柔術が発展した。",
            u8"つづく",
            u8"柔道"
        };

        for (const string& str : devStrings)
        {
            const char* iteratorPtr = str.c_str(); /* Note: If empty, this points to a null terminator. */
            /* Iterate through the codepoints/characters in this string and (potentially) add each to the set. */
            while (*iteratorPtr != '\0') /* While not at the null terminator. */
            {
                /* Decode the current codepoint and (potentially) add it to the set of codepoints. */
                int bytesToNext = 0; /* Output parmaeter. */
                codepoints.emplace(GetCodepointNext(iteratorPtr, &bytesToNext));
                /* Iterate to the next codepoint in the string which is 'byteToNext' bytes from 'iteratorPtr'. */
                iteratorPtr += bytesToNext;
            }
        }
    }

    return codepoints;
}

Font GetFont(const string& tag)
{
    if (sFontsMap.count(tag)) /* If the font was previously loaded. */
        return sFontsMap[tag];

    /* If we haven't returned, the font hasn't been loaded yet. So, try to load it. */
    const string fileName = GetFontFileName(tag);
    const string path = PathAppend(GetFontsDirectory(), fileName);
    Font font = FONT_INIT;
    if (FileExists(path.c_str()))
    {
        const set<int> codepoints = _GetCodepoints(tag); /* Set of codepoints this Font will need to display. */
        const size_t codepointsLength = codepoints.size(); /* Length of the set of codepoints. */
        int* codepointsArray = new int[codepointsLength]; /* Set of codepoints as an integer array for LoadFontEx(). */
        copy(codepoints.begin(), codepoints.end(), codepointsArray); /* Copy the set's elements into the array. */
        font = LoadFontEx(path.c_str(), gConfig.fontGlyphSize, codepointsArray, codepointsLength); /* Load the font. */
        delete[] codepointsArray; /* Free the array allocated a few lines above. */
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR); /* Enable bilinear scaling for the font's texture. */
    }
    else
    {
        TraceLog(LOG_WARNING, "DD: Font file \"%s\" does not exist", path.c_str());
        font = GetFontDefault();
    }

    sFontsMap[tag] = font;
    return font;
}

string GetPrimaryLanguageTag(const string& tag)
{
    const size_t hyphenIndex = tag.find_first_of('-'); /* Get the index of '-'. */
    if (hyphenIndex != string::npos) /* If a '-' was found. */
        return tag.substr(0, hyphenIndex); /* Get a substring up to, but not including, the '-'. */

    return tag; /* For other cases, assume the tag lacks an extended language subtag (e.g. it's "en", not "en-us"). */
}

bool IsConfiguredLanguage(const string& tag)
{
    /* Strip the given tag down to its primary and compare it against the configuration's language tag. */
    return GetPrimaryLanguageTag(tag) == gConfig.language;
}

set<string> GetLanguageTags(void)
{
    set<string> tags;

    /* This program's native language is English. Add its "en" tag because it's guaranteed to be known. */
    tags.emplace("en");

    /* Add language tags of the localizations loaded when the program launched. */
    for (const pair<const string, Localization>& pair : sLocalizations)
        tags.emplace(pair.second.language); /* This is a set. No need to explicitly check for duplicates. */

    return tags;
}

set<int> GetCodepointsSet(const string& tag)
{
    set<int, less<int>> codepoints; /* Set to be populated. */

    /* Begin by adding codepoints for some characters that we can reasonably assume will be used. This includes */
    /* basically anything in ASCII that's visible: digits, punctuation, lowercase and uppercase letters, etc. */
    for (char a = '!'; a <= '~'; a++) /* Iterate from the first visible codepoint ('1') to the last ('~'). */
        codepoints.emplace(a);

    if (sLocalizations.count(tag)) /* If a localization for this language exists. */
    {
        map<string, string>& strings = sLocalizations[tag].strings; /* Alias. */
        for (map<string, string>::iterator it = strings.begin(); it != strings.end(); it++)
        {
            /* Speaking in JSON terms, the key-value pair should look like.. */
            /*    { "LOAD" : "ロード" }   */
            /* However, the pair may actually look like... */
            /*    { "LOAD" : "" }   */
            /* ...if the localization is still being worked on or an example. Think of it as a placeholder. */
            /* We want the pair's value (it->second) but need to fall back to the key (it->first) if it's empty. */
            const char* iteratorPtr = !it->second.empty() ? it->second.c_str() : it->first.c_str();
            /* Iterate through the codepoints/characters in this string and (potentially) add each to the set. */
            while (iteratorPtr && *iteratorPtr != '\0') /* While not null and not at the null terminator. */
            {
                /* Decode the current codepoint and (potentially) add it to the set of codepoints. */
                int bytesToNext = 0; /* Output parmaeter. */
                codepoints.emplace(GetCodepointNext(iteratorPtr, &bytesToNext));
                /* Iterate to the next codepoint in the string which is 'byteToNext' bytes from 'iteratorPtr'. */
                iteratorPtr += bytesToNext;
            }
        }
    }
    else
    {
        TraceLog(LOG_WARNING, "DD: Attempted to generate codepoints for language tag \"%s\" but no localization is "
            "associated with it", tag.c_str());
    }

    return codepoints;
}

/** @brief Correspond to objects expected in the localization file as JSON. */
enum
{
    LOCAL_NONE = 0, /**< No JSON detected yet, not even a root object. */
    LOCAL_ROOT, /**< Root object. Expected to contain a "language", "codepoints", and the main "strings" array. */
    LOCAL_ARRAY, /**< Inside the main array. Each object is expected to be a single string-string key-value pair. */
    LOCAL_STRING /**< An object expected to have a single name-value pair whose name is a string in English and whose
                      value is an equivalent string in another language. */
};

/**
 * @brief Read the localization document by loading and parsing the file with the given (absolute) file name.
 * @param fileName Absolute path to the JSON file containing the string translations.
 * @param[out] outLocalizatoinPtr Pointer to a Localization model derived from the file read, if successful.
 * @return `true` if reading the file as a Localization was successful, `false` if not.
 */
static bool _TryReadLocalization(const char* fileName, Localization* outLocalizationPtr)
{
    if (!outLocalizationPtr)
    {
        TraceLog(LOG_WARNING, "DD: A null output parameter was passed to _TryReadLocalization()");
        return false;
    }

    Localization localization = LOCALIZATION_INIT; /* Resulting Localization, if nothing goes wrong. */
    bool isError = false; /* Flag indicating if parsing has run into an error. */

    char* content = LoadFileText(fileName);
    if (!content)
    {
        TraceLog(LOG_WARNING, "DD: Could not read localization document \"%s\"", fileName);
        /* Assign an empty object to the output just so it's not based on random memory. */
        *outLocalizationPtr = LOCALIZATION_INIT;
        return false;
    }
    else
    {
        /*
         * A localization file is a JSON document with a format like:
         *   {
         *     "language" : "ja"
         *     "codepoints" : "!\"#$%&'()*+,-./0123456789..."
         *     "strings" :
         *     [
         *       { "LOAD" : "ロード" },
         *       { "NEW GAME" : "ニューゲーム" }
         *     ]
         *   }
         */

        hojson_context_t json = {};
        int phase = LOCAL_NONE;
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
                /* Error case. Maybe someone edited the file manually, it was corrupted, etc. No way to recover. */
                TraceLog(LOG_ERROR, "DD: Ran into an error parsing localization document \"%s\" at line %d, column %d",
                    fileName, json.line, json.column);
                isError = true;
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

            case HOJSON_ARRAY_BEGIN:
                switch (phase)
                {
                case LOCAL_ROOT:
                    if (json.name && strcmp(json.name, "strings") == 0) /* If not null and named "strings". */
                        phase = LOCAL_ARRAY;
                    else
                    {
                        TraceLog(LOG_WARNING, "DD: Found an unnamed or incorrectly-named array at line %d, column %d, "
                            "of localization document \"%s\"", json.line, json.column, fileName);
                        isError = true;
                    }
                break;
                default:
                    TraceLog(LOG_WARNING, "DD: Found an array at an unexpected depth at line %d, column %d of "
                        "localization document \"%s\"", json.line, json.column, fileName);
                    isError = true;
                break;
                }
            break;

            case HOJSON_ARRAY_END:
                switch (phase)
                {
                case LOCAL_ARRAY:
                    phase = LOCAL_ROOT;
                break;
                default:
                    TraceLog(LOG_WARNING, "DD: Found an array end at an unexpected depth at line %d, column %d of the "
                        "localization document \"%s\"", json.line, json.column, fileName);
                    isError = true;
                break;
                }
            break;

            case HOJSON_OBJECT_BEGIN:
                switch (phase)
                {
                case LOCAL_NONE:
                    phase = LOCAL_ROOT;
                break;
                case LOCAL_ARRAY:
                    phase = LOCAL_STRING;
                break;
                default:
                    TraceLog(LOG_WARNING, "DD: Found an object at an unexpected depth at line %d, column %d of "
                        "localization document \"%s\"", json.line, json.column, fileName);
                    isError = true;
                break;
                }
            break;

            case HOJSON_OBJECT_END:
                switch (phase)
                {
                case LOCAL_ROOT:
                    phase = LOCAL_NONE;
                break;
                case LOCAL_STRING:
                    phase = LOCAL_ARRAY;
                break;
                default:
                    TraceLog(LOG_WARNING, "DD: Found an object end at an unexpected depth at line %d, column %d of "
                        "localization document \"%s\"", json.line, json.column, fileName);
                    isError = true;
                break;
                }
            break;

            case HOJSON_VALUE:
                if (json.name && json.value_type == HOJSON_TYPE_STRING && json.string_value) /* Null checks. */
                {
                    switch (phase)
                    {
                    case LOCAL_ROOT:
                        if (strcmp(json.name, "language") == 0 && json.value_type == HOJSON_TYPE_STRING)
                            localization.language = json.string_value;
                        else if (strcmp(json.name, "codepoints") == 0 && json.value_type == HOJSON_TYPE_STRING)
                        {
                            /* The value is a string as it exists in the document. That means it's using text */
                            /* encoding (UTF-8) but we need the decoded numbers (codepoints). We'll need to decode */
                            /* each character in the string. */
                            const char* iteratorPtr = json.string_value;
                            while (iteratorPtr && *iteratorPtr != '\0') /* While not null and not at the terminator. */
                            {
                                /* Get the decoded number, meaning the codepoint, as well as the number of bytes used */
                                /* by this character. (It may be 1, 2, 3, or 4 bytes.) */
                                int bytesToNext = 0; /* Output parameter. */
                                localization.codepoints.emplace(GetCodepointNext(iteratorPtr, &bytesToNext));
                                iteratorPtr += bytesToNext; /* Iterate by the number of bytes of this character. */
                            }
                        }
                    break;
                    case LOCAL_STRING:
                        if (localization.strings.count(json.name) == 0) /* If not already added to the map. */
                            localization.strings[json.name] = json.string_value;
                        else /* If this string was previously mapped to a translation. */
                        {
                            TraceLog(LOG_WARNING, "DD: String \"%s\" of localization document \"%s\" at line %d, "
                                "column %d is already mapped to a translation (\"%s\") and subsequent translations "
                                "will be ignored", json.name, fileName, json.line, json.column,
                                localization.strings[json.name].c_str());
                        }
                    break;
                    }
                }
            break;
            default: break;
            }
        }

        delete[] buffer;
        buffer  = nullptr;
        UnloadFileText(content);
        content = nullptr;
    }

    /* Assign the output pointer with the value of the Localization we (hopefully) just populated and return `true` */
    /* if there was no error the there is a language (IETF tag) assigned */
    *outLocalizationPtr = localization;
    return !isError && !localization.language.empty();
}

/** @brief Searches for, parses, and caches N localization(s). */
static void _ReadLocalizations(void)
{
    /* Get a list of all files in the locale directory with a specific file extension (e.g. ".json"). */
    FilePathList pathList = LoadDirectoryFilesEx(GetLocaleDirectory().c_str(), LOCALIZATION_FILE_EXTENSION, false);

    if (pathList.count > 0) /* If there's at least one localization document in the locale directory. */
    {
        /* Cycle through each file and try to parse them as localization documents/dictionaries. */
        for (unsigned int i = 0; i < pathList.count; i++)
        {
            Localization localization; /* Output parameter. */
            if (_TryReadLocalization(pathList.paths[i], &localization)) /* If parsing the document succeeded. */
            {
                if (sLocalizations.count(localization.language))
                {
                    /* If a localization with this one's loanguage was previously loaded and stored in the map. */

                    TraceLog(LOG_WARNING, "DD: A localization for language \"%s\" was already loaded - subsequent "
                        "localization with this language will be tossed", localization.language.c_str());
                }
                else /* If this localization is new and should be stored in the map. */
                    sLocalizations[localization.language] = localization;
            }
        }
    }
    else /* If there are no localization documents in the locale directory. */
    {
        /* Log this as a warning. This doesn't prevent the game from working so it's not teeeeechnically an error. */
        TraceLog(LOG_WARNING, "DD: The locale directory \"%s\" does not contain any localization documents",
            GetLocaleDirectory().c_str());
    }

    UnloadDirectoryFiles(pathList);
}

/** @brief Parses and caches the font mapping. */
static void _ReadFontsDictionary(void)
{
    const string path = PathAppend(GetFontsDirectory(), FONTS_FILE_NAME);
    char* content = LoadFileText(path.c_str());
    if (!content)
        TraceLog(LOG_WARNING, "DD: Could not read fonts file \"%s\"; some languages cannot be displayed", path.c_str());
    else
    {
        hojson_context_t json = {};
        bool isError = false; /* Flag indicating if parsing has run into an error. */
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
                /* Error case. Maybe someone edited the file manually, it was corrupted, etc. No way to recover. */
                TraceLog(LOG_ERROR, "DD: Ran into an error parsing the fonts file \"%s\" at line %d, column %d",
                    path.c_str(), json.line, json.column);
                isError = true;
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
            case HOJSON_VALUE:
                /* Quick check for required strings and a file format check. Language-font pairs should be at */
                /* depth == 1. */
                if (json.name && json.string_value && json.depth == 1)
                {
                    const string tag = json.name;
                    if (sFontFileNames.count(tag) == 0)
                        sFontFileNames.insert(make_pair(tag, json.string_value));
                    else
                    {
                        TraceLog(LOG_WARNING, "DD: A subsequent entry for the font/language tag \"%s\" was found in "
                            "the fonts file \"%s\" at line %d, column %d; only the first entry will be used",
                            tag.c_str(), path.c_str(), json.line, json.column);
                    }
                }
            break;
            default: break;
            }
        }

        delete[] buffer;
        buffer = nullptr;
        UnloadFileText(content);
        content = nullptr;
    }
}
