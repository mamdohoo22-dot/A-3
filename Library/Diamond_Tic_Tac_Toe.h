#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class DiamondTicTacToeBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char INVALID = '#';

    bool is_valid_cell(int row, int column) const;
    bool has_complete_line(char symbol, int length,
                           std::vector<std::pair<int, int>>& directions) const;

public:
    DiamondTicTacToeBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondTicTacToeMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int SEARCH_DEPTH = 5;

    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& board) const;
    int minimax(bgf::Board<char>& board, int depth, int alpha, int beta,
                bool maximizing) const;

public:
    DiamondTicTacToeMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondTicTacToeConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondTicTacToeConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
