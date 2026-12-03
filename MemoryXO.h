#pragma once
 
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

using namespace std;

class MemoryXOBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char HIDDEN = '?';

public:
    MemoryXOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    vector<vector<char>> get_display_matrix() const override;
    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class MemoryXOConsoleUI : public bgf::ConsoleUI<char> {
public:
    MemoryXOConsoleUI();

    array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};