#include "NumericalXO_Game.h"

////////////////////////////////////// MOHAMED PART //////////////////////////////////////////

// make default constructor with empty 3x3 board

NumericalBoard :: NumericalBoard() : bgf::Board<int>(3,3,EMPTY){};

// checking inputs bounds & even/odd status

bool NumericalBoard::matches_parity(int num, NumberParity parity) {

    // check bounds
    if (num<1 || num>9) return false;
    // check odd
    if (parity == NumberParity::ODD) return (num%2==1);
    // check even
    if (parity == NumberParity::EVEN) return (num%2==0);
}

// update board while playing (move)

bool NumericalBoard::update_board(const bgf::Move<int> &move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    // check if move is not outbound
    if (!in_bounds(x,y)) return false;

    // check if cell is empty (can make a move)
    if (board[x][y] != EMPTY) return false;

    // check if number used is valid
    if (!is_number_available(num)) return false;

    // check if next play expected is valid
    NumberParity expected_play;
    int parity;

    if (n_moves % 2 == 0 ) {
        expected_play = NumberParity::EVEN;
        parity = 2;
    }
    if (n_moves % 2 == 1 ) {
        expected_play = NumberParity::ODD;
        parity =1;
    }
    if (!matches_parity(num, expected_play)) return false;

    // if all is true then make the move

    board[x][y] = num;
    ++n_moves;
    used_numbers.insert(num);
    move_history.push_back(move);
    move_owners.push_back(parity);

    return true;
}

// Undo move for backtracking step

bool NumericalBoard::undo_move(const bgf::Move<int> &move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    // check if there isn't last move or it is outbound
    if (move_history.empty() || !in_bounds(x,y)) return false;

    // make variable takes the last move
    const bgf::Move<int> &last_move = move_history.back();

    // make sure that its the last move

    if (last_move.get_symbol() != num || last_move.get_x() != x || last_move.get_y() != y) return false;

    // if all conditions is true , undo move

    board[x][y] = EMPTY;
    --n_moves;
    used_numbers.erase(num);
    move_history.pop_back();
    if (!move_owners.empty()) {
        move_owners.pop_back();
    }
    return true;
}

//////////////////////////////////////////////////////////////////////////////////////////////