#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std;

/**
 * @brief Memory Tic-Tac-Toe (Game #13).
 *
 * Board: 3x3 grid where marks ('X' or 'O') are stored internally on the board
 * but hidden from view on the display matrix once placed (e.g., shown as '*').
 * A player wins by aligning three of their hidden marks in a row, column, or diagonal.
 * If all 9 cells are filled without a winner, the game is a draw.
 */
class MemoryBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char HIDDEN_MARK = '*';

    vector<bgf::Move<char>> move_history;

public:
    MemoryBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    vector<std::vector<char>> get_display_matrix() const override;
    unique_ptr<bgf::Board<char>> clone() const override;
    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class MemoryConsoleUI : public bgf::ConsoleUI<char> {
public:
    MemoryConsoleUI();

    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
