#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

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

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};