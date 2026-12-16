#ifndef OOP_ASSIGNMENT_3_TIC_TAC_5X5_H
#define OOP_ASSIGNMENT_3_TIC_TAC_5X5_H
#include "BoardGame_Framework.h"
#include <iostream>
#include <algorithm>
#include <vector>
#include <array>
#include <memory>
#include <optional>
#include <set>

using namespace std;
/*
5 * 5 Tic-tac-toe
Introduction: A variant played on a larger 5x5 grid where the goal is to have the most three-in-a-row sequences.
Board: A 5x5 grid.
Rules: Players take turns placing their mark in an empty square until only one square remains empty. This
*/


class Tic_Tac_5x5 : public bgf::Board<char> {
private:
    int cnt_x = 0;
    int cnt_o = 0;
    int moves_cnt = 0;
    void count_both(int &cx, int &co) const;

    int countof(int x, int y, char letter) const;

    char blank_symbol = ' ';
    std::vector<int> move_owners;
    std::vector<bgf::Move<char> > used_words;

public:
    Tic_Tac_5x5();
    bool is_lose(const bgf::Player<char> &player) const override;

    vector<bgf::Move<char> > get_valid_moves(char symbol) const override;
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    bool undo_move(const bgf::Move<char> &move) override;
    bool is_board_full() const;
    unique_ptr<bgf::Board<char> > clone() const override;
    optional<bgf::Move<char> > get_last_move() const;
    const std::vector<bgf::Move<char> > &get_move_history() const;
};

//consleUI
class tictoe5in5ConsleUI : public bgf::ConsoleUI<char> {
public:
    tictoe5in5ConsleUI();
    std::array<std::shared_ptr<bgf::Player<char> >, 2> setup_players() override;
    std::optional<bgf::Move<char> > get_human_move(const bgf::Player<char> &player) override;
};

//AI

class TicTacToe5AIPlayer : public bgf::Player<char> {
private:
    int max_depth;
    char get_opponent_symbol() const;
    int evaluate_board(const bgf::Board<char> &board_ref) const;
    int minimax(bgf::Board<char> &sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    TicTacToe5AIPlayer(std::string name, char symbol, int depth = 3);
    std::optional<bgf::Move<char> > choose_move() override;
};

#endif //OOP_ASSIGNMENT_3_TIC_TAC_5X5_H
