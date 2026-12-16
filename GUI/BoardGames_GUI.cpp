#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#pragma comment(lib, "comctl32.lib")

// Framework core header (kept untouched per Open/Closed Principle)
#include "BoardGame_Framework.h"

// Individual Games (1..8)
#include "SUS_XO.h"
#include "FourInARow.h"
#include "Tic_Tac_5x5.h"
#include "Word_Tic_Tac.h"
#include "MisereXO_Game.h"
#include "DiamondXO_Game.h"
#include "FourByFourXO_Game.h"
#include "PyramidXO_Game.h"

// Group Games (9..11; no Smart AI classes in our codebase)
#include "NumericalXO_Game.h"
#include "InfinityXO_Game.h"
#include "MemoryXO_Game.h"

// ============================================================================
// Control IDs, Timer IDs, Palette Constants, and Configuration
// ============================================================================

// Control identifiers for top bar, per-game inputs, AI speed presets/slider, Help, End, and cells
enum ControlID {
    ID_COMBO_GAME = 10,
    ID_COMBO_P1_TYPE = 11,
    ID_COMBO_P2_TYPE = 12,
    ID_BTN_START = 13,
    ID_BTN_RESTART = 14,
    ID_EDIT_WORD_CHAR = 15,
    ID_COMBO_NUM_CHOICE = 16,
    ID_BTN_HELP = 17,
    ID_SLIDER_AI_SPEED = 18,
    ID_BTN_END = 19,
    ID_BTN_SPEED_SLOW = 20,
    ID_BTN_SPEED_NORMAL = 21,
    ID_BTN_SPEED_FAST = 22,
    ID_GRID_BASE = 1000 // Cell (r, c) maps to ID_GRID_BASE + (r * MAX_COLS + c)
};

// Subclass identifier for forwarding keyboard events from child controls to the main window
static constexpr UINT_PTR KEY_FORWARD_SUBCLASS_ID = 7001;

// Timer ID used to step AI vs AI turns incrementally on the UI thread
enum TimerID {
    TIMER_AI_TURN = 1
};

// Game indices matching the dropdown order
enum GameID {
    GAME_SUS = 0,          // 1. SUS (3x3)
    GAME_FOUR_IN_A_ROW = 1,// 2. Four-in-a-row (6x7)
    GAME_5X5 = 2,          // 3. 5x5 Tic-Tac-Toe (5x5)
    GAME_WORD = 3,         // 4. Word Tic-Tac-Toe (3x3)
    GAME_MISERE = 4,       // 5. Misere Tic-Tac-Toe (3x3)
    GAME_DIAMOND = 5,      // 6. Diamond Tic-Tac-Toe (5x5 Diamond)
    GAME_4X4 = 6,          // 7. 4x4 Sliding Tic-Tac-Toe (4x4)
    GAME_PYRAMID = 7,      // 8. Pyramid Tic-Tac-Toe (3x5 Pyramid)
    GAME_NUMERICAL = 8,    // 9. Numerical Tic-Tac-Toe (3x3 - no Smart AI)
    GAME_INFINITY = 9,     // 10. Infinity Tic-Tac-Toe (3x3 - no Smart AI)
    GAME_MEMORY = 10       // 11. Memory Tic-Tac-Toe (3x3 - no Smart AI)
};

static constexpr int MAX_ROWS = 6;
static constexpr int MAX_COLS = 7;
static constexpr int MIN_AI_SPEED_STEP = 1;  // Slowest AI step (highest delay)
static constexpr int MAX_AI_SPEED_STEP = 10; // Fastest AI step (lowest delay)
static constexpr int DEFAULT_AI_SPEED_STEP = 5;
static constexpr int SPEED_PRESET_SLOW = 2;
static constexpr int SPEED_PRESET_NORMAL = 5;
static constexpr int SPEED_PRESET_FAST = 9;
static constexpr int MAX_AI_STEPS_GUARD = 200;

// Native Win32 GDI color palette (dark theme with crisp white slider and polished buttons)
static constexpr COLORREF CLR_BG_DARK        = RGB(13, 17, 27);   // Main window background
static constexpr COLORREF CLR_PANEL_BG       = RGB(22, 28, 44);   // Top control panel background
static constexpr COLORREF CLR_PANEL_BORDER   = RGB(64, 90, 138);  // Panel border color
static constexpr COLORREF CLR_TEXT_LIGHT     = RGB(248, 250, 252);// Primary light text
static constexpr COLORREF CLR_TEXT_MUTED     = RGB(165, 180, 204);// Secondary / inactive label text
static constexpr COLORREF CLR_WHITE_BRIGHT   = RGB(255, 255, 255);// High-contrast white for slider
static constexpr COLORREF CLR_SLIDER_TRACK   = RGB(226, 232, 240);// Bright track line for slider visibility
static constexpr COLORREF CLR_ACCENT_START   = RGB(20, 212, 146); // Start button fill
static constexpr COLORREF CLR_ACCENT_RESTART = RGB(245, 176, 39); // Restart button fill
static constexpr COLORREF CLR_ACCENT_END     = RGB(244, 114, 114);// End button fill
static constexpr COLORREF CLR_ACCENT_HELP    = RGB(96, 182, 247); // Help button fill
static constexpr COLORREF CLR_PRESET_ACTIVE  = RGB(255, 255, 255);// Active speed preset fill
static constexpr COLORREF CLR_PRESET_IDLE    = RGB(32, 42, 66);   // Inactive speed preset fill
static constexpr COLORREF CLR_CELL_EMPTY     = RGB(25, 33, 52);   // Default empty cell fill
static constexpr COLORREF CLR_CELL_SELECTED  = RGB(32, 58, 108);  // Selected 4x4 piece fill
static constexpr COLORREF CLR_CELL_VALID_DST = RGB(20, 62, 68);   // Valid 4x4 adjacent move fill
static constexpr COLORREF CLR_CELL_LAST_MOVE = RGB(44, 48, 86);   // Last move highlight fill
static constexpr COLORREF CLR_CELL_CUR_CELL  = RGB(34, 48, 82);   // Keyboard target cell in Word/Numerical
static constexpr COLORREF CLR_CELL_BORDER    = RGB(74, 102, 152); // Default cell border
static constexpr COLORREF CLR_BORDER_LAST    = RGB(250, 204, 21); // Gold border for last move
static constexpr COLORREF CLR_BORDER_VALID   = RGB(52, 211, 153); // Mint border for valid 4x4 move
static constexpr COLORREF CLR_BORDER_CUR_CELL= RGB(56, 189, 248); // Sky border for keyboard target cursor
static constexpr COLORREF CLR_NEON_X_CYAN    = RGB(0, 235, 255);  // Bright cyan for X / S / Odd
static constexpr COLORREF CLR_NEON_O_PINK    = RGB(255, 56, 168); // Bright pink for O / U / Even
static constexpr COLORREF CLR_NEON_HIDDEN    = RGB(184, 118, 255);// Bright violet for Memory '*'
static constexpr COLORREF CLR_WORD_LETTER    = RGB(125, 211, 252);// Distinct letter tint for Word game

// ============================================================================
// Global State
// ============================================================================

HWND g_hWnd = nullptr;
HWND g_lblGame = nullptr;
HWND g_comboGame = nullptr;
HWND g_lblP1 = nullptr;
HWND g_comboP1Type = nullptr;
HWND g_lblP2 = nullptr;
HWND g_comboP2Type = nullptr;
HWND g_btnStart = nullptr;
HWND g_btnRestart = nullptr;
HWND g_btnEnd = nullptr;
HWND g_btnHelp = nullptr;
HWND g_lblSpeed = nullptr;
HWND g_sliderSpeed = nullptr;
HWND g_btnSpeedSlow = nullptr;
HWND g_btnSpeedNormal = nullptr;
HWND g_btnSpeedFast = nullptr;
HWND g_statusText = nullptr;
HWND g_extraLabel = nullptr;
HWND g_editWordChar = nullptr;
HWND g_comboNumChoice = nullptr;

// 2D grid of cell button handles
std::vector<std::vector<HWND>> g_cells;

// Native GDI brushes and fonts
HBRUSH g_hbrBgDark = nullptr;
HBRUSH g_hbrPanelBg = nullptr;
HBRUSH g_hbrInputBg = nullptr;
HFONT g_uiFont = nullptr;
HFONT g_smallUiFont = nullptr;
HFONT g_boardFont = nullptr;
HFONT g_smallBoardFont = nullptr;

// Top control card bottom coordinate (updated dynamically during LayoutControls)
int g_panelCardBottom = 166;

// Active game metadata and match state
GameID g_currentGame = GAME_SUS;
int g_rows = 3;
int g_cols = 3;
bool g_isNumerical = false;
bool g_matchStarted = false;       // Remains false until Start/Restart is pressed or after End
bool g_matchEndedManually = false; // True when the user explicitly stops the active match via End

// Last played move tracking (used to highlight the most recent move on the board)
bool g_hasLastMove = false;
int g_lastMoveRow = -1;
int g_lastMoveCol = -1;

// Keyboard-selected target cell for Word and Numerical Tic-Tac-Toe (navigable via Arrow keys or click)
int g_targetRow = 0;
int g_targetCol = 0;

// AI speed state (slider position 1..10 maps to timer delay in milliseconds)
int g_aiSpeedStep = DEFAULT_AI_SPEED_STEP;

// Active game engines (char-based for 10 games, int-based for Numerical)
std::unique_ptr<bgf::GameEngine<char>> g_charEngine;
std::unique_ptr<bgf::GameEngine<int>> g_intEngine;

// Origin selection state for 4x4 sliding Tic-Tac-Toe
bool g_hasSelectedOrigin = false;
int g_originRow = -1;
int g_originCol = -1;

// AI vs AI timer state
bool g_aiTimerRunning = false;
int g_aiStepsExecuted = 0;

void LayoutControls(HWND hwnd);
void UpdateScreen(HWND hwnd);
void StopAITimer(HWND hwnd);
void EndCurrentMatch(HWND hwnd);
void SetAISpeedStep(HWND hwnd, int step);
bool IsCurrentTurnNonHuman();
bool ExecuteSingleAIStep();
bool SubmitWordMoveAt(HWND hwnd, int row, int col, char letter);
bool SubmitNumericalMoveAt(HWND hwnd, int row, int col, int chosenNum);
void AttachKeyForwarding(HWND hChild);

// ============================================================================
// Child Control Keyboard Forwarding (Fixes Focus Capture on Buttons/Sliders)
// ============================================================================

// Forwards Arrow keys, Enter, and direct A-Z / 1-9 typing from child controls to g_hWnd
// when Word or Numerical mode is active so clicking a cell never traps keyboard input
LRESULT CALLBACK KeyForwardSubclassProc(
    HWND hChild, UINT msg, WPARAM wParam, LPARAM lParam,
    UINT_PTR uIdSubclass, DWORD_PTR /*dwRefData*/) {

    if (uIdSubclass == KEY_FORWARD_SUBCLASS_ID && g_hWnd &&
        (g_currentGame == GAME_WORD || g_currentGame == GAME_NUMERICAL) &&
        g_matchStarted && !g_aiTimerRunning) {

        if (msg == WM_KEYDOWN) {
            if (wParam == VK_LEFT || wParam == VK_RIGHT ||
                wParam == VK_UP || wParam == VK_DOWN || wParam == VK_RETURN) {
                SendMessageA(g_hWnd, WM_KEYDOWN, wParam, lParam);
                return 0;
            }
        } else if (msg == WM_CHAR) {
            unsigned char ch = static_cast<unsigned char>(wParam);
            if (g_currentGame == GAME_WORD && std::isalpha(ch)) {
                SendMessageA(g_hWnd, WM_CHAR, wParam, lParam);
                return 0;
            }
            if (g_currentGame == GAME_NUMERICAL && ch >= '1' && ch <= '9') {
                SendMessageA(g_hWnd, WM_CHAR, wParam, lParam);
                return 0;
            }
        }
    }

    return DefSubclassProc(hChild, msg, wParam, lParam);
}

// Attaches the keyboard-forwarding subclass to a child control
void AttachKeyForwarding(HWND hChild) {
    if (hChild) {
        SetWindowSubclass(hChild, KeyForwardSubclassProc, KEY_FORWARD_SUBCLASS_ID, 0);
    }
}

// ============================================================================
// Game Metadata, Help Rules, Smart AI Availability, and Speed Mapping
// ============================================================================

// Returns the label shown in the game selection dropdown
const char* GetGameName(int gameId) {
    switch (gameId) {
        case GAME_SUS:           return "1. SUS (3x3)";
        case GAME_FOUR_IN_A_ROW: return "2. Four-in-a-row (6x7)";
        case GAME_5X5:           return "3. 5x5 Tic-Tac-Toe (5x5)";
        case GAME_WORD:          return "4. Word Tic-Tac-Toe (3x3)";
        case GAME_MISERE:        return "5. Misere Tic-Tac-Toe (3x3)";
        case GAME_DIAMOND:       return "6. Diamond Tic-Tac-Toe (5x5 Diamond)";
        case GAME_4X4:           return "7. 4x4 Sliding Tic-Tac-Toe (4x4)";
        case GAME_PYRAMID:       return "8. Pyramid Tic-Tac-Toe (3x5 Pyramid)";
        case GAME_NUMERICAL:     return "9. Numerical Tic-Tac-Toe (3x3)";
        case GAME_INFINITY:      return "10. Infinity Tic-Tac-Toe (3x3)";
        case GAME_MEMORY:        return "11. Memory Tic-Tac-Toe (3x3)";
        default:                 return "Unknown Game";
    }
}

// Returns a clear explanation of the active game's rules and goal for the Help button
const char* GetGameHelpText(GameID gameId) {
    switch (gameId) {
        case GAME_SUS:
            return "1. SUS (3x3 Grid)\n\n"
                   "- Players place 'S' or 'U' in empty cells and score 1 point for each S-U-S line formed.\n"
                   "- The game ends when the board is full; the player with the most S-U-S sequences wins.";
        case GAME_FOUR_IN_A_ROW:
            return "2. Four-in-a-row (6x7 Grid)\n\n"
                   "- Click a column to place your mark in the lowest available row of that column.\n"
                   "- The first player to connect 4 marks horizontally, vertically, or diagonally wins.";
        case GAME_5X5:
            return "3. 5x5 Tic-Tac-Toe (5x5 Grid)\n\n"
                   "- Players take turns placing marks until 24 moves are made (1 cell remains empty).\n"
                   "- The player with the most three-in-a-row sequences wins.";
        case GAME_WORD:
            return "4. Word Tic-Tac-Toe (3x3 Grid)\n\n"
                   "- Use Arrow keys to pick a square, type A-Z on the keyboard, and press Enter (or click a cell).\n"
                   "- Form a valid 3-letter word horizontally, vertically, or diagonally to win.";
        case GAME_MISERE:
            return "5. Misere Tic-Tac-Toe (3x3 Grid)\n\n"
                   "- Reverse rules: avoid getting three of your marks in a row, column, or diagonal.\n"
                   "- Completing a line of 3 of your own marks loses the game.";
        case GAME_DIAMOND:
            return "6. Diamond Tic-Tac-Toe (5x5 Diamond)\n\n"
                   "- Place your mark in empty cells on the diamond board.\n"
                   "- Win by completing a line of 3 and a line of 4 in different directions.";
        case GAME_4X4:
            return "7. 4x4 Sliding Tic-Tac-Toe (4x4 Grid)\n\n"
                   "- Click one of your pieces to select it (valid adjacent squares highlight in green),\n"
                   "  then click an adjacent empty square (up/down/left/right).\n"
                   "- Align 3 of your marks in a row, column, or diagonal to win.";
        case GAME_PYRAMID:
            return "8. Pyramid Tic-Tac-Toe (3x5 Pyramid)\n\n"
                   "- Place your mark on any active square of the pyramid board.\n"
                   "- Align 3 of your marks horizontally, vertically, or diagonally to win.";
        case GAME_NUMERICAL:
            return "9. Numerical Tic-Tac-Toe (3x3 Grid)\n\n"
                   "- Use Arrow keys to pick a square, type an available digit (1-9) on the keyboard,\n"
                   "  and press Enter (or click a cell).\n"
                   "- Player 1 uses odd numbers (1,3,5,7,9) and Player 2 uses even numbers (2,4,6,8).\n"
                   "- Win by making a row, column, or diagonal sum to 15.";
        case GAME_INFINITY:
            return "10. Infinity Tic-Tac-Toe (3x3 Grid)\n\n"
                   "- After 6 total moves, the oldest mark on the board disappears after each turn.\n"
                   "- Align 3 marks in a row before any of those marks vanish to win.";
        case GAME_MEMORY:
            return "11. Memory Tic-Tac-Toe (3x3 Grid)\n\n"
                   "- Placed marks are hidden ('*') after placement; remember their positions.\n"
                   "- Align 3 of your hidden marks in a row, column, or diagonal to win.";
        default:
            return "Select a game and press Start to play.";
    }
}

// Converts slider step (1 = slow, 10 = fast) to timer interval in milliseconds
UINT GetAISpeedDelayMs(int speedStep) {
    int clamped = std::clamp(speedStep, MIN_AI_SPEED_STEP, MAX_AI_SPEED_STEP);
    // Step 1 -> 620 ms, Step 5 -> 300 ms, Step 10 -> 45 ms
    return static_cast<UINT>(620 - (clamped - 1) * 63);
}

// Games 9 (Numerical), 10 (Infinity), and 11 (Memory) do not have Smart AI classes
bool GameSupportsSmartAI(GameID gameId) {
    switch (gameId) {
        case GAME_SUS:
        case GAME_FOUR_IN_A_ROW:
        case GAME_5X5:
        case GAME_MISERE:
        case GAME_DIAMOND:
        case GAME_4X4:
        case GAME_PYRAMID:
            return true;
        case GAME_NUMERICAL:
        case GAME_INFINITY:
        case GAME_MEMORY:
        default:
            return false;
    }
}

// Rebuilds P1 and P2 player-type dropdowns so "Smart AI" is only offered for games 1..8
void SyncPlayerTypeDropdownsForGame(GameID gameId) {
    bool allowSmart = GameSupportsSmartAI(gameId);

    auto updateCombo = [allowSmart](HWND hCombo) {
        int prevSel = (int)SendMessageA(hCombo, CB_GETCURSEL, 0, 0);
        if (prevSel < 0) prevSel = 0;

        // Fall back to Random AI (1) if Smart AI was selected before switching to games 9..11
        if (!allowSmart && prevSel >= 2) {
            prevSel = 1;
        }

        SendMessageA(hCombo, CB_RESETCONTENT, 0, 0);
        SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)"Human");
        SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)"Random AI");
        if (allowSmart) {
            SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)"Smart AI");
        }

        int maxSel = allowSmart ? 2 : 1;
        if (prevSel > maxSel) prevSel = maxSel;
        SendMessageA(hCombo, CB_SETCURSEL, prevSel, 0);
    };

    updateCombo(g_comboP1Type);
    updateCombo(g_comboP2Type);
}

// Sets board dimensions for the active game
void GetGameDimensions(GameID gameId, int& rows, int& cols) {
    switch (gameId) {
        case GAME_FOUR_IN_A_ROW: rows = 6; cols = 7; break;
        case GAME_5X5:           rows = 5; cols = 5; break;
        case GAME_DIAMOND:       rows = 5; cols = 5; break;
        case GAME_4X4:           rows = 4; cols = 4; break;
        case GAME_PYRAMID:       rows = 3; cols = 5; break;
        default:                 rows = 3; cols = 3; break;
    }
}

// Determines active cells for Diamond (13 cells) and Pyramid (9 cells) boards
bool IsPlayableShapeCell(GameID gameId, int r, int c) {
    if (gameId == GAME_DIAMOND) {
        return std::abs(r - 2) + std::abs(c - 2) <= 2;
    }
    if (gameId == GAME_PYRAMID) {
        if (r == 0) return c == 2;
        if (r == 1) return c >= 1 && c <= 3;
        return r == 2 && c >= 0 && c <= 4;
    }
    return true;
}

// Checks whether (r, c) is an orthogonal empty neighbor of the selected 4x4 origin piece
bool IsValid4x4TargetCell(int r, int c) {
    if (g_currentGame != GAME_4X4 || !g_hasSelectedOrigin || !g_charEngine) {
        return false;
    }
    int dr = std::abs(r - g_originRow);
    int dc = std::abs(c - g_originCol);
    if (dr + dc != 1) {
        return false;
    }
    const auto matrix = g_charEngine->get_board().get_board_matrix();
    if (r < 0 || r >= g_rows || c < 0 || c >= g_cols) return false;
    char cell = matrix[r][c];
    return (cell == '.' || cell == ' ' || cell == '\0');
}

// Shows or hides per-game extra controls (Word letter input, Numerical number list, 4x4 hint)
void UpdateExtraControls() {
    bool showWord = (g_currentGame == GAME_WORD);
    bool showNum = (g_currentGame == GAME_NUMERICAL);

    ShowWindow(g_editWordChar, showWord ? SW_SHOW : SW_HIDE);
    ShowWindow(g_comboNumChoice, showNum ? SW_SHOW : SW_HIDE);

    if (showWord) {
        SetWindowTextA(g_extraLabel, "Arrows + A-Z + Enter:");
        ShowWindow(g_extraLabel, SW_SHOW);
    } else if (showNum) {
        SetWindowTextA(g_extraLabel, "Arrows + 1-9 + Enter:");
        ShowWindow(g_extraLabel, SW_SHOW);
    } else if (g_currentGame == GAME_4X4) {
        SetWindowTextA(g_extraLabel, "Pick -> adjacent empty");
        ShowWindow(g_extraLabel, SW_SHOW);
    } else {
        ShowWindow(g_extraLabel, SW_HIDE);
    }
}

// Updates the AI speed label and preset button highlights
void RefreshSpeedControlsVisuals() {
    std::string label = "AI Speed (" + std::to_string(g_aiSpeedStep) + "/10):";
    SetWindowTextA(g_lblSpeed, label.c_str());

    if (g_btnSpeedSlow) InvalidateRect(g_btnSpeedSlow, nullptr, TRUE);
    if (g_btnSpeedNormal) InvalidateRect(g_btnSpeedNormal, nullptr, TRUE);
    if (g_btnSpeedFast) InvalidateRect(g_btnSpeedFast, nullptr, TRUE);
}

// Applies a chosen AI speed step (1..10) to slider, label, presets, and active timer
void SetAISpeedStep(HWND hwnd, int step) {
    g_aiSpeedStep = std::clamp(step, MIN_AI_SPEED_STEP, MAX_AI_SPEED_STEP);
    if (g_sliderSpeed) {
        SendMessageA(g_sliderSpeed, TBM_SETPOS, TRUE, g_aiSpeedStep);
        InvalidateRect(g_sliderSpeed, nullptr, TRUE);
    }
    RefreshSpeedControlsVisuals();

    if (g_aiTimerRunning) {
        KillTimer(hwnd, TIMER_AI_TURN);
        SetTimer(hwnd, TIMER_AI_TURN, GetAISpeedDelayMs(g_aiSpeedStep), nullptr);
    }
}

// Populates available odd/even numbers for Numerical Tic-Tac-Toe while preserving current selection if valid
void RefreshNumericalDropdown() {
    if (!g_isNumerical || !g_intEngine) return;

    int prevNum = -1;
    int prevIdx = (int)SendMessageA(g_comboNumChoice, CB_GETCURSEL, 0, 0);
    if (prevIdx != CB_ERR) {
        char prevBuf[16] = {};
        SendMessageA(g_comboNumChoice, CB_GETLBTEXT, prevIdx, (LPARAM)prevBuf);
        prevNum = std::atoi(prevBuf);
    }

    SendMessageA(g_comboNumChoice, CB_RESETCONTENT, 0, 0);

    const auto* numBoard = dynamic_cast<const NumericalBoard*>(&g_intEngine->get_board());
    if (!numBoard) return;

    int sym = g_intEngine->get_current_player().get_symbol();
    NumberParity parity = (sym == 1) ? NumberParity::ODD : NumberParity::EVEN;
    std::vector<int> available = numBoard->get_available_numbers(parity);

    int matchedIdx = 0;
    for (size_t i = 0; i < available.size(); ++i) {
        std::string label = std::to_string(available[i]);
        SendMessageA(g_comboNumChoice, CB_ADDSTRING, 0, (LPARAM)label.c_str());
        if (available[i] == prevNum) {
            matchedIdx = static_cast<int>(i);
        }
    }

    if (!available.empty()) {
        SendMessageA(g_comboNumChoice, CB_SETCURSEL, matchedIdx, 0);
    }
}

// Selects a specific digit (1..9) in the Numerical choice dropdown if currently available
bool SelectNumericalDigitFromKeyboard(int digit) {
    if (!g_isNumerical || g_currentGame != GAME_NUMERICAL || !g_comboNumChoice) return false;
    int count = (int)SendMessageA(g_comboNumChoice, CB_GETCOUNT, 0, 0);
    for (int i = 0; i < count; ++i) {
        char buf[16] = {};
        SendMessageA(g_comboNumChoice, CB_GETLBTEXT, i, (LPARAM)buf);
        if (std::atoi(buf) == digit) {
            SendMessageA(g_comboNumChoice, CB_SETCURSEL, i, 0);
            return true;
        }
    }
    return false;
}

// ============================================================================
// Grid Creation & Responsive Wrapping / Scaling Layout
// ============================================================================

// Destroys existing grid cell buttons before recreating a board
void DestroyBoardButtons() {
    for (auto& row : g_cells) {
        for (HWND btn : row) {
            if (btn) DestroyWindow(btn);
        }
    }
    g_cells.clear();
}

// Creates owner-drawn GDI buttons for all cells of the selected game
void CreateBoardButtons(HWND hwnd) {
    DestroyBoardButtons();
    GetGameDimensions(g_currentGame, g_rows, g_cols);

    g_cells.assign(g_rows, std::vector<HWND>(g_cols, nullptr));

    for (int r = 0; r < g_rows; ++r) {
        for (int c = 0; c < g_cols; ++c) {
            int id = ID_GRID_BASE + (r * MAX_COLS + c);

            HWND hBtn = CreateWindowA(
                "BUTTON", " ",
                WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                0, 0, 50, 50,
                hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr
            );
            AttachKeyForwarding(hBtn);

            if (!IsPlayableShapeCell(g_currentGame, r, c)) {
                ShowWindow(hBtn, SW_HIDE);
            }

            g_cells[r][c] = hBtn;
        }
    }

    LayoutControls(hwnd);
}

// Recomputes positions and wraps controls cleanly on narrow windows or fullscreen/maximize
void LayoutControls(HWND hwnd) {
    RECT rc = {};
    GetClientRect(hwnd, &rc);

    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;
    if (width <= 0 || height <= 0) return;

    const int margin = 16;
    const int usableWidth = std::max(280, width - 2 * margin);
    const int rightEdge = margin + usableWidth;

    // Row 1: Game selector + Start + Restart + End + Help
    int startBtnW = 70;
    int restartBtnW = 78;
    int endBtnW = 60;
    int helpBtnW = 64;
    int lblGameW = 48;
    int gap = 6;
    int minRow1Combo = 150;
    int row1FixedW = lblGameW + startBtnW + restartBtnW + endBtnW + helpBtnW + 5 * gap;

    int row2Y = 53;
    int x = margin;

    if (row1FixedW + minRow1Combo <= usableWidth) {
        int comboGameW = usableWidth - row1FixedW;
        MoveWindow(g_lblGame, x, 17, lblGameW, 24, TRUE);
        x += lblGameW + gap;
        MoveWindow(g_comboGame, x, 13, comboGameW, 260, TRUE);
        x += comboGameW + gap;
        MoveWindow(g_btnStart, x, 13, startBtnW, 31, TRUE);
        x += startBtnW + gap;
        MoveWindow(g_btnRestart, x, 13, restartBtnW, 31, TRUE);
        x += restartBtnW + gap;
        MoveWindow(g_btnEnd, x, 13, endBtnW, 31, TRUE);
        x += endBtnW + gap;
        MoveWindow(g_btnHelp, x, 13, helpBtnW, 31, TRUE);
        row2Y = 54;
    } else {
        // Narrow window fallback: put Game combo on top line and action buttons right below it
        MoveWindow(g_lblGame, margin, 15, lblGameW, 24, TRUE);
        MoveWindow(g_comboGame, margin + lblGameW + gap, 11,
                   std::max(120, usableWidth - lblGameW - gap), 260, TRUE);

        int bx = margin;
        MoveWindow(g_btnStart, bx, 47, startBtnW, 29, TRUE);
        bx += startBtnW + gap;
        MoveWindow(g_btnRestart, bx, 47, restartBtnW, 29, TRUE);
        bx += restartBtnW + gap;
        MoveWindow(g_btnEnd, bx, 47, endBtnW, 29, TRUE);
        bx += endBtnW + gap;
        MoveWindow(g_btnHelp, bx, 47, helpBtnW, 29, TRUE);
        row2Y = 86;
    }

    // Row 2: P1 & P2 selectors + AI Speed slider + Slow/Normal/Fast presets + optional game input
    int pLblW = 26;
    int pComboW = 104;
    int speedLblW = 112;
    int speedSliderW = 102;
    int presetW = 46;
    int presetsTotalW = 3 * presetW + 2 * 4;

    int row2NeededW = (pLblW + 4 + pComboW + 8) * 2 + speedLblW + 4 + speedSliderW + 8 + presetsTotalW;
    int row3Y = row2Y + 38;
    x = margin;

    if (row2NeededW <= usableWidth) {
        MoveWindow(g_lblP1, x, row2Y + 4, pLblW, 24, TRUE);
        x += pLblW + 4;
        MoveWindow(g_comboP1Type, x, row2Y, pComboW, 140, TRUE);
        x += pComboW + 8;

        MoveWindow(g_lblP2, x, row2Y + 4, pLblW, 24, TRUE);
        x += pLblW + 4;
        MoveWindow(g_comboP2Type, x, row2Y, pComboW, 140, TRUE);
        x += pComboW + 10;

        MoveWindow(g_lblSpeed, x, row2Y + 4, speedLblW, 24, TRUE);
        x += speedLblW + 4;
        MoveWindow(g_sliderSpeed, x, row2Y, speedSliderW, 28, TRUE);
        x += speedSliderW + 6;

        MoveWindow(g_btnSpeedSlow, x, row2Y + 1, presetW, 26, TRUE);
        x += presetW + 4;
        MoveWindow(g_btnSpeedNormal, x, row2Y + 1, presetW, 26, TRUE);
        x += presetW + 4;
        MoveWindow(g_btnSpeedFast, x, row2Y + 1, presetW, 26, TRUE);
        x += presetW + 10;

        int extraAreaWidth = rightEdge - x;
        if (extraAreaWidth >= 90) {
            if (g_currentGame == GAME_WORD) {
                int inputW = 44;
                int lblW = std::max(44, extraAreaWidth - inputW - 6);
                MoveWindow(g_extraLabel, x, row2Y + 4, lblW, 24, TRUE);
                MoveWindow(g_editWordChar, x + lblW + 6, row2Y, inputW, 28, TRUE);
            } else if (g_currentGame == GAME_NUMERICAL) {
                int inputW = 54;
                int lblW = std::max(36, extraAreaWidth - inputW - 6);
                MoveWindow(g_extraLabel, x, row2Y + 4, lblW, 24, TRUE);
                MoveWindow(g_comboNumChoice, x + lblW + 6, row2Y, inputW, 160, TRUE);
            } else if (g_currentGame == GAME_4X4) {
                MoveWindow(g_extraLabel, x, row2Y + 4, extraAreaWidth, 24, TRUE);
            }
        } else {
            // Place extra game input on its own sub-row if horizontal space is tight
            int ex = margin;
            if (g_currentGame == GAME_WORD) {
                MoveWindow(g_extraLabel, ex, row3Y + 4, 155, 24, TRUE);
                MoveWindow(g_editWordChar, ex + 161, row3Y, 44, 28, TRUE);
                row3Y += 36;
            } else if (g_currentGame == GAME_NUMERICAL) {
                MoveWindow(g_extraLabel, ex, row3Y + 4, 155, 24, TRUE);
                MoveWindow(g_comboNumChoice, ex + 161, row3Y, 56, 160, TRUE);
                row3Y += 36;
            } else if (g_currentGame == GAME_4X4) {
                MoveWindow(g_extraLabel, ex, row3Y + 4, usableWidth, 24, TRUE);
                row3Y += 34;
            }
        }
    } else {
        // Wrap P1/P2 onto row2Y and AI speed + presets onto a dedicated row below
        MoveWindow(g_lblP1, x, row2Y + 4, pLblW, 24, TRUE);
        x += pLblW + 4;
        MoveWindow(g_comboP1Type, x, row2Y, pComboW, 140, TRUE);
        x += pComboW + 10;

        MoveWindow(g_lblP2, x, row2Y + 4, pLblW, 24, TRUE);
        x += pLblW + 4;
        MoveWindow(g_comboP2Type, x, row2Y, pComboW, 140, TRUE);

        int speedRowY = row2Y + 36;
        int sx = margin;
        int localSliderW = std::clamp(usableWidth - speedLblW - presetsTotalW - 20, 72, 130);
        MoveWindow(g_lblSpeed, sx, speedRowY + 4, speedLblW, 24, TRUE);
        sx += speedLblW + 4;
        MoveWindow(g_sliderSpeed, sx, speedRowY, localSliderW, 28, TRUE);
        sx += localSliderW + 6;
        MoveWindow(g_btnSpeedSlow, sx, speedRowY + 1, presetW, 26, TRUE);
        sx += presetW + 4;
        MoveWindow(g_btnSpeedNormal, sx, speedRowY + 1, presetW, 26, TRUE);
        sx += presetW + 4;
        MoveWindow(g_btnSpeedFast, sx, speedRowY + 1, presetW, 26, TRUE);

        row3Y = speedRowY + 36;
    }

    // Status row + panel bottom boundary
    const int statusH = 28;
    MoveWindow(g_statusText, margin, row3Y, usableWidth, statusH, TRUE);
    g_panelCardBottom = row3Y + statusH + 10;

    // Remaining space below panel for centered board grid (scales up in fullscreen/maximize)
    const int boardTop = g_panelCardBottom + 16;
    const int boardBottom = height - margin;
    const int availW = usableWidth;
    const int availH = std::max(120, boardBottom - boardTop);

    if (g_cells.empty() || g_rows <= 0 || g_cols <= 0) return;

    const int cellGap = 8;
    int maxCellW = (availW - (g_cols - 1) * cellGap) / g_cols;
    int maxCellH = (availH - (g_rows - 1) * cellGap) / g_rows;
    int btnSize = std::clamp(std::min(maxCellW, maxCellH), 34, 170);

    int gridW = g_cols * btnSize + (g_cols - 1) * cellGap;
    int gridH = g_rows * btnSize + (g_rows - 1) * cellGap;
    int gridStartX = margin + (availW - gridW) / 2;
    int gridStartY = boardTop + (availH - gridH) / 2;

    HFONT cellFont = (btnSize >= 74) ? g_boardFont : g_smallBoardFont;

    for (int r = 0; r < g_rows; ++r) {
        for (int c = 0; c < g_cols; ++c) {
            HWND hBtn = g_cells[r][c];
            if (!hBtn) continue;
            int bx = gridStartX + c * (btnSize + cellGap);
            int by = gridStartY + r * (btnSize + cellGap);
            MoveWindow(hBtn, bx, by, btnSize, btnSize, TRUE);
            SendMessageA(hBtn, WM_SETFONT, (WPARAM)cellFont, TRUE);
        }
    }

    InvalidateRect(hwnd, nullptr, TRUE);
}

// ============================================================================
// Pure Win32 GDI Rendering (White Slider, Polished Buttons & Board Cells)
// ============================================================================

// Custom-draws the Win32 trackbar with a bright white track and white thumb for high visibility
LRESULT HandleSliderCustomDraw(const NMCUSTOMDRAW* nmcd) {
    if (!nmcd) return CDRF_DODEFAULT;

    if (nmcd->dwDrawStage == CDDS_PREPAINT) {
        return CDRF_NOTIFYITEMDRAW;
    }

    if (nmcd->dwDrawStage == CDDS_ITEMPREPAINT) {
        HDC hdc = nmcd->hdc;
        RECT rc = nmcd->rc;

        if (nmcd->dwItemSpec == TBCD_CHANNEL) {
            HBRUSH chBrush = CreateSolidBrush(CLR_SLIDER_TRACK);
            HPEN chPen = CreatePen(PS_SOLID, 1, CLR_WHITE_BRIGHT);
            HGDIOBJ oldB = SelectObject(hdc, chBrush);
            HGDIOBJ oldP = SelectObject(hdc, chPen);
            int midY = (rc.top + rc.bottom) / 2;
            RoundRect(hdc, rc.left, midY - 3, rc.right, midY + 3, 4, 4);
            SelectObject(hdc, oldP);
            SelectObject(hdc, oldB);
            DeleteObject(chPen);
            DeleteObject(chBrush);
            return CDRF_SKIPDEFAULT;
        }

        if (nmcd->dwItemSpec == TBCD_THUMB) {
            HBRUSH thBrush = CreateSolidBrush(CLR_WHITE_BRIGHT);
            HPEN thPen = CreatePen(PS_SOLID, 2, CLR_BG_DARK);
            HGDIOBJ oldB = SelectObject(hdc, thBrush);
            HGDIOBJ oldP = SelectObject(hdc, thPen);
            RoundRect(hdc, rc.left + 1, rc.top + 3, rc.right - 1, rc.bottom - 3, 6, 6);
            SelectObject(hdc, oldP);
            SelectObject(hdc, oldB);
            DeleteObject(thPen);
            DeleteObject(thBrush);
            return CDRF_SKIPDEFAULT;
        }
    }

    return CDRF_DODEFAULT;
}

// Draws compact speed preset buttons (Slow / Norm / Fast) with crisp borders and active state
void DrawSpeedPresetButton(const DRAWITEMSTRUCT* dis, int presetStep) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;

    bool isActive = false;
    if (presetStep == SPEED_PRESET_SLOW) {
        isActive = (g_aiSpeedStep <= 3);
    } else if (presetStep == SPEED_PRESET_NORMAL) {
        isActive = (g_aiSpeedStep >= 4 && g_aiSpeedStep <= 7);
    } else if (presetStep == SPEED_PRESET_FAST) {
        isActive = (g_aiSpeedStep >= 8);
    }

    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    COLORREF fillCol = pressed ? CLR_CELL_SELECTED
                     : (isActive ? CLR_PRESET_ACTIVE : CLR_PRESET_IDLE);
    COLORREF borderCol = isActive ? CLR_WHITE_BRIGHT : CLR_CELL_BORDER;
    COLORREF textCol = pressed ? CLR_WHITE_BRIGHT
                     : (isActive ? CLR_BG_DARK : CLR_TEXT_LIGHT);

    HBRUSH hBrush = CreateSolidBrush(fillCol);
    HPEN hPen = CreatePen(PS_SOLID, isActive ? 2 : 1, borderCol);
    HGDIOBJ oldBrush = SelectObject(hdc, hBrush);
    HGDIOBJ oldPen = SelectObject(hdc, hPen);

    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 6, 6);

    char text[32] = {};
    GetWindowTextA(dis->hwndItem, text, sizeof(text));

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, textCol);
    HGDIOBJ oldFont = SelectObject(hdc, g_smallUiFont);
    DrawTextA(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, oldFont);
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(hPen);
    DeleteObject(hBrush);
}

// Draws Start, Restart, End, and Help buttons with polished bevel highlight, border, and shadow
void DrawActionButton(const DRAWITEMSTRUCT* dis, COLORREF fillColor) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;

    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    bool focused = (dis->itemState & ODS_FOCUS) != 0;

    int r = GetRValue(fillColor);
    int g = GetGValue(fillColor);
    int b = GetBValue(fillColor);

    COLORREF topHighlight = RGB(std::min(255, r + 48), std::min(255, g + 48), std::min(255, b + 48));
    COLORREF bottomShadow = RGB(std::max(0, r - 45), std::max(0, g - 45), std::max(0, b - 45));
    COLORREF actualFill = pressed ? bottomShadow : fillColor;
    COLORREF borderCol = focused ? CLR_WHITE_BRIGHT : bottomShadow;

    HBRUSH hBrush = CreateSolidBrush(actualFill);
    HPEN hPen = CreatePen(PS_SOLID, focused ? 2 : 1, borderCol);
    HGDIOBJ oldBrush = SelectObject(hdc, hBrush);
    HGDIOBJ oldPen = SelectObject(hdc, hPen);

    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 8, 8);

    // Subtle top edge highlight when not pressed
    if (!pressed && (rc.right - rc.left) > 12 && (rc.bottom - rc.top) > 10) {
        HPEN hiPen = CreatePen(PS_SOLID, 1, topHighlight);
        SelectObject(hdc, hiPen);
        MoveToEx(hdc, rc.left + 6, rc.top + 2, nullptr);
        LineTo(hdc, rc.right - 6, rc.top + 2);
        SelectObject(hdc, hPen);
        DeleteObject(hiPen);
    }

    char text[64] = {};
    GetWindowTextA(dis->hwndItem, text, sizeof(text));

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, CLR_BG_DARK);
    HGDIOBJ oldFont = SelectObject(hdc, g_uiFont);
    DrawTextA(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, oldFont);
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(hPen);
    DeleteObject(hBrush);
}

// Draws neon-accented 'X' or 'O' strokes for X/O games (never used for Word Tic-Tac-Toe letters)
bool DrawNeonXO(HDC hdc, char sym, const RECT& rc, bool selected) {
    char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(sym)));
    if (upper != 'X' && upper != 'O') {
        return false;
    }

    COLORREF baseColor = (upper == 'X') ? CLR_NEON_X_CYAN : CLR_NEON_O_PINK;
    COLORREF haloColor = (upper == 'X') ? RGB(0, 110, 130) : RGB(130, 20, 82);

    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int pad = std::max(8, std::min(w, h) / 5);

    int left = rc.left + pad;
    int top = rc.top + pad;
    int right = rc.right - pad;
    int bottom = rc.bottom - pad;
    int penW = std::clamp(std::min(w, h) / 14, 3, 7);

    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));

    if (upper == 'X') {
        HPEN haloPen = CreatePen(PS_SOLID, penW + 3, haloColor);
        HGDIOBJ oldPen = SelectObject(hdc, haloPen);
        MoveToEx(hdc, left, top, nullptr);
        LineTo(hdc, right, bottom);
        MoveToEx(hdc, right, top, nullptr);
        LineTo(hdc, left, bottom);

        HPEN corePen = CreatePen(PS_SOLID, penW, baseColor);
        SelectObject(hdc, corePen);
        MoveToEx(hdc, left, top, nullptr);
        LineTo(hdc, right, bottom);
        MoveToEx(hdc, right, top, nullptr);
        LineTo(hdc, left, bottom);

        SelectObject(hdc, oldPen);
        DeleteObject(corePen);
        DeleteObject(haloPen);
    } else {
        HPEN haloPen = CreatePen(PS_SOLID, penW + 3, haloColor);
        HGDIOBJ oldPen = SelectObject(hdc, haloPen);
        Ellipse(hdc, left, top, right, bottom);

        HPEN corePen = CreatePen(PS_SOLID, penW, baseColor);
        SelectObject(hdc, corePen);
        Ellipse(hdc, left, top, right, bottom);

        SelectObject(hdc, oldPen);
        DeleteObject(corePen);
        DeleteObject(haloPen);
    }

    if (selected) {
        HPEN selPen = CreatePen(PS_DOT, 1, CLR_NEON_X_CYAN);
        HGDIOBJ oldSel = SelectObject(hdc, selPen);
        Rectangle(hdc, rc.left + 4, rc.top + 4, rc.right - 4, rc.bottom - 4);
        SelectObject(hdc, oldSel);
        DeleteObject(selPen);
    }

    SelectObject(hdc, oldBrush);
    return true;
}

// Draws each board square with highlights for 4x4, Word/Numerical target cell, and last move
void DrawBoardCellButton(const DRAWITEMSTRUCT* dis) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;

    int offset = (int)(dis->CtlID) - ID_GRID_BASE;
    int r = offset / MAX_COLS;
    int c = offset % MAX_COLS;

    char text[16] = {};
    GetWindowTextA(dis->hwndItem, text, sizeof(text));

    bool isSelected = (g_currentGame == GAME_4X4 && g_hasSelectedOrigin &&
                       r == g_originRow && c == g_originCol);
    bool isValidTarget = IsValid4x4TargetCell(r, c);
    bool isKeyCursor = ((g_currentGame == GAME_WORD || g_currentGame == GAME_NUMERICAL) &&
                        g_matchStarted && !g_aiTimerRunning &&
                        r == g_targetRow && c == g_targetCol);
    bool isLastMove = (g_hasLastMove && r == g_lastMoveRow && c == g_lastMoveCol);
    bool isPressed = (dis->itemState & ODS_SELECTED) != 0;

    COLORREF fillCol = isSelected ? CLR_CELL_SELECTED
                     : (isValidTarget ? CLR_CELL_VALID_DST
                     : (isKeyCursor ? CLR_CELL_CUR_CELL
                     : (isLastMove ? CLR_CELL_LAST_MOVE
                     : (isPressed ? RGB(34, 45, 70) : CLR_CELL_EMPTY))));

    COLORREF borderCol = isSelected ? CLR_NEON_X_CYAN
                       : (isValidTarget ? CLR_BORDER_VALID
                       : (isKeyCursor ? CLR_BORDER_CUR_CELL
                       : (isLastMove ? CLR_BORDER_LAST : CLR_CELL_BORDER)));

    int borderWidth = (isSelected || isValidTarget || isKeyCursor || isLastMove) ? 2 : 1;

    HBRUSH hBrush = CreateSolidBrush(fillCol);
    HPEN hPen = CreatePen(PS_SOLID, borderWidth, borderCol);
    HGDIOBJ oldBrush = SelectObject(hdc, hBrush);
    HGDIOBJ oldPen = SelectObject(hdc, hPen);

    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 10, 10);

    std::string trimmed(text);
    while (!trimmed.empty() && trimmed.front() == ' ') trimmed.erase(trimmed.begin());
    while (!trimmed.empty() && trimmed.back() == ' ') trimmed.pop_back();

    if (!trimmed.empty()) {
        char bareChar = 0;
        if (trimmed.size() == 1) {
            bareChar = trimmed[0];
        } else if (trimmed.size() == 3 && trimmed.front() == '[' && trimmed.back() == ']') {
            bareChar = trimmed[1];
        }

        // Keep Word Tic-Tac-Toe letters as letters rather than X/O neon symbols
        if (g_currentGame != GAME_WORD &&
            (bareChar == 'X' || bareChar == 'x' || bareChar == 'O' || bareChar == 'o')) {
            SelectObject(hdc, oldPen);
            SelectObject(hdc, oldBrush);
            DeleteObject(hPen);
            DeleteObject(hBrush);
            DrawNeonXO(hdc, bareChar, rc, isSelected);
            return;
        }

        char lead = bareChar ? bareChar : trimmed[0];
        COLORREF textCol = CLR_TEXT_LIGHT;
        if (g_currentGame == GAME_WORD) {
            textCol = CLR_WORD_LETTER;
        } else if (lead == 'S' || lead == '1' || lead == '3' || lead == '5' || lead == '7' || lead == '9') {
            textCol = CLR_NEON_X_CYAN;
        } else if (lead == 'U' || lead == '2' || lead == '4' || lead == '6' || lead == '8') {
            textCol = CLR_NEON_O_PINK;
        } else if (lead == '*') {
            textCol = CLR_NEON_HIDDEN;
        } else if (std::isalpha(static_cast<unsigned char>(lead))) {
            textCol = CLR_NEON_X_CYAN;
        }

        int cellW = rc.right - rc.left;
        HFONT fontToUse = (cellW >= 74) ? g_boardFont : g_smallBoardFont;
        HGDIOBJ oldFont = SelectObject(hdc, fontToUse);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, textCol);
        DrawTextA(hdc, trimmed.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, oldFont);
    }

    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(hPen);
    DeleteObject(hBrush);
}

// ============================================================================
// Player Factory Helpers (No Smart AI for Games 9, 10, and 11)
// ============================================================================

std::shared_ptr<bgf::Player<char>> CreateCharPlayer(
    GameID gameId, const std::string& name, char symbol, int typeIndex) {

    if (typeIndex == 0) {
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }

    if (typeIndex == 2 && GameSupportsSmartAI(gameId)) {
        switch (gameId) {
            case GAME_SUS:           return std::make_shared<SUSMinimaxPlayer>(name, symbol);
            case GAME_FOUR_IN_A_ROW: return std::make_shared<FourInARowAI>(name, symbol, 4);
            case GAME_5X5:           return std::make_shared<TicTacToe5AIPlayer>(name, symbol, 3);
            case GAME_MISERE:        return std::make_shared<MisereMinimaxPlayer>(name, symbol);
            case GAME_DIAMOND:       return std::make_shared<DiamondAIPlayer>(name, symbol);
            case GAME_4X4:           return std::make_shared<FourByFourAI>(name, symbol);
            case GAME_PYRAMID:       return std::make_shared<PyramidAI>(name, symbol);
            default:                 break;
        }
    }

    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

std::shared_ptr<bgf::Player<int>> CreateIntPlayer(
    const std::string& name, int symbol, int typeIndex) {

    if (typeIndex == 0) {
        return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
    }
    return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
}

// ============================================================================
// Last Move Detection & AI Turn Automation
// ============================================================================

// Detects which board cell changed after a move so it can be visually highlighted
void RecordLastMoveFromDiff(
    const std::vector<std::vector<char>>& beforeChar,
    const std::vector<std::vector<int>>& beforeInt) {

    if (g_isNumerical && g_intEngine) {
        const auto afterInt = g_intEngine->get_board().get_display_matrix();
        for (int r = 0; r < g_rows; ++r) {
            for (int c = 0; c < g_cols; ++c) {
                if (r < (int)beforeInt.size() && c < (int)beforeInt[r].size() &&
                    beforeInt[r][c] != afterInt[r][c] && afterInt[r][c] != 0) {
                    g_hasLastMove = true;
                    g_lastMoveRow = r;
                    g_lastMoveCol = c;
                    return;
                }
            }
        }
        return;
    }

    if (g_charEngine) {
        const auto afterChar = g_charEngine->get_board().get_display_matrix();

        // In 4x4 sliding mode, prefer a newly occupied destination cell over the vacated origin
        if (g_currentGame == GAME_4X4) {
            for (int r = 0; r < g_rows; ++r) {
                for (int c = 0; c < g_cols; ++c) {
                    if (r < (int)beforeChar.size() && c < (int)beforeChar[r].size() &&
                        beforeChar[r][c] == '.' && afterChar[r][c] != '.') {
                        g_hasLastMove = true;
                        g_lastMoveRow = r;
                        g_lastMoveCol = c;
                        return;
                    }
                }
            }
        }

        for (int r = 0; r < g_rows; ++r) {
            for (int c = 0; c < g_cols; ++c) {
                if (!IsPlayableShapeCell(g_currentGame, r, c)) continue;
                if (r < (int)beforeChar.size() && c < (int)beforeChar[r].size() &&
                    beforeChar[r][c] != afterChar[r][c]) {
                    g_hasLastMove = true;
                    g_lastMoveRow = r;
                    g_lastMoveCol = c;
                    return;
                }
            }
        }
    }
}

void StopAITimer(HWND hwnd) {
    if (g_aiTimerRunning) {
        KillTimer(hwnd, TIMER_AI_TURN);
        g_aiTimerRunning = false;
    }
}

// Immediately halts the active game and AI timer without altering board or game headers
void EndCurrentMatch(HWND hwnd) {
    StopAITimer(hwnd);
    g_matchStarted = false;
    g_matchEndedManually = true;
    g_hasSelectedOrigin = false;
    g_originRow = -1;
    g_originCol = -1;
    UpdateScreen(hwnd);
}

bool IsCurrentTurnNonHuman() {
    if (!g_matchStarted) return false;

    if (g_isNumerical && g_intEngine) {
        return g_intEngine->get_status() == bgf::GameStatus::IN_PROGRESS &&
               g_intEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN;
    }
    if (g_charEngine) {
        return g_charEngine->get_status() == bgf::GameStatus::IN_PROGRESS &&
               g_charEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN;
    }
    return false;
}

bool ExecuteSingleAIStep() {
    if (!g_matchStarted || g_aiStepsExecuted >= MAX_AI_STEPS_GUARD) {
        return false;
    }

    std::vector<std::vector<char>> beforeChar;
    std::vector<std::vector<int>> beforeInt;
    if (g_isNumerical && g_intEngine) {
        beforeInt = g_intEngine->get_board().get_display_matrix();
    } else if (g_charEngine) {
        beforeChar = g_charEngine->get_board().get_display_matrix();
    }

    bool moved = false;
    if (g_isNumerical && g_intEngine) {
        moved = g_intEngine->step_ai();
    } else if (g_charEngine) {
        moved = g_charEngine->step_ai();
    }

    if (moved) {
        ++g_aiStepsExecuted;
        RecordLastMoveFromDiff(beforeChar, beforeInt);
    }
    return moved;
}

void SyncAITurns(HWND hwnd) {
    StopAITimer(hwnd);

    if (!g_matchStarted || !IsCurrentTurnNonHuman()) {
        return;
    }

    if (!ExecuteSingleAIStep()) {
        return;
    }

    if (IsCurrentTurnNonHuman()) {
        SetTimer(hwnd, TIMER_AI_TURN, GetAISpeedDelayMs(g_aiSpeedStep), nullptr);
        g_aiTimerRunning = true;
    }
}

// ============================================================================
// Screen Updates and Match Lifecycle
// ============================================================================

void UpdateScreen(HWND hwnd) {
    bool isOver = false;
    std::string statusMsg;

    if (!g_matchStarted) {
        if (g_matchEndedManually) {
            statusMsg = "Game ended. Press Start or Restart to play again";
        } else {
            statusMsg = "Select game and players, then press Start";
        }
    } else if (g_isNumerical && g_intEngine) {
        const auto matrix = g_intEngine->get_board().get_display_matrix();
        isOver = (g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

        for (int r = 0; r < g_rows; ++r) {
            for (int c = 0; c < g_cols; ++c) {
                if (matrix[r][c] == 0) {
                    SetWindowTextA(g_cells[r][c], " ");
                } else {
                    std::string val = std::to_string(matrix[r][c]);
                    SetWindowTextA(g_cells[r][c], val.c_str());
                }
            }
        }

        if (isOver) {
            statusMsg = g_intEngine->get_status_message();
        } else {
            const auto& active = g_intEngine->get_current_player();
            std::string parityLabel = (active.get_symbol() == 1) ? "Odd: 1,3,5,7,9" : "Even: 2,4,6,8";
            RefreshNumericalDropdown();

            int selIdx = (int)SendMessageA(g_comboNumChoice, CB_GETCURSEL, 0, 0);
            std::string chosenNumStr = "-";
            if (selIdx != CB_ERR) {
                char numBuf[16] = {};
                SendMessageA(g_comboNumChoice, CB_GETLBTEXT, selIdx, (LPARAM)numBuf);
                chosenNumStr = numBuf;
            }

            statusMsg = "Turn: " + active.get_name() + " (" + parityLabel + ")" +
                        "  |  Cell (" + std::to_string(g_targetRow + 1) + "," +
                        std::to_string(g_targetCol + 1) + ")  Num: " + chosenNumStr;
        }
    } else if (g_charEngine) {
        const auto matrix = g_charEngine->get_board().get_display_matrix();
        isOver = (g_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

        for (int r = 0; r < g_rows; ++r) {
            for (int c = 0; c < g_cols; ++c) {
                if (!IsPlayableShapeCell(g_currentGame, r, c)) continue;

                char ch = matrix[r][c];
                if (g_currentGame == GAME_WORD && ch == '.') ch = ' ';

                std::string label(1, ch);
                if (g_currentGame == GAME_4X4 && g_hasSelectedOrigin &&
                    r == g_originRow && c == g_originCol) {
                    label = "[" + label + "]";
                }

                SetWindowTextA(g_cells[r][c], label.c_str());
            }
        }

        if (isOver) {
            statusMsg = g_charEngine->get_status_message();
        } else {
            const auto& active = g_charEngine->get_current_player();
            statusMsg = "Turn: " + active.get_name() + " (" + active.get_symbol() + ")";

            if (g_currentGame == GAME_SUS) {
                const auto* sus = dynamic_cast<const SUSBoard*>(&g_charEngine->get_board());
                if (sus) {
                    statusMsg += "  |  S: " + std::to_string(sus->get_score('S')) +
                                 "  U: " + std::to_string(sus->get_score('U'));
                }
            } else if (g_currentGame == GAME_INFINITY) {
                const auto* inf = dynamic_cast<const InfinityBoard*>(&g_charEngine->get_board());
                if (inf && inf->get_move_history().size() == 6) {
                    statusMsg += "  |  Oldest mark vanishes next move!";
                }
            } else if (g_currentGame == GAME_WORD) {
                char letterBuf[4] = {};
                GetWindowTextA(g_editWordChar, letterBuf, sizeof(letterBuf));
                char chosen = std::isalpha(static_cast<unsigned char>(letterBuf[0]))
                    ? static_cast<char>(std::toupper(static_cast<unsigned char>(letterBuf[0])))
                    : 'A';
                statusMsg += "  |  Cell (" + std::to_string(g_targetRow + 1) + "," +
                             std::to_string(g_targetCol + 1) + ")  Letter: " + chosen;
            }
        }
    }

    SetWindowTextA(g_statusText, statusMsg.c_str());

    for (int r = 0; r < g_rows; ++r) {
        for (int c = 0; c < g_cols; ++c) {
            if (g_cells[r][c] && IsPlayableShapeCell(g_currentGame, r, c)) {
                InvalidateRect(g_cells[r][c], nullptr, TRUE);
            }
        }
    }

    if (isOver) {
        g_matchStarted = false;
        g_matchEndedManually = false;
        StopAITimer(hwnd);
        MessageBoxA(hwnd, statusMsg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
    }
}

// Initializes board and engine; autoStart == false keeps AI vs AI idle until Start is clicked
void SetupMatchState(HWND hwnd, bool autoStart) {
    StopAITimer(hwnd);
    g_aiStepsExecuted = 0;
    g_matchStarted = autoStart;
    g_matchEndedManually = false;
    g_hasLastMove = false;
    g_lastMoveRow = -1;
    g_lastMoveCol = -1;
    g_targetRow = 0;
    g_targetCol = 0;

    int gameIdx = (int)SendMessageA(g_comboGame, CB_GETCURSEL, 0, 0);
    if (gameIdx < 0) gameIdx = 0;
    g_currentGame = static_cast<GameID>(gameIdx);

    SyncPlayerTypeDropdownsForGame(g_currentGame);

    int p1Type = (int)SendMessageA(g_comboP1Type, CB_GETCURSEL, 0, 0);
    int p2Type = (int)SendMessageA(g_comboP2Type, CB_GETCURSEL, 0, 0);
    if (p1Type < 0) p1Type = 0;
    if (p2Type < 0) p2Type = 0;

    g_isNumerical = (g_currentGame == GAME_NUMERICAL);
    g_hasSelectedOrigin = false;
    g_originRow = -1;
    g_originCol = -1;

    g_charEngine.reset();
    g_intEngine.reset();

    CreateBoardButtons(hwnd);
    UpdateExtraControls();

    if (g_isNumerical) {
        auto board = std::make_shared<NumericalBoard>();
        auto p1 = CreateIntPlayer("Player 1 (Odd)", 1, p1Type);
        auto p2 = CreateIntPlayer("Player 2 (Even)", 2, p2Type);
        g_intEngine = std::make_unique<bgf::GameEngine<int>>(board, std::array{ p1, p2 }, nullptr);
    } else {
        std::shared_ptr<bgf::Board<char>> board;
        char s1 = 'X';
        char s2 = 'O';

        switch (g_currentGame) {
            case GAME_SUS:
                board = std::make_shared<SUSBoard>();
                s1 = 'S';
                s2 = 'U';
                break;
            case GAME_FOUR_IN_A_ROW: board = std::make_shared<FourInARowBoard>(); break;
            case GAME_5X5:           board = std::make_shared<Tic_Tac_5x5>(); break;
            case GAME_WORD:
                board = std::make_shared<Word_Tic_Tac>();
                s1 = '1';
                s2 = '2';
                break;
            case GAME_MISERE:        board = std::make_shared<MisereBoard>(); break;
            case GAME_DIAMOND:       board = std::make_shared<DiamondBoard>(); break;
            case GAME_4X4:           board = std::make_shared<FourByFourBoard>(); break;
            case GAME_PYRAMID:       board = std::make_shared<PyramidBoard>(); break;
            case GAME_INFINITY:      board = std::make_shared<InfinityBoard>(); break;
            case GAME_MEMORY:        board = std::make_shared<MemoryBoard>(); break;
            default:                 board = std::make_shared<InfinityBoard>(); break;
        }

        std::string n1 = (g_currentGame == GAME_SUS) ? "Player S" :
                         (g_currentGame == GAME_WORD) ? "Player 1" : "Player X";
        std::string n2 = (g_currentGame == GAME_SUS) ? "Player U" :
                         (g_currentGame == GAME_WORD) ? "Player 2" : "Player O";

        auto p1 = CreateCharPlayer(g_currentGame, n1, s1, p1Type);
        auto p2 = CreateCharPlayer(g_currentGame, n2, s2, p2Type);

        // nullptr UI because Win32 handles rendering and input directly
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    }

    if (autoStart) {
        SyncAITurns(hwnd);
    }
    UpdateScreen(hwnd);
}

// ============================================================================
// Human Move Input & Keyboard Navigation Helpers (Word & Numerical)
// ============================================================================

// Submits a letter move for Word Tic-Tac-Toe at (row, col) and advances AI if needed
bool SubmitWordMoveAt(HWND hwnd, int row, int col, char letter) {
    if (!g_charEngine || g_currentGame != GAME_WORD) return false;
    if (g_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS) return false;
    if (g_charEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return false;

    char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    if (!std::isalpha(static_cast<unsigned char>(upper))) return false;

    const auto beforeChar = g_charEngine->get_board().get_display_matrix();
    if (g_charEngine->submit_move(bgf::Move<char>(row, col, upper))) {
        g_targetRow = row;
        g_targetCol = col;
        RecordLastMoveFromDiff(beforeChar, {});
        SyncAITurns(hwnd);
        UpdateScreen(hwnd);
        return true;
    }
    return false;
}

// Submits a chosen number move for Numerical Tic-Tac-Toe at (row, col) and advances AI if needed
bool SubmitNumericalMoveAt(HWND hwnd, int row, int col, int chosenNum) {
    if (!g_isNumerical || !g_intEngine || g_currentGame != GAME_NUMERICAL) return false;
    if (g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS) return false;
    if (g_intEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return false;

    const auto beforeInt = g_intEngine->get_board().get_display_matrix();
    if (g_intEngine->submit_move(bgf::Move<int>(row, col, chosenNum))) {
        g_targetRow = row;
        g_targetCol = col;
        RecordLastMoveFromDiff({}, beforeInt);
        SyncAITurns(hwnd);
        UpdateScreen(hwnd);
        return true;
    }
    return false;
}

// Moves the keyboard target cell cursor for Word or Numerical Tic-Tac-Toe using Arrow keys
void MoveKeyboardTargetCell(HWND hwnd, int dRow, int dCol) {
    if ((g_currentGame != GAME_WORD && g_currentGame != GAME_NUMERICAL) ||
        !g_matchStarted || g_aiTimerRunning) {
        return;
    }
    g_targetRow = std::clamp(g_targetRow + dRow, 0, g_rows - 1);
    g_targetCol = std::clamp(g_targetCol + dCol, 0, g_cols - 1);
    UpdateScreen(hwnd);
}

void HandleCellClick(HWND hwnd, int row, int col) {
    if (!g_matchStarted || g_aiTimerRunning) {
        return;
    }

    if (g_isNumerical && g_intEngine) {
        if (g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        if (g_intEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;

        g_targetRow = row;
        g_targetCol = col;

        int selIdx = (int)SendMessageA(g_comboNumChoice, CB_GETCURSEL, 0, 0);
        if (selIdx == CB_ERR) {
            UpdateScreen(hwnd);
            return;
        }

        char buf[16] = {};
        SendMessageA(g_comboNumChoice, CB_GETLBTEXT, selIdx, (LPARAM)buf);
        int chosenNum = std::atoi(buf);

        if (!SubmitNumericalMoveAt(hwnd, row, col, chosenNum)) {
            UpdateScreen(hwnd);
        }
        return;
    }

    if (!g_charEngine || g_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
    if (g_charEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;

    char sym = g_charEngine->get_current_player().get_symbol();

    if (g_currentGame == GAME_WORD) {
        g_targetRow = row;
        g_targetCol = col;

        char buf[8] = {};
        GetWindowTextA(g_editWordChar, buf, sizeof(buf));
        if (!std::isalpha(static_cast<unsigned char>(buf[0]))) {
            UpdateScreen(hwnd);
            MessageBoxA(hwnd, "Type a letter (A-Z) on the keyboard or in the Letter box first.",
                        "Input Needed", MB_OK | MB_ICONWARNING);
            return;
        }
        if (!SubmitWordMoveAt(hwnd, row, col, buf[0])) {
            UpdateScreen(hwnd);
        }
        return;
    }

    if (g_currentGame == GAME_4X4) {
        const auto matrix = g_charEngine->get_board().get_board_matrix();

        if (!g_hasSelectedOrigin) {
            if (matrix[row][col] == sym) {
                g_hasSelectedOrigin = true;
                g_originRow = row;
                g_originCol = col;
                UpdateScreen(hwnd);
            }
            return;
        }

        if (row == g_originRow && col == g_originCol) {
            g_hasSelectedOrigin = false;
            UpdateScreen(hwnd);
            return;
        }

        if (matrix[row][col] == sym) {
            g_originRow = row;
            g_originCol = col;
            UpdateScreen(hwnd);
            return;
        }

        const auto beforeChar = g_charEngine->get_board().get_display_matrix();
        bgf::Move<char> slideMove(row, col, sym, g_originRow, g_originCol);
        g_hasSelectedOrigin = false;

        if (g_charEngine->submit_move(slideMove)) {
            RecordLastMoveFromDiff(beforeChar, {});
            SyncAITurns(hwnd);
        }
        UpdateScreen(hwnd);
        return;
    }

    const auto beforeChar = g_charEngine->get_board().get_display_matrix();
    if (g_charEngine->submit_move(bgf::Move<char>(row, col, sym))) {
        RecordLastMoveFromDiff(beforeChar, {});
        SyncAITurns(hwnd);
        UpdateScreen(hwnd);
    }
}

// ============================================================================
// Win32 Window Procedure
// ============================================================================

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            INITCOMMONCONTROLSEX icc = {};
            icc.dwSize = sizeof(icc);
            icc.dwICC = ICC_BAR_CLASSES | ICC_WIN95_CLASSES;
            InitCommonControlsEx(&icc);

            g_hbrBgDark = CreateSolidBrush(CLR_BG_DARK);
            g_hbrPanelBg = CreateSolidBrush(CLR_PANEL_BG);
            g_hbrInputBg = CreateSolidBrush(CLR_CELL_EMPTY);

            g_uiFont = CreateFontA(16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            g_smallUiFont = CreateFontA(13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            g_boardFont = CreateFontA(42, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            g_smallBoardFont = CreateFontA(26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            g_lblGame = CreateWindowA("STATIC", "Game:", WS_CHILD | WS_VISIBLE,
                0, 0, 50, 24, hwnd, nullptr, nullptr, nullptr);
            SendMessageA(g_lblGame, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

            g_comboGame = CreateWindowA("COMBOBOX", "",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                0, 0, 200, 260, hwnd, (HMENU)ID_COMBO_GAME, nullptr, nullptr);
            SendMessageA(g_comboGame, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
            AttachKeyForwarding(g_comboGame);
            for (int i = 0; i <= 10; ++i) {
                SendMessageA(g_comboGame, CB_ADDSTRING, 0, (LPARAM)GetGameName(i));
            }
            SendMessageA(g_comboGame, CB_SETCURSEL, 0, 0);

            g_btnStart = CreateWindowA("BUTTON", "Start",
                WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                0, 0, 70, 31, hwnd, (HMENU)ID_BTN_START, nullptr, nullptr);
            SendMessageA(g_btnStart, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
            AttachKeyForwarding(g_btnStart);

            g_btnRestart = CreateWindowA("BUTTON", "Restart",
                WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                0, 0, 78, 31, hwnd, (HMENU)ID_BTN_RESTART, nullptr, nullptr);
            SendMessageA(g_btnRestart, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
            AttachKeyForwarding(g_btnRestart);

            g_btnEnd = CreateWindowA("BUTTON", "End",
                WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                0, 0, 60, 31, hwnd, (HMENU)ID_BTN_END, nullptr, nullptr);
            SendMessageA(g_btnEnd, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
            AttachKeyForwarding(g_btnEnd);

            g_btnHelp = CreateWindowA("BUTTON", "Help",
                WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                0, 0, 64, 31, hwnd, (HMENU)ID_BTN_HELP, nullptr, nullptr);
            SendMessageA(g_btnHelp, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
            AttachKeyForwarding(g_btnHelp);

            g_lblP1 = CreateWindowA("STATIC", "P1:", WS_CHILD | WS_VISIBLE,
                0, 0, 30, 24, hwnd, nullptr, nullptr, nullptr);
            SendMessageA(g_lblP1, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

            g_comboP1Type = CreateWindowA("COMBOBOX", "",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
                0, 0, 104, 140, hwnd, (HMENU)ID_COMBO_P1_TYPE, nullptr, nullptr);
            SendMessageA(g_comboP1Type, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
            AttachKeyForwarding(g_comboP1Type);

            g_lblP2 = CreateWindowA("STATIC", "P2:", WS_CHILD | WS_VISIBLE,
                0, 0, 30, 24, hwnd, nullptr, nullptr, nullptr);
            SendMessageA(g_lblP2, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

            g_comboP2Type = CreateWindowA("COMBOBOX", "",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
                0, 0, 104, 140, hwnd, (HMENU)ID_COMBO_P2_TYPE, nullptr, nullptr);
            SendMessageA(g_comboP2Type, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
            AttachKeyForwarding(g_comboP2Type);

            g_lblSpeed = CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE,
                0, 0, 112, 24, hwnd, nullptr, nullptr, nullptr);
            SendMessageA(g_lblSpeed, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

            g_sliderSpeed = CreateWindowA(
                TRACKBAR_CLASSA, "",
                WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS,
                0, 0, 102, 28, hwnd, (HMENU)ID_SLIDER_AI_SPEED, nullptr, nullptr
            );
            SendMessageA(g_sliderSpeed, TBM_SETRANGE, TRUE, MAKELONG(MIN_AI_SPEED_STEP, MAX_AI_SPEED_STEP));
            SendMessageA(g_sliderSpeed, TBM_SETPOS, TRUE, DEFAULT_AI_SPEED_STEP);
            AttachKeyForwarding(g_sliderSpeed);
            g_aiSpeedStep = DEFAULT_AI_SPEED_STEP;

            g_btnSpeedSlow = CreateWindowA("BUTTON", "Slow",
                WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                0, 0, 46, 26, hwnd, (HMENU)ID_BTN_SPEED_SLOW, nullptr, nullptr);
            AttachKeyForwarding(g_btnSpeedSlow);

            g_btnSpeedNormal = CreateWindowA("BUTTON", "Norm",
                WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                0, 0, 46, 26, hwnd, (HMENU)ID_BTN_SPEED_NORMAL, nullptr, nullptr);
            AttachKeyForwarding(g_btnSpeedNormal);

            g_btnSpeedFast = CreateWindowA("BUTTON", "Fast",
                WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                0, 0, 46, 26, hwnd, (HMENU)ID_BTN_SPEED_FAST, nullptr, nullptr);
            AttachKeyForwarding(g_btnSpeedFast);

            RefreshSpeedControlsVisuals();

            SyncPlayerTypeDropdownsForGame(GAME_SUS);
            SendMessageA(g_comboP1Type, CB_SETCURSEL, 0, 0);
            SendMessageA(g_comboP2Type, CB_SETCURSEL, 2, 0);

            g_extraLabel = CreateWindowA("STATIC", "", WS_CHILD | SS_RIGHT,
                0, 0, 155, 24, hwnd, nullptr, nullptr, nullptr);
            SendMessageA(g_extraLabel, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

            g_editWordChar = CreateWindowA("EDIT", "A",
                WS_CHILD | WS_BORDER | ES_CENTER | ES_UPPERCASE,
                0, 0, 44, 28, hwnd, (HMENU)ID_EDIT_WORD_CHAR, nullptr, nullptr);
            SendMessageA(g_editWordChar, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
            SendMessageA(g_editWordChar, EM_LIMITTEXT, 1, 0);
            AttachKeyForwarding(g_editWordChar);

            g_comboNumChoice = CreateWindowA("COMBOBOX", "",
                WS_CHILD | CBS_DROPDOWNLIST,
                0, 0, 56, 160, hwnd, (HMENU)ID_COMBO_NUM_CHOICE, nullptr, nullptr);
            SendMessageA(g_comboNumChoice, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
            AttachKeyForwarding(g_comboNumChoice);

            g_statusText = CreateWindowA("STATIC", "",
                WS_CHILD | WS_VISIBLE | SS_CENTER,
                0, 0, 500, 28, hwnd, nullptr, nullptr, nullptr);
            SendMessageA(g_statusText, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

            SetupMatchState(hwnd, false);
            return 0;
        }

        case WM_SIZE: {
            LayoutControls(hwnd);
            return 0;
        }

        case WM_ERASEBKGND: {
            HDC hdc = (HDC)wParam;
            RECT rc = {};
            GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, g_hbrBgDark);

            if (rc.right - rc.left > 24) {
                HBRUSH cardBrush = CreateSolidBrush(CLR_PANEL_BG);
                HPEN cardPen = CreatePen(PS_SOLID, 1, CLR_PANEL_BORDER);
                HGDIOBJ oldB = SelectObject(hdc, cardBrush);
                HGDIOBJ oldP = SelectObject(hdc, cardPen);
                RoundRect(hdc, 10, 8, rc.right - 10, g_panelCardBottom, 10, 10);
                SelectObject(hdc, oldP);
                SelectObject(hdc, oldB);
                DeleteObject(cardPen);
                DeleteObject(cardBrush);
            }
            return 1;
        }

        case WM_CTLCOLORSTATIC: {
            HDC hdcStatic = (HDC)wParam;
            HWND hCtl = (HWND)lParam;
            SetBkMode(hdcStatic, TRANSPARENT);
            SetTextColor(hdcStatic, (hCtl == g_statusText) ? CLR_NEON_X_CYAN : CLR_TEXT_LIGHT);
            return (INT_PTR)g_hbrPanelBg;
        }

        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX: {
            HDC hdcCtl = (HDC)wParam;
            SetTextColor(hdcCtl, CLR_TEXT_LIGHT);
            SetBkColor(hdcCtl, CLR_CELL_EMPTY);
            return (INT_PTR)g_hbrInputBg;
        }

        case WM_NOTIFY: {
            const auto* nmhdr = reinterpret_cast<const NMHDR*>(lParam);
            if (nmhdr && nmhdr->hwndFrom == g_sliderSpeed && nmhdr->code == NM_CUSTOMDRAW) {
                return HandleSliderCustomDraw(reinterpret_cast<const NMCUSTOMDRAW*>(lParam));
            }
            break;
        }

        case WM_HSCROLL: {
            if ((HWND)lParam == g_sliderSpeed) {
                int pos = (int)SendMessageA(g_sliderSpeed, TBM_GETPOS, 0, 0);
                SetAISpeedStep(hwnd, pos);
                return 0;
            }
            break;
        }

        // Keyboard target cell selection (Arrow keys) and move submission (Enter) in Word & Numerical
        case WM_KEYDOWN: {
            if ((g_currentGame == GAME_WORD || g_currentGame == GAME_NUMERICAL) &&
                g_matchStarted && !g_aiTimerRunning) {

                if (wParam == VK_LEFT)  { MoveKeyboardTargetCell(hwnd, 0, -1); return 0; }
                if (wParam == VK_RIGHT) { MoveKeyboardTargetCell(hwnd, 0, 1);  return 0; }
                if (wParam == VK_UP)    { MoveKeyboardTargetCell(hwnd, -1, 0); return 0; }
                if (wParam == VK_DOWN)  { MoveKeyboardTargetCell(hwnd, 1, 0);  return 0; }

                if (wParam == VK_RETURN) {
                    if (g_currentGame == GAME_WORD) {
                        char buf[8] = {};
                        GetWindowTextA(g_editWordChar, buf, sizeof(buf));
                        if (std::isalpha(static_cast<unsigned char>(buf[0]))) {
                            SubmitWordMoveAt(hwnd, g_targetRow, g_targetCol, buf[0]);
                        }
                    } else if (g_currentGame == GAME_NUMERICAL) {
                        int selIdx = (int)SendMessageA(g_comboNumChoice, CB_GETCURSEL, 0, 0);
                        if (selIdx != CB_ERR) {
                            char numBuf[16] = {};
                            SendMessageA(g_comboNumChoice, CB_GETLBTEXT, selIdx, (LPARAM)numBuf);
                            SubmitNumericalMoveAt(hwnd, g_targetRow, g_targetCol, std::atoi(numBuf));
                        }
                    }
                    return 0;
                }
            }
            break;
        }

        // Direct keyboard entry: A-Z for Word Tic-Tac-Toe, and 1-9 for Numerical Tic-Tac-Toe
        case WM_CHAR: {
            if (g_currentGame == GAME_WORD && g_matchStarted && !g_aiTimerRunning) {
                unsigned char ch = static_cast<unsigned char>(wParam);
                if (std::isalpha(ch)) {
                    char upperStr[2] = { static_cast<char>(std::toupper(ch)), '\0' };
                    SetWindowTextA(g_editWordChar, upperStr);
                    UpdateScreen(hwnd);
                    return 0;
                }
            } else if (g_currentGame == GAME_NUMERICAL && g_matchStarted && !g_aiTimerRunning) {
                unsigned char ch = static_cast<unsigned char>(wParam);
                if (ch >= '1' && ch <= '9') {
                    int digit = ch - '0';
                    if (SelectNumericalDigitFromKeyboard(digit)) {
                        UpdateScreen(hwnd);
                    }
                    return 0;
                }
            }
            break;
        }

        case WM_DRAWITEM: {
            const auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            if (!dis) break;

            if (dis->CtlID == ID_BTN_START) {
                DrawActionButton(dis, CLR_ACCENT_START);
                return TRUE;
            }
            if (dis->CtlID == ID_BTN_RESTART) {
                DrawActionButton(dis, CLR_ACCENT_RESTART);
                return TRUE;
            }
            if (dis->CtlID == ID_BTN_END) {
                DrawActionButton(dis, CLR_ACCENT_END);
                return TRUE;
            }
            if (dis->CtlID == ID_BTN_HELP) {
                DrawActionButton(dis, CLR_ACCENT_HELP);
                return TRUE;
            }
            if (dis->CtlID == ID_BTN_SPEED_SLOW) {
                DrawSpeedPresetButton(dis, SPEED_PRESET_SLOW);
                return TRUE;
            }
            if (dis->CtlID == ID_BTN_SPEED_NORMAL) {
                DrawSpeedPresetButton(dis, SPEED_PRESET_NORMAL);
                return TRUE;
            }
            if (dis->CtlID == ID_BTN_SPEED_FAST) {
                DrawSpeedPresetButton(dis, SPEED_PRESET_FAST);
                return TRUE;
            }
            if (dis->CtlID >= ID_GRID_BASE && dis->CtlID < ID_GRID_BASE + MAX_ROWS * MAX_COLS) {
                DrawBoardCellButton(dis);
                return TRUE;
            }
            break;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);

            if (id == ID_BTN_START || id == ID_BTN_RESTART) {
                SetupMatchState(hwnd, true);
                return 0;
            }

            if (id == ID_BTN_END) {
                EndCurrentMatch(hwnd);
                return 0;
            }

            if (id == ID_BTN_HELP) {
                MessageBoxA(hwnd, GetGameHelpText(g_currentGame),
                            GetGameName(g_currentGame), MB_OK | MB_ICONINFORMATION);
                return 0;
            }

            if (id == ID_BTN_SPEED_SLOW) {
                SetAISpeedStep(hwnd, SPEED_PRESET_SLOW);
                return 0;
            }
            if (id == ID_BTN_SPEED_NORMAL) {
                SetAISpeedStep(hwnd, SPEED_PRESET_NORMAL);
                return 0;
            }
            if (id == ID_BTN_SPEED_FAST) {
                SetAISpeedStep(hwnd, SPEED_PRESET_FAST);
                return 0;
            }

            if ((id == ID_COMBO_GAME || id == ID_COMBO_P1_TYPE || id == ID_COMBO_P2_TYPE) &&
                code == CBN_SELCHANGE) {
                SetupMatchState(hwnd, false);
                return 0;
            }

            if (id >= ID_GRID_BASE && id < ID_GRID_BASE + MAX_ROWS * MAX_COLS) {
                int offset = id - ID_GRID_BASE;
                int row = offset / MAX_COLS;
                int col = offset % MAX_COLS;
                HandleCellClick(hwnd, row, col);
                return 0;
            }
            return 0;
        }

        case WM_TIMER: {
            if (wParam == TIMER_AI_TURN) {
                if (!IsCurrentTurnNonHuman() || !ExecuteSingleAIStep()) {
                    StopAITimer(hwnd);
                    UpdateScreen(hwnd);
                    return 0;
                }

                UpdateScreen(hwnd);

                if (!IsCurrentTurnNonHuman()) {
                    StopAITimer(hwnd);
                }
                return 0;
            }
            break;
        }

        case WM_DESTROY: {
            StopAITimer(hwnd);
            DestroyBoardButtons();
            if (g_uiFont) DeleteObject(g_uiFont);
            if (g_smallUiFont) DeleteObject(g_smallUiFont);
            if (g_boardFont) DeleteObject(g_boardFont);
            if (g_smallBoardFont) DeleteObject(g_smallBoardFont);
            if (g_hbrBgDark) DeleteObject(g_hbrBgDark);
            if (g_hbrPanelBg) DeleteObject(g_hbrPanelBg);
            if (g_hbrInputBg) DeleteObject(g_hbrInputBg);
            PostQuitMessage(0);
            return 0;
        }
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// ============================================================================
// WinMain Entry Point
// ============================================================================

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "FCAIBoardGamesGUI";
    wc.hbrBackground = nullptr;
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    RegisterClassA(&wc);

    g_hWnd = CreateWindowA(
        "FCAIBoardGamesGUI",
        "CS213 - FCAI Board Games Suite",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        820, 740,
        nullptr, nullptr, hInstance, nullptr
    );

    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return 0;
}
