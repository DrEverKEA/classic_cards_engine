

https://github.com/user-attachments/assets/30b0c2e0-d03e-415f-b590-fb8bd735a413

# Classic Cards Engine

A modern C++14 engine for classic solitaire games, built with a strict Model-View-Controller (MVC) architecture and Test-Driven Development (TDD). 

Currently, the engine features a fully playable Command Line Interface (CLI) version of Klondike Solitaire. The backend is completely decoupled from the view, allowing for future Graphical User Interface (GUI) extensions without altering the core game logic.

# Klondike Solitaire CLI

[![Klondike CLI Demo](https://asciinema.org/a/dl7DQsB8sJ1w8Zx6.svg)](https://asciinema.org/a/dl7DQsB8sJ1w8Zx6)

A fully-playable, terminal-based implementation of classic Klondike Solitaire, built with modern C++ and a strict MVC architecture.

## Features
* **Classic Rules:** Standard draw-1 mechanics, foundation building, and full tableau validation.
...

## Prerequisites

To build and run this project, you will need:
* A C++ compiler supporting **C++14** or higher
* **CMake** (version 3.20 or higher)
* A terminal that supports ANSI escape codes and Unicode (for colored card suits)

## Build Instructions

This project uses CMake for its build system. To compile the game, open your terminal and run the following commands from the project root:

```bash
# Create a dedicated build directory
mkdir build
cd build

# Configure the project
cmake ..

# Compile the executable
cmake --build .
```

## Running Tests

To verify the game logic and state management, run the automated test suite:
```bash
ctest --output-on-failure
```

## How to Play (CLI)

After a successful build, run the executable from inside your build directory:

./classic_cards_cli
./classic_cards_sdl


### Game Commands

The CLI accepts text commands to move cards around the board. Enter a command and press Return.

    * d : Draw a card from the Stock to the Waste.

    * w t <T> : Move the top card from the Waste to Tableau <T> (e.g., w t 0).

    * w f <F> : Move the top card from the Waste to Foundation <F> (e.g., w f 0).

    * t f <T> <F> : Move the top card from Tableau <T> to Foundation <F> (e.g., t f 0 1).

    * t t <S> <D> <N> : Move <N> cards from the source Tableau <S> to the destination Tableau <D> (e.g., t t 0 1 3).

    * r : Restart with a new game.

    * q : Quit the game.

### Architecture Highlights

* **Memory Safety:** Completely avoids raw pointers (`new`/`delete`) and manual memory management by leveraging RAII and standard C++ containers (`std::vector`, `std::array`).
* **MVC Pattern:** The `KlondikeController` acts as a strict facade, keeping the views (`CLIView`, `SDLView`) completely ignorant of the underlying game mechanics (`KlondikeRules`, `Deck`, `Pile`).
* **Strict Header Management:** Integrated Include-What-You-Use (IWYU) directly into the CMake build pipeline to guarantee optimal dependency resolution and fast compilation times.

### Changelog

* **[2026-10-25]** Implemented core Card entity with strict type safety and TDD
* **[2026-10-25]** Implemented Deck factory and refine Card mechanics via TDD
* **[2026-10-26]** Implemented Pile entity, sub-stack mechanics via TDD and integrate Doxygen build targets
* **[2026-10-31]** Implemented KlondikeBoard controller and standard 28-card deal
* **[2026-11-01]** Implemented stateless Klondike rules validator via TDD
* **[2026-11-01]** Wrote the signature of the core methods of the Klondike Controller and wrote the associated test to help with the actual implementation
* **[2026-11-01]** Architectural adjustments to KlondikeBoard, to facilitate the KlondikeController. Plus: added the test for the Controller.
* **[2026-11-03]** Implemented MVC Controller and expanded Deck API to support waste recycling
* **[2026-11-08]** Built a playable CLI version, updated Pile API, and finalized the README file.
* **[2026-11-09]** Implemented win-state detection and game restart loop.
* **[2026-11-09]** Added a manual restart command for dead-end games.
* **[2026-11-16]** Introduce SDL2 GUI skeleton and strictly decouple Views
* **[2026-11-16]** Implemented the SDL2 window initialization, persistent game loop
* **[2026-11-16]** Implement responsive scaling and finalize standard Solitaire layout(base)
* **[2026-11-17]** Implement coordinate mapping and mouse hit detection
* **[2026-11-18]** Implement visual selection highlight and perfect UI hitboxes
* **[2026-11-18]** Implement win state, reset mechanics, and UI letterboxing
* **[2026-11-25]** Replace click-to-move with real-time Drag-and-Drop mechanics
* **[2026-11-30]** Add SDL_ttf victory text, Memento undo stack, and double-click auto-move
* **[2026-11-30]** Expose controller undo() command in CLI interface
* **[2026-12-08]** Add Foundation-to-Tableau moves, Auto-Complete, unit tests, and CI test reporting
* **[2026-12-09]** Add debug almost-won hotkey (F9), board state injection, and portable asset loading
* **[2026-12-10]** Add classic Klondike scoring with Memento undo support and HUD display
* **[2026-12-14]** Add Move Counter, Game Timer HUD, and IWYU header cleanup
* **[2026-12-14]** Add Redo stack (Y key) with Memento timeline-branching support
* **[2026-12-22]** Add Draw-3 mode with fanned Waste rendering, hit-testing, and HUD toggle
* **[2026-12-23]** Add Hint System (H key) with priority heuristic and upgrade to C++17
* **[2026-12-31]** Upgrade CLIView to full feature parity with SDLView
