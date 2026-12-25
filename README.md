# Double Duo
  
Double Duo (DD) is a standalone minigame where kids play with cards at school.
  
DD's main goal is to be a semi-fun game. It also aims to allow people to play this card game without the Random rule
forced on them, to prove video games can still run completely offline on a potato, and to be a resource for people
learning game development.
  
![Very short GIF of the player standing near the 1F directory](assets/readme/directory.gif)
  
![Very short GIF of the player's turn in a card game](assets/readme//cards.gif)
  
## Files
  
DD creates save, configuration, and log files in specific directories.
  
### Configuration
| Platform | Directory                                  |
| -------- | ------------------------------------------ |
| Windows  | %APPDATA%\doubleduo\config.cfg             |
| macOS    | ~/Library/Preferences/doubleduo/config.cfg |
| *nix     | ~/.config/doubleduo/config.cfg             |
  
### Saves
| Platform | Directory                               |
| -------- | --------------------------------------- |
| Windows  | %USERPROFILE%\Saved Games\doubleduo     |
| macOS    | ~/Library/Application Support/doubleduo |
| *nix     | ~/.local/share/doubleduo                |
  
### Logs
| Platform | Directory                                    |
| -------- | -------------------------------------------- |
| Windows  | %APPDATA%\doubleduo\logs                     |
| macOS    | ~/Library/Application Support/doubleduo/Logs |
| *nix     | ~/.local/share/doubleduo/logs                |
  
## Building from source
  
DD theoretically supports all desktop platforms supported by raylib. The three below are just the most popular.
  
### Windows
  
A build of raylib and a compiler toolchain are required: raylib and w64devkit.
  
Download raylib from [https://github.com/raysan5/raylib/releases](https://github.com/raysan5/raylib/releases). Look for
a "mingw_w64" archive like "raylib-6.2_win64_mingw-w64.zip" and extract it anywhere. Examples below use D:\raylib.
  
Download w64devkit from [https://github.com/skeeto/w64devkit/releases](https://github.com/skeeto/w64devkit/releases).
Look for a file like "w64devkit-x64-2.11.0.7z.exe" and run it to extract its files. Extract them anywhere. Examples
below use D:\w64devkit.
  
Add the `w64devkit/bin` directory to your path. For example, inside a Command Prompt console:
```
set PATH=D:\w64devkit\bin;%PATH%
```
Alternatively, add this directory to your `Path` environment variable permanently.
  
In a Command Prompt or similar console, change directories to DD's root directory (the one with `Makefile`).
Alternatively, go DD's root directory with Windows' Explorer, type "cmd" in the address bar, and hit Enter.
  
To build DD:
```
make clean && make RAYLIB_PATH=D:/raylib
```
This outputs a release build to the `bin` directory, and creates it if needed.
  
Developers that want a debug build may run:
```
make RAYLIB_PATH=D:/raylib BUILD_MODE=DEBUG
```
### Linux
  
A build of raylib, the usual development tools (`make`, `g++`, etc.), and some raylib dependencies are required.
  
Download raylib from [https://github.com/raysan5/raylib/releases](https://github.com/raysan5/raylib/releases). Look for
a "linux" archive like "raylib-6.2_linux_amd64.tar.gz" and extract it anywhere. Examples below use ~/raylib.
  
For Debian/Ubuntu users:
```
sudo apt install build-essential libegl1-mesa-dev
```
Other distributions have equivalent metapackages. See
[the raylib wiki's "Working on GNU Linux" page](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux) for help
with other distributions.
  
To build DD:
```
make clean; make RAYLIB_PATH=~/raylib
```
This outputs a release build to the `bin` directory, and creates it if needed.
  
Developers that want a debug build may run:
```
make RAYLIB_PATH=~/raylib BUILD_MODE=DEBUG
```
### macOS
  
A build of raylib and XCode tools are required.
  
Download raylib from [https://github.com/raysan5/raylib/releases](https://github.com/raysan5/raylib/releases). Look for
a "macos" archive like "raylib-6.2_macos.tar.gz" and extract it anywhere. Examples below use ~/raylib.
  
To install XCode tools (which includes tools like `make`, `clang` [`g++`], etc.), open Terminal and run:
```
xcode-select --install
```
To build DD:
```
make clean; make RAYLIB_PATH=~/raylib
```
This outputs a release build to the `bin` directory, and creates it if needed.
  
Developers that want a debug build may run:
```
make RAYLIB_PATH=~/raylib BUILD_MODE=DEBUG
```
## License
  
DD is licensed under the Zero-Clause BSD (0BSD) license. Third-party assets (audio, fonts, and UI prompt graphics) are
licensed separately. See [ATTRIBUTION.md](ATTRIBUTION.md).
  
This means you are free to copy, modify, stream, or otherwise use DD however you'd like without any need to ask for permission or give credit.