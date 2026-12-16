#include "Word_Game.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
    std::ifstream open_dictionary() {
        std::vector<std::filesystem::path> dictionary_paths = {
            "dic.txt",
            "Library/dic.txt",
        };

#ifdef _WIN32
        std::vector<wchar_t> executable_path(32768);
        DWORD path_length = GetModuleFileNameW(
            nullptr, executable_path.data(),
            static_cast<DWORD>(executable_path.size()));
        if (path_length > 0 && path_length < executable_path.size()) {
            std::filesystem::path executable_directory =
                std::filesystem::path(executable_path.data()).parent_path();
            dictionary_paths.push_back(executable_directory / L"dic.txt");
            dictionary_paths.push_back(executable_directory / L"Library" / L"dic.txt");
            dictionary_paths.push_back(
                executable_directory.parent_path() / L"Library" / L"dic.txt");
        }
#endif

        for (const auto& path : dictionary_paths) {
            std::ifstream file(path);
            if (file.is_open()) {
                return file;
            }
        }
        return {};
    }
}

WordBoard::WordBoard() : bgf::Board<char>(3, 3, BLANK) {
    std::ifstream file = open_dictionary();
    if (!file.is_open()) {
        throw std::runtime_error(
            "Could not open dic.txt. Place it beside the executable or in its Library directory.");
    }

    std::string word;
    while (file >> word) {
        std::transform(word.begin(), word.end(), word.begin(),
            [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
        dictionary.insert(word);
    }
}

bool WordBoard::is_word(char a, char b, char c) const {
    return dictionary.count(std::string{ a, b, c }) > 0;
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK || !std::isalpha(static_cast<unsigned char>(letter))) {
        return false;
    }

    board[x][y] = letter;
    ++n_moves;
    return true;
}


bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}


std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

bool WordBoard::is_win(const bgf::Player<char>& player) const {
    for (int i = 0; i < 3; ++i) {
        
        if (is_word(board[i][0], board[i][1], board[i][2]) ||
            is_word(board[i][2], board[i][1], board[i][0])) {
            return true;
        }
        
        if (is_word(board[0][i], board[1][i], board[2][i]) ||
            is_word(board[2][i], board[1][i], board[0][i])) {
            return true;
        }
    }

   
    if (is_word(board[0][0], board[1][1], board[2][2]) ||
        is_word(board[2][2], board[1][1], board[0][0])) {
        return true;
    }

    
    if (is_word(board[0][2], board[1][1], board[2][0]) ||
        is_word(board[2][0], board[1][1], board[0][2])) {
        return true;
    }

    return false;
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK)
                for (char c = 'A'; c <= 'Z'; ++c)
                    moves.emplace_back(i, j, c);
    return moves;
}



WordSmartPlayer::WordSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}


bool WordSmartPlayer::opponent_can_win(bgf::Board<char>& sim) const {
    char opponent = (symbol == 'X') ? 'O' : 'X';

    for (const auto& reply : sim.get_valid_moves(opponent)) {
        sim.update_board(reply);
        bool wins = sim.is_win(*this);   
        sim.undo_move(reply);
        if (wins) return true;
    }
    return false;
}

std::optional<bgf::Move<char>> WordSmartPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (!real_board) return std::nullopt;

    
    std::unique_ptr<bgf::Board<char>> sim = real_board->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    std::optional<bgf::Move<char>> safe_move = std::nullopt;

    for (const auto& move : candidates) {
        sim->update_board(move);

        
        if (sim->is_win(*this)) {
            sim->undo_move(move);
            return move;
        }

        
        if (!safe_move && !opponent_can_win(*sim)) {
            safe_move = move;
        }

        sim->undo_move(move);
    }

    
    if (safe_move) return safe_move;
    return candidates[0];
}



WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI) {
            return std::make_shared<WordSmartPlayer>(name, symbol);
        }
        if (type == bgf::PlayerType::HUMAN) {
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };

    return {
        create_player("Player 1", 'X'),
        create_player("Player 2", 'O')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name() << ", enter x y letter (x and y from 0 to 2): ";

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 ||
           !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter x y (0 to 2) and a letter, e.g. 0 1 A: ";
    }

    
    return bgf::Move<char>(x, y, letter);
}