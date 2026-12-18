/*
 * CodeAlpha C++ Programming Internship - Task 3: Sudoku Solver (GUI version)
 *
 * A graphical Sudoku solver for Windows. It uses only the plain Win32 API that
 * ships with Windows, so there is nothing extra to install.
 *
 *   - Click a cell, then type 1-9 to enter a clue (0 / Delete / Backspace clears it)
 *   - Arrow keys move the selection;  Enter or the Solve button solves the puzzle
 *   - Ctrl+V pastes a puzzle from the clipboard (81 cells: 1-9, and 0 . _ for empty)
 *   - Clues that break a Sudoku rule are shown in red as you type
 *   - Digits found by the solver are drawn in blue so you can tell them apart
 *
 * The solving code (isSafe / solve) is the same recursive backtracking algorithm
 * as main.cpp. It is copied here so that gui.cpp builds on its own.
 *
 * Build (MinGW / g++):  g++ -std=c++17 -O2 gui.cpp -o sudoku_gui.exe -mwindows -lgdi32
 * Build (MSVC):         cl /EHsc /std:c++17 /O2 gui.cpp user32.lib gdi32.lib /link /subsystem:windows
 */

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <array>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

namespace {

// ============================================================================
//  Solver core (same algorithm as main.cpp)
// ============================================================================

constexpr int N = 9;    // board size
constexpr int BOX = 3;  // box size
using Grid = std::array<std::array<int, N>, N>;

struct Stats {
    long long placements = 0;  // digits tried on the board
    long long backtracks = 0;  // placements that had to be undone
    long long limit = 0;       // stop after this many placements (0 = no limit)
    bool aborted = false;      // true if the limit was hit
};

// Can `num` be placed at (row, col) without breaking a Sudoku rule?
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

// The empty cell with the fewest valid candidates; false if the grid is full.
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
                if (count <= 1) return true;
            }
        }
    }
    return bestCount <= N;
}

// Recursive backtracking solver. Fills `g` in place; returns true if solved.
bool solve(Grid& g, Stats& stats) {
    int row = 0, col = 0;
    if (!findBestEmptyCell(g, row, col)) return true;  // no empty cell: solved

    for (int num = 1; num <= N; ++num) {
        if (!isSafe(g, row, col, num)) continue;  // rules checked BEFORE placing
        g[row][col] = num;                        // place
        ++stats.placements;
        if (stats.limit > 0 && stats.placements > stats.limit) {
            stats.aborted = true;  // keeps the window responsive on hopeless puzzles
            return false;
        }
        if (solve(g, stats)) return true;  // recurse
        if (stats.aborted) return false;
        g[row][col] = 0;  // undo (backtrack)
        ++stats.backtracks;
    }
    return false;
}

// Does the digit at (r, c) clash with another copy of itself in its row, column or box?
bool hasConflict(const Grid& g, int r, int c) {
    int v = g[r][c];
    if (v == 0) return false;
    for (int i = 0; i < N; ++i) {
        if (i != c && g[r][i] == v) return true;
        if (i != r && g[i][c] == v) return true;
    }
    int boxRow = r - r % BOX;
    int boxCol = c - c % BOX;
    for (int rr = boxRow; rr < boxRow + BOX; ++rr)
        for (int cc = boxCol; cc < boxCol + BOX; ++cc)
            if ((rr != r || cc != c) && g[rr][cc] == v) return true;
    return false;
}

// Describes the first conflicting clue (reading order); returns false if there is none.
bool firstConflict(const Grid& g, std::string& msg) {
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (hasConflict(g, r, c)) {
                msg = "digit " + std::to_string(g[r][c]) + " at row " + std::to_string(r + 1) +
                      ", column " + std::to_string(c + 1) +
                      " clashes with another " + std::to_string(g[r][c]) +
                      " in its row, column or box.";
                return true;
            }
    return false;
}

// 1-9 are clues; 0 . _ are empty; whitespace is ignored. Anything else is an error.
bool parseCells(const std::string& text, std::vector<int>& cells, std::string& err) {
    cells.clear();
    for (unsigned char ch : text) {
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') continue;
        if (ch >= '1' && ch <= '9') cells.push_back(ch - '0');
        else if (ch == '0' || ch == '.' || ch == '_') cells.push_back(0);
        else {
            err = std::string("unexpected character '") + static_cast<char>(ch) + "'.";
            return false;
        }
    }
    return true;
}

Grid gridFromString(const char* s) {
    std::vector<int> cells;
    std::string err;
    parseCells(s, cells, err);
    Grid g{};
    for (int i = 0; i < N * N && i < static_cast<int>(cells.size()); ++i) g[i / N][i % N] = cells[i];
    return g;
}

int countClues(const Grid& g) {
    int n = 0;
    for (const auto& row : g)
        for (int v : row)
            if (v != 0) ++n;
    return n;
}

// ============================================================================
//  Application state
// ============================================================================

constexpr int CELL = 54;                // cell size in pixels
constexpr int BOARD = CELL * N;         // board size in pixels
constexpr int LEFT = 30;                // board position
constexpr int TOP = 64;
constexpr int CLIENT_W = LEFT * 2 + BOARD;
constexpr int STATUS_Y = TOP + BOARD + 10;
constexpr int BUTTON_Y = STATUS_Y + 54;
constexpr int BUTTON_H = 36;
constexpr int HELP_Y = BUTTON_Y + BUTTON_H + 10;
constexpr int CLIENT_H = HELP_Y + 28;
constexpr long long STEP_LIMIT = 2000000;  // give up after this many placements

enum { ID_SOLVE = 101, ID_RESET = 102, ID_CLEAR = 103, ID_SAMPLE = 104 };

const char* SAMPLE_NAMES[] = {"Easy", "Very hard (Arto Inkala)", "Slow for brute force"};
const char* SAMPLE_DATA[] = {
    "530070000600195000098000060800060003400803001700020006060000280000419005000080079",
    "800000000003600000070090200050007000000045700000100030001000068008500010090000400",
    "000000000000003085001020000000507000004000100090000000500000073002010000000040009",
};

const COLORREF COL_BG = RGB(248, 249, 251);
const COLORREF COL_TEXT = RGB(25, 25, 30);
const COLORREF COL_CLUE_BAD = RGB(205, 30, 30);
const COLORREF COL_SOLVED = RGB(30, 90, 210);
const COLORREF COL_INFO = RGB(90, 95, 105);
const COLORREF COL_GOOD = RGB(25, 135, 70);
const COLORREF COL_ERROR = RGB(205, 30, 30);

struct App {
    Grid puzzle{};  // the clues the user typed
    Grid shown{};   // the puzzle, or its solution after Solve
    bool solved = false;
    int selRow = 0, selCol = 0;
    std::string status = "Click a cell and type 1-9. Press Solve when you are ready.";
    COLORREF statusColor = COL_INFO;
    int nextSample = 0;
    HFONT fontDigit = nullptr, fontTitle = nullptr, fontUi = nullptr;
};
App app;

void setStatus(const std::string& text, COLORREF color) {
    app.status = text;
    app.statusColor = color;
}

// ============================================================================
//  Actions
// ============================================================================

void setCell(int r, int c, int v) {
    app.solved = false;  // editing always goes back to the user's own clues
    app.puzzle[r][c] = v;
    app.shown = app.puzzle;
    std::string msg;
    if (v != 0 && hasConflict(app.puzzle, r, c))
        setStatus("Digit " + std::to_string(v) + " clashes with another " + std::to_string(v) +
                      " in its row, column or box.",
                  COL_ERROR);
    else if (firstConflict(app.puzzle, msg))
        setStatus("Invalid puzzle: " + msg, COL_ERROR);
    else
        setStatus("Enter your clues, then press Solve.", COL_INFO);
}

void doSolve() {
    if (app.solved) {
        setStatus("Already solved. Press Reset to go back to your clues.", COL_INFO);
        return;
    }
    std::string msg;
    if (firstConflict(app.puzzle, msg)) {
        setStatus("Invalid puzzle: " + msg, COL_ERROR);
        return;
    }
    Grid g = app.puzzle;
    Stats stats;
    stats.limit = STEP_LIMIT;
    auto start = std::chrono::steady_clock::now();
    bool ok = solve(g, stats);
    std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start;

    if (stats.aborted) {
        setStatus("Gave up after 2,000,000 steps. This puzzle is extremely hard or has no solution.",
                  COL_ERROR);
    } else if (!ok) {
        setStatus("No solution exists for this puzzle.", COL_ERROR);
    } else {
        app.shown = g;
        app.solved = true;
        char buf[200];
        std::snprintf(buf, sizeof buf,
                      "Solved in %.2f ms (%lld placements, %lld backtracks). Blue digits were filled in by the solver.",
                      elapsed.count(), stats.placements, stats.backtracks);
        setStatus(buf, COL_GOOD);
    }
}

void doReset() {
    app.solved = false;
    app.shown = app.puzzle;
    setStatus("Back to your clues.", COL_INFO);
}

void doClearAll() {
    app.puzzle = Grid{};
    app.shown = Grid{};
    app.solved = false;
    setStatus("Board cleared. Click a cell and type 1-9.", COL_INFO);
}

void doSample() {
    int i = app.nextSample;
    app.nextSample = (app.nextSample + 1) % 3;
    app.puzzle = gridFromString(SAMPLE_DATA[i]);
    app.shown = app.puzzle;
    app.solved = false;
    setStatus(std::string("Loaded sample: ") + SAMPLE_NAMES[i] + " (" +
                  std::to_string(countClues(app.puzzle)) + " clues). Press Solve.",
              COL_INFO);
}

void doPaste(HWND hwnd) {
    if (!OpenClipboard(hwnd)) return;
    std::string text;
    HANDLE h = GetClipboardData(CF_TEXT);
    if (h) {
        const char* p = static_cast<const char*>(GlobalLock(h));
        if (p) {
            text = p;
            GlobalUnlock(h);
        }
    }
    CloseClipboard();

    std::vector<int> cells;
    std::string err;
    if (!parseCells(text, cells, err)) {
        setStatus("Paste failed: " + err + " Use 1-9 for clues and 0 or . for empty cells.", COL_ERROR);
    } else if (cells.size() != static_cast<size_t>(N * N)) {
        setStatus("Paste failed: expected 81 cells but the clipboard has " + std::to_string(cells.size()) + ".",
                  COL_ERROR);
    } else {
        for (int i = 0; i < N * N; ++i) app.puzzle[i / N][i % N] = cells[i];
        app.shown = app.puzzle;
        app.solved = false;
        std::string msg;
        if (firstConflict(app.puzzle, msg)) setStatus("Pasted, but the puzzle is invalid: " + msg, COL_ERROR);
        else setStatus("Pasted a puzzle with " + std::to_string(countClues(app.puzzle)) + " clues. Press Solve.", COL_INFO);
    }
}

// ============================================================================
//  Drawing (double-buffered, so there is no flicker)
// ============================================================================

void drawText(HDC hdc, const char* text, RECT rc, UINT flags, HFONT font, COLORREF color) {
    SelectObject(hdc, font);
    SetTextColor(hdc, color);
    DrawTextA(hdc, text, -1, &rc, flags);
}

void paint(HDC hdc, int width, int height) {
    SetBkMode(hdc, TRANSPARENT);

    HBRUSH bg = CreateSolidBrush(COL_BG);
    RECT full = {0, 0, width, height};
    FillRect(hdc, &full, bg);
    DeleteObject(bg);

    RECT title = {0, 14, width, 54};
    drawText(hdc, "Sudoku Solver", title, DT_CENTER | DT_VCENTER | DT_SINGLELINE, app.fontTitle, COL_TEXT);

    // Cells: background colour first, then the digit.
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            RECT cell = {LEFT + c * CELL, TOP + r * CELL, LEFT + (c + 1) * CELL, TOP + (r + 1) * CELL};
            bool selected = (r == app.selRow && c == app.selCol);
            bool bad = !app.solved && hasConflict(app.puzzle, r, c);
            COLORREF fill = ((r / BOX + c / BOX) % 2) ? RGB(236, 240, 246) : RGB(255, 255, 255);
            if (bad) fill = RGB(255, 222, 222);
            if (selected) fill = RGB(186, 217, 255);
            HBRUSH b = CreateSolidBrush(fill);
            FillRect(hdc, &cell, b);
            DeleteObject(b);

            int v = app.shown[r][c];
            if (v != 0) {
                char s[2] = {static_cast<char>('0' + v), 0};
                COLORREF color = COL_TEXT;
                if (app.solved && app.puzzle[r][c] == 0) color = COL_SOLVED;
                else if (bad) color = COL_CLUE_BAD;
                drawText(hdc, s, cell, DT_CENTER | DT_VCENTER | DT_SINGLELINE, app.fontDigit, color);
            }
        }
    }

    // Grid lines: thin between cells, thick between 3x3 boxes.
    HPEN thin = CreatePen(PS_SOLID, 1, RGB(170, 175, 185));
    HPEN thick = CreatePen(PS_SOLID, 3, RGB(30, 32, 40));
    HGDIOBJ oldPen = SelectObject(hdc, thin);
    for (int i = 0; i <= N; ++i) {
        if (i % BOX == 0) continue;
        MoveToEx(hdc, LEFT + i * CELL, TOP, nullptr);
        LineTo(hdc, LEFT + i * CELL, TOP + BOARD);
        MoveToEx(hdc, LEFT, TOP + i * CELL, nullptr);
        LineTo(hdc, LEFT + BOARD, TOP + i * CELL);
    }
    SelectObject(hdc, thick);
    for (int i = 0; i <= N; i += BOX) {
        MoveToEx(hdc, LEFT + i * CELL, TOP - 1, nullptr);
        LineTo(hdc, LEFT + i * CELL, TOP + BOARD + 2);
        MoveToEx(hdc, LEFT - 1, TOP + i * CELL, nullptr);
        LineTo(hdc, LEFT + BOARD + 2, TOP + i * CELL);
    }
    SelectObject(hdc, oldPen);
    DeleteObject(thin);
    DeleteObject(thick);

    RECT status = {LEFT, STATUS_Y, width - LEFT, STATUS_Y + 48};
    drawText(hdc, app.status.c_str(), status, DT_CENTER | DT_VCENTER | DT_WORDBREAK, app.fontUi,
             app.statusColor);

    RECT help = {0, HELP_Y, width, HELP_Y + 22};
    drawText(hdc, "Arrows: move  |  1-9: enter  |  0 / Del: clear  |  Enter: solve  |  Ctrl+V: paste puzzle",
             help, DT_CENTER | DT_VCENTER | DT_SINGLELINE, app.fontUi, COL_INFO);
}

// ============================================================================
//  Window procedure
// ============================================================================

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE: {
            app.fontDigit = CreateFontA(-32, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, ANSI_CHARSET,
                                        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            app.fontTitle = CreateFontA(-30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET,
                                        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            app.fontUi = CreateFontA(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET,
                                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                     DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            const char* labels[] = {"Solve", "Reset", "Clear all", "Sample"};
            const int ids[] = {ID_SOLVE, ID_RESET, ID_CLEAR, ID_SAMPLE};
            const int bw = 120, gap = 12;
            int x = (CLIENT_W - (4 * bw + 3 * gap)) / 2;
            HINSTANCE inst = reinterpret_cast<LPCREATESTRUCTA>(lp)->hInstance;
            for (int i = 0; i < 4; ++i) {
                HWND b = CreateWindowExA(0, "BUTTON", labels[i], WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         x + i * (bw + gap), BUTTON_Y, bw, BUTTON_H, hwnd,
                                         reinterpret_cast<HMENU>(static_cast<INT_PTR>(ids[i])), inst, nullptr);
                SendMessageA(b, WM_SETFONT, reinterpret_cast<WPARAM>(app.fontUi), TRUE);
            }
            return 0;
        }

        case WM_COMMAND:
            if (HIWORD(wp) == BN_CLICKED) {
                switch (LOWORD(wp)) {
                    case ID_SOLVE:  doSolve(); break;
                    case ID_RESET:  doReset(); break;
                    case ID_CLEAR:  doClearAll(); break;
                    case ID_SAMPLE: doSample(); break;
                }
                SetFocus(hwnd);  // give the keyboard back to the board
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;

        case WM_LBUTTONDOWN: {
            int x = LOWORD(lp), y = HIWORD(lp);
            if (x >= LEFT && x < LEFT + BOARD && y >= TOP && y < TOP + BOARD) {
                app.selCol = (x - LEFT) / CELL;
                app.selRow = (y - TOP) / CELL;
            }
            SetFocus(hwnd);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_KEYDOWN: {
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            int key = static_cast<int>(wp);
            if (key == VK_LEFT && app.selCol > 0) --app.selCol;
            else if (key == VK_RIGHT && app.selCol < N - 1) ++app.selCol;
            else if (key == VK_UP && app.selRow > 0) --app.selRow;
            else if (key == VK_DOWN && app.selRow < N - 1) ++app.selRow;
            else if (key >= '1' && key <= '9') setCell(app.selRow, app.selCol, key - '0');
            else if (key >= VK_NUMPAD1 && key <= VK_NUMPAD9) setCell(app.selRow, app.selCol, key - VK_NUMPAD0);
            else if (key == '0' || key == VK_NUMPAD0 || key == VK_BACK || key == VK_DELETE)
                setCell(app.selRow, app.selCol, 0);
            else if (key == 'V' && ctrl) doPaste(hwnd);
            else if (key == VK_RETURN) doSolve();
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;  // everything is painted in WM_PAINT

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);
            HDC mem = CreateCompatibleDC(hdc);
            HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
            HGDIOBJ old = SelectObject(mem, bmp);
            paint(mem, rc.right, rc.bottom);
            BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
            SelectObject(mem, old);
            DeleteObject(bmp);
            DeleteDC(mem);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            DeleteObject(app.fontDigit);
            DeleteObject(app.fontTitle);
            DeleteObject(app.fontUi);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

}  // namespace

// ============================================================================
//  Entry point
// ============================================================================

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int showCmd) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconA(nullptr, IDI_APPLICATION);
    wc.lpszClassName = "CodeAlphaSudokuWindow";
    if (!RegisterClassA(&wc)) return 1;

    // Fixed-size window (no resize / maximise); the client area is exactly CLIENT_W x CLIENT_H.
    DWORD style = (WS_OVERLAPPEDWINDOW & ~(WS_THICKFRAME | WS_MAXIMIZEBOX)) | WS_CLIPCHILDREN;
    RECT rc = {0, 0, CLIENT_W, CLIENT_H};
    AdjustWindowRect(&rc, style, FALSE);

    HWND hwnd = CreateWindowExA(0, wc.lpszClassName, "Sudoku Solver - CodeAlpha C++ Internship", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                nullptr, nullptr, inst, nullptr);
    if (!hwnd) return 1;

    ShowWindow(hwnd, showCmd);
    UpdateWindow(hwnd);
    SetFocus(hwnd);

    MSG m;
    while (GetMessageA(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageA(&m);
    }
    return static_cast<int>(m.wParam);
}
