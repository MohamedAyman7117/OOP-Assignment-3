
#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ==================== SUSBoard ====================

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    int s_score = 0;
    int u_score = 0;

    int count_sus_sequences() const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const;
};


// ==================== SUSConsoleUI ====================

class SUSConsoleUI : public bgf::ConsoleUI<char> {
private:
    char choose_symbol(const std::string& player_name);

public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>setup_players() override;
    std::optional<bgf::Move<char>>get_human_move(const bgf::Player<char>& player) override;
};


// ==================== Smart ai ====================

class SUSMinimaxPlayer : public bgf::Player<char>{
private:
    // Count all SUS sequences in a simulated board
    int count_sequences(const std::vector<std::vector<char>>& simulated_board) const;

    // Evaluate all possible future moves using Minimax
    int minimax(
        std::vector<std::vector<char>>& simulated_board,
        char current_symbol,
        char ai_symbol,
        int s_score,
        int u_score
    ) const;

public:
    SUSMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};
