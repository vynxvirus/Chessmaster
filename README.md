# Chessmaster

Chessmaster is a C++ chess application with a console edition and an SFML
graphical edition. The GUI provides menu configuration, human-vs-human and
human-vs-computer play, board interaction, clocks, move history, undo,
resignation, draw handling, promotion, and board flipping.

## Features

- Human vs human and human vs computer modes
- Random, white, or black side assignment
- Bullet, blitz, rapid, and untimed presets
- Legal move generation and move validation
- Check, checkmate, stalemate, insufficient-material draw, and timeout handling
- Castling, en passant, and promotion support
- SAN-style move history
- Drag-and-drop and click-to-move board controls
- Undo, resign, draw, flip board, and new-game actions
- Console edition using row-and-column coordinates

## Repository layout

- `main.cpp` - console edition entry point
- `CMakeLists.txt` - builds the SFML GUI executable
- `include/chessmaster/` - board, pieces, players, and rule validation
- `src/gui/` - GUI application, session, rendering, and entry point
- `tests/` - project tests
- `Chess_Uml/` - UML/design documentation
- `assets/` - GUI assets such as fonts, when present

## Architecture and shared workflow

The application is divided into presentation, session control, and chess rules:

1. `src/gui/main.cpp` creates `gui::GuiApp`.
2. `GuiApp` initializes the SFML window and font, processes events, updates
   the application, and renders the menu or game screen.
3. `ChessSession` owns the active game configuration, clocks, players, move
   history, game outcome, and board state.
4. `RuleValidator` provides legal moves, check/checkmate/stalemate detection,
   attack detection, draw checks, and construction of the state after a move.
5. `BoardState` is the 8x8 rules representation. GUI and rules code use row
   and column coordinates from `0` to `7`.
6. The GUI's `chessmaster::Board`/piece model is synchronized for
   display/inspection compatibility, while `ChessSession` and `RuleValidator`
   drive the rules and turn flow.

### Core state model

A piece is represented by a character in `BoardState`:

- Uppercase characters are white pieces: `K`, `Q`, `R`, `B`, `N`, `P`
- Lowercase characters are black pieces: `k`, `q`, `r`, `b`, `n`, `p`
- `.` represents an empty square
- `BoardState` also tracks the side to move, castling rights, and en passant
  state

Coordinates are `[row][column]`; the GUI converts algebraic-style board
orientation and flipped-board drawing to these internal coordinates.

## GUI workflow

### 1. Application startup

`GuiApp::init()`:

1. Creates the 1280x720 SFML window.
2. Configures the application view and minimum window size.
3. Attempts to load `assets/fonts/font.ttf`, then a system font.
4. Restarts the frame clock used for updates.

`GuiApp::run()` processes events, updates session clocks/computer turns, and
renders frames at a maximum of 60 FPS.

### 2. Menu configuration

The menu is handled in `Screen::Menu`.

The player selects:

- Human vs human or human vs computer
- Player names
- White, random, or black side assignment
- Bullet, blitz, rapid, or untimed

Starting a match calls `startMatchFromConfig()`, which:

1. Calls `ChessSession::startNewGame(config_)`.
2. Initializes pieces and board state.
3. Creates human/computer player objects for the chosen mode.
4. Initializes clocks and turn state.
5. Switches from the menu to the game screen.
6. Flips the board automatically when appropriate for the human side.

### 3. Event and board interaction flow

`GuiApp::handleEvents()` converts SFML window events into application actions
for mouse, keyboard/text input, resize, scroll, and close events.

For board interaction:

1. A mouse position is converted from window pixels to the application canvas.
2. `pointToSquare()` determines the internal row and column.
3. A friendly piece is selected.
4. `ChessSession::legalMovesFrom()` queries `RuleValidator` for legal moves.
5. Legal destinations are shown and can be clicked or dragged to.
6. A move is sent to `ChessSession::tryApplyHumanMove()`.
7. `RuleValidator::isValidMove()` validates the move and
   `RuleValidator::applyMove()` creates the next state.
8. The session records SAN/history, updates clocks, synchronizes the board,
   and evaluates the end condition.

Board interaction supports both click-to-move and drag-and-drop. Clicking
another friendly piece changes selection; invalid destinations clear or
change selection as applicable.

### 4. Promotion

When a human move reaches the back rank:

1. `ChessSession::requiresPromotion()` opens the promotion decision path.
2. The GUI displays the promotion modal.
3. The player chooses queen, rook, bishop, or knight.
4. `GuiApp::confirmPromotion()` submits the move with the selected piece.
5. The move is applied and the modal closes.

### 5. Turn and computer flow

In human-vs-computer mode:

1. `ChessSession::update(dt)` runs each frame.
2. Timed clocks decrease for the side to move.
3. On the computer turn, an internal delay elapses.
4. `pickComputerMove()` enumerates legal moves and chooses a scored move,
   preferring captures, promotions, checks/checkmate, and center control.
5. The move is committed through the same session move path as human moves.

In human-vs-human mode, both sides are treated as human turns.

### 6. Clocks and moves

For timed presets:

- The active side's clock decreases while the clock is running.
- A move starts the clocks.
- An increment is added to the side that just moved.
- If a clock reaches zero, the timeout outcome is set.
- Untimed games use no countdown.

The move history stores the move, SAN text, captured piece, state before the
move, and clock values before the move. It is used for the history panel and
undo.

### 7. Game actions

- **Undo**: restores the last move state. In human-vs-computer mode, undo
  attempts to return play to the human's turn.
- **Draw**: in human-vs-human the draw offer flow is used; in
  human-vs-computer a computer response is calculated from material and move
  count.
- **Resign**: ends the match with the opposing side as winner.
- **Flip**: reverses the board drawing orientation.
- **New game**: restarts from the current menu configuration.
- **Main menu**: returns to menu configuration.

### 8. Outcomes

`ChessSession` can produce checkmate, stalemate, insufficient-material draw,
draw agreement, resignation, and timeout outcomes. After an outcome:

1. `syncModalFromOutcome()` opens the game-over modal when required.
2. The outcome title/subtitle and winner are displayed.
3. The player can play again or return to the main menu.

## Console edition

Build or run `main.cpp` as the console executable. It creates `Board`,
alternates a `currentTurn` string between `White` and `Black`, and reads
commands from standard input.

Commands:

```text
move <startRow> <startColumn> <endRow> <endColumn>
<startRow> <startColumn> <endRow> <endColumn>
reset
help
quit
```

Example:

```text
move 6 0 4 0
```

Rows and columns are numbered `0` to `7`. The console checks for a piece,
checks that it belongs to the current player, calls `Board::movePiece()`, and
changes turns after a successful move.

## Building the GUI

Requirements:

- C++17 compiler
- CMake 3.20 or newer
- SFML 3 with the Graphics component

Configure and build:

```powershell
cd "<Chessmaster repository>"
cmake -S . -B build/gui -G Ninja
cmake --build build/gui
```

Run:

```powershell
.\build\gui\ChessMasterGUI.exe
```

The CMake project links `SFML::Graphics` and copies detected MinGW runtime DLLs
next to the GUI executable on Windows. Paths and generator availability may
vary if SFML or the compiler is installed/configured differently.

## Building/running the console edition

The console entry point is `main.cpp` and is not currently a target in the GUI
`CMakeLists.txt`. A compiler-specific direct build is therefore useful, for
example if headers/libraries are already configured:

```powershell
g++ -std=c++17 -Iinclude main.cpp -o chessmaster_console.exe
.\chessmaster_console.exe
```

The console implementation is header-driven in this repository; compile
requirements can still vary with the local compiler setup.

## Development notes

- Internal GUI rules use `BoardState` and `RuleValidator`.
- `ChessSession::syncBoardFromState()` keeps the legacy `Board` model
  synchronized with move history for display/inspection compatibility.
- Board and coordinate code should remain consistent after changes to
  layout/resizing or board-flip behavior.
- Clock, undo, computer, and outcome changes should be validated in
  `ChessSession`, since it is the source of truth for the active game.
- SFML event APIs and target definitions can differ between SFML 2 and SFML
  3; this project is configured for SFML 3.
