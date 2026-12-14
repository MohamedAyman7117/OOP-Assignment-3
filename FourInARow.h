#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ==================== FourInARowBoard ====================

class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>>get_valid_moves(char symbol) const override;
};


// ==================== FourInARowAI ====================

class FourInARowAI : public bgf::Player<char> {
private:
    int search_depth;

    char opponent_symbol() const;

    int evaluate_board(const bgf::Board<char>& board) const;

    int minimax(
        bgf::Board<char>& board,
        int depth,
        int alpha,
        int beta,
        bool maximizing
    ) const;

public:
    FourInARowAI(
        std::string name,
        char symbol,
        int search_depth = 4
    );

    std::optional<bgf::Move<char>>choose_move() override;
};


// ==================== FourInARowUI ====================

class FourInARowUI : public bgf::ConsoleUI<char> {
public:
    FourInARowUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>setup_players() override;
    std::optional<bgf::Move<char>>get_human_move(const bgf::Player<char>& player) override;
};
