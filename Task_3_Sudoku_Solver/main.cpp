/*
 * CodeAlpha C++ Programming Internship - Task 3: Sudoku Solver
 *
 * How it works
 *   - The board is a 9x9 2D array (std::array of std::array); 0 means "empty".
 *   - isSafe() checks the three Sudoku rules (row, column, 3x3 box) before
 *     a number is placed.
 *   - solve() is a recursive backtracking algorithm: pick an empty cell, try
 *     every number 1-9 that is safe, recurse; if the recursion fails, undo the
 *     placement (backtrack) and try the next number.
 *   - Improvement over the plain version: instead of always taking the first
 *     empty cell, solve() takes the empty cell with the FEWEST valid candidates.
 *     It is still backtracking, but far fewer dead ends are explored, so even
 *     puzzles that are brutal for brute force solve in milliseconds.
 *   - The given clues are validated first, so a puzzle that already breaks the
 *     rules is reported as invalid rather than just "no solution".
 *
 * Ways to give a puzzle
 *   1. Type it in row by row     2. Load it from a text file
 *   3. Pick a built-in sample    4. ./sudoku puzzle.txt  (solve directly)
 *
 * Build:  g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o sudoku
 *
 * A graphical (Windows) version of this solver is in gui.cpp.
 */

#include <array>
#include <cctype>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

constexpr int N = 9;    // board size
constexpr int BOX = 3;  // box size
using Grid = std::array<std::array<int, N>, N>;

struct Stats {
    long long placements = 0;  // digits tried on the board
    long long backtracks = 0;  // placements that had to be undone
};

struct InputClosed {};  // thrown when stdin ends (Ctrl+D / Ctrl+Z)

// ============================================================================
//  Core algorithm
// ============================================================================

// Can `num` be placed at (row, col) without breaking a Sudoku rule?
// The cell itself is expected to be empty (0).
bool isSafe(const Grid& g, int row, int col, int num) {
    for (int i = 0; i < N; ++i) {
        if (g[row][i] == num) return false;  // same row
        if (g[i][col] == num) return false;  // same column
    }
    int boxRow = row - row % BOX;
    int boxCol = col - col % BOX;
    for (int r = 0; r < BOX; ++r)
        for (int c = 0; c < BOX; ++c)
            if (g[boxRow + r][boxCol + c] == num) return false;  // same 3x3 box
    return true;
}

// Finds the empty cell with the fewest valid candidates.
// Returns false when there are no empty cells left (puzzle is complete).
bool findBestEmptyCell(const Grid& g, int& bestRow, int& bestCol) {
    int bestCount = N + 1;
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            if (g[r][c] != 0) continue;
            int count = 0;
            for (int num = 1; num <= N; ++num)
                if (isSafe(g, r, c, num)) ++count;
            if (count < bestCount) {
                bestCount = count;
                bestRow = r;
                bestCol = c;
                if (count <= 1) return true;  // dead end or forced move: take it now
            }
        }
    }
    return bestCount <= N;
}

// Recursive backtracking solver. Fills the grid in place; returns true if solved.
bool solve(Grid& g, Stats& stats) {
    int row = 0, col = 0;
    if (!findBestEmptyCell(g, row, col)) return true;  // no empty cell: solved

    for (int num = 1; num <= N; ++num) {
        if (!isSafe(g, row, col, num)) continue;  // rules checked BEFORE placing
        g[row][col] = num;                        // place
        ++stats.placements;
        if (solve(g, stats)) return true;         // recurse
        g[row][col] = 0;                          // undo (backtrack)
        ++stats.backtracks;
    }
    return false;  // nothing fits here: caller must change an earlier choice
}

// Checks that the starting clues don't already break a rule.
bool cluesAreConsistent(Grid g, std::string& err) {
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            int v = g[r][c];
            if (v == 0) continue;
            g[r][c] = 0;  // temporarily lift the digit and see if it still fits
            bool ok = isSafe(g, r, c, v);
            g[r][c] = v;
            if (!ok) {
                err = "digit " + std::to_string(v) + " at row " + std::to_string(r + 1) +
                      ", column " + std::to_string(c + 1) +
                      " conflicts with another " + std::to_string(v) +
                      " in its row, column or box.";
                return false;
            }
        }
    }
    return true;
}

// ============================================================================
//  Display
// ============================================================================

void printGrid(const Grid& g) {
    const std::string border = "  +-------+-------+-------+\n";
    for (int r = 0; r < N; ++r) {
        if (r % BOX == 0) std::cout << border;
        std::cout << "  |";
        for (int c = 0; c < N; ++c) {
            std::cout << ' ' << (g[r][c] ? static_cast<char>('0' + g[r][c]) : '.');
            if (c % BOX == BOX - 1) std::cout << " |";
        }
        std::cout << '\n';
    }
    std::cout << border;
}

int countClues(const Grid& g) {
    int n = 0;
    for (const auto& row : g)
        for (int v : row)
            if (v != 0) ++n;
    return n;
}

// ============================================================================
//  Input
// ============================================================================

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) throw InputClosed{};
    return s;
}

int readChoice(const std::string& prompt, int lo, int hi) {
    while (true) {
        std::string s = readLine(prompt);
        try {
            size_t pos = 0;
            int v = std::stoi(s, &pos);
            while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) ++pos;
            if (pos == s.size() && v >= lo && v <= hi) return v;
        } catch (const std::exception&) {
        }
        std::cout << "  Please enter a number between " << lo << " and " << hi << ".\n";
    }
}

// Turns text into cell values. 1-9 are clues; 0 . _ are empty; whitespace is ignored.
bool parseCells(const std::string& text, std::vector<int>& cells, std::string& err) {
    cells.clear();
    for (unsigned char ch : text) {
        if (std::isspace(ch)) continue;
        if (ch >= '1' && ch <= '9') cells.push_back(ch - '0');
        else if (ch == '0' || ch == '.' || ch == '_') cells.push_back(0);
        else {
            err = std::string("unexpected character '") + static_cast<char>(ch) +
                  "'. Use digits 1-9, and 0 or . for empty cells.";
            return false;
        }
    }
    return true;
}

Grid enterPuzzle() {
    std::cout << "\nEnter the puzzle one row at a time: 9 cells per row, using 0 or . for empty.\n"
                 "Example row:  53..7....\n";
    Grid g{};
    for (int r = 0; r < N; ++r) {
        while (true) {
            std::vector<int> cells;
            std::string err;
            std::string line = readLine("  Row " + std::to_string(r + 1) + ": ");
            if (!parseCells(line, cells, err)) {
                std::cout << "  Error: " << err << "\n";
            } else if (cells.size() != static_cast<size_t>(N)) {
                std::cout << "  Error: expected 9 cells but got " << cells.size() << ".\n";
            } else {
                for (int c = 0; c < N; ++c) g[r][c] = cells[c];
                break;
            }
        }
    }
    return g;
}

bool loadFromFile(const std::string& path, Grid& g, std::string& err) {
    std::ifstream in(path);
    if (!in) {
        err = "could not open '" + path + "'.";
        return false;
    }
    std::stringstream buf;
    buf << in.rdbuf();
    std::vector<int> cells;
    if (!parseCells(buf.str(), cells, err)) return false;
    if (cells.size() != static_cast<size_t>(N * N)) {
        err = "expected 81 cells but found " + std::to_string(cells.size()) + ".";
        return false;
    }
    for (int i = 0; i < N * N; ++i) g[i / N][i % N] = cells[i];
    return true;
}

Grid samplePuzzle(int which) {
    static const char* samples[] = {
        // Easy (the classic example from Wikipedia)
        "530070000600195000098000060800060003400803001700020006060000280000419005000080079",
        // Very hard (Arto Inkala's puzzle)
        "800000000003600000070090200050007000000045700000100030001000068008500010090000400",
        // Built to be slow for plain brute force
        "000000000000003085001020000000507000004000100090000000500000073002010000000040009",
    };
    std::vector<int> cells;
    std::string err;
    parseCells(samples[which], cells, err);
    Grid g{};
    for (int i = 0; i < N * N; ++i) g[i / N][i % N] = cells[i];
    return g;
}

// ============================================================================
//  Solve + report
// ============================================================================

bool solveAndShow(const Grid& puzzle) {
    std::cout << "\nPuzzle (" << countClues(puzzle) << " clues):\n";
    printGrid(puzzle);

    std::string err;
    if (!cluesAreConsistent(puzzle, err)) {
        std::cout << "\nInvalid puzzle: " << err << "\n";
        return false;
    }

    Grid g = puzzle;
    Stats stats;
    auto start = std::chrono::steady_clock::now();
    bool solved = solve(g, stats);
    std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start;

    if (!solved) {
        std::cout << "\nNo solution exists for this puzzle (checked in " << std::fixed
                  << std::setprecision(2) << elapsed.count() << " ms).\n";
        return false;
    }
    std::cout << "\nSolution:\n";
    printGrid(g);
    std::cout << "\nSolved in " << std::fixed << std::setprecision(2) << elapsed.count() << " ms  ("
              << stats.placements << " placements, " << stats.backtracks << " backtracks)\n";
    return true;
}

void printMenu() {
    std::cout << "\n=========== Sudoku Solver ===========\n"
                 "  1. Enter a puzzle manually\n"
                 "  2. Load a puzzle from a file\n"
                 "  3. Use a sample puzzle\n"
                 "  0. Exit\n"
                 "=====================================\n";
}

void runMenu() {
    while (true) {
        printMenu();
        int choice = readChoice("Choose an option: ", 0, 3);
        Grid puzzle{};
        if (choice == 0) return;
        if (choice == 1) {
            puzzle = enterPuzzle();
        } else if (choice == 2) {
            std::string path = readLine("  File path: ");
            std::string err;
            if (!loadFromFile(path, puzzle, err)) {
                std::cout << "  Error: " << err << "\n";
                continue;
            }
        } else {
            std::cout << "  1. Easy\n  2. Very hard (Arto Inkala)\n  3. Slow for brute force\n";
            puzzle = samplePuzzle(readChoice("  Pick a sample: ", 1, 3) - 1);
        }
        solveAndShow(puzzle);
    }
}

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Usage: " << argv[0] << " [puzzle_file]\n";
        return 2;
    }
    if (argc == 2) {  // non-interactive: solve the file and exit
        Grid puzzle{};
        std::string err;
        if (!loadFromFile(argv[1], puzzle, err)) {
            std::cerr << "Error: " << err << "\n";
            return 2;
        }
        return solveAndShow(puzzle) ? 0 : 1;
    }
    try {
        runMenu();
    } catch (const InputClosed&) {
        std::cout << "\nInput closed.\n";
    }
    std::cout << "Goodbye!\n";
    return 0;
}
