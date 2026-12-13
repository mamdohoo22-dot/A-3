#pragma once

#include "BoardGame_Framework.h"
#include <algorithm>
#include <array>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class FiveByFiveBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
public:
    FiveByFiveBoard();
    int count_sequences(char symbol) const;   
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;               
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;           
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};


class FiveByFiveMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int SEARCH_DEPTH = 3;     

    char opponent_symbol() const;
    int evaluate(const FiveByFiveBoard& board) const;
    int minimax(FiveByFiveBoard& board, int depth, bool maximizing) const;

public:
    FiveByFiveMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
public:
    FiveByFiveConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

