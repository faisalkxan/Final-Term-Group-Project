# Smart Lost & Found Management System — Complete Project

A C++ desktop application using SFML 2.5.1 and text-file storage.

## Implemented features
- SFML graphical dashboard and sidebar navigation
- Report Lost Item and Report Found Item forms
- Item records stored in a custom singly linked list
- AVL tree index for Item ID lookup
- Text-file persistence for items and claims
- Text search by name, category, location and description
- Claim submission and FIFO pending-claim processing
- Custom max heap for priority ordering
- Undo snapshots using a stack
- Optional video evidence for found-item reports (MP4, AVI, MOV, MKV; up to 250 MB)
- Open an attached item video using the computer default video player
- Dashboard statistics and recent item display

## Data structures
- `ItemList`: singly linked list stores item records.
- `AVLTree`: balanced search tree indexes IDs.
- `ClaimQueue`: FIFO queue of pending claims.
- `UndoStack`: LIFO stack of snapshots.
- `PriorityHeap`: custom max heap orders priority items.

## Requirements
- C++17 compiler
- SFML 2.5.1 development package
- SFML package matching your MinGW compiler toolchain and architecture
- A TrueType font at `assets/fonts/arial.ttf`

The project ZIP includes `assets/fonts/arial.ttf`; keep this file in place so the application can load its interface font.

## Build with MinGW g++
Run the command from the project root (change the SFML path if needed):

```bash
g++ -std=c++17 src/main.cpp -o SmartLostAndFound.exe -IC:/SFML-2.5.1/include -Iinclude -LC:/SFML-2.5.1/lib -lsfml-graphics -lsfml-window -lsfml-system -lcomdlg32 -lshell32 -luser32
```

Copy the SFML runtime DLLs from `C:\SFML-2.5.1\bin` beside the EXE. Ensure the matching MinGW runtime DLLs are available through PATH.

Run:
```bash
.\SmartLostAndFound.exe
```

## Build with CMake
```bash
cmake -S . -B build -DSFML_DIR=C:/SFML-2.5.1/lib/cmake/SFML
cmake --build build --config Release
```
If your SFML package does not include CMake package files, use the MinGW command above.

## How to use
- Use the left navigation to switch screens.
- Click a form field and type.
- Use Tab to move between form fields.
- Report screens: fill item name, category and location; date, description and priority are optional.
- Search screen: click the search field, type a query, then click Search.
- Manage Items: enter an Item ID and click Delete Item.
- Claims: enter claimant and details, submit, then process oldest.
- Found items: choose an optional video using **Choose Item Video** before submitting. Supported formats are MP4, AVI, MOV and MKV; the file must be no larger than 250 MB. The app copies the video to `data/videos/` and saves its relative path in the item record.
- Manage Items: enter the item ID and choose **Open Item Video** to open its attached video in the default Windows video player. Items without an attached video show a status message.
- Priority: view items sorted by priority.
- Undo: restores the most recent snapshot for supported actions.

## Data files
The app reads/writes:
- `data/items.txt`
- `data/claims.txt`
- `data/videos/` (copied video evidence files)

The app must be launched with the project root as the working directory.

## Important project notes
This is a complete working academic project baseline, not a production identity-verification service. Claims are simple requests and are not linked to verified ownership. The current GUI uses text fields and lists; embedded video playback is not included: SFML 2.5.1 has no built-in video decoder. Videos open in the default Windows player. The Windows file picker and video launching use the Windows Common Dialog and Shell APIs, so MinGW builds must link `comdlg32` and `shell32`.
