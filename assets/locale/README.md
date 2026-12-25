# Localization documents

These files provide mappings of English strings to equivalent strings in other languages. These files are loaded at
runtime requiring a restart if one is added. Each file is intended to be a localization for a specific language.
  
  
## Format
  
``` json
{ // Root element.
  "language" : "ja", // Language being translated to. This is an IETF language tag like "ja" for Japanese.
  "codepoints" : "01235679abcABCロードニュゲム", // Series of characters used in this localization's strings.
  "strings" :
  [
    { "LOAD" : "ロード" }, // Name-value pair whose name is an English string and whose value is its translation.
    { "NEW GAME" : "ニューゲーム" } // Another translation in this category.
  ]
}
```
  
  
## Creating a new localization
  
To localize for a new language or dialect:
- Add a new JSON document
- Write translations for all strings
- Add a new font (if needed)
- Generate codepoints
- Add the JSON document (and maybe font) to the build
- Check for errors and/or warnings
  
See the details for each step below.
  
### Add a JSON document
  
Create a new JSON document in this directory, "assets/locale". The file must have a "json" extension but its name can
technically be anything, although the IETF language tag ("ja", "de", etc.) is recommended.
  
![Add a new JSON document for the localization](readme/new_file.png)
  
An English localization, en.json, is provided with an exhaustive list of strings used in the game but without
translations. It's meant to be used as a base for new localizations.
  
#### Directories
  
This README's directory is for source files. The game will *not* look here for localizations. It will look in the "bin"
directory, in "C:\Program Files\", or elsewhere depending on a couple things. So see where the game is looking, check a
recent log file.
  
![Excerpt of a log file listing directories](readme/directories.png)
  
On Windows, these logs can be found in "%APPDATA%\doubleduo\logs".
  
### Writing translations
  
For every string in the game, write an appropriate equivalent string in the new language. In this JSON document, the
English string being translated is the key and its translation is the value:
  
![Excerpt of Japanese translations](readme/translations.png)
  
This will cause "食堂へ" to be shown shown where "TO CAFETERIA" would normally go (if configured for Japanese).
  
### Fonts
  
A TrueType Font (TTF) is responsible for telling the game how to draw each letter/character as pixels. (This is because
text is stored as numbers. For example, a computer sees "Text" as the numbers 84, 101, 120, and 116.) A new localization
may or may not require a new font. Localizations for European languages are likely fine using the existing font for
English. Localizations for Asian languages will likely need a new font.
  
If, after running with a new localization, the game resembles...
  
![Screenshot of the main menu with a font missing](readme/font_missing.png)
  
...then a new font is needed. If the game resemebles...
  
![Screenshot of the main menu with a font found](readme/font_found.png)
  
...then the existing font is probably enough.
  
Usable fonts can be found in a number of places but the de facto one is [Google Fonts](https://fonts.google.com/). The
font must use a permissive license like the SIL Open Font License (OFL). However, licenses like the OFL often have
conditions. More on that below.
  
There are no strict crtieria on which font should be chosen but aim for a small file size if possible.
  
#### Add a font to source
  
In this context, adding to source means placing a TrueType Font (TTF) file to this project and editing a JSON document
to tell the game this font should be used for a given language.
  
Place the TTF file in "assets/fonts", a directory adjacent to this one.
  
Open the "fonts.json" file in that directory and add the base file name of that TTF file to it with the IETF tag. This
tells the game to use e.g. "MPLUS2-Bold.ttf" when configured for language "ja" (Japanese).
  
![Content of the font mapping showing "ja" mapped to "MPLUS2-Bold.ttf"](readme/font_mapping.png)
  
However, this is the source file. It's copied copied when the game is compiled/built and the file the game opens will be
elsewhere. If working with a pre-built copy of this game and need to test with a new font, the "fonts.json" in the "bin"
directory needs to be edited. Refer to the directories listed in a recent log file.
  
#### Add font attribution
  
Again, licenses like the OFL often have conditions. In plain English this means things like "you must give me credit"
and "you must distribute this license with the font." Generally speaking, this just means adding a few links to the
[ATTRIBUTION.md](../../ATTRIBUTION.md) file a couple directories up.
  
![Excerpt of the ATTRIBUTION file showing the M PLUS 2 font's attribution](readme/font_attribution_main.png)
  
If the license is one that requires the text of the license to be distributed with the font (e.g. OFL), add the
licenses's text to the [fonts/](../fonts/) directory and add a line to the [Makefile](../../Makefile) to copy it to the
build output.
  
![Excerpt of the Makefile showing the copy of the OFL](readme/makefile_license.png)
  
Also add a link to the license to ATTRIBUTION.md if not already there.
  
![Excerpt of the ATTRIBUTION file showing a link to the OFL](readme/font_attribution_license.png)
  
### Generating codepoints
  
Remember how "Text" is seen as 84, 101, 120, and 116 by a computer? Those numbers are called codepoints. They are
pre-calculated and stored in a localization file in order to tell the game which visual letters/characters are needed.
There is a utility built into the game to generate this list but it is in the hidden developer screen. To enable the
developer screen, add a line to your configuration file:
  
``` json
  "isDev" : true
```
  
The configuration file's location will depend on a couple things. On Windows, go to the "%APPDATA%\doubleduo" directory.
For other systems, refer to the directories listed in a recent log file.
  
![Screenshot of a configuration file with "isDev"](readme/codepoints_config.png)
  
When the game is run, a "DEV MENU" item will be added to the main menu:
  
![Screenshot of the "DEV MENU" item in the main menu](readme/codepoints_dev_menu_item.png)
  
This will take you to the developer screen whose menu begins with a "CODEPOINTS" item:
  
![Screenshot of the developer screen with the "CODEPOINTS" item](readme/codepoints_dev_screen.png)
  
Selecting it will bring up another menu that lists the known localizations that codepoints can be generated for:
  
![Screenshot of the developer screen's codepoint submenu](readme/codepoints_generate_menu.png)
  
Select the new localization and a list of codepoints will quickly be generated. An alert will show the
location of the output:
  
![Screenshot of the codepoint generation alert for a "ja" localization](readme/codepoints_generate_alert.png)
  
![Screenshot of the generated codepoints for a "ja" localization](readme/codepoints_file_list.png)
  
Copy and paste the content of this file into the new localization document as the value of the "codepoints" pair.
  
Generating codepoints is *technically* optional. If the "codepoints" pair is missing or has an empty value, the game
will calculate codepoints at runtime. Generating them ahead of time is just more efficient.
  
### Adding to the build
  
When this game is compiled/built, many asset files are copied from this "src" directory to another "bin" directory.
This new JSON document, and new font if added, must be added to that process.
  
Open the "Makefile" file a couple directories up and find the build target that copies assets. (If that doesn't make
sense, just Ctrl + F for "en.json" to find it.) Add "cp" commands for the new JSON file (and TTF file) like:
  
![Excerpt of the Makefile highlighting lines that copy the localization and font](readme/makefile_ttf.png)
  
### Errors and warnings
  
Please check for strings that are missing translations. While running the game, this will look like:
  
![Screenshot of the main menu screen's settings menu with two untranslated strings](readme/translations_missing.png)
  
Please also check log messages for anything labeled as [ERROR] or [WARN]. Many possible mistakes in a localization file
are checked and logged. For example, this JSON syntax error...
  
![JSON syntax error in file "ja.json"](readme/error_syntax.png)
  
...will appear in a log file as...
  
```
[20:07:08] [INFO]:  FILEIO: [D:\Code\doubleduo\bin\locale\en.json] Text file loaded successfully
[20:07:08] [INFO]:  FILEIO: [D:\Code\doubleduo\bin\locale\ja.json] Text file loaded successfully
[20:07:08] [ERROR]: DD: Ran into an error parsing localization document "D:\Code\doubleduo\bin\locale\ja.json" at line 213, column 83
[20:07:08] [INFO]:  FILEIO: [D:\Code\doubleduo\bin\fonts\fonts.json] Text file loaded successfully
```
  
  
## Usage
  
In code, these translations are fetched with the GetString() function. Like its inspiration,
[GNU gettext](https://www.gnu.org/software/gettext/), calling e.g. GetString("LOAD") will search for a non-empty 
translation of "LOAD" matching the configured language and return it. If not found, the original English string is
returned.
