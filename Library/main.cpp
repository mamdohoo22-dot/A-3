
#include "BoardGame_Framework.h"
#include "MemoryGame.h"
#include "SUS_Game.h"
#include "FourinRow.h"
#include "Memory Tic-Tac-Toe.h"
#include "Infinity Tic-Tac-Toe.h"
#include <iostream>

void play_xo() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
 auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


void play_memory_tic_tac_toe() {
    auto ui = std::make_shared<MemoryTicTacToeConsoleUI>();
    auto board = std::make_shared<MemoryTicTacToeBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_sus(){
auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
      auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

}
void play_infinity_tic_tac_toe() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

} 
void play_FourinRow(){
auto ui = std::make_shared<FourinRowConsoleUI>();
    auto board = std::make_shared<FourinRowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Memory game (3x3)\n"
            << "2. SUS game (3x3)\n"
            << "3. 4inRow game (6x7)\n"
            << "4. Memory Tic-Tac-Toe (3x3)\n"
            << "5. Infinity Tic-Tac-Toe (3x3)\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_xo();
            break;

            case 2 :
                play_sus();
                break ;

            case 3 : 
                play_FourinRow();
                break ;
           case 4 :
            play_memory_tic_tac_toe();
            break;
        case 5:
            play_infinity_tic_tac_toe();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
