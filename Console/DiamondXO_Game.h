#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class DiamondBoard : public bgf::Board<char>
{

private:

    static constexpr char BLANK = ' ';
    static constexpr char BLOCKED = '#';

    bool is_inside_diamond(int r, int c) const;
    bool check_diamond_win(char symbol) const;

public:

    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;

    friend class DiamondAIPlayer;
};

class DiamondAIPlayer : public bgf::Player<char>
{

private:

    static constexpr int MAX_DEPTH = 4;

    char opponent_symbol() const;
    int evaluate_board(const bgf::Board<char>& sim_board) const;
    int minimax(bgf::Board<char>& sim_board, int depth, int my_best, int opp_best, bool is_maximizing) const;

public:

    DiamondAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char>
{

public:

    DiamondConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};