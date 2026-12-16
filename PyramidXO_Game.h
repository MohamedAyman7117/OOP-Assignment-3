#pragma once

#include "BoardGame_Framework.h"

class PyramidBoard : public bgf::Board<char>
{
private:
    static constexpr char BLANK = ' ';
    static constexpr char BLOCKED = '#';

public:
    PyramidBoard();

    bool update_board(const bgf::Move<char>& move) override;

    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;

    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};


class PyramidAI : public bgf::Player<char>
{
private:
    int minimax(bgf::Board<char>& sim_board,
                int depth, bool maximizing);

public:
    PyramidAI(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};


class PyramidConsoleUI : public bgf::ConsoleUI<char>
{
public:
    PyramidConsoleUI();

    void display_board_matrix(
        const std::vector<std::vector<char>>& matrix) const override;

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player) override;
};