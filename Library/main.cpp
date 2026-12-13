#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "SUS_GAME.h"
#include "FourinRow.h"
#include "Memory Tic-Tac-Toe.h"
#include "Infinity Tic-Tac-Toe.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"
#include "Misère_Tic_Tac_Toe.h"
#include "Numerical_Tic_Tac_Toe.h"
#include "Diamond_Tic_Tac_Toe.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"

#include <iostream>
#include <limits>
#include <memory>

template <typename BoardType, typename UIType>
void play_game() {
    auto ui = std::make_shared<UIType>();
    auto board = std::make_shared<BoardType>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. SUS (3x3)\n"
            << "2. Four in a Row (6x7)\n"
            << "3. Memory Tic-Tac-Toe (3x3)\n"
            << "4. Infinity Tic-Tac-Toe (3x3)\n"
            << "5. Five-by-Five Tic-Tac-Toe (5x5)\n"
            << "6. Word Tic-Tac-Toe (3x3)\n"
            << "7. Misere Tic-Tac-Toe (3x3)\n"
            << "8. XO (3x3)\n"
            << "9. Memory Game (3x3)\n"
            << "10. Four-by-Four Tic-Tac-Toe (4x4)\n"
            << "11. Pyramid Tic-Tac-Toe\n"
            << "12. Numerical Tic-Tac-Toe (sum 15)\n"
            << "13. Diamond Tic-Tac-Toe\n"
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
            play_game<SUSBoard, SUSConsoleUI>();
            break;
        case 2:
            play_game<FourinRowBoard, FourinRowConsoleUI>();
            break;
        case 3:
            play_game<FiveByFiveBoard, FiveByFiveConsoleUI>();
            break;
        case 4:
         play_game<WordBoard, WordConsoleUI>();
            break;
        case 5:
        play_game<Misère_Tic_Tac_Toe, Misère_Tic_Tac_Toe_ConsoleUI>();
            break;
        case 6:
         play_game<DiamondTicTacToeBoard, DiamondTicTacToeConsoleUI>();

            break;
        case 7:
        play_game<FourByFourBoard, FourByFourConsoleUI>();
            break;
        case 8:
        play_game<PyramidBoard, PyramidConsoleUI>();
            break;
        case 9:
        play_game<NumericalTicTacToeBoard, NumericalTicTacToeConsoleUI>();    
            break;
        case 10:
            play_game<InfinityBoard, InfinityConsoleUI>();
            break;
        case 11:
            play_game<MemoryTicTacToeBoard, MemoryTicTacToeConsoleUI>();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}
