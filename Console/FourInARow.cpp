#include "FourInARow.h"
#include <algorithm>
#include <iostream>
#include <limits>

//=========================================================================================================\\

// Board implementation
// initialize 6x7 empty board

FourInARowBoard::FourInARowBoard(): bgf::Board<char>(6, 7, BLANK) {}

// Place symbol in the lowest empty cell
bool FourInARowBoard::update_board (const bgf::Move<char>& move) {

    int col = move.get_y();
    char symbol = move.get_symbol();

    // check bounds
    if (col < 0 || col >= 7) return false;

    // Find lowest empty cell
    for (int row = 5 ; row >= 0; row--) {

        if (board[row][col] == BLANK) {

            board[row][col] = symbol;
            ++n_moves;

            return true;
        }
    }

    return false;
}


// Undo the latest move in a column
bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {

    int col = move.get_y();

    // check bounds
    if (col < 0 || col >=7) return false;

    // clear cell
    for (int row = 0; row < 6; row++) {

        if (board[row][col] != BLANK) {

            board[row][col] = BLANK;
            --n_moves;

            return true;
        }
    }

    return false;
}

// Check four consecutive symbols
bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {

    char s = player.get_symbol();

    // loop for all rows & columns to check 4 consecutive symbols
    for (int r = 0; r < 6; r++) {
        for (int c = 0; c < 7; c++) {

            if (board[r][c] != s) continue;

            // Horizontal
            if (c + 3 < 7 && board[r][c + 1] == s && board[r][c + 2] == s && board[r][c + 3] == s) return true;

            // Vertical
            if (r + 3 < 6 && board[r + 1][c] == s && board[r + 2][c] == s && board[r + 3][c] == s) return true;

            // Diagonal down-right
            if (r + 3 < 6 && c + 3 < 7 && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s && board[r + 3][c + 3] == s) return true;

            // Diagonal down-left
            if (r + 3 < 6 && c - 3 >= 0 && board[r + 1][c - 1] == s && board[r + 2][c - 2] == s && board[r + 3][c - 3] == s) return true;
        }
    }

    return false;
}


// Check draw
bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 42 && !is_win(player);
}

// Clone board
std::unique_ptr<bgf::Board<char>>FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

// Get available columns
std::vector<bgf::Move<char>>FourInARowBoard::get_valid_moves(char symbol) const {

    // create an object
    std::vector<bgf::Move<char>> moves;

    for (int c = 0; c < columns; c++) {
        if (board[0][c] == BLANK) moves.emplace_back(0, c, symbol);
    }

    return moves;
}

//=========================================================================================================\\

// Smart ai implementation

FourInARowAI::FourInARowAI(
    std::string name,
    char symbol,
    int search_depth): bgf::Player<char>(std::move(name),symbol,bgf::PlayerType::AI),search_depth(search_depth) {}

// gets opponent symbol
char FourInARowAI::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

// Evaluate groups of four cells
int FourInARowAI::evaluate_board(const bgf::Board<char>& b) const {

    const auto& grid = b.get_board_matrix();

    int score = 0;

    auto evaluate_window = [&](char a, char b1,char c, char d) {

        char cells[4] = {a, b1, c, d};

        int mine = 0;
        int opponent = 0;

        for (char cell : cells) {
            if (cell == symbol) mine++;
            else if (cell == opponent_symbol()) opponent++;
        }

        if (mine > 0 && opponent > 0) return 0;

        if (mine == 4) return 100000;
        if (opponent == 4) return -100000;

        if (mine == 3) return 100;
        if (mine == 2) return 10;
        if (mine == 1) return 1;

        if (opponent == 3) return -120;
        if (opponent == 2) return -10;
        if (opponent == 1) return -1;

        return 0;
    };

    // Horizontal windows
    for (int r = 0; r < 6; r++) {
        for (int c = 0; c < 4; c++) {

            score += evaluate_window(
                grid[r][c],
                grid[r][c + 1],
                grid[r][c + 2],
                grid[r][c + 3]
            );
        }
    }

    // Vertical windows
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 7; c++) {

            score += evaluate_window(
                grid[r][c],
                grid[r + 1][c],
                grid[r + 2][c],
                grid[r + 3][c]
            );
        }
    }

    // Diagonal down-right
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 4; c++) {

            score += evaluate_window(
                grid[r][c],
                grid[r + 1][c + 1],
                grid[r + 2][c + 2],
                grid[r + 3][c + 3]
            );
        }
    }

    // Diagonal down-left
    for (int r = 0; r < 3; r++) {
        for (int c = 3; c < 7; c++) {

            score += evaluate_window(
                grid[r][c],
                grid[r + 1][c - 1],
                grid[r + 2][c - 2],
                grid[r + 3][c - 3]
            );
        }
    }

    // Prefer the center column
    for (int r = 0; r < 6; r++) {
        if (grid[r][3] == symbol) score += 3;
        else if (grid[r][3] == opponent_symbol()) score -= 3;
    }

    return score;
}


// Minimax with Alpha-Beta pruning
int FourInARowAI::minimax(
    bgf::Board<char>& b,
    int depth,
    int alpha,
    int beta,
    bool maximizing) const {

    bgf::Player<char> me("AI", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent("Opponent", opponent_symbol(),bgf::PlayerType::HUMAN);

    if (b.is_win(me)) return 100000 + depth;

    if (b.is_win(opponent)) return -100000 - depth;

    if (depth == 0 || b.is_draw(me)) return evaluate_board(b);

    char current_symbol = maximizing ? symbol : opponent_symbol();

    auto moves = b.get_valid_moves(current_symbol);

    if (maximizing) {

        int best = std::numeric_limits<int>::min();

        for (const auto& move : moves) {

            if (!b.update_board(move)) continue;

            int score = minimax(b, depth - 1, alpha, beta, false);

            b.undo_move(move);

            best = std::max(best, score);
            alpha = std::max(alpha, best);

            if (beta <= alpha) break;
        }

        return best;
    }

    else {

        int best = std::numeric_limits<int>::max();

        for (const auto& move : moves) {

            if (!b.update_board(move)) continue;

            int score = minimax(b, depth - 1, alpha, beta, true);

            b.undo_move(move);

            best = std::min(best, score);
            beta = std::min(beta, best);

            if (beta <= alpha) break;
        }

        return best;
    }
}


// Choose best move
std::optional<bgf::Move<char>>FourInARowAI::choose_move() {

    const bgf::Board<char>* original = get_board_ptr();

    if (!original) return std::nullopt;

    auto simulation = original->clone();

    if (!simulation) return std::nullopt;

    auto moves = simulation->get_valid_moves(symbol);

    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();

    std::optional<bgf::Move<char>> best_move;

    // Center-first move ordering
    const int order[] = {3, 2, 4, 1, 5, 0, 6};

    for (int col : order) {

        for (const auto& move : moves) {

            if (move.get_y() != col) continue;

            if (!simulation->update_board(move)) continue;

            int score = minimax(
                *simulation,
                search_depth - 1,
                std::numeric_limits<int>::min(),
                std::numeric_limits<int>::max(),
                false
            );

            simulation->undo_move(move);

            if (score > best_score) {
                best_score = score;
                best_move = move;
            }
        }
    }

    return best_move;
}

//=========================================================================================================\\
// Console UI implementation

FourInARowUI::FourInARowUI(): bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
FourInARowUI::setup_players() {

    auto create_player =[this](const std::string& label, char symbol)-> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {

        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        case bgf::PlayerType::AI:
            return std::make_shared<FourInARowAI>(name, symbol, 4);

        case bgf::PlayerType::HUMAN:
        default:

            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}


// Get human move
std::optional<bgf::Move<char>>FourInARowUI::get_human_move(const bgf::Player<char>& player) {

    int col;

    std::cout << "\n" << player.get_name()<< " (" << player.get_symbol()<< "), choose column (0 to 6): ";

    while (!(std::cin >> col) || col < 0 || col > 6) {
        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(),
            '\n'
        );

        std::cout << "Invalid column. Enter 0 to 6: ";
    }

    return bgf::Move<char>(0, col, player.get_symbol());
}
