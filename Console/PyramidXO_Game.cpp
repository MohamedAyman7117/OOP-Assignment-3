#include "PyramidXO_Game.h"
#include <iostream>
#include <limits>
#include <algorithm>

using namespace std;

// Constructor
PyramidBoard::PyramidBoard() : bgf::Board<char>(3, 5, BLOCKED) {
    board[0][2] = BLANK;

    for (int j = 1; j <= 3; j++) {
        board[1][j] = BLANK;
    }

    for (int j = 0; j < 5; j++) {
        board[2][j] = BLANK;
    }
}

// Update Board
bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (symbol != 'X' && symbol != 'O') {
        return false;
    }

    if (!in_bounds(x, y)) {
        return false;
    }

    if (board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = symbol;
    n_moves++;

    return true;
}

// Undo Move
bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y)) {
        return false;
    }

    if (symbol != 'X' && symbol != 'O') {
        return false;
    }

    if (n_moves == 0 || board[x][y] != symbol) {
        return false;
    }

    board[x][y] = BLANK;
    n_moves--;

    return true;
}

// Check Winner
bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    if (s != 'X' && s != 'O') {
        return false;
    }

    // Middle row
    if (board[1][1] == s && board[1][2] == s && board[1][3] == s) {
        return true;
    }

    // Bottom row
    for (int j = 0; j < 3; j++) {
        if (board[2][j] == s && board[2][j + 1] == s && board[2][j + 2] == s) {
            return true;
        }
    }

    // Vertical
    if (board[0][2] == s && board[1][2] == s && board[2][2] == s) {
        return true;
    }

    // Left diagonal
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) {
        return true;
    }

    // Right diagonal
    if (board[0][2] == s && board[1][3] == s && board[2][4] == s) {
        return true;
    }

    return false;
}

// Check Draw
bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

// Clone Board
unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return make_unique<PyramidBoard>(*this);
}

// Get Valid Moves
vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;

    if (symbol != 'X' && symbol != 'O') {
        return moves;
    }

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 5; j++) {
            if (board[i][j] == BLANK) {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }

    return moves;
}

// Console UI Constructor
PyramidConsoleUI::PyramidConsoleUI() : bgf::ConsoleUI<char>(3) {
}

// Display Board
void PyramidConsoleUI::display_board_matrix(const vector<vector<char>>& matrix) const {
    cout << "\n    0   1   2   3   4\n";

    for (int i = 0; i < 3; i++) {
        cout << i << "  ";

        for (int j = 0; j < 5; j++) {
            if (matrix[i][j] == '#') {
                cout << "    ";
            } else {
                cout << "[" << matrix[i][j] << "] ";
            }
        }

        cout << "\n";
    }

    cout << "\n";
}

// Setup Players
array<shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    array<shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; i++) {
        char symbol;
        string label;

        if (i == 0) {
            symbol = 'X';
            label = "Player X";
        } else {
            symbol = 'O';
            label = "Player O";
        }

        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) {
            players[i] = make_shared<bgf::RandomPlayer<char>>(name, symbol);
        } else if (type == bgf::PlayerType::AI) {
            players[i] = make_shared<PyramidAI>(name, symbol);
        } else {
            players[i] = make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

// Get Human Move
optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    cout << player.get_name() << " (" << player.get_symbol() << ")\n";
    cout << "Enter row and column: ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Try again: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

// AI Constructor
PyramidAI::PyramidAI(string name, char symbol) : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

// Minimax
int PyramidAI::minimax(bgf::Board<char>& sim_board, int depth, bool maximizing) {
    char opponent;

    if (symbol == 'X') {
        opponent = 'O';
    } else {
        opponent = 'X';
    }

    bgf::Player<char> enemy("Enemy", opponent, bgf::PlayerType::HUMAN);

    if (sim_board.is_win(*this)) {
        return 100 - depth;
    }

    if (sim_board.is_win(enemy)) {
        return depth - 100;
    }

    char current_symbol;

    if (maximizing) {
        current_symbol = symbol;
    } else {
        current_symbol = opponent;
    }

    vector<bgf::Move<char>> moves = sim_board.get_valid_moves(current_symbol);

    if (moves.empty()) {
        return 0;
    }

    int best;

    if (maximizing) {
        best = -1000;
    } else {
        best = 1000;
    }

    for (bgf::Move<char> move : moves) {
        if (!sim_board.update_board(move)) {
            continue;
        }

        int score = minimax(sim_board, depth + 1, !maximizing);
        sim_board.undo_move(move);

        if (maximizing) {
            best = max(best, score);
        } else {
            best = min(best, score);
        }
    }

    return best;
}

// Choose AI Move
optional<bgf::Move<char>> PyramidAI::choose_move() {
    if (get_board_ptr() == nullptr) {
        return nullopt;
    }

    unique_ptr<bgf::Board<char>> copy = get_board_ptr()->clone();

    if (copy == nullptr) {
        return nullopt;
    }

    vector<bgf::Move<char>> moves = copy->get_valid_moves(symbol);

    int best_score = -1000;
    optional<bgf::Move<char>> best_move;

    for (bgf::Move<char> move : moves) {
        if (!copy->update_board(move)) {
            continue;
        }

        int score = minimax(*copy, 1, false);
        copy->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}