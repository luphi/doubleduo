.PHONY: all clean

# Define required environment variables
#-----------------------------------------------------------------------------------------------------------------------
# Path to raylib's folder with headers and binaries
RAYLIB_PATH         ?= D:/raylib
# Build mode for project: DEBUG or RELEASE
BUILD_MODE          ?= RELEASE
# Define raylib release directory for compiled library
RAYLIB_RELEASE_PATH ?= $(RAYLIB_PATH)/lib
# Path to the source code files (i.e. *.c and *.h files)
SRC_DIR              = ./src
# Paths to source asset files, most of which will be copied to the output
AST_DIR              = ./assets
AUDIO_AST_DIR        = $(AST_DIR)/audio
CARDS_AST_DIR        = $(AST_DIR)/cards
CHARACTERS_AST_DIR   = $(AST_DIR)/characters
FONTS_AST_DIR        = $(AST_DIR)/fonts
LOCALE_AST_DIR       = $(AST_DIR)/locale
MAPS_AST_DIR         = $(AST_DIR)/maps
UI_AST_DIR           = $(AST_DIR)/ui
# Paths to directories where the program and necessary assets will be output to
BIN_DIR              = ./bin
FONTS_BIN_DIR        = $(BIN_DIR)/fonts
LICENSES_BIN_DIR     = $(BIN_DIR)/licenses
LOCALE_BIN_DIR       = $(BIN_DIR)/locale
MAPS_BIN_DIR         = $(BIN_DIR)/maps

# Determine the OS: PLATFORM_OS
#-----------------------------------------------------------------------------------------------------------------------
ifeq ($(OS),Windows_NT)
	PLATFORM_OS = WINDOWS
else
	# Use the 'uname' tool to get the kernel's name
	UNAMEOS = $(shell uname)
	# If one of the many flavors of Linux
	ifeq ($(UNAMEOS),Linux)
		PLATFORM_OS = LINUX
	# If macOS 10+
	else ifeq ($(UNAMEOS),Darwin)
		PLATFORM_OS = OSX
	endif
#	ifeq ($(UNAMEOS),FreeBSD)
#		PLATFORM_OS = BSD
#	endif
#	ifeq ($(UNAMEOS),OpenBSD)
#		PLATFORM_OS = BSD
#	endif
#	ifeq ($(UNAMEOS),NetBSD)
#		PLATFORM_OS = BSD
#	endif
#	ifeq ($(UNAMEOS),DragonFly)
#		PLATFORM_OS = BSD
#	endif
endif

# Name of the resulting executable: EXE
#-----------------------------------------------------------------------------------------------------------------------
# *.exe for Windows, extensionless for everything else
ifeq ($(PLATFORM_OS),WINDOWS)
	EXE = $(BIN_DIR)/doubleduo.exe
else
	EXE = $(BIN_DIR)/doubleduo
endif

# Define the C++ compiler: CXX
#------------------------------------------------------------------------------------------------
CXX = g++

# Define compiler flags: CFLAGS
#-----------------------------------------------------------------------------------------------------------------------
# -std=c++11   defines the C++ language version (2011 revision of standard C++)
# -Wall        "...enables all the warnings about constructions that some users consider questionable..."
# -Wextra      "...enables some extra warning flags that are not enabled by -Wall."
# -pedantic    "Issue all the warnings demanded by strict ISO C and ISO C++."
CFLAGS = -std=c++11 -Wall -Wextra -pedantic

ifeq ($(BUILD_MODE),DEBUG)
# -O0       disables most optimizations
# -g        include debug symbols
# -DDEBUG   equivalent to "#define DEBUG"
	CFLAGS += -O0 -g -DDEBUG
else
# -Os   optimizes for size and enables all -Os optimizations except those that often increase code size
	CFLAGS += -Os
endif

# Define include paths for required headers: INCLUDE_PATHS
#-----------------------------------------------------------------------------------------------------------------------
# $(RAYLIB_PATH)/include for raylib.h and its inclusion
# ./external for header-only libraries used by this program (raytmx, hoxml, hojson)
INCLUDE_PATHS = -I$(RAYLIB_PATH)/include \
				-I./external \
				-I./src \
				-I./src/screens \
				-I./src/screens/cards \
				-I./src/screens/settings

# Define library paths containing required libs: LDFLAGS
#-----------------------------------------------------------------------------------------------------------------------
LDFLAGS = -L. -L$(RAYLIB_RELEASE_PATH)
ifeq ($(PLATFORM_OS),WINDOWS)
	# NOTE: The resource .rc file contains windows executable icon and properties
	#LDFLAGS += $(RAYLIB_PATH)/src/raylib.rc.data
	ifeq ($(BUILD_MODE),RELEASE)
		# -Wl,--subsystem,windows hides the console window
		LDFLAGS += -Wl,--subsystem,windows
	endif
endif

# Define libraries required on linking: LDLIBS
#-----------------------------------------------------------------------------------------------------------------------
ifeq ($(PLATFORM_OS),WINDOWS)
# Libraries for Windows desktop compilation
	LDLIBS = $(RAYLIB_RELEASE_PATH)/libraylib.a -lopengl32 -lgdi32 -lwinmm
else ifeq ($(PLATFORM_OS),LINUX)
# Libraries for Debian GNU/Linux desktop compiling
# NOTE: Debian/Ubuntu users can install libegl1-mesa-dev to get these libraries
	LDLIBS = $(RAYLIB_RELEASE_PATH)/libraylib.a -lGL -lm -ldl -lrt -lX11
# On Wayland windowing system, additional libraries are required
	ifeq ($(USE_WAYLAND_DISPLAY),TRUE)
		LDLIBS += -lwayland-client -lwayland-cursor -lwayland-egl -lxkbcommon
	endif
else ifeq ($(PLATFORM_OS),OSX)
# Libraries for macOS 10+ desktop compiling
	LDLIBS = $(RAYLIB_RELEASE_PATH)/libraylib.a -framework OpenGL -framework Cocoa -framework IOKit \
		-framework CoreAudio -framework CoreVideo -framework QuartzCore
# else ifeq ($(PLATFORM_OS,BSD))
#	?
endif

# Create a list of source files: SRCS
#-----------------------------------------------------------------------------------------------------------------------
SRCS := $(shell find * -type f -name "*.cpp")

# Create a list of object files to build: OBJS
#-----------------------------------------------------------------------------------------------------------------------
OBJS := $(addprefix $(BIN_DIR)/,$(SRCS:.cpp=.o))

# Build targets
#-----------------------------------------------------------------------------------------------------------------------

# The default target that builds everything
all: $(EXE)

# Build the executable and output it to the binary directory
$(EXE): $(OBJS)
	mkdir -p $(BIN_DIR)
# Compile/link the executable.
	$(CXX) -o $(EXE) $(OBJS) $(CFLAGS) $(INCLUDE_PATHS) $(LDFLAGS) $(LDLIBS)
# Strip unnecessary symbols to shrink the executable.
	strip -x $(EXE)
# Delete the directory that object files (".o" files) were output to. They aren't needed anymore.
	rm -rf $(BIN_DIR)/src
# Copy assets. The program will look for these relative to itself (e.g. "./ui/gamepad.png").
	cp -r $(AUDIO_AST_DIR) $(BIN_DIR)
	cp -r $(CARDS_AST_DIR) $(BIN_DIR)
	cp -r $(CHARACTERS_AST_DIR) $(BIN_DIR)
	cp -r $(UI_AST_DIR) $(BIN_DIR)
# Copy localizations. Here, we want to copy only the JSON files that are ready for use.
	mkdir -p $(LOCALE_BIN_DIR)
	cp $(LOCALE_AST_DIR)/en.json $(LOCALE_BIN_DIR)/en.json
#	cp $(LOCALE_AST_DIR)/ja.json $(LOCALE_BIN_DIR)/ja.json # Not ready yet.
# Copy fonts. Here, again, we want to copy only what's ready for use.
	mkdir -p $(FONTS_BIN_DIR)
	cp $(FONTS_AST_DIR)/fonts.json $(FONTS_BIN_DIR)/fonts.json
	cp $(FONTS_AST_DIR)/DMSans_36pt-Bold.ttf $(FONTS_BIN_DIR)/DMSans_36pt-Bold.ttf
#	cp $(FONTS_AST_DIR)/MPLUS2-Bold.ttf $(FONTS_BIN_DIR)/MPLUS2-Bold.ttf # Awaiting a Japanese localization.
# Copy maps and files they reference. This means Tiled's TMX, TSX, and TX files plus the tilesets as PNGs.
	mkdir -p $(MAPS_BIN_DIR)
	cp $(MAPS_AST_DIR)/*.tmx $(MAPS_BIN_DIR)
	cp -r $(MAPS_AST_DIR)/templates $(MAPS_BIN_DIR)/templates
	cp -r $(MAPS_AST_DIR)/tilesets $(MAPS_BIN_DIR)/tilesets
# Copy the ATTRIBUTION file to comply with licenses of third-party assets. Also copy the full text of the license(s)
# that require it to a dedicated "licenses" directory.
	cp ./ATTRIBUTION.md $(BIN_DIR)/ATTRIBUTION.md
	mkdir -p $(LICENSES_BIN_DIR)
	cp $(FONTS_AST_DIR)/OFL-1.1.txt $(LICENSES_BIN_DIR)/OFL-1.1.txt

# Build the objects and output them to subdirectories of the binary directory
$(OBJS): $(BIN_DIR)/%.o: %.cpp
	mkdir -p $(@D)
	$(CXX) -c $< -o $@ $(CFLAGS) $(INCLUDE_PATHS)

# Remove anything previously built by this Makefile.
clean:
	rm -rf $(BIN_DIR)
