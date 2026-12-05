#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

/**
 * @brief Numerical Tic-Tac-Toe (Game #9).
 *
 * Board: 3x3 grid using integer values (0 = empty).
 * Player 1 (odd numbers: 1, 3, 5, 7, 9) and Player 2 (even numbers: 2, 4, 6, 8)
 * alternate placing an unused number from their pool into an empty cell.
 * A player wins when any row, column, or diagonal sums to exactly 15.
 * If all 9 cells are filled with no line summing to 15, the game is a draw.
 */

enum class NumberParity {
    ODD,
    EVEN
};

class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int EMPTY = 0;
    static constexpr int TARGET_SUM = 15;

    std::set<int> used_numbers;
    std::vector<bgf::Move<int>> move_history;
    std::vector<int> move_owners; // Stores parity (1 for ODD, 2 for EVEN) per move

    bool line_sums_to_target(int a, int b, int c) const;
    static bool matches_parity(int num, NumberParity parity);

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;

    bool is_number_available(int num);

    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
    std::vector<bgf::Move<int>> get_valid_moves_for_parity(NumberParity parity) const;

    bool is_board_full() const;
    bool is_number_available(int num) const;
    std::vector<int> get_available_numbers(NumberParity parity) const;
    std::optional<bgf::Move<int>> get_last_move() const;
    const std::vector<bgf::Move<int>>& get_move_history() const;
};

class NumericalMinimaxPlayer : public bgf::Player<int> {
private:
    NumberParity ai_parity;
    int max_depth;

    static NumberParity opposite_parity(NumberParity parity);
    int evaluate_board(const NumericalBoard& board, NumberParity current_turn_parity) const;
    int minimax(NumericalBoard& sim_board, int depth, int alpha, int beta,
                bool is_maximizing, NumberParity current_turn_parity) const;

public:
    NumericalMinimaxPlayer(std::string name, int symbol, NumberParity parity, int depth = 6);

    NumberParity get_parity() const;
    std::optional<bgf::Move<int>> choose_move() override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};