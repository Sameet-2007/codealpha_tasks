# CodeAlpha_SudokuSolver

A Sudoku solver written in modern C++ (C++17) for the **CodeAlpha C++ Programming Internship, Task 3**. It solves any valid 9x9 puzzle using recursive backtracking, and comes in two versions: a console program and a Windows GUI.

## Files

| File | What it is |
|---|---|
| `main.cpp` | Console version (works on Windows, Linux and macOS) |
| `gui.cpp` | Graphical version for Windows (plain Win32 API, nothing to install) |
| `README.md` | This file |

## Features

- Board stored as a **2D array** (`std::array<std::array<int, 9>, 9>`), where `0` means an empty cell
- **Rule check before every placement**: a digit is only placed if it is not already in the cell's row, column or 3x3 box
- **Recursive backtracking**: try a digit, recurse, and undo the placement if the recursion fails
- **Input validation**: a puzzle whose clues already break a rule is reported as *invalid* (naming the exact cell), which is different from *no solution exists*
- **Console version**: type a puzzle row by row, load it from a text file, or pick a built-in sample; prints the solution with time, placements and backtracks
- **GUI version**: click cells and type digits, clashing clues turn red as you type, solved digits are shown in blue, plus Solve / Reset / Clear all / Sample buttons and paste from the clipboard

## How the algorithm works

```
solve(grid):
    cell = the empty cell with the fewest valid candidates
    if there is no empty cell:  return SOLVED
    for num in 1..9:
        if num is safe in cell (row, column and 3x3 box):
            place num in cell
            if solve(grid) == SOLVED:  return SOLVED
            remove num from cell          <- backtrack
    return FAILED                         <- forces the caller to backtrack
```

A plain backtracking solver takes the *first* empty cell. This one takes the empty cell with the **fewest candidates** (the "minimum remaining values" heuristic). It is still backtracking, but it explores far fewer dead ends, so even puzzles built to be slow for brute force solve in milliseconds:

| Puzzle | Clues | Time | Backtracks |
|---|---|---|---|
| Easy (Wikipedia example) | 30 | ~0.05 ms | 0 |
| Very hard (Arto Inkala) | 21 | ~11 ms | 13,750 |
| Slow for brute force | 17 | ~45 ms | 58,169 |

Times were measured on one machine and will vary.

## Build and run

Requires a C++17 compiler.

### Console version

```bash
g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o sudoku

./sudoku                    # interactive menu
./sudoku puzzle.txt         # solve a puzzle file directly
```

### GUI version (Windows)

```bash
# MinGW / g++
g++ -std=c++17 -O2 gui.cpp -o sudoku_gui.exe -mwindows -lgdi32

# MSVC (Developer Command Prompt)
cl /EHsc /std:c++17 /O2 gui.cpp user32.lib gdi32.lib /link /subsystem:windows
```

Then run `sudoku_gui.exe`.

> Each file builds on its own. If you add both to one IDE project, that is fine too: `main.cpp` and `gui.cpp` do not clash.

## GUI controls

| Action | How |
|---|---|
| Select a cell | Click it, or use the arrow keys |
| Enter a clue | Type `1`-`9` (top row or numpad) |
| Clear a cell | `0`, `Delete` or `Backspace` |
| Solve | `Enter` or the **Solve** button |
| Go back to your own clues | **Reset** |
| Empty the board | **Clear all** |
| Load a sample puzzle | **Sample** (cycles through Easy, Very hard, Slow for brute force) |
| Paste a puzzle | `Ctrl+V` with 81 cells on the clipboard |

Colours: black digits are your clues, **blue** digits were filled in by the solver, and a **red** cell means that clue clashes with another one. Editing the board after solving takes you back to your clues.

To keep the window responsive, the GUI stops a search after 2,000,000 placements and says so. No valid puzzle in the samples comes anywhere near that limit.

## Puzzle format

Used for the console version's file loading and for pasting into the GUI: 81 cells, normally 9 lines of 9 characters. Whitespace is ignored.

- `1`-`9` are clues
- `0`, `.` or `_` are empty cells

```
530070000
600195000
098000060
800060003
400803001
700020006
060000280
000419005
000080079
```

## Example output (console)

```
Puzzle (30 clues):
  +-------+-------+-------+
  | 5 3 . | . 7 . | . . . |
  | 6 . . | 1 9 5 | . . . |
  ...

Solution:
  +-------+-------+-------+
  | 5 3 4 | 6 7 8 | 9 1 2 |
  | 6 7 2 | 1 9 5 | 3 4 8 |
  ...

Solved in 0.03 ms  (51 placements, 0 backtracks)
```

## Notes

- `gui.cpp` contains its own copy of the solving code (`isSafe`, `solve`) so that it compiles on its own. The algorithm is identical to `main.cpp`.
- The GUI is Windows-only because it uses the Win32 API. The console version runs everywhere.

## Possible extensions

- Detect puzzles with **multiple solutions** by counting solutions up to 2
- A puzzle generator with a difficulty setting
- Step-by-step mode that shows each placement and backtrack
- A cross-platform GUI (Qt or SFML)
