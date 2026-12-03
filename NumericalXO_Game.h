#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace std;

/**
 * @brief Numerical Tic-Tac-Toe (Game #9).
 *
 * Board: 3x3 grid using integer values (0 = empty).
 * Player 1 (odd numbers: 1, 3, 5, 7, 9) and Player 2 (even numbers: 2, 4, 6, 8)
 * alternate placing an unused number from their pool into an empty cell.
 * A player wins when any row, column, or diagonal sums to exactly 15.
 * If all 9 cells are filled with no line summing to 15, the game is a draw.
 */

class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int EMPTY = 0;
    static constexpr int TARGET_SUM = 15;

    set<int> used_numbers;
    vector<bgf::Move<int>> move_history;

    bool line_sums_to_target(int a, int b, int c) const;

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    unique_ptr<bgf::Board<int>> clone() const override;
    vector<bgf::Move<int>> get_valid_moves(int symbol) const override;

    bool is_number_available(int num) const;
    vector<int> get_available_numbers(int parity_mode) const;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    void display_board_matrix(const vector<vector<int>>& matrix) const override;
    array<shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};
