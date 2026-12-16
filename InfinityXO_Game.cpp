#include "InfinityXO_Game.h"
#include <iostream>
#include <limits>

//======================================== Mohamed Part ===========================================\\

bool InfinityBoard::has_three_in_line(char symbol) const {
    // check symbol in cell
    if (symbol == BLANK) return false;

    // Check all 3 rows and all 3 columns
    for (int i = 0; i < rows; ++i) {
        if ((board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) ||
            (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol)) {
            return true;
            }
    }

    // Check both main diagonals
    if ((board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) ||
        (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol)) {
        return true;
        }

    return false;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_line(player.get_symbol());
}

// there is no draw in this game but is_draw must be implement (abstract class)
bool InfinityBoard::is_draw(const bgf::Player<char>& player) const {
    return false;
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    // create an object
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return std::make_unique<InfinityBoard>(*this);
}

//===============================================================================================//

//======================================== Ahmed Sameh Part ===========================================//

InfinityBoard::InfinityBoard() : bgf::Board<char>(3, 3)
{
    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            board[i][j] = BLANK;
        }
    }
    n_moves = 0;
    active_moves.clear();
    vanished_stack.clear();
}

bool InfinityBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // 1. Validate board bounds, empty cell, and valid symbol
    if (!in_bounds(x, y))
    {
        return false;
    }
    if (board[x][y] != BLANK || (sym != 'X' && sym != 'O'))
    {
        return false;
    }

    // 2. Place the mark and record it in the FIFO queue
    board[x][y] = sym;
    ++n_moves;
    active_moves.push_back(move);

    // 3. Starting from the 7th move, remove the oldest mark
    if (active_moves.size() > MAX_ACTIVE_MARKS)
    {
        bgf::Move<char> oldest = active_moves.front();
        active_moves.pop_front();
        board[oldest.get_x()][oldest.get_y()] = BLANK;

        // Save the vanished move so undo_move() can restore it during AI search
        vanished_stack.push_back(oldest);
    }
    else 
    {
        vanished_stack.push_back(std::nullopt);
    }

    return true;
}

bool InfinityBoard::undo_move(const bgf::Move<char>& move)
{
    if (active_moves.empty() || vanished_stack.empty())
    {
        return false;
    }

    // Ensure the move to undo matches the most recently played move
    const bgf::Move<char>& last = active_moves.back();
    if (move.get_x() != last.get_x() || move.get_y() != last.get_y() || move.get_symbol() != last.get_symbol())
    {
        return false;
    }

    // 1. Clear the last placed mark and remove it from the back of the queue
    board[last.get_x()][last.get_y()] = BLANK;
    active_moves.pop_back();

    // 2. If a mark vanished on this turn, restore it to the board and the front of the queue
    if (vanished_stack.back().has_value())
    {
        bgf::Move<char> restored = *vanished_stack.back();
        board[restored.get_x()][restored.get_y()] = restored.get_symbol();
        active_moves.push_front(restored);
    }

    vanished_stack.pop_back();
    --n_moves;
    return true;
}

std::optional<bgf::Move<char>> InfinityBoard::get_last_move() const 
{
    if (active_moves.empty())
    {
        return std::nullopt;
    }

    return active_moves.back();
}

const std::deque<bgf::Move<char>>& InfinityBoard::get_move_history() const
{
    return active_moves;
}

//===============================================================================================//

//======================================== Adham Part ===========================================//

InfinityConsoleUI::InfinityConsoleUI() : bgf::ConsoleUI<char>(3) {
}

// Display the board
void InfinityConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);

    int count = 0;

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (matrix[i][j] == 'X' || matrix[i][j] == 'O') {
                count++;
            }
        }
    }

    if (count == 6) {
        std::cout << "The oldest mark will disappear on the next move.\n";
    }
}

// Setup players
std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; i++) {
        char symbol;
        std::string label;

        if (i == 0) {
            symbol = 'X';
            label = "Player X";
        } else {
            symbol = 'O';
            label = "Player O";
        }

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        } else if (type == bgf::PlayerType::AI) {
            players[i] = std::make_shared<InfinityMinimaxPlayer>(name, symbol);
        } else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

// Get human move
std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    std::cout << player.get_name() << " (" << player.get_symbol() << ")\n";
    std::cout << "Enter row and column (0 to 2): ";

    while (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        std::cout << "Invalid input. Enter two numbers: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

//===============================================================================================//

//===============================================================================================//


////////////////////////////////////////Nour part//////////////////////////////////////////////////
char InfinityMinimaxPlayer::opponent_symbol() const {
    if (this->symbol == 'X') return 'O';
    if (this->symbol == 'O') return 'X';
    return (this->symbol == 'x') ? '0' : 'x';
}

int InfinityMinimaxPlayer::evaluate_board(const InfinityBoard& sim_board) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 1000;
    if (sim_board.is_win(opp_probe)) return -1000;

    int score = 0;
    const auto& history = sim_board.get_move_history();
    const bool will_vanish_next = (history.size() >= 6);
    const auto oldest_pos = will_vanish_next
        ? std::optional<std::pair<int, int>>{{history.front().get_x(), history.front().get_y()}}
        : std::nullopt;

    auto is_oldest_cell = [&](int r, int c) -> bool {
        return oldest_pos.has_value() && oldest_pos->first == r && oldest_pos->second == c;
    };

    const int lines[8][3][2] = {
        {{0, 0}, {0, 1}, {0, 2}},
        {{1, 0}, {1, 1}, {1, 2}},
        {{2, 0}, {2, 1}, {2, 2}},
        {{0, 0}, {1, 0}, {2, 0}},
        {{0, 1}, {1, 1}, {2, 1}},
        {{0, 2}, {1, 2}, {2, 2}},
        {{0, 0}, {1, 1}, {2, 2}},
        {{0, 2}, {1, 1}, {2, 0}}
    };

    const char me = this->symbol;
    const char opp = opponent_symbol();

    for (const auto& line : lines) {
        int my_count = 0, opp_count = 0, empty_count = 0;
        bool has_oldest = false;

        for (int k = 0; k < 3; ++k) {
            int r = line[k][0];
            int c = line[k][1];
            char cell = sim_board.get_cell(r, c);
            if (cell == me) {
                ++my_count;
                if (is_oldest_cell(r, c)) has_oldest = true;
            } else if (cell == opp) {
                ++opp_count;
                if (is_oldest_cell(r, c)) has_oldest = true;
            } else {
                ++empty_count;
            }
        }

        if (my_count == 2 && empty_count == 1) {
            score += has_oldest ? 15 : 40;
        } else if (opp_count == 2 && empty_count == 1) {
            score -= has_oldest ? 15 : 45;
        }
    }

    if (sim_board.get_cell(1, 1) == me) score += is_oldest_cell(1, 1) ? 2 : 10;
    if (sim_board.get_cell(1, 1) == opp) score -= is_oldest_cell(1, 1) ? 2 : 10;

    return score;
}