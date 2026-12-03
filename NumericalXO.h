#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <set>
#include <vector>

class NumericalXOBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;
    static constexpr int TARGET_SUM = 15;

    std::set<int> used_numbers;

    bool is_valid_number_for_player(int num, int player_symbol) const;
    bool has_line_sum_15() const;

public:
    NumericalXOBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
    const std::set<int>& get_used_numbers() const { return used_numbers; }
};

class NumericalXOConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};