#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

/**
 * @brief Game #11: Infinity Tic-Tac-Toe
 * - Board & Core State: Shared between Mohamed & Ahmed
 * - Smart AI Player: Nour
 * - Console UI: Adham
 */

// ============================================================================
// Class: InfinityBoard
// Responsibilities split between Ahmed (State/Queue/Vanishing/Undo)
// and Mohamed (Win/Draw/Valid Moves/Clone)
// ============================================================================

class InfinityBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr std::size_t MAX_ACTIVE_MARKS = 6;

    // ------------------------------------------------------------------------
    // [Ahmed]: Internal Chronological Move Queue & Vanishing History
    // ------------------------------------------------------------------------
    std::deque<bgf::Move<char>> active_moves;               // Tracks currently active marks in FIFO order
    std::vector<std::optional<bgf::Move<char>>> vanished_stack; // Stores vanished move per turn to support undo_move()

    // ------------------------------------------------------------------------
    // [Mohamed]: Private Helper for Three-in-a-Row Detection
    // ------------------------------------------------------------------------
    bool has_three_in_line(char symbol) const;

public:
    // ------------------------------------------------------------------------
    // [Ahmed]: Initialization, Move Application, Vanishing & Undo/History
    // ------------------------------------------------------------------------
    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    std::optional<bgf::Move<char>> get_last_move() const;
    const std::deque<bgf::Move<char>>& get_move_history() const;

    // ------------------------------------------------------------------------
    // [Mohamed]: Win/Draw Rules, Candidate Moves & Deep Cloning
    // ------------------------------------------------------------------------
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

// ============================================================================
// [Nour]: Vanishing-Aware Minimax AI Player (InfinityMinimaxPlayer)
// ============================================================================
class InfinityMinimaxPlayer : public bgf::Player<char> {
private:
    int max_depth;

    char opponent_symbol() const;
    int evaluate_board(const InfinityBoard& sim_board) const;
    int minimax(InfinityBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    InfinityMinimaxPlayer(std::string name, char symbol, int max_depth = 6);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ============================================================================
// [Adham]: Console UI, Aging Display & Human Input (InfinityConsoleUI)
// ============================================================================
class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};