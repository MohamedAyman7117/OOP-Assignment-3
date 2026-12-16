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

// GDI+ gives us anti-aliased shapes, gradients and glow effects
using std::min;
using std::max;
#include <objidl.h>
#include <gdiplus.h>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdiplus.lib")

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
    ID_BTN_GAMES_HUB = 23,           // Returns from an active game view to the 11-game hub
    ID_HUB_GAME_BASE = 2000,         // Launcher card buttons map to ID_HUB_GAME_BASE + gameIndex (0..10)
    ID_GRID_BASE = 1000              // Cell (r, c) maps to ID_GRID_BASE + (r * MAX_COLS + c)
};

// Subclass identifier for forwarding keyboard events from child controls to the main window
static constexpr UINT_PTR KEY_FORWARD_SUBCLASS_ID = 7001;

// Timer ID used to step AI vs AI turns incrementally on the UI thread
enum TimerID {
    TIMER_AI_TURN = 1,
    TIMER_ANIM = 2      // Short "pop-in" animation for the newest mark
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
static constexpr COLORREF CLR_BOARD_PLATE    = RGB(17, 23, 38);   // Raised plate behind the board grid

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
HWND g_btnGamesHub = nullptr;
HWND g_statusText = nullptr;

// Launcher / Hub state: when true, the startup game selection cards are shown instead of the board
bool g_inGameHub = true;
std::vector<HWND> g_hubGameButtons;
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

// Hover tracking (for glow effects) and the board plate rectangle drawn behind the grid
HWND g_hoverWnd = nullptr;
RECT g_boardPlate = {};
bool g_hasBoardPlate = false;
HFONT g_titleFont = nullptr;          // Title shown in the top-left of the control panel
int g_cellsGame = -1;                 // Game the current cell controls were built for (reused between matches)
ULONGLONG g_lastMoveTick = 0;         // When the newest mark was placed (drives the pop-in animation)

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
void ShowGameHub(HWND hwnd);
void LaunchGameFromHub(HWND hwnd, GameID gameId);
void UpdateHubAndBoardVisibility();
// Forward-declared because LaunchGameFromHub calls SetupMatchState before its definition
void SetupMatchState(HWND hwnd, bool autoStart);
bool IsCurrentTurnNonHuman();
bool ExecuteSingleAIStep();
bool SubmitWordMoveAt(HWND hwnd, int row, int col, char letter);
bool SubmitNumericalMoveAt(HWND hwnd, int row, int col, int chosenNum);
void AttachKeyForwarding(HWND hChild);

// ============================================================================
// Visual effects helpers (GDI+ anti-aliasing, gradients, neon glow, double buffering)
// ============================================================================
namespace fx {

inline Gdiplus::Color Col(COLORREF c, int a = 255) {
    return Gdiplus::Color(static_cast<BYTE>(a), GetRValue(c), GetGValue(c), GetBValue(c));
}

// Lightens (d > 0) or darkens (d < 0) a color
inline COLORREF Shade(COLORREF c, int d) {
    return RGB(std::clamp(static_cast<int>(GetRValue(c)) + d, 0, 255),
               std::clamp(static_cast<int>(GetGValue(c)) + d, 0, 255),
               std::clamp(static_cast<int>(GetBValue(c)) + d, 0, 255));
}

// Blends color a toward color b by pct percent (0..100)
inline COLORREF Blend(COLORREF a, COLORREF b, int pct) {
    return RGB((GetRValue(a) * (100 - pct) + GetRValue(b) * pct) / 100,
               (GetGValue(a) * (100 - pct) + GetGValue(b) * pct) / 100,
               (GetBValue(a) * (100 - pct) + GetBValue(b) * pct) / 100);
}

inline void Smooth(Gdiplus::Graphics& g) {
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
}

inline void RoundPath(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float r) {
    float d = std::min(r * 2.0f, std::min(w, h));
    if (d < 1.0f) d = 1.0f;
    p.AddArc(x, y, d, d, 180.0f, 90.0f);
    p.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    p.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    p.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    p.CloseFigure();
}

// Vertical-gradient rounded rectangle with optional border
inline void FillRound(Gdiplus::Graphics& g, float x, float y, float w, float h, float r,
                      COLORREF top, COLORREF bottom, COLORREF border, float bw, int borderAlpha = 255) {
    if (w < 2.0f || h < 2.0f) return;
    Gdiplus::GraphicsPath path;
    RoundPath(path, x, y, w, h, r);
    Gdiplus::LinearGradientBrush br(Gdiplus::RectF(x, y, w, h), Col(top), Col(bottom),
                                    Gdiplus::LinearGradientModeVertical);
    g.FillPath(&br, &path);
    if (bw > 0.0f) {
        Gdiplus::Pen pen(Col(border, borderAlpha), bw);
        pen.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPath(&pen, &path);
    }
}

// Soft outer glow made of stacked translucent strokes
inline void Glow(Gdiplus::Graphics& g, Gdiplus::GraphicsPath& path, COLORREF c, int layers = 4, int alpha = 26) {
    for (int i = layers; i >= 1; --i) {
        Gdiplus::Pen pen(Col(c, alpha), 1.0f + i * 2.5f);
        pen.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPath(&pen, &path);
    }
}

inline void GlowLine(Gdiplus::Graphics& g, COLORREF c, float pw, float x1, float y1, float x2, float y2) {
    for (int i = 4; i >= 1; --i) {
        Gdiplus::Pen p(Col(c, 26), pw + i * 3.5f);
        p.SetStartCap(Gdiplus::LineCapRound);
        p.SetEndCap(Gdiplus::LineCapRound);
        g.DrawLine(&p, x1, y1, x2, y2);
    }
    Gdiplus::Pen core(Col(c), pw);
    core.SetStartCap(Gdiplus::LineCapRound);
    core.SetEndCap(Gdiplus::LineCapRound);
    g.DrawLine(&core, x1, y1, x2, y2);

    Gdiplus::Pen hi(Col(Blend(c, RGB(255, 255, 255), 60), 210), std::max(1.5f, pw * 0.35f));
    hi.SetStartCap(Gdiplus::LineCapRound);
    hi.SetEndCap(Gdiplus::LineCapRound);
    g.DrawLine(&hi, x1, y1, x2, y2);
}

inline void GlowEllipse(Gdiplus::Graphics& g, COLORREF c, float pw, float x, float y, float w, float h) {
    for (int i = 4; i >= 1; --i) {
        Gdiplus::Pen p(Col(c, 26), pw + i * 3.5f);
        g.DrawEllipse(&p, x, y, w, h);
    }
    Gdiplus::Pen core(Col(c), pw);
    g.DrawEllipse(&core, x, y, w, h);
    Gdiplus::Pen hi(Col(Blend(c, RGB(255, 255, 255), 60), 210), std::max(1.5f, pw * 0.35f));
    g.DrawEllipse(&hi, x, y, w, h);
}

// Plain GDI text (ClearType) drawn onto a double-buffered DC
inline void Text(HDC dc, const char* s, RECT r, HFONT font, COLORREF col, UINT fmt) {
    HGDIOBJ old = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, col);
    DrawTextA(dc, s, -1, &r, fmt | DT_NOPREFIX);
    SelectObject(dc, old);
}

// Off-screen buffer: everything is drawn to memory, then blitted once (no flicker)
struct Canvas {
    HDC dst;
    RECT rc;
    int w, h;
    HDC mem;
    HBITMAP bmp;
    HGDIOBJ oldBmp;

    Canvas(HDC hdc, const RECT& r, COLORREF backdrop) : dst(hdc), rc(r) {
        w = r.right - r.left;
        h = r.bottom - r.top;
        mem = CreateCompatibleDC(hdc);
        bmp = CreateCompatibleBitmap(hdc, w, h);
        oldBmp = SelectObject(mem, bmp);
        HBRUSH b = CreateSolidBrush(backdrop);
        RECT lr = { 0, 0, w, h };
        FillRect(mem, &lr, b);
        DeleteObject(b);
    }
    ~Canvas() {
        BitBlt(dst, rc.left, rc.top, w, h, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldBmp);
        DeleteObject(bmp);
        DeleteDC(mem);
    }
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;
};

} // namespace fx

// Updates a control's text only when it really changed (avoids needless repaints = flicker)
static void SetTextIfChanged(HWND h, const char* s) {
    if (!h) return;
    char cur[256] = {};
    GetWindowTextA(h, cur, sizeof(cur));
    if (std::strcmp(cur, s) != 0) SetWindowTextA(h, s);
}

// Freezes painting of the main window while many controls are shown/hidden/moved,
// then repaints everything once at the end (removes the stutter when switching screens)
struct RedrawBatch {
    HWND h;
    bool active;
    explicit RedrawBatch(HWND hw) : h(hw), active(hw && IsWindowVisible(hw) != 0) {
        if (active) SendMessageA(h, WM_SETREDRAW, FALSE, 0);
    }
    ~RedrawBatch() {
        if (active) {
            SendMessageA(h, WM_SETREDRAW, TRUE, 0);
            RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        }
    }
    RedrawBatch(const RedrawBatch&) = delete;
    RedrawBatch& operator=(const RedrawBatch&) = delete;
};

// Starts the short animation that makes the newest mark "pop" into its cell
static void StartMoveAnimation() {
    g_lastMoveTick = GetTickCount64();
    if (g_hWnd) SetTimer(g_hWnd, TIMER_ANIM, 16, nullptr);
}


// ============================================================================
// Child Control Keyboard Forwarding (Fixes Focus Capture on Buttons/Sliders)
// ============================================================================

// Forwards Arrow keys, Enter, and direct A-Z / 1-9 typing from child controls to g_hWnd
// when Word or Numerical mode is active so clicking a cell never traps keyboard input
LRESULT CALLBACK KeyForwardSubclassProc(
    HWND hChild, UINT msg, WPARAM wParam, LPARAM lParam,
    UINT_PTR uIdSubclass, DWORD_PTR /*dwRefData*/) {

    // Owner-drawn buttons paint every pixel themselves: skipping the default erase removes the flashing
    if (msg == WM_ERASEBKGND) {
        char cls[16] = {};
        GetClassNameA(hChild, cls, sizeof(cls));
        if (lstrcmpiA(cls, "Button") == 0 &&
            (GetWindowLongA(hChild, GWL_STYLE) & BS_TYPEMASK) == BS_OWNERDRAW) {
            return 1;
        }
    }

    // Hover tracking so buttons/cards/cells can light up under the mouse
    if (msg == WM_MOUSEMOVE) {
        if (g_hoverWnd != hChild) {
            HWND prev = g_hoverWnd;
            g_hoverWnd = hChild;
            if (prev) InvalidateRect(prev, nullptr, FALSE);
            InvalidateRect(hChild, nullptr, FALSE);
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hChild, 0 };
            TrackMouseEvent(&tme);
        }
    } else if (msg == WM_MOUSELEAVE) {
        if (g_hoverWnd == hChild) {
            g_hoverWnd = nullptr;
            InvalidateRect(hChild, nullptr, FALSE);
        }
    }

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
    g_hoverWnd = nullptr;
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


// ============================================================================
// Game Selection Hub (Startup Launcher Screen for All 11 Games)
// ============================================================================

// Returns a concise subtitle (board shape and special mechanic) for each hub card
const char* GetGameHubSubtitle(int gameId) {
    switch (gameId) {
        case GAME_SUS:           return "3x3  |  Score S-U-S lines";
        case GAME_FOUR_IN_A_ROW: return "6x7  |  Drop & connect 4";
        case GAME_5X5:           return "5x5  |  Most 3-in-a-row (24 moves)";
        case GAME_WORD:          return "3x3  |  Form 3-letter words";
        case GAME_MISERE:        return "3x3  |  Avoid 3-in-a-row";
        case GAME_DIAMOND:       return "5x5  |  Line of 3 + line of 4";
        case GAME_4X4:           return "4x4  |  Slide piece to neighbor";
        case GAME_PYRAMID:       return "3x5  |  Pyramid 3-in-a-row";
        case GAME_NUMERICAL:     return "3x3  |  Odd/Even sum to 15";
        case GAME_INFINITY:      return "3x3  |  Oldest mark fades after 6";
        case GAME_MEMORY:        return "3x3  |  Hidden '*' memory grid";
        default:                 return "Board Game";
    }
}

// Creates the 11 launcher card buttons once during window creation
void CreateHubGameButtons(HWND hwnd) {
    g_hubGameButtons.clear();
    g_hubGameButtons.reserve(11);

    for (int i = 0; i <= 10; ++i) {
        HWND hCard = CreateWindowA(
            "BUTTON",
            GetGameName(i),
            WS_CHILD | BS_OWNERDRAW,
            0, 0, 220, 74,
            hwnd,
            (HMENU)(INT_PTR)(ID_HUB_GAME_BASE + i),
            nullptr,
            nullptr
        );
        AttachKeyForwarding(hCard);
        g_hubGameButtons.push_back(hCard);
    }
}

// Toggles visibility between the 11-game startup hub and the active game board/controls
void UpdateHubAndBoardVisibility() {
    int showHubCmd = g_inGameHub ? SW_SHOW : SW_HIDE;
    int showGameCmd = g_inGameHub ? SW_HIDE : SW_SHOW;

    // Start / Restart / End / Help only make sense while a game board is open
    if (g_btnStart) ShowWindow(g_btnStart, showGameCmd);
    if (g_btnRestart) ShowWindow(g_btnRestart, showGameCmd);
    if (g_btnEnd) ShowWindow(g_btnEnd, showGameCmd);
    if (g_btnHelp) ShowWindow(g_btnHelp, showGameCmd);
    if (g_lblGame) {
        LONG_PTR st = GetWindowLongPtrA(g_lblGame, GWL_STYLE);
        st = (st & ~static_cast<LONG_PTR>(SS_TYPEMASK)) | (g_inGameHub ? SS_CENTER : SS_LEFT);
        SetWindowLongPtrA(g_lblGame, GWL_STYLE, st);
        InvalidateRect(g_lblGame, nullptr, TRUE);
    }
    SetTextIfChanged(g_lblGame, g_inGameHub ? "Board Games Arena"
                                            : GetGameName(static_cast<int>(g_currentGame)));

    for (HWND hCard : g_hubGameButtons) {
        if (hCard) ShowWindow(hCard, showHubCmd);
    }

    // Keep top row (Game combo, Start, Restart, End, Help, Games Hub) visible in both views
    if (g_btnGamesHub) {
        ShowWindow(g_btnGamesHub, g_inGameHub ? SW_HIDE : SW_SHOW);
    }

    // Hide match-specific controls and board cells while browsing the startup game hub
    if (g_lblP1) ShowWindow(g_lblP1, showGameCmd);
    if (g_comboP1Type) ShowWindow(g_comboP1Type, showGameCmd);
    if (g_lblP2) ShowWindow(g_lblP2, showGameCmd);
    if (g_comboP2Type) ShowWindow(g_comboP2Type, showGameCmd);
    if (g_lblSpeed) ShowWindow(g_lblSpeed, showGameCmd);
    if (g_sliderSpeed) ShowWindow(g_sliderSpeed, showGameCmd);
    if (g_btnSpeedSlow) ShowWindow(g_btnSpeedSlow, showGameCmd);
    if (g_btnSpeedNormal) ShowWindow(g_btnSpeedNormal, showGameCmd);
    if (g_btnSpeedFast) ShowWindow(g_btnSpeedFast, showGameCmd);

    if (g_inGameHub) {
        if (g_extraLabel) ShowWindow(g_extraLabel, SW_HIDE);
        if (g_editWordChar) ShowWindow(g_editWordChar, SW_HIDE);
        if (g_comboNumChoice) ShowWindow(g_comboNumChoice, SW_HIDE);
    } else {
        UpdateExtraControls();
    }

    for (int r = 0; r < g_rows; ++r) {
        for (int c = 0; c < g_cols; ++c) {
            if (!g_cells.empty() && r < (int)g_cells.size() && c < (int)g_cells[r].size() && g_cells[r][c]) {
                bool playable = IsPlayableShapeCell(g_currentGame, r, c);
                ShowWindow(g_cells[r][c], (!g_inGameHub && playable) ? SW_SHOW : SW_HIDE);
            }
        }
    }
}

// Opens the 11-game selection hub and halts any running AI timer
void ShowGameHub(HWND hwnd) {
    RedrawBatch batch(hwnd);
    StopAITimer(hwnd);
    g_matchStarted = false;
    g_matchEndedManually = false;
    g_hasSelectedOrigin = false;
    g_originRow = -1;
    g_originCol = -1;
    g_inGameHub = true;

    UpdateHubAndBoardVisibility();
    LayoutControls(hwnd);
    SetTextIfChanged(g_statusText, "Pick a game below to open its board");
}

// Selects a game from the hub cards and opens its board; the match begins only when Start is pressed
void LaunchGameFromHub(HWND hwnd, GameID gameId) {
    RedrawBatch batch(hwnd);
    int clampedIdx = std::clamp(static_cast<int>(gameId), 0, 10);
    g_currentGame = static_cast<GameID>(clampedIdx);
    g_inGameHub = false;

    SendMessageA(g_comboGame, CB_SETCURSEL, clampedIdx, 0);
    SyncPlayerTypeDropdownsForGame(g_currentGame);
    UpdateHubAndBoardVisibility();
    SetupMatchState(hwnd, false);
    LayoutControls(hwnd);
}

// Draws each game selection card on the startup hub with title, subtitle, and hover/press feedback
void DrawHubGameCard(const DRAWITEMSTRUCT* dis) {
    RECT rc = dis->rcItem;
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;

    int gameIdx = static_cast<int>(dis->CtlID) - ID_HUB_GAME_BASE;
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    bool focused = (dis->itemState & ODS_FOCUS) != 0;
    bool isCurrent = (gameIdx == static_cast<int>(g_currentGame));
    bool hot = (dis->hwndItem == g_hoverWnd);

    static const COLORREF kAccents[5] = {
        CLR_NEON_X_CYAN, CLR_NEON_O_PINK, CLR_NEON_HIDDEN, CLR_BORDER_VALID, CLR_BORDER_LAST
    };
    COLORREF accent = kAccents[((gameIdx % 5) + 5) % 5];

    fx::Canvas cv(dis->hDC, rc, CLR_BG_DARK);
    const float w = static_cast<float>(cv.w);
    const float h = static_cast<float>(cv.h);
    const float inset = pressed ? 4.0f : 3.0f;
    float badgeD = std::clamp(h - 2.0f * inset - 24.0f, 26.0f, 46.0f);
    float badgeX = inset + 16.0f;
    float badgeY = (h - badgeD) / 2.0f;

    {
        Gdiplus::Graphics g(cv.mem);
        fx::Smooth(g);

        COLORREF top = pressed ? RGB(34, 48, 82) : (hot ? RGB(38, 52, 88) : RGB(30, 38, 62));
        COLORREF bot = pressed ? RGB(24, 34, 62) : (hot ? RGB(26, 36, 64) : RGB(20, 26, 44));
        COLORREF border = focused ? CLR_NEON_X_CYAN
                        : (hot ? accent
                        : (isCurrent ? CLR_ACCENT_START : fx::Shade(CLR_CELL_BORDER, -26)));

        if (hot || focused) {
            Gdiplus::GraphicsPath gp;
            fx::RoundPath(gp, inset + 0.5f, inset + 0.5f, w - 2 * inset - 1.0f, h - 2 * inset - 1.0f, 14.0f);
            fx::Glow(g, gp, focused ? CLR_NEON_X_CYAN : accent, 3, 22);
        }
        fx::FillRound(g, inset, inset, w - 2 * inset, h - 2 * inset, 14.0f, top, bot, border,
                      (hot || focused || isCurrent) ? 2.0f : 1.2f);

        // Accent strip along the left edge
        {
            Gdiplus::GraphicsPath strip;
            fx::RoundPath(strip, inset + 6.0f, inset + 14.0f, 4.0f, h - 2 * inset - 28.0f, 2.0f);
            Gdiplus::SolidBrush sb(fx::Col(accent, 230));
            g.FillPath(&sb, &strip);
        }

        // Number badge
        Gdiplus::SolidBrush badgeFill(fx::Col(accent, 38));
        g.FillEllipse(&badgeFill, badgeX, badgeY, badgeD, badgeD);
        Gdiplus::Pen ring(fx::Col(accent, 235), 2.0f);
        g.DrawEllipse(&ring, badgeX, badgeY, badgeD, badgeD);
    }

    // Texts (GDI / ClearType)
    char num[8] = {};
    wsprintfA(num, "%d", gameIdx + 1);
    RECT badgeRc = { static_cast<int>(badgeX), static_cast<int>(badgeY),
                     static_cast<int>(badgeX + badgeD), static_cast<int>(badgeY + badgeD) };
    fx::Text(cv.mem, num, badgeRc, g_uiFont, accent, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    int textLeft = static_cast<int>(badgeX + badgeD + 14.0f);
    int ty = std::max(4, (cv.h - 40) / 2);
    RECT titleRc = { textLeft, ty, cv.w - 14, ty + 22 };
    RECT subRc = { textLeft, ty + 22, cv.w - 14, ty + 42 };
    fx::Text(cv.mem, GetGameName(gameIdx), titleRc, g_uiFont, CLR_TEXT_LIGHT,
             DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    fx::Text(cv.mem, GetGameHubSubtitle(gameIdx), subRc, g_smallUiFont, CLR_TEXT_MUTED,
             DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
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

    // Row 1: Game selector + Start + Restart + End + Help (+ Games Hub button in board view)
    int startBtnW = 68;
    int restartBtnW = 76;
    int endBtnW = 56;
    int helpBtnW = 60;
    int hubBtnW = g_inGameHub ? 0 : 72;
    int lblGameW = 48;
    int gap = 6;
    int extraBtnCount = g_inGameHub ? 4 : 5;
    int minRow1Combo = 140;
    int row1FixedW = lblGameW + startBtnW + restartBtnW + endBtnW + helpBtnW + hubBtnW + extraBtnCount * gap;

    int row2Y = 53;
    int x = margin;

    if (g_inGameHub) {
        // Hub: just the title across the panel
        MoveWindow(g_lblGame, margin, 15, usableWidth, 28, FALSE);
        row2Y = 54;
    } else if (row1FixedW + minRow1Combo <= usableWidth) {
        int comboGameW = usableWidth - row1FixedW;
        // The title takes the space the old game drop-down used (selection now happens in the hub)
        MoveWindow(g_lblGame, x, 15, lblGameW + gap + comboGameW, 28, FALSE);
        x += lblGameW + gap + comboGameW + gap;
        MoveWindow(g_btnStart, x, 13, startBtnW, 31, FALSE);
        x += startBtnW + gap;
        MoveWindow(g_btnRestart, x, 13, restartBtnW, 31, FALSE);
        x += restartBtnW + gap;
        MoveWindow(g_btnEnd, x, 13, endBtnW, 31, FALSE);
        x += endBtnW + gap;
        MoveWindow(g_btnHelp, x, 13, helpBtnW, 31, FALSE);
        x += helpBtnW + gap;
        if (!g_inGameHub && g_btnGamesHub) {
            MoveWindow(g_btnGamesHub, x, 13, hubBtnW, 31, FALSE);
        }
        row2Y = 54;
    } else {
        // Narrow window fallback: put Game combo on top line and action buttons right below it
        MoveWindow(g_lblGame, margin, 11, usableWidth, 28, FALSE);

        int bx = margin;
        MoveWindow(g_btnStart, bx, 47, startBtnW, 29, FALSE);
        bx += startBtnW + gap;
        MoveWindow(g_btnRestart, bx, 47, restartBtnW, 29, FALSE);
        bx += restartBtnW + gap;
        MoveWindow(g_btnEnd, bx, 47, endBtnW, 29, FALSE);
        bx += endBtnW + gap;
        MoveWindow(g_btnHelp, bx, 47, helpBtnW, 29, FALSE);
        bx += helpBtnW + gap;
        if (!g_inGameHub && g_btnGamesHub) {
            MoveWindow(g_btnGamesHub, bx, 47, hubBtnW, 29, FALSE);
        }
        row2Y = 86;
    }

    int row3Y = row2Y;
    x = margin;

    if (!g_inGameHub) {
        // Row 2: P1 & P2 selectors + AI Speed slider + Slow/Normal/Fast presets + optional game input
        int pLblW = 26;
        int pComboW = 104;
        int speedLblW = 112;
        int speedSliderW = 102;
        int presetW = 46;
        int presetsTotalW = 3 * presetW + 2 * 4;

        int row2NeededW = (pLblW + 4 + pComboW + 8) * 2 + speedLblW + 4 + speedSliderW + 8 + presetsTotalW;
        row3Y = row2Y + 38;

        if (row2NeededW <= usableWidth) {
            MoveWindow(g_lblP1, x, row2Y + 4, pLblW, 24, FALSE);
            x += pLblW + 4;
            MoveWindow(g_comboP1Type, x, row2Y, pComboW, 140, FALSE);
            x += pComboW + 8;

            MoveWindow(g_lblP2, x, row2Y + 4, pLblW, 24, FALSE);
            x += pLblW + 4;
            MoveWindow(g_comboP2Type, x, row2Y, pComboW, 140, FALSE);
            x += pComboW + 10;

            MoveWindow(g_lblSpeed, x, row2Y + 4, speedLblW, 24, FALSE);
            x += speedLblW + 4;
            MoveWindow(g_sliderSpeed, x, row2Y, speedSliderW, 28, FALSE);
            x += speedSliderW + 6;

            MoveWindow(g_btnSpeedSlow, x, row2Y + 1, presetW, 26, FALSE);
            x += presetW + 4;
            MoveWindow(g_btnSpeedNormal, x, row2Y + 1, presetW, 26, FALSE);
            x += presetW + 4;
            MoveWindow(g_btnSpeedFast, x, row2Y + 1, presetW, 26, FALSE);
            x += presetW + 10;

            int extraAreaWidth = rightEdge - x;
            if (extraAreaWidth >= 90) {
                if (g_currentGame == GAME_WORD) {
                    int inputW = 44;
                    int lblW = std::max(44, extraAreaWidth - inputW - 6);
                    MoveWindow(g_extraLabel, x, row2Y + 4, lblW, 24, FALSE);
                    MoveWindow(g_editWordChar, x + lblW + 6, row2Y, inputW, 28, FALSE);
                } else if (g_currentGame == GAME_NUMERICAL) {
                    int inputW = 54;
                    int lblW = std::max(36, extraAreaWidth - inputW - 6);
                    MoveWindow(g_extraLabel, x, row2Y + 4, lblW, 24, FALSE);
                    MoveWindow(g_comboNumChoice, x + lblW + 6, row2Y, inputW, 160, FALSE);
                } else if (g_currentGame == GAME_4X4) {
                    MoveWindow(g_extraLabel, x, row2Y + 4, extraAreaWidth, 24, FALSE);
                }
            } else {
                // Place extra game input on its own sub-row if horizontal space is tight
                int ex = margin;
                if (g_currentGame == GAME_WORD) {
                    MoveWindow(g_extraLabel, ex, row3Y + 4, 155, 24, FALSE);
                    MoveWindow(g_editWordChar, ex + 161, row3Y, 44, 28, FALSE);
                    row3Y += 36;
                } else if (g_currentGame == GAME_NUMERICAL) {
                    MoveWindow(g_extraLabel, ex, row3Y + 4, 155, 24, FALSE);
                    MoveWindow(g_comboNumChoice, ex + 161, row3Y, 56, 160, FALSE);
                    row3Y += 36;
                } else if (g_currentGame == GAME_4X4) {
                    MoveWindow(g_extraLabel, ex, row3Y + 4, usableWidth, 24, FALSE);
                    row3Y += 34;
                }
            }
        } else {
            // Wrap P1/P2 onto row2Y and AI speed + presets onto a dedicated row below
            MoveWindow(g_lblP1, x, row2Y + 4, pLblW, 24, FALSE);
            x += pLblW + 4;
            MoveWindow(g_comboP1Type, x, row2Y, pComboW, 140, FALSE);
            x += pComboW + 10;

            MoveWindow(g_lblP2, x, row2Y + 4, pLblW, 24, FALSE);
            x += pLblW + 4;
            MoveWindow(g_comboP2Type, x, row2Y, pComboW, 140, FALSE);

            int speedRowY = row2Y + 36;
            int sx = margin;
            int localSliderW = std::clamp(usableWidth - speedLblW - presetsTotalW - 20, 72, 130);
            MoveWindow(g_lblSpeed, sx, speedRowY + 4, speedLblW, 24, FALSE);
            sx += speedLblW + 4;
            MoveWindow(g_sliderSpeed, sx, speedRowY, localSliderW, 28, FALSE);
            sx += localSliderW + 6;
            MoveWindow(g_btnSpeedSlow, sx, speedRowY + 1, presetW, 26, FALSE);
            sx += presetW + 4;
            MoveWindow(g_btnSpeedNormal, sx, speedRowY + 1, presetW, 26, FALSE);
            sx += presetW + 4;
            MoveWindow(g_btnSpeedFast, sx, speedRowY + 1, presetW, 26, FALSE);

            row3Y = speedRowY + 36;
        }
    }

    // Status row + panel bottom boundary
    const int statusH = 28;
    MoveWindow(g_statusText, margin, row3Y, usableWidth, statusH, FALSE);
    g_panelCardBottom = row3Y + statusH + 10;

    // Remaining space below panel for either the 11-game hub grid or the active game board
    const int boardTop = g_panelCardBottom + 16;
    const int boardBottom = height - margin;
    const int availW = usableWidth;
    const int availH = std::max(120, boardBottom - boardTop);

    g_hasBoardPlate = false;

    if (g_inGameHub) {
        int totalCards = static_cast<int>(g_hubGameButtons.size());
        if (totalCards > 0) {
            const int cardGap = 12;
            int cols = (availW >= 780) ? 3 : ((availW >= 500) ? 2 : 1);
            int rows = (totalCards + cols - 1) / cols;
            int cardW = std::max(180, (availW - (cols - 1) * cardGap) / cols);
            int cardH = std::clamp((availH - (rows - 1) * cardGap) / rows, 56, 110);

            int gridW = cols * cardW + (cols - 1) * cardGap;
            int startX = margin + (availW - gridW) / 2;
            int startY = boardTop;

            for (int i = 0; i < totalCards; ++i) {
                int r = i / cols;
                int c = i % cols;
                int cx = startX + c * (cardW + cardGap);
                int cy = startY + r * (cardH + cardGap);
                MoveWindow(g_hubGameButtons[i], cx, cy, cardW, cardH, FALSE);
            }
        }
        RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        return;
    }

    if (g_cells.empty() || g_rows <= 0 || g_cols <= 0) return;

    const int cellGap = 8;
    int maxCellW = (availW - (g_cols - 1) * cellGap) / g_cols;
    int maxCellH = (availH - (g_rows - 1) * cellGap) / g_rows;
    int btnSize = std::clamp(std::min(maxCellW, maxCellH), 34, 170);

    int gridW = g_cols * btnSize + (g_cols - 1) * cellGap;
    int gridH = g_rows * btnSize + (g_rows - 1) * cellGap;
    int gridStartX = margin + (availW - gridW) / 2;
    int gridStartY = boardTop + (availH - gridH) / 2;

    // Plate rectangle drawn behind the grid (see WM_ERASEBKGND)
    {
        const int platePad = 14;
        g_boardPlate = { gridStartX - platePad, gridStartY - platePad,
                         gridStartX + gridW + platePad, gridStartY + gridH + platePad };
        g_hasBoardPlate = true;
    }

    HFONT cellFont = (btnSize >= 74) ? g_boardFont : g_smallBoardFont;

    for (int r = 0; r < g_rows; ++r) {
        for (int c = 0; c < g_cols; ++c) {
            HWND hBtn = g_cells[r][c];
            if (!hBtn) continue;
            int bx = gridStartX + c * (btnSize + cellGap);
            int by = gridStartY + r * (btnSize + cellGap);
            MoveWindow(hBtn, bx, by, btnSize, btnSize, FALSE);
            SendMessageA(hBtn, WM_SETFONT, (WPARAM)cellFont, FALSE);
        }
    }

    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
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
        const float w = static_cast<float>(rc.right - rc.left);
        const float h = static_cast<float>(rc.bottom - rc.top);

        if (nmcd->dwItemSpec == TBCD_CHANNEL) {
            Gdiplus::Graphics g(hdc);
            fx::Smooth(g);
            float midY = (rc.top + rc.bottom) / 2.0f;

            // Empty track
            fx::FillRound(g, static_cast<float>(rc.left), midY - 3.0f, w, 6.0f, 3.0f,
                          RGB(40, 52, 82), RGB(54, 68, 102), RGB(70, 90, 134), 1.0f);

            // Filled portion (cyan -> pink) up to the current speed step
            int pos = static_cast<int>(SendMessageA(nmcd->hdr.hwndFrom, TBM_GETPOS, 0, 0));
            float t = static_cast<float>(std::clamp(pos, MIN_AI_SPEED_STEP, MAX_AI_SPEED_STEP) - MIN_AI_SPEED_STEP) /
                      static_cast<float>(MAX_AI_SPEED_STEP - MIN_AI_SPEED_STEP);
            float fw = std::max(6.0f, w * t);
            Gdiplus::GraphicsPath fill;
            fx::RoundPath(fill, static_cast<float>(rc.left), midY - 3.0f, fw, 6.0f, 3.0f);
            Gdiplus::LinearGradientBrush lg(
                Gdiplus::PointF(static_cast<float>(rc.left), 0.0f),
                Gdiplus::PointF(static_cast<float>(rc.right), 0.0f),
                fx::Col(CLR_NEON_X_CYAN), fx::Col(CLR_NEON_O_PINK));
            g.FillPath(&lg, &fill);
            return CDRF_SKIPDEFAULT;
        }

        if (nmcd->dwItemSpec == TBCD_THUMB) {
            Gdiplus::Graphics g(hdc);
            fx::Smooth(g);
            fx::FillRound(g, rc.left + 1.0f, rc.top + 2.0f, w - 2.0f, h - 4.0f, (w - 2.0f) / 2.0f,
                          RGB(255, 255, 255), RGB(196, 208, 230), CLR_NEON_X_CYAN, 2.0f);
            return CDRF_SKIPDEFAULT;
        }
    }

    return CDRF_DODEFAULT;
}

// Draws compact speed preset buttons (Slow / Norm / Fast) with crisp borders and active state
void DrawSpeedPresetButton(const DRAWITEMSTRUCT* dis, int presetStep) {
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
    bool hot = (dis->hwndItem == g_hoverWnd);

    COLORREF top = isActive ? RGB(255, 255, 255) : (hot ? RGB(52, 66, 104) : RGB(40, 52, 82));
    COLORREF bot = isActive ? RGB(205, 216, 236) : (hot ? RGB(36, 48, 78) : RGB(28, 38, 62));
    if (pressed) { top = fx::Shade(top, -20); bot = fx::Shade(bot, -20); }
    COLORREF border = isActive ? CLR_NEON_X_CYAN : (hot ? CLR_NEON_X_CYAN : CLR_CELL_BORDER);
    COLORREF textCol = isActive ? CLR_BG_DARK : CLR_TEXT_LIGHT;

    fx::Canvas cv(dis->hDC, rc, CLR_PANEL_BG);
    {
        Gdiplus::Graphics g(cv.mem);
        fx::Smooth(g);
        fx::FillRound(g, 1.0f, 1.0f, cv.w - 2.0f, cv.h - 2.0f, 8.0f, top, bot, border,
                      (isActive || hot) ? 1.8f : 1.0f);
    }

    char text[32] = {};
    GetWindowTextA(dis->hwndItem, text, sizeof(text));
    RECT tr = { 0, pressed ? 1 : 0, cv.w, cv.h + (pressed ? 1 : 0) };
    fx::Text(cv.mem, text, tr, g_smallUiFont, textCol, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// Draws Start, Restart, End, and Help buttons with polished bevel highlight, border, and shadow
void DrawActionButton(const DRAWITEMSTRUCT* dis, COLORREF fillColor) {
    RECT rc = dis->rcItem;
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;

    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    bool focused = (dis->itemState & ODS_FOCUS) != 0;
    bool hot = (dis->hwndItem == g_hoverWnd);

    COLORREF base = pressed ? fx::Shade(fillColor, -34) : (hot ? fx::Shade(fillColor, 22) : fillColor);
    COLORREF top = fx::Shade(base, 40);
    COLORREF bottom = fx::Shade(base, -26);
    COLORREF border = focused ? CLR_WHITE_BRIGHT : fx::Shade(fillColor, -62);

    fx::Canvas cv(dis->hDC, rc, CLR_PANEL_BG);
    {
        Gdiplus::Graphics g(cv.mem);
        fx::Smooth(g);
        const float w = static_cast<float>(cv.w);
        const float h = static_cast<float>(cv.h);

        // Soft drop shadow
        if (!pressed) {
            Gdiplus::GraphicsPath sh;
            fx::RoundPath(sh, 2.0f, 3.0f, w - 4.0f, h - 4.0f, 9.0f);
            Gdiplus::SolidBrush sb(fx::Col(RGB(0, 0, 0), 70));
            g.FillPath(&sb, &sh);
        }

        fx::FillRound(g, 1.5f, 1.5f, w - 4.0f, h - 5.0f, 9.0f, top, bottom, border, focused ? 2.0f : 1.0f);

        // Glossy highlight on the top half
        if (!pressed && w > 16.0f && h > 14.0f) {
            Gdiplus::GraphicsPath gloss;
            fx::RoundPath(gloss, 3.5f, 3.0f, w - 8.0f, (h - 6.0f) * 0.42f, 6.0f);
            Gdiplus::SolidBrush gb(fx::Col(RGB(255, 255, 255), 52));
            g.FillPath(&gb, &gloss);
        }
    }

    char text[64] = {};
    GetWindowTextA(dis->hwndItem, text, sizeof(text));
    RECT tr = { 0, pressed ? 2 : 0, cv.w - 2, cv.h - 3 + (pressed ? 2 : 0) };
    fx::Text(cv.mem, text, tr, g_uiFont, CLR_BG_DARK, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// Draws neon-accented 'X' or 'O' strokes for X/O games (never used for Word Tic-Tac-Toe letters)
bool DrawNeonXO(Gdiplus::Graphics& g, char sym, float w, float h, bool selected) {
    char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(sym)));
    if (upper != 'X' && upper != 'O') {
        return false;
    }

    COLORREF baseColor = (upper == 'X') ? CLR_NEON_X_CYAN : CLR_NEON_O_PINK;
    float m = std::min(w, h);
    float pad = std::max(14.0f, m * 0.27f);
    float pw = std::clamp(m / 11.0f, 4.0f, 9.0f);

    float left = pad, top = pad, right = w - pad, bottom = h - pad;

    if (upper == 'X') {
        fx::GlowLine(g, baseColor, pw, left, top, right, bottom);
        fx::GlowLine(g, baseColor, pw, right, top, left, bottom);
    } else {
        fx::GlowEllipse(g, baseColor, pw, left, top, right - left, bottom - top);
    }

    if (selected) {
        Gdiplus::Pen selPen(fx::Col(CLR_NEON_X_CYAN, 200), 1.5f);
        selPen.SetDashStyle(Gdiplus::DashStyleDot);
        Gdiplus::GraphicsPath sp;
        fx::RoundPath(sp, 5.0f, 5.0f, w - 10.0f, h - 10.0f, 10.0f);
        g.DrawPath(&selPen, &sp);
    }
    return true;
}

// Draws each board square with highlights for 4x4, Word/Numerical target cell, and last move
void DrawBoardCellButton(const DRAWITEMSTRUCT* dis) {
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
    bool hot = (dis->hwndItem == g_hoverWnd) && g_matchStarted;

    COLORREF fillCol = isSelected ? CLR_CELL_SELECTED
                     : (isValidTarget ? CLR_CELL_VALID_DST
                     : (isKeyCursor ? CLR_CELL_CUR_CELL
                     : (isLastMove ? CLR_CELL_LAST_MOVE
                     : (isPressed ? RGB(34, 45, 70) : CLR_CELL_EMPTY))));
    if (hot && !isPressed) fillCol = fx::Shade(fillCol, 9);

    COLORREF borderCol = isSelected ? CLR_NEON_X_CYAN
                       : (isValidTarget ? CLR_BORDER_VALID
                       : (isKeyCursor ? CLR_BORDER_CUR_CELL
                       : (isLastMove ? CLR_BORDER_LAST
                       : (hot ? CLR_NEON_X_CYAN : CLR_CELL_BORDER))));
    bool highlighted = (isSelected || isValidTarget || isKeyCursor || isLastMove || hot);

    std::string trimmed(text);
    while (!trimmed.empty() && trimmed.front() == ' ') trimmed.erase(trimmed.begin());
    while (!trimmed.empty() && trimmed.back() == ' ') trimmed.pop_back();

    char bareChar = 0;
    if (trimmed.size() == 1) {
        bareChar = trimmed[0];
    } else if (trimmed.size() == 3 && trimmed.front() == '[' && trimmed.back() == ']') {
        bareChar = trimmed[1];
    }
    bool drawAsNeonXO = (!trimmed.empty() && g_currentGame != GAME_WORD &&
                         (bareChar == 'X' || bareChar == 'x' || bareChar == 'O' || bareChar == 'o'));

    fx::Canvas cv(dis->hDC, rc, CLR_BOARD_PLATE);
    const float w = static_cast<float>(cv.w);
    const float h = static_cast<float>(cv.h);
    const float inset = isPressed ? 4.0f : 3.0f;

    {
        Gdiplus::Graphics g(cv.mem);
        fx::Smooth(g);

        if (highlighted) {
            Gdiplus::GraphicsPath gp;
            fx::RoundPath(gp, inset + 0.5f, inset + 0.5f, w - 2 * inset - 1.0f, h - 2 * inset - 1.0f, 14.0f);
            fx::Glow(g, gp, borderCol, 3, hot && !isLastMove && !isSelected && !isValidTarget && !isKeyCursor ? 14 : 26);
        }
        fx::FillRound(g, inset, inset, w - 2 * inset, h - 2 * inset, 14.0f,
                      fx::Shade(fillCol, 11), fx::Shade(fillCol, -9), borderCol,
                      highlighted ? 2.0f : 1.2f);

        // Small mint dot marks a legal destination in the sliding 4x4 game
        if (isValidTarget && trimmed.empty()) {
            float rr = std::max(4.0f, std::min(w, h) * 0.09f);
            Gdiplus::SolidBrush dot(fx::Col(CLR_BORDER_VALID, 190));
            g.FillEllipse(&dot, w / 2 - rr, h / 2 - rr, rr * 2, rr * 2);
        }

        if (drawAsNeonXO) {
            // Newest mark pops in with a small overshoot
            float pop = 1.0f;
            if (isLastMove) {
                ULONGLONG age = GetTickCount64() - g_lastMoveTick;
                if (age < 240) {
                    float tt = static_cast<float>(age) / 240.0f;
                    float ease = 1.0f - std::pow(1.0f - tt, 3.0f);
                    pop = 0.55f + 0.45f * ease + 0.12f * std::sin(tt * 3.14159f);
                }
            }
            if (pop != 1.0f) {
                g.TranslateTransform(w / 2, h / 2);
                g.ScaleTransform(pop, pop);
                g.TranslateTransform(-w / 2, -h / 2);
            }
            DrawNeonXO(g, bareChar, w, h, isSelected);
            g.ResetTransform();
        }
    }

    if (!trimmed.empty() && !drawAsNeonXO) {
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

        HFONT fontToUse = (cv.w >= 74) ? g_boardFont : g_smallBoardFont;
        RECT shadowRc = { 0, 2, cv.w, cv.h + 2 };
        RECT textRc = { 0, 0, cv.w, cv.h };
        fx::Text(cv.mem, trimmed.c_str(), shadowRc, fontToUse, fx::Shade(textCol, -150),
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        fx::Text(cv.mem, trimmed.c_str(), textRc, fontToUse, textCol,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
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
                    StartMoveAnimation();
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
                    StartMoveAnimation();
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
                    StartMoveAnimation();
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
            statusMsg = "Choose the players, then press Start to begin";
        }
    } else if (g_isNumerical && g_intEngine) {
        const auto matrix = g_intEngine->get_board().get_display_matrix();
        isOver = (g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

        for (int r = 0; r < g_rows; ++r) {
            for (int c = 0; c < g_cols; ++c) {
                if (matrix[r][c] == 0) {
                    SetTextIfChanged(g_cells[r][c], " ");
                } else {
                    std::string val = std::to_string(matrix[r][c]);
                    SetTextIfChanged(g_cells[r][c], val.c_str());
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

                SetTextIfChanged(g_cells[r][c], label.c_str());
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

    SetTextIfChanged(g_statusText, statusMsg.c_str());

    for (int r = 0; r < g_rows; ++r) {
        for (int c = 0; c < g_cols; ++c) {
            if (g_cells[r][c] && IsPlayableShapeCell(g_currentGame, r, c)) {
                InvalidateRect(g_cells[r][c], nullptr, FALSE);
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

// Shows the freshly created board (e.g. the 4x4 starting tokens) before Start is pressed
static void PreviewBoardCells() {
    if (g_isNumerical || !g_charEngine) return;
    const auto matrix = g_charEngine->get_board().get_display_matrix();
    for (int r = 0; r < g_rows && r < (int)g_cells.size(); ++r) {
        for (int c = 0; c < g_cols && c < (int)g_cells[r].size(); ++c) {
            if (!g_cells[r][c] || !IsPlayableShapeCell(g_currentGame, r, c)) continue;
            char ch = matrix[r][c];
            if (g_currentGame == GAME_WORD && ch == '.') ch = ' ';
            SetTextIfChanged(g_cells[r][c], std::string(1, ch).c_str());
        }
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

    // Rebuild the cell controls only when the game changed; otherwise reuse and blank them (no flicker)
    if (g_cells.empty() || g_cellsGame != static_cast<int>(g_currentGame)) {
        CreateBoardButtons(hwnd);
        g_cellsGame = static_cast<int>(g_currentGame);
    } else {
        for (auto& row : g_cells) {
            for (HWND btn : row) {
                if (btn) SetTextIfChanged(btn, " ");
            }
        }
    }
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
    } else {
        PreviewBoardCells();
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

            g_titleFont = CreateFontA(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            g_lblGame = CreateWindowA("STATIC", "Board Games Arena", WS_CHILD | WS_VISIBLE,
                0, 0, 50, 24, hwnd, nullptr, nullptr, nullptr);
            SendMessageA(g_lblGame, WM_SETFONT, (WPARAM)g_titleFont, TRUE);

            g_comboGame = CreateWindowA("COMBOBOX", "",
                WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,   // never shown: kept only as the game-index holder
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

            g_btnGamesHub = CreateWindowA("BUTTON", "Games",
                WS_CHILD | BS_OWNERDRAW,
                0, 0, 72, 31, hwnd, (HMENU)ID_BTN_GAMES_HUB, nullptr, nullptr);
            SendMessageA(g_btnGamesHub, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
            AttachKeyForwarding(g_btnGamesHub);

            CreateHubGameButtons(hwnd);

            g_statusText = CreateWindowA("STATIC", "",
                WS_CHILD | WS_VISIBLE | SS_CENTER,
                0, 0, 500, 28, hwnd, nullptr, nullptr, nullptr);
            SendMessageA(g_statusText, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

            SetupMatchState(hwnd, false);
            ShowGameHub(hwnd);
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
            if (rc.right <= rc.left || rc.bottom <= rc.top) return 1;

            {
                fx::Canvas cv(hdc, rc, CLR_BG_DARK);
                Gdiplus::Graphics g(cv.mem);
                fx::Smooth(g);
                const float w = static_cast<float>(cv.w);

                // Top control panel card with a neon gradient accent line
                if (cv.w > 24) {
                    fx::FillRound(g, 10.5f, 8.5f, w - 21.0f, static_cast<float>(g_panelCardBottom - 9), 12.0f,
                                  CLR_PANEL_BG, CLR_PANEL_BG, CLR_PANEL_BORDER, 1.0f, 200);

                    Gdiplus::LinearGradientBrush acc(
                        Gdiplus::PointF(28.0f, 0.0f), Gdiplus::PointF(w - 28.0f, 0.0f),
                        fx::Col(CLR_NEON_X_CYAN), fx::Col(CLR_NEON_O_PINK));
                    Gdiplus::Pen accPen(&acc, 2.5f);
                    accPen.SetStartCap(Gdiplus::LineCapRound);
                    accPen.SetEndCap(Gdiplus::LineCapRound);
                    g.DrawLine(&accPen, 28.0f, 9.5f, w - 28.0f, 9.5f);
                }

                // Raised board plate behind the grid
                if (g_hasBoardPlate && !g_inGameHub) {
                    float px = static_cast<float>(g_boardPlate.left);
                    float py = static_cast<float>(g_boardPlate.top);
                    float pw = static_cast<float>(g_boardPlate.right - g_boardPlate.left);
                    float ph = static_cast<float>(g_boardPlate.bottom - g_boardPlate.top);

                    Gdiplus::GraphicsPath pp;
                    fx::RoundPath(pp, px, py, pw, ph, 20.0f);
                    fx::Glow(g, pp, CLR_NEON_X_CYAN, 3, 9);
                    fx::FillRound(g, px, py, pw, ph, 20.0f, CLR_BOARD_PLATE, CLR_BOARD_PLATE,
                                  CLR_PANEL_BORDER, 1.5f, 150);
                }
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

            if (dis->CtlID == ID_BTN_GAMES_HUB) {
                DrawActionButton(dis, CLR_ACCENT_HELP);
                return TRUE;
            }
            if (dis->CtlID >= ID_HUB_GAME_BASE && dis->CtlID < ID_HUB_GAME_BASE + 11) {
                DrawHubGameCard(dis);
                return TRUE;
            }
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

            if (id == ID_BTN_GAMES_HUB) {
                ShowGameHub(hwnd);
                return 0;
            }

            if (id >= ID_HUB_GAME_BASE && id < ID_HUB_GAME_BASE + 11) {
                LaunchGameFromHub(hwnd, static_cast<GameID>(id - ID_HUB_GAME_BASE));
                return 0;
            }

            if (id == ID_BTN_START || id == ID_BTN_RESTART) {
                g_inGameHub = false;
                UpdateHubAndBoardVisibility();
                SetupMatchState(hwnd, true);
                LayoutControls(hwnd);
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
                if (id == ID_COMBO_GAME) {
                    int sel = (int)SendMessageA(g_comboGame, CB_GETCURSEL, 0, 0);
                    if (sel >= 0 && sel <= 10) {
                        g_currentGame = static_cast<GameID>(sel);
                    }
                }
                g_inGameHub = false;
                UpdateHubAndBoardVisibility();
                SetupMatchState(hwnd, false);
                LayoutControls(hwnd);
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
            if (wParam == TIMER_ANIM) {
                if (g_hasLastMove && g_lastMoveRow >= 0 && g_lastMoveRow < (int)g_cells.size() &&
                    g_lastMoveCol >= 0 && g_lastMoveCol < (int)g_cells[g_lastMoveRow].size() &&
                    g_cells[g_lastMoveRow][g_lastMoveCol]) {
                    InvalidateRect(g_cells[g_lastMoveRow][g_lastMoveCol], nullptr, FALSE);
                }
                if (GetTickCount64() - g_lastMoveTick > 280) {
                    KillTimer(hwnd, TIMER_ANIM);
                }
                return 0;
            }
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
            if (g_titleFont) DeleteObject(g_titleFont);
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
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken = 0;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);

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
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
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

    Gdiplus::GdiplusShutdown(gdiplusToken);
    return 0;
}