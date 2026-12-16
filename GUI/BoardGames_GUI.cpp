#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <memory>
#include <string>

// Unchanged framework and game files
#include "BoardGame_Framework.h"

// Games 1..8 (all have Smart AI except Word)
#include "SUS_XO.h"
#include "FourInARow.h"
#include "Tic_Tac_5x5.h"
#include "Word_Tic_Tac.h"
#include "MisereXO_Game.h"
#include "DiamondXO_Game.h"
#include "FourByFourXO_Game.h"
#include "PyramidXO_Game.h"

// Group games 9..11 (no Smart AI)
#include "NumericalXO_Game.h"
#include "InfinityXO_Game.h"
#include "MemoryXO_Game.h"

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------
enum GameID {
    GAME_SUS, GAME_FOUR_IN_A_ROW, GAME_5X5, GAME_WORD, GAME_MISERE, GAME_DIAMOND,
    GAME_4X4, GAME_PYRAMID, GAME_NUMERICAL, GAME_INFINITY, GAME_MEMORY
};

enum {   // control IDs; cell (r, c) has ID 100 + r * MAX_COLS + c
    ID_GAME = 1, ID_P1, ID_P2, ID_START, ID_END, ID_HELP, ID_LETTER, ID_NUMBER, ID_CELL_BASE = 100
};

const int MAX_ROWS = 6, MAX_COLS = 7;     // biggest board is Four-in-a-row (6x7)
const int MIN_CELL = 40, MAX_CELL = 140;  // button size limits in pixels
const int GAP = 5;                        // space between buttons
const int BOARD_TOP = 125;                // y where the board area starts
const int AI_TIMER = 1, AI_DELAY_MS = 400;

// Dark theme colors
const COLORREF CLR_BG     = RGB(13, 17, 27);
const COLORREF CLR_CELL   = RGB(25, 33, 52);
const COLORREF CLR_BORDER = RGB(74, 102, 152);
const COLORREF CLR_TEXT   = RGB(248, 250, 252);
const COLORREF CLR_X      = RGB(0, 235, 255);     // cyan: X, S, odd numbers
const COLORREF CLR_O      = RGB(255, 56, 168);    // pink: O, U, even numbers
const COLORREF CLR_HIDDEN = RGB(184, 118, 255);   // violet: Memory '*'
const COLORREF CLR_WORD   = RGB(125, 211, 252);   // Word XO letters

const char* GAME_NAMES[11] = {
    "1. SUS (3x3)", "2. Four-in-a-row (6x7)", "3. 5x5 Tic-Tac-Toe",
    "4. Word Tic-Tac-Toe", "5. Misere Tic-Tac-Toe", "6. Diamond Tic-Tac-Toe",
    "7. 4x4 Sliding Tic-Tac-Toe", "8. Pyramid Tic-Tac-Toe", "9. Numerical Tic-Tac-Toe",
    "10. Infinity Tic-Tac-Toe", "11. Memory Tic-Tac-Toe"
};

const char* GAME_HELP[11] = {
    "Place S or U. Each S-U-S line gives 1 point. Most points wins.",
    "Click a column. Connect 4 marks to win.",
    "Play until 24 moves. Most three-in-a-rows wins.",
    "Type a letter (A-Z) in the box, then click a cell. Make a valid 3-letter word to win.",
    "Reverse rules: making 3 in a row of your own marks LOSES.",
    "Win with a line of 3 and a line of 4 in different directions.",
    "Click your piece, then click an adjacent empty cell. Align 3 to win.",
    "Align 3 marks on the pyramid board.",
    "Pick a number from the box, then click a cell. P1 = odd, P2 = even. A line summing to 15 wins.",
    "After 6 moves the oldest mark disappears each turn. Align 3 to win.",
    "Marks are hidden ('*'). Remember them and align 3 to win."
};

// ---------------------------------------------------------------------------
// UI handles and game state
// ---------------------------------------------------------------------------
HWND g_cells[MAX_ROWS][MAX_COLS];
HWND g_gameBox, g_p1Box, g_p2Box;        // drop-down lists
HWND g_letterBox, g_numberBox;           // extra inputs (Word / Numerical)
HWND g_statusText;
HFONT g_bigFont, g_uiFont;
HBRUSH g_bgBrush;
int g_fontHeight = 0;                    // height of g_bigFont (changes with the cell size)
bool g_ready = false;                    // true after WM_CREATE finished

// Numerical XO uses int symbols, all other games use char symbols
std::unique_ptr<bgf::GameEngine<char>> g_charGame;
std::unique_ptr<bgf::GameEngine<int>> g_intGame;

int g_game = GAME_SUS;                   // selected game
int g_rows = 3, g_cols = 3;              // board size of the selected game
bool g_playing = false;                  // true only between Start and End / Game Over
bool g_hasOrigin = false;                // 4x4 game: is a piece selected?
int g_originRow = -1, g_originCol = -1;

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------
bool HasSmartAI(int game) { return game < GAME_NUMERICAL && game != GAME_WORD; }

// Diamond and Pyramid do not use every cell of their 5x5 grid
bool IsPlayable(int game, int r, int c) {
    if (game == GAME_DIAMOND) return std::abs(r - 2) + std::abs(c - 2) <= 2;
    if (game == GAME_PYRAMID) return r == 2 || (r == 1 && c >= 1 && c <= 3) || (r == 0 && c == 2);
    return true;
}

void GetDimensions(int game, int& rows, int& cols) {
    rows = 3; cols = 3;
    if (game == GAME_FOUR_IN_A_ROW) { rows = 6; cols = 7; }
    if (game == GAME_5X5 || game == GAME_DIAMOND) { rows = 5; cols = 5; }
    if (game == GAME_4X4) { rows = 4; cols = 4; }
    if (game == GAME_PYRAMID) { rows = 3; cols = 5; }
}

// Can a human (human = true) or an AI (human = false) play right now? Works for both engines
template <class T>
bool CanPlay(const std::unique_ptr<bgf::GameEngine<T>>& g, bool human) {
    return g && g_playing && g->get_status() == bgf::GameStatus::IN_PROGRESS &&
           (g->get_current_player().get_type() == bgf::PlayerType::HUMAN) == human;
}

// Player drop-down: Human, Random AI, and Smart AI (only if the game has one)
void FillPlayerBox(HWND box, bool smart) {
    int old = (int)SendMessageA(box, CB_GETCURSEL, 0, 0);
    int last = smart ? 2 : 1;
    SendMessageA(box, CB_RESETCONTENT, 0, 0);
    SendMessageA(box, CB_ADDSTRING, 0, (LPARAM)"Human");
    SendMessageA(box, CB_ADDSTRING, 0, (LPARAM)"Random AI");
    if (smart) SendMessageA(box, CB_ADDSTRING, 0, (LPARAM)"Smart AI");
    SendMessageA(box, CB_SETCURSEL, (old < 0 || old > last) ? last : old, 0);
}

// Number drop-down: the numbers the current player may still use
void RefreshNumberBox() {
    SendMessageA(g_numberBox, CB_RESETCONTENT, 0, 0);
    const auto* numBoard = dynamic_cast<const NumericalBoard*>(&g_intGame->get_board());
    if (!numBoard) return;

    bool odd = (g_intGame->get_current_player().get_symbol() == 1);
    for (int n : numBoard->get_available_numbers(odd ? NumberParity::ODD : NumberParity::EVEN)) {
        std::string s = std::to_string(n);
        SendMessageA(g_numberBox, CB_ADDSTRING, 0, (LPARAM)s.c_str());
    }
    SendMessageA(g_numberBox, CB_SETCURSEL, 0, 0);
}

// Place / show / hide the 6x7 button grid. The cell size follows the window size.
void SetupBoard(HWND hwnd) {
    GetDimensions(g_game, g_rows, g_cols);

    RECT client;
    GetClientRect(hwnd, &client);
    int availW = client.right - 40;                      // 20 px margin on each side
    int availH = client.bottom - BOARD_TOP - 20;

    // Biggest square cell that fits in the free area
    int byWidth = (availW - (g_cols - 1) * GAP) / g_cols;
    int byHeight = (availH - (g_rows - 1) * GAP) / g_rows;
    int cell = std::clamp(std::min(byWidth, byHeight), MIN_CELL, MAX_CELL);

    // The mark font grows with the cells (rebuilt only when its size changes)
    if (cell * 45 / 100 != g_fontHeight) {
        g_fontHeight = cell * 45 / 100;
        if (g_bigFont) DeleteObject(g_bigFont);
        g_bigFont = CreateFontA(g_fontHeight, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    }

    // Center the board in the free area
    int gridW = g_cols * cell + (g_cols - 1) * GAP;
    int gridH = g_rows * cell + (g_rows - 1) * GAP;
    int left = (client.right - gridW) / 2;
    int top = BOARD_TOP + (availH - gridH) / 2;

    for (int r = 0; r < MAX_ROWS; ++r) {
        for (int c = 0; c < MAX_COLS; ++c) {
            bool show = (r < g_rows && c < g_cols && IsPlayable(g_game, r, c));
            ShowWindow(g_cells[r][c], show ? SW_SHOW : SW_HIDE);
            MoveWindow(g_cells[r][c], left + c * (cell + GAP), top + r * (cell + GAP), cell, cell, TRUE);
        }
    }

    MoveWindow(g_statusText, 20, 90, client.right - 40, 25, TRUE);   // status label stretches
    ShowWindow(g_letterBox, g_game == GAME_WORD ? SW_SHOW : SW_HIDE);
    ShowWindow(g_numberBox, g_game == GAME_NUMERICAL ? SW_SHOW : SW_HIDE);
}

// ---------------------------------------------------------------------------
// Players
// ---------------------------------------------------------------------------
std::shared_ptr<bgf::Player<char>> MakeCharPlayer(const std::string& name, char sym, int type) {
    if (type == 0)
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);

    if (type == 2 && HasSmartAI(g_game)) {
        switch (g_game) {
            case GAME_SUS:           return std::make_shared<SUSMinimaxPlayer>(name, sym);
            case GAME_FOUR_IN_A_ROW: return std::make_shared<FourInARowAI>(name, sym, 4);
            case GAME_5X5:           return std::make_shared<TicTacToe5AIPlayer>(name, sym, 3);
            case GAME_MISERE:        return std::make_shared<MisereMinimaxPlayer>(name, sym);
            case GAME_DIAMOND:       return std::make_shared<DiamondAIPlayer>(name, sym);
            case GAME_4X4:           return std::make_shared<FourByFourAI>(name, sym);
            default:                 return std::make_shared<PyramidAI>(name, sym);
        }
    }
    return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
}

std::shared_ptr<bgf::Player<int>> MakeIntPlayer(const std::string& name, int sym, int type) {
    if (type == 0)
        return std::make_shared<bgf::Player<int>>(name, sym, bgf::PlayerType::HUMAN);
    return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
}

// ---------------------------------------------------------------------------
// AI turns: one AI move every AI_DELAY_MS so the player can see each move
// ---------------------------------------------------------------------------
void ScheduleAI(HWND hwnd) {
    KillTimer(hwnd, AI_TIMER);
    if (CanPlay(g_charGame, false) || CanPlay(g_intGame, false))
        SetTimer(hwnd, AI_TIMER, AI_DELAY_MS, nullptr);
}

// ---------------------------------------------------------------------------
// Update all buttons and the status label from the framework's board
// ---------------------------------------------------------------------------
void UpdateScreen(HWND hwnd) {
    bool isOver = false;
    std::string status = "Choose the players, then press Start";

    if (g_intGame) {
        // ----- Numerical XO (int board) -----
        const auto board = g_intGame->get_board().get_display_matrix();
        isOver = (g_intGame->get_status() != bgf::GameStatus::IN_PROGRESS);

        for (int r = 0; r < g_rows; ++r)
            for (int c = 0; c < g_cols; ++c)
                SetWindowTextA(g_cells[r][c], board[r][c] == 0 ? " " : std::to_string(board[r][c]).c_str());

        if (isOver) {
            status = g_intGame->get_status_message();
        } else {
            RefreshNumberBox();
            status = "Turn: " + g_intGame->get_current_player().get_name() +
                     "  |  pick a number, then click a cell";
        }
    }
    else if (g_charGame) {
        // ----- All other games (char board) -----
        const auto board = g_charGame->get_board().get_display_matrix();
        isOver = (g_charGame->get_status() != bgf::GameStatus::IN_PROGRESS);

        for (int r = 0; r < g_rows; ++r) {
            for (int c = 0; c < g_cols; ++c) {
                if (!IsPlayable(g_game, r, c)) continue;
                std::string text(1, board[r][c] == '.' ? ' ' : board[r][c]);
                if (g_hasOrigin && r == g_originRow && c == g_originCol)
                    text = "[" + text + "]";                   // selected piece (4x4 game)
                SetWindowTextA(g_cells[r][c], text.c_str());
            }
        }

        if (isOver) {
            status = g_charGame->get_status_message();
        } else {
            const auto& player = g_charGame->get_current_player();
            status = "Turn: " + player.get_name() + " (" + player.get_symbol() + ")";

            if (g_game == GAME_SUS) {
                const auto* sus = dynamic_cast<const SUSBoard*>(&g_charGame->get_board());
                if (sus)
                    status += "  |  S: " + std::to_string(sus->get_score('S')) +
                              "  U: " + std::to_string(sus->get_score('U'));
            }
            if (g_game == GAME_WORD) status += "  |  type a letter, then click a cell";
            if (g_game == GAME_4X4)  status += "  |  click your piece, then an empty neighbor";
        }
    }
    else {
        // No game yet: empty board
        for (int r = 0; r < MAX_ROWS; ++r)
            for (int c = 0; c < MAX_COLS; ++c)
                SetWindowTextA(g_cells[r][c], " ");
    }

    SetWindowTextA(g_statusText, status.c_str());

    if (isOver) {
        g_playing = false;
        KillTimer(hwnd, AI_TIMER);
        MessageBoxA(hwnd, status.c_str(), "Game Over", MB_OK);
    }
}

// ---------------------------------------------------------------------------
// New screen: reads the three drop-downs. play = false only shows an empty board,
// play = true (Start button) also creates the game and starts playing.
// ---------------------------------------------------------------------------
void NewGame(HWND hwnd, bool play) {
    KillTimer(hwnd, AI_TIMER);
    g_playing = play;
    g_hasOrigin = false;
    g_game = (int)SendMessageA(g_gameBox, CB_GETCURSEL, 0, 0);
    int type1 = (int)SendMessageA(g_p1Box, CB_GETCURSEL, 0, 0);
    int type2 = (int)SendMessageA(g_p2Box, CB_GETCURSEL, 0, 0);

    g_charGame.reset();
    g_intGame.reset();
    SetupBoard(hwnd);

    if (play && g_game == GAME_NUMERICAL) {
        auto board = std::make_shared<NumericalBoard>();
        auto p1 = MakeIntPlayer("Player 1 (Odd)", 1, type1);
        auto p2 = MakeIntPlayer("Player 2 (Even)", 2, type2);
        g_intGame = std::make_unique<bgf::GameEngine<int>>(board, std::array{ p1, p2 }, nullptr);
    }
    else if (play) {
        std::shared_ptr<bgf::Board<char>> board;
        char s1 = 'X', s2 = 'O';

        switch (g_game) {
            case GAME_SUS:           board = std::make_shared<SUSBoard>(); s1 = 'S'; s2 = 'U'; break;
            case GAME_FOUR_IN_A_ROW: board = std::make_shared<FourInARowBoard>(); break;
            case GAME_5X5:           board = std::make_shared<Tic_Tac_5x5>(); break;
            case GAME_WORD:          board = std::make_shared<Word_Tic_Tac>(); s1 = '1'; s2 = '2'; break;
            case GAME_MISERE:        board = std::make_shared<MisereBoard>(); break;
            case GAME_DIAMOND:       board = std::make_shared<DiamondBoard>(); break;
            case GAME_4X4:           board = std::make_shared<FourByFourBoard>(); break;
            case GAME_PYRAMID:       board = std::make_shared<PyramidBoard>(); break;
            case GAME_INFINITY:      board = std::make_shared<InfinityBoard>(); break;
            default:                 board = std::make_shared<MemoryBoard>(); break;
        }

        auto p1 = MakeCharPlayer(std::string("Player ") + s1, s1, type1);
        auto p2 = MakeCharPlayer(std::string("Player ") + s2, s2, type2);

        // Pass nullptr for UI because Windows handles the screen
        g_charGame = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    }

    UpdateScreen(hwnd);
    ScheduleAI(hwnd);     // if player 1 is an AI, it plays by itself
}

// ---------------------------------------------------------------------------
// Handling a click on a board cell
// ---------------------------------------------------------------------------
template <class T>
void Submit(HWND hwnd, std::unique_ptr<bgf::GameEngine<T>>& game, bgf::Move<T> move) {
    game->submit_move(move);
    UpdateScreen(hwnd);
    ScheduleAI(hwnd);     // if the next player is an AI, let it play
}

void OnCellClick(HWND hwnd, int row, int col) {
    // ----- Numerical XO: the number comes from the drop-down -----
    if (g_intGame) {
        int sel = (int)SendMessageA(g_numberBox, CB_GETCURSEL, 0, 0);
        if (!CanPlay(g_intGame, true) || sel == CB_ERR) return;
        char buf[16] = {};
        SendMessageA(g_numberBox, CB_GETLBTEXT, sel, (LPARAM)buf);
        Submit(hwnd, g_intGame, bgf::Move<int>(row, col, std::atoi(buf)));
        return;
    }

    if (!CanPlay(g_charGame, true)) return;
    char sym = g_charGame->get_current_player().get_symbol();

    // ----- Word XO: the symbol is the letter typed in the box -----
    if (g_game == GAME_WORD) {
        char buf[4] = {};
        GetWindowTextA(g_letterBox, buf, sizeof(buf));
        if (!std::isalpha((unsigned char)buf[0])) {
            MessageBoxA(hwnd, "Type a letter (A-Z) in the box first.", "Input Needed", MB_OK);
            return;
        }
        Submit(hwnd, g_charGame, bgf::Move<char>(row, col, (char)std::toupper((unsigned char)buf[0])));
    }
    // ----- 4x4 Sliding: first click = pick a piece, second click = destination -----
    else if (g_game == GAME_4X4) {
        if (g_charGame->get_board().get_board_matrix()[row][col] == sym) {   // own piece: select it
            g_hasOrigin = true;
            g_originRow = row;
            g_originCol = col;
            UpdateScreen(hwnd);
        }
        else if (g_hasOrigin) {                                              // else: try to slide
            g_hasOrigin = false;
            Submit(hwnd, g_charGame, bgf::Move<char>(row, col, sym, g_originRow, g_originCol));
        }
    }
    // ----- All other games: a normal move -----
    else {
        Submit(hwnd, g_charGame, bgf::Move<char>(row, col, sym));
    }
}

// ---------------------------------------------------------------------------
// Drawing (plain GDI): the buttons are "owner draw", so Windows asks us to paint them
// ---------------------------------------------------------------------------

// Rounded rectangle with a fill color and a border
void Box(HDC dc, RECT rc, COLORREF fill, COLORREF line, int lineWidth, int radius) {
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, lineWidth, line);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, radius, radius);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

// Text centered in a rectangle
void Label(HDC dc, const char* text, int len, RECT rc, HFONT font, COLORREF color) {
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextA(dc, text, len, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, oldFont);
}

// Draws X or O as thick lines: a dark wide pen first (glow), then a bright thin pen
void DrawMark(HDC dc, RECT rc, char mark) {
    int pad = (rc.right - rc.left) * 27 / 100;
    int l = rc.left + pad, t = rc.top + pad, r = rc.right - pad, b = rc.bottom - pad;
    COLORREF color = (mark == 'X') ? CLR_X : CLR_O;
    COLORREF glow = RGB(GetRValue(color) / 3, GetGValue(color) / 3, GetBValue(color) / 3);

    for (int pass = 0; pass < 2; ++pass) {
        HPEN pen = CreatePen(PS_SOLID, pass == 0 ? 11 : 5, pass == 0 ? glow : color);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
        if (mark == 'X') {
            MoveToEx(dc, l, t, nullptr); LineTo(dc, r, b);
            MoveToEx(dc, r, t, nullptr); LineTo(dc, l, b);
        } else {
            Ellipse(dc, l, t, r, b);
        }
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(pen);
    }
}

// Paints one board cell: rounded square + X/O shape or colored letter/number
void DrawCell(const DRAWITEMSTRUCT* dis) {
    RECT rc = dis->rcItem;
    FillRect(dis->hDC, &rc, g_bgBrush);                  // corners match the window

    // "[X]" means this is the selected piece in the 4x4 game
    char text[8] = {};
    GetWindowTextA(dis->hwndItem, text, sizeof(text));
    char ch = ' ';
    bool selected = false;
    for (char* p = text; *p; ++p) {
        if (*p == '[') selected = true;
        else if (*p != ' ' && *p != ']') ch = *p;
    }

    RECT box = { rc.left + 2, rc.top + 2, rc.right - 2, rc.bottom - 2 };
    Box(dis->hDC, box, CLR_CELL, selected ? CLR_X : CLR_BORDER, selected ? 3 : 1, 16);

    char up = (char)std::toupper((unsigned char)ch);
    if (g_game != GAME_WORD && (up == 'X' || up == 'O')) {
        DrawMark(dis->hDC, rc, up);
    }
    else if (ch != ' ') {
        COLORREF color = CLR_O;                                          // U, even numbers
        if (g_game == GAME_WORD) color = CLR_WORD;
        else if (ch == '*') color = CLR_HIDDEN;
        else if (ch == 'S' || (ch >= '1' && ch <= '9' && (ch - '0') % 2 == 1)) color = CLR_X;
        Label(dis->hDC, &ch, 1, rc, g_bigFont, color);
    }
}

// Paints the Start / End / Help buttons: colored rounded rectangle with dark text
void DrawFlatButton(const DRAWITEMSTRUCT* dis) {
    COLORREF color = (dis->CtlID == ID_START) ? RGB(20, 212, 146)
                   : (dis->CtlID == ID_END)   ? RGB(244, 114, 114) : RGB(96, 182, 247);
    if (dis->itemState & ODS_SELECTED)                   // darker while pressed
        color = RGB(GetRValue(color) * 3 / 4, GetGValue(color) * 3 / 4, GetBValue(color) * 3 / 4);

    FillRect(dis->hDC, &dis->rcItem, g_bgBrush);
    Box(dis->hDC, dis->rcItem, color, color, 1, 12);

    char text[32] = {};
    GetWindowTextA(dis->hwndItem, text, sizeof(text));
    Label(dis->hDC, text, -1, dis->rcItem, g_uiFont, CLR_BG);
}

// ---------------------------------------------------------------------------
// Handles all window events (creation, clicks, resize, timer, closing)
// ---------------------------------------------------------------------------
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        // Row 1: game selector + buttons
        CreateWindowA("STATIC", "Game:", WS_VISIBLE | WS_CHILD,
            20, 20, 45, 22, hwnd, nullptr, nullptr, nullptr);
        g_gameBox = CreateWindowA("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
            65, 15, 260, 300, hwnd, (HMENU)ID_GAME, nullptr, nullptr);
        for (int i = 0; i < 11; ++i)
            SendMessageA(g_gameBox, CB_ADDSTRING, 0, (LPARAM)GAME_NAMES[i]);
        SendMessageA(g_gameBox, CB_SETCURSEL, 0, 0);

        CreateWindowA("BUTTON", "Start", WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            335, 14, 80, 28, hwnd, (HMENU)ID_START, nullptr, nullptr);
        CreateWindowA("BUTTON", "End", WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            420, 14, 60, 28, hwnd, (HMENU)ID_END, nullptr, nullptr);
        CreateWindowA("BUTTON", "Help", WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            485, 14, 60, 28, hwnd, (HMENU)ID_HELP, nullptr, nullptr);

        // Row 2: player types + extra inputs (letter box for Word, number box for Numerical)
        CreateWindowA("STATIC", "P1:", WS_VISIBLE | WS_CHILD,
            20, 55, 25, 22, hwnd, nullptr, nullptr, nullptr);
        g_p1Box = CreateWindowA("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            48, 50, 110, 200, hwnd, (HMENU)ID_P1, nullptr, nullptr);
        CreateWindowA("STATIC", "P2:", WS_VISIBLE | WS_CHILD,
            175, 55, 25, 22, hwnd, nullptr, nullptr, nullptr);
        g_p2Box = CreateWindowA("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            203, 50, 110, 200, hwnd, (HMENU)ID_P2, nullptr, nullptr);
        g_letterBox = CreateWindowA("EDIT", "A", WS_CHILD | WS_BORDER | ES_CENTER | ES_UPPERCASE,
            340, 50, 40, 24, hwnd, (HMENU)ID_LETTER, nullptr, nullptr);
        SendMessageA(g_letterBox, EM_LIMITTEXT, 1, 0);
        g_numberBox = CreateWindowA("COMBOBOX", "", WS_CHILD | CBS_DROPDOWNLIST,
            340, 50, 60, 200, hwnd, (HMENU)ID_NUMBER, nullptr, nullptr);

        FillPlayerBox(g_p1Box, true);
        FillPlayerBox(g_p2Box, true);
        SendMessageA(g_p1Box, CB_SETCURSEL, 0, 0);     // P1 = Human by default

        g_statusText = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 90, 545, 25, hwnd, nullptr, nullptr, nullptr);

        // Same font for all controls created so far
        g_uiFont = CreateFontA(16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        EnumChildWindows(hwnd, [](HWND h, LPARAM f) -> BOOL {
            SendMessageA(h, WM_SETFONT, (WPARAM)f, TRUE);
            return TRUE;
        }, (LPARAM)g_uiFont);

        // 6x7 grid buttons (IDs 100 to 141), the unused ones are hidden in SetupBoard()
        for (int r = 0; r < MAX_ROWS; ++r)
            for (int c = 0; c < MAX_COLS; ++c)
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_CHILD | BS_OWNERDRAW, 0, 0, 50, 50,
                    hwnd, (HMENU)(INT_PTR)(ID_CELL_BASE + r * MAX_COLS + c), nullptr, nullptr);

        NewGame(hwnd, false);     // empty board until Start is pressed
        g_ready = true;
        return 0;
    }

    // Window resized: recompute the cell size and reposition the board
    if (msg == WM_SIZE) {
        if (g_ready && wParam != SIZE_MINIMIZED) {
            SetupBoard(hwnd);
            InvalidateRect(hwnd, nullptr, TRUE);
        }
        return 0;
    }

    // Do not let the window become too small for the top controls
    if (msg == WM_GETMINMAXINFO) {
        MINMAXINFO* info = (MINMAXINFO*)lParam;
        info->ptMinTrackSize.x = 600;
        info->ptMinTrackSize.y = 520;
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == ID_START) NewGame(hwnd, true);

        if (id == ID_END && g_playing) {
            g_playing = false;
            KillTimer(hwnd, AI_TIMER);
            SetWindowTextA(g_statusText, "Game ended. Press Start to play again");
        }

        if (id == ID_HELP) MessageBoxA(hwnd, GAME_HELP[g_game], GAME_NAMES[g_game], MB_OK);

        // Game or player type changed: show an empty board (the game starts with Start)
        if (code == CBN_SELCHANGE && (id == ID_GAME || id == ID_P1 || id == ID_P2)) {
            if (id == ID_GAME) {          // the Smart AI option depends on the game
                bool smart = HasSmartAI((int)SendMessageA(g_gameBox, CB_GETCURSEL, 0, 0));
                FillPlayerBox(g_p1Box, smart);
                FillPlayerBox(g_p2Box, smart);
            }
            NewGame(hwnd, false);
        }

        // Clicked one of the board buttons
        if (id >= ID_CELL_BASE && id < ID_CELL_BASE + MAX_ROWS * MAX_COLS)
            OnCellClick(hwnd, (id - ID_CELL_BASE) / MAX_COLS, (id - ID_CELL_BASE) % MAX_COLS);
        return 0;
    }

    if (msg == WM_TIMER) {
        KillTimer(hwnd, AI_TIMER);
        if (CanPlay(g_intGame, false)) g_intGame->step_ai();
        else if (CanPlay(g_charGame, false)) g_charGame->step_ai();
        UpdateScreen(hwnd);
        ScheduleAI(hwnd);     // keeps going while the next player is also an AI
        return 0;
    }

    if (msg == WM_DRAWITEM) {
        const DRAWITEMSTRUCT* dis = (const DRAWITEMSTRUCT*)lParam;
        if (dis->CtlID >= ID_CELL_BASE) DrawCell(dis);
        else DrawFlatButton(dis);
        return TRUE;
    }

    // Dark colors for labels and the letter box
    if (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLOREDIT) {
        SetBkColor((HDC)wParam, CLR_BG);
        SetTextColor((HDC)wParam, ((HWND)lParam == g_statusText) ? CLR_X : CLR_TEXT);
        return (LRESULT)g_bgBrush;
    }

    if (msg == WM_DESTROY) {
        KillTimer(hwnd, AI_TIMER);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    g_bgBrush = CreateSolidBrush(CLR_BG);

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "BoardGamesWindow";
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.hbrBackground = g_bgBrush;
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("BoardGamesWindow", "Board Games",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 600, 670,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}