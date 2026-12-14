#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class NumericalTicTacToeBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    bool used_numbers[10] = {};

    bool is_line_sum(char a, char b, char c) const;

public:
    NumericalTicTacToeBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class NumericalTicTacToeMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int SEARCH_DEPTH = 3;

    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& board, char next_symbol) const;
    int minimax(bgf::Board<char>& board, char last_mover, int depth,
                int alpha, int beta, bool maximizing) const;

public:
    NumericalTicTacToeMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class NumericalTicTacToeConsoleUI : public bgf::ConsoleUI<char> {
public:
    NumericalTicTacToeConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
