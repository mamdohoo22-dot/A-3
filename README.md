# FCAI Board Games Collection

A C++ board games collection developed as part of the **CS213 – Object-Oriented Programming (OOP)** course.

The project brings together multiple board games under one application using a shared game framework. It demonstrates key OOP concepts through reusable components, inheritance, polymorphism, and game-specific implementations.

## Overview

The application provides a collection of 11 board games, each with its own rules, board design, and gameplay mechanics.

Players can interact with the games through a console-based interface or a Windows graphical user interface (GUI).

The project is built around a common framework that handles the main game structure while allowing each game to implement its own rules and behavior.

## Available Games

The project includes the following games:

1. SUS
2. Four-in-a-Row
3. 5×5 Tic-Tac-Toe
4. Word Tic-Tac-Toe
5. Misère Tic-Tac-Toe
6. Diamond Tic-Tac-Toe
7. 4×4 Tic-Tac-Toe
8. Pyramid Tic-Tac-Toe
9. Numerical Tic-Tac-Toe
10. Infinity Tic-Tac-Toe
11. Memory Tic-Tac-Toe

## Features

- **Multiple Games:** 11 different board games with different rules and gameplay mechanics.
- **Reusable Game Framework:** A shared framework for managing boards, players, moves, and game flow.
- **Multiple Player Types:** Support for human players and computer-controlled players.
- **AI Opponents:** Different AI strategies, including Minimax in supported games.
- **Console Interface:** A menu-based interface for selecting and playing games.
- **Graphical Interface:** A Windows GUI that provides a visual way to play the games.
- **Game-Specific Rules:** Each game handles its own move validation, winning conditions, and draw conditions.

## Object-Oriented Design

The project uses several important OOP concepts:

- **Inheritance:** Game-specific boards and players extend shared base classes.
- **Polymorphism:** Virtual functions allow each game to implement its own behavior.
- **Abstraction:** The framework defines common interfaces for boards, players, and game interactions.
- **Encapsulation:** Game data and internal logic are organized within their respective classes.
- **Templates:** The framework uses templates to support reusable game components.

## Project Structure

```text
Project/
│
├── Library/
│   ├── BoardGame_Framework.h
│   ├── main.cpp
│   ├── Game Source Files (.cpp)
│   ├── Game Header Files (.h)
│   └── dic.txt
│
└── GUI/
    └── Games_GUI 1.cpp
```

**Main Components:**

- `BoardGame_Framework.h`: Contains the shared framework, including the base Board, Player, Move, and GameEngine classes.
- `main.cpp`: Provides the console application menu and launches the selected game.
- Game source and header files: Contain the implementation and rules of each individual game.
- `dic.txt`: Dictionary file used by Word Tic-Tac-Toe.
- `Games_GUI 1.cpp`: Contains the Windows graphical interface for the game collection.

## Requirements

- C++ compiler with C++17 support.
- Visual Studio is recommended for building the Windows GUI.
- Windows operating system for the graphical interface.
- The `dic.txt` file must be available in the working directory when playing Word Tic-Tac-Toe.

## How to Run

### Console Version

1. Open the `Library` folder in your C++ IDE.
2. Build the project using C++17 or later.
3. Make sure `main.cpp` is included in the build.
4. Exclude other files that define separate application entry points, such as `XO_Windows.cpp` and `SUS_Windows.cpp`.
5. Run the generated executable.
6. Select a game from the main menu.

### GUI Version (Windows)

1. Open Visual Studio.
2. Create or open a Windows Desktop project.
3. Add the game source files, header files, and `Games_GUI 1.cpp`.
4. Exclude `main.cpp`, `XO_Windows.cpp`, and `SUS_Windows.cpp` from the build because they contain separate entry points.
5. Make sure `dic.txt` is available in the working directory.
6. Build and run the application.

## Team

Developed by:

- Steven Ehab
- Zeyad Mohamed
- Amr Ahmed
- Youssef Mamdouh

## Course

**CS213 – Object-Oriented Programming**

Faculty of Computers and Artificial Intelligence

---

*This project was developed for educational purposes as part of the CS213 OOP course.*لا