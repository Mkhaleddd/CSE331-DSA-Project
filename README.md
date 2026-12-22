# xml_editor

A desktop app (CLI and GUI) for working with social-network XML files using custom data structures and graph algorithms.

## What It Does
- Validate XML files, flag broken tags with line numbers and optionally auto fix errors.
- Format XML into clean indentation, minify it, convert it to JSON, and losslessly compress or decompress it.
- Visualize the social network as a directed graph.
- Rank top influencers and most active users, find mutual followers, suggest new connections and search posts by keyword or topic.
- Run tasks from the terminal or edit, preview, and save results in a graphical interface.

## Building & Running the Qt GUI

### Prerequisites
- C++17 compiler (GCC, Clang, or MSVC / MinGW)
- Qt 5 or Qt 6 (`Widgets` module)
- CMake 3.16+ (or Qt Creator with `qmake`)

### Build with CMake
```bash
cmake -S . -B build -DBUILD_GUI=ON
cmake --build build --target xml_editor_gui
```
Then run `./build/xml_editor_gui` (or `build\xml_editor_gui.exe` on Windows).

### Build with Qt Creator
Open `xml_editor_gui.pro` (or `CMakeLists.txt`) directly in Qt Creator, select your Qt Desktop kit, and click **Build & Run**.

### GUI Features
- **XML Editor & Validation**: Open, edit, undo/redo, validate with clickable line-numbered errors, and auto-fix XML.
- **Transformations**: Prettify/format XML, minify, convert to JSON, and losslessly compress/decompress (`.comp`).
- **Interactive Social Graph**: Native Qt directed graph visualizer with zoom, pan, curved bidirectional edges, influencer/active highlights, and PNG/JPEG export.
- **Network Analysis & Search**: Most influencer, most active user, mutual followers, 2-hop connection suggestions, and post search by keyword or topic.

