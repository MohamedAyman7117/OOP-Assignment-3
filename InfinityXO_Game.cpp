# include "InfinityXO_Game.h"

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

//==================================================================================//