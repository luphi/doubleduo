/**
 * @file locale.hpp
 * @brief Declarations of localization functions and values.
 */

#ifndef _LOCALE_HPP_
#define _LOCALE_HPP_

#include <set> /* std::set */
#include <string> /* std::string */

using std::set;
using std::string;

#include "raylib.h"

/**
 * @brief Reads localization and font mappings from disk. To be called when the program is starting up.
 *
 * @details Reads all localization and font mapping files in their respective directories. This leads to both being in
 * memory at all times even though only one is likely to be used for any execution. However, the alternative method of
 * loading them just-in-time has drawbacks of its own. Unless this project has dozens of localizations someday, keeping
 * everything in memory after initialization is the lesser evil.
 */
extern void InitLocale(void);

/** @brief Unloads any fonts that were loaded as needed. To be called when the program is shutting down. */
extern void UnloadFonts(void);

/**
 * @brief Gets the locale-appropriate string (translation) of the given English string.
 *
 * @details For the given English string, returns an equivalent string (translation) in a more appropriate language. If
 * no such translation can be found, the original string is returned. The language is determined by the global
 * configuration. The translations are derived from a localization file in the locale asset directory.
 *
 * @param str An English string whose translation should be found.
 * @return A translation of the given string, or the original string if not translation can be found.
 */
extern string GetString(const string& str);

/**
 * @brief Gets the locale-appropriate string (translation) of the given English string in the given language.
 *
 * @details For the given English string, returns an equivalent string (translation) in the given language. If no such
 * translation can be found, the original string is returned. The translations are derived from a localization file in
 * the locale asset directory.
 *
 * @param tag An IETF langauge tag (e.g. "en-br", "ja", etc.).
 * @param str An English string whose translation should be found.
 * @return A translation of the given string, or the original string if not translation can be found.
 */
extern string GetString(const string& tag, const string& str);

/**
 * @brief Gets the base file name of the font appropriate for the given language.
 *
 * @details Given an IETF language tag (e.g. "en"), gets the base file name of a TTF font in the fonts asset directory
 * appropriate for displaying text in that language.
 *
 * @param tag An IETF langauge tag (e.g. "en-br", "ja", etc.).
 * @return A base file name of a TTF font in the fonts directory.
 */
extern string GetFontFileName(const string& tag);

/**
 * @brief Given an IETF language tag (e.g. "en"), gets a raylib font appropriate for displaying text in that language.
 * @param tag An IETF language tag (e.g. "en-br", "ja", etc.).
 * @return A raylib Font object. If the appropriate font could not be loaded, the default font is returned.
 */
extern Font GetFont(const string& tag);

/**
 * @brief Given an IETF language tag (e.g. "en-us"), gets the primary language subtag (e.g. "en").
 * @param tag An IETF language tag (e.g. "en-br", "ja", etc.).
 * @return The primary language subtag of the given ITEF language tag.
 */
extern string GetPrimaryLanguageTag(const string& tag);

/**
 * @brief Given an IETF language tag, determines if the language set in the global configuration is a match.
 * @param tag An IETF language tag (e.g. "en-us", "ja", etc.).
 * @return True if the language tag is a match for the globally-configured language.
 */
extern bool IsConfiguredLanguage(const string& tag);

/**
 * @brief Gets a list of language tags whose localizations/translations were found at startup.
 * @return List of known IETF language tags.
 */
extern set<string> GetLanguageTags(void);

/**
 * @brief Determines the codepoints used by this program to draw the given language.
 *
 * @details Gets the codepoints that must be included when loading a Font. These codepoints are derived from the known
 * strings defined in the given language's localization. This means, for example, if 'A' appears in locale/english.json
 * then its codepoint (65) is in the output set. This function includes a sort-of base set of common codepoints like
 * digits, parentheses, etc.
 *
 * @param tag An IETF language tag (e.g. "en-us", "ja", etc.).
 * @return A colleciton of unique codepoints in ascending order.
 */
extern set<int> GetCodepointsSet(const string& tag);

#endif /* _LOCALE_HPP_ */
