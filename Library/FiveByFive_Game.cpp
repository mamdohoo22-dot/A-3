#include "FiveByFive_Game.h"
#include <iostream>
#include <limits>

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}
bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}


bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}


std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

int FiveByFiveBoard::count_sequences(char symbol) const {
    int count = 0;

    
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j <= 2; ++j) {
            if (board[i][j] == symbol &&
                board[i][j + 1] == symbol &&
                board[i][j + 2] == symbol) {
                ++count;
            }
        }
    }

    
    for (int i = 0; i <= 2; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (board[i][j] == symbol &&
                board[i + 1][j] == symbol &&
                board[i + 2][j] == symbol) {
                ++count;
            }
        }
    }

    
    for (int i = 0; i <= 2; ++i) {
        for (int j = 0; j <= 2; ++j) {
            if (board[i][j] == symbol &&
                board[i + 1][j + 1] == symbol &&
                board[i + 2][j + 2] == symbol) {
                ++count;
            }
        }
    }

    
    for (int i = 0; i <= 2; ++i) {
        for (int j = 2; j < 5; ++j) {
            if (board[i][j] == symbol &&
                board[i + 1][j - 1] == symbol &&
                board[i + 2][j - 2] == symbol) {
                ++count;
            }
        }
    }

    return count;
}
bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 24) {
        return false; 
    }
    char my_sym = player.get_symbol();
    char opp_sym = (my_sym == 'X') ? 'O' : 'X';

    return count_sequences(my_sym) > count_sequences(opp_sym);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 24) {
        return false;
    }
    char my_sym = player.get_symbol();
    char opp_sym = (my_sym == 'X') ? 'O' : 'X';

    return count_sequences(my_sym) < count_sequences(opp_sym);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 24) {
        return false;
    }
    char my_sym = player.get_symbol();
    char opp_sym = (my_sym == 'X') ? 'O' : 'X';

    return count_sequences(my_sym) == count_sequences(opp_sym);
}
std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}



FiveByFiveMinimaxPlayer::FiveByFiveMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FiveByFiveMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}


int FiveByFiveMinimaxPlayer::evaluate(const FiveByFiveBoard& board) const {
    return board.count_sequences(symbol) - board.count_sequences(opponent_symbol());
}


int FiveByFiveMinimaxPlayer::minimax(FiveByFiveBoard& board, int depth, bool maximizing) const {
    if (depth == 0 || board.get_n_moves() == 24) {
        return evaluate(board);
    }

    char mover = maximizing ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = board.get_valid_moves(mover);
    if (moves.empty()) {
        return evaluate(board);
    }

    int best_score = maximizing ? std::numeric_limits<int>::min()
                                : std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        board.update_board(move);                                    
        int score = minimax(board, depth - 1, !maximizing);          
        board.undo_move(move);                                       

        if (maximizing) best_score = std::max(best_score, score);
        else            best_score = std::min(best_score, score);
    }
    return best_score;
}

std::optional<bgf::Move<char>> FiveByFiveMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (!real_board) return std::nullopt;

    
    std::unique_ptr<bgf::Board<char>> copy = real_board->clone();
    FiveByFiveBoard* sim = dynamic_cast<FiveByFiveBoard*>(copy.get());
    if (!sim) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : sim->get_valid_moves(symbol)) {
        sim->update_board(move);
        int score = minimax(*sim, SEARCH_DEPTH - 1, false);  
        sim->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}



FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(5) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI) {
            return std::make_shared<FiveByFiveMinimaxPlayer>(name, symbol);
        }
        if (type == bgf::PlayerType::HUMAN) {
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

    



