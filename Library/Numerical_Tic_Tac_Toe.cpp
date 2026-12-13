#include "Numerical_Tic_Tac_Toe.h"
#include <cctype>
#include <iostream>
#include <limits>

NumericalTicTacToeBoard::NumericalTicTacToeBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool NumericalTicTacToeBoard::is_line_sum(char a, char b, char c) const {
    if (a == BLANK || b == BLANK || c == BLANK) return false;
    if (!std::isdigit(static_cast<unsigned char>(a)) ||
        !std::isdigit(static_cast<unsigned char>(b)) ||
        !std::isdigit(static_cast<unsigned char>(c))) return false;

    return (a - '0') + (b - '0') + (c - '0') == 15;
}

bool NumericalTicTacToeBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char number = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (!std::isdigit(static_cast<unsigned char>(number))) return false;

    int value = number - '0';
    if (value < 1 || value > 9 || used_numbers[value]) return false;

    board[x][y] = number;
    used_numbers[value] = true;
    ++n_moves;
    return true;
}

bool NumericalTicTacToeBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    char number = board[x][y];
    board[x][y] = BLANK;
    used_numbers[number - '0'] = false;
    --n_moves;
    return true;
}

bool NumericalTicTacToeBoard::is_win(const bgf::Player<char>& player) const {
    for (int i = 0; i < 3; ++i) {
        if (is_line_sum(board[i][0], board[i][1], board[i][2])) return true;
        if (is_line_sum(board[0][i], board[1][i], board[2][i])) return true;
    }

    return is_line_sum(board[0][0], board[1][1], board[2][2]) ||
           is_line_sum(board[0][2], board[1][1], board[2][0]);
}

bool NumericalTicTacToeBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> NumericalTicTacToeBoard::clone() const {
    auto copy = std::make_unique<NumericalTicTacToeBoard>();
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            copy->board[i][j] = board[i][j];
        }
    }
    copy->n_moves = n_moves;
    for (int i = 0; i < 10; ++i) copy->used_numbers[i] = used_numbers[i];
    return copy;
}

std::vector<bgf::Move<char>> NumericalTicTacToeBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    bool odd_player = (symbol == 'X');

    for (int value = odd_player ? 1 : 2;
         value <= 9;
         value += 2) {
        if (used_numbers[value]) continue;

        for (int x = 0; x < 3; ++x) {
            for (int y = 0; y < 3; ++y) {
                if (board[x][y] == BLANK) {
                    moves.emplace_back(x, y, static_cast<char>('0' + value));
                }
            }
        }
    }
    return moves;
}

NumericalTicTacToeConsoleUI::NumericalTicTacToeConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
NumericalTicTacToeConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol,
                                bgf::PlayerType type) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    std::cout << "Player 1 uses odd numbers (1, 3, 5, 7, 9).\n";
    std::cout << "Choose Player 1 type:\n1. Human\n2. Random Computer\n> ";
    int type1 = 1;
    while (!(std::cin >> type1) || type1 < 1 || type1 > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1 or 2: ";
    }

    std::cout << "Player 2 uses even numbers (2, 4, 6, 8).\n";
    std::cout << "Choose Player 2 type:\n1. Human\n2. Random Computer\n> ";
    int type2 = 1;
    while (!(std::cin >> type2) || type2 < 1 || type2 > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1 or 2: ";
    }

    auto odd_type = type1 == 2 ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;
    auto even_type = type2 == 2 ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;

    return {
        create_player("Odd-Number Player", 'X', odd_type),
        create_player("Even-Number Player", 'O', even_type)
    };
}

std::optional<bgf::Move<char>>
NumericalTicTacToeConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x = 0;
    int y = 0;
    int number = 0;
    bool odd_player = (player.get_symbol() == 'X');

    std::cout << "\n" << player.get_name() << " ("
              << (odd_player ? "odd numbers" : "even numbers")
              << "), enter row and column (0 to 2): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid position. Enter two numbers from 0 to 2: ";
    }

    std::cout << "Enter an "
              << (odd_player ? "odd number (1, 3, 5, 7, 9)" : "even number (2, 4, 6, 8)")
              << ": ";
    while (!(std::cin >> number) ||
           number < 1 || number > 9 ||
           ((number % 2 == 1) != odd_player)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid number for this player. Try again: ";
    }

    return bgf::Move<char>(x, y, static_cast<char>('0' + number));
}
