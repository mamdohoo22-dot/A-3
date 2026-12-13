#include "Diamond_Tic_Tac_Toe.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
    constexpr std::pair<int, int> DIRECTIONS[] = {
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    };
}

DiamondTicTacToeBoard::DiamondTicTacToeBoard()
    : bgf::Board<char>(5, 5, INVALID) {
    for (int row = 0; row < 5; ++row) {
        for (int column = 0; column < 5; ++column) {
            if (is_valid_cell(row, column)) {
                board[row][column] = BLANK;
            }
        }
    }
}

bool DiamondTicTacToeBoard::is_valid_cell(int row, int column) const {
    return std::abs(row - 2) + std::abs(column - 2) <= 2;
}

bool DiamondTicTacToeBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();

    if (!in_bounds(row, column) ||
        !is_valid_cell(row, column) ||
        board[row][column] != BLANK) {
        return false;
    }

    board[row][column] = move.get_symbol();
    ++n_moves;
    return true;
}

bool DiamondTicTacToeBoard::undo_move(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();

    if (!in_bounds(row, column) ||
        !is_valid_cell(row, column) ||
        board[row][column] == BLANK) {
        return false;
    }

    board[row][column] = BLANK;
    --n_moves;
    return true;
}

bool DiamondTicTacToeBoard::has_complete_line(
    char symbol, int length,
    std::vector<std::pair<int, int>>& directions) const {
    directions.clear();

    for (const auto& dir : DIRECTIONS) {
        for (int row = 0; row < 5; ++row) {
            for (int column = 0; column < 5; ++column) {
                bool complete = true;
                for (int index = 0; index < length; ++index) {
                    int next_row = row + index * dir.first;
                    int next_column = column + index * dir.second;

                    if (!in_bounds(next_row, next_column) ||
                        !is_valid_cell(next_row, next_column) ||
                        board[next_row][next_column] != symbol) {
                        complete = false;
                        break;
                    }
                }

                if (complete) {
                    if (std::find(directions.begin(), directions.end(), dir) ==
                        directions.end()) {
                        directions.push_back(dir);
                    }
                }
            }
        }
    }
    return !directions.empty();
}

bool DiamondTicTacToeBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();
    std::vector<std::pair<int, int>> three_directions;
    std::vector<std::pair<int, int>> four_directions;

    bool has_three = has_complete_line(symbol, 3, three_directions);
    bool has_four = has_complete_line(symbol, 4, four_directions);

    if (!has_three || !has_four) return false;

    for (const auto& three_direction : three_directions) {
        for (const auto& four_direction : four_directions) {
            if (three_direction != four_direction) return true;
        }
    }
    return false;
}

bool DiamondTicTacToeBoard::is_draw(const bgf::Player<char>& player) const {
    return get_valid_moves(player.get_symbol()).empty() && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondTicTacToeBoard::clone() const {
    auto copy = std::make_unique<DiamondTicTacToeBoard>();
    for (int row = 0; row < 5; ++row) {
        for (int column = 0; column < 5; ++column) {
            copy->board[row][column] = board[row][column];
        }
    }
    copy->n_moves = n_moves;
    return copy;
}

std::vector<bgf::Move<char>>
DiamondTicTacToeBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int row = 0; row < 5; ++row) {
        for (int column = 0; column < 5; ++column) {
            if (is_valid_cell(row, column) && board[row][column] == BLANK) {
                moves.emplace_back(row, column, symbol);
            }
        }
    }
    return moves;
}

DiamondTicTacToeConsoleUI::DiamondTicTacToeConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
DiamondTicTacToeConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM ||
            type == bgf::PlayerType::AI) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>>
DiamondTicTacToeConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row;
    int column;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (valid diamond cells): ";

    while (!(std::cin >> row >> column) || row < 0 || row > 4 ||
           column < 0 || column > 4 ||
           std::abs(row - 2) + std::abs(column - 2) > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid diamond cell. Try again: ";
    }

    return bgf::Move<char>(row, column, player.get_symbol());
}
