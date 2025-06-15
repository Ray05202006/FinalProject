# Twisted Fables Card Game

## Project Introduction
Twisted Fables is a card game implementation featuring characters from reimagined fairy tales such as the Match Girl, Mermaid, and Alice. The game includes character-specific card effects, state transitions, and passive abilities in a turn-based strategy format.

This project implements the game's core engine, character abilities, card system, state management, and a text-based user interface (TUI) for playing the game.

## Requirements

### System Requirements
- Linux Operating System
- GCC Compiler (Version 9.0 or higher recommended)
- Make build system
- Bash shell

### Dependencies
- Standard C libraries
- JSON parsing capability (for card data)

## Installation

1. Clone the repository:
```bash
git clone <repository-url>
cd FinalProject
```

2. Ensure you have the required dependencies installed:
```bash
# For Ubuntu/Debian systems
sudo apt-get update
sudo apt-get install build-essential
```

## Compilation

### Using Makefile
The project includes a Makefile for easy compilation:

```bash
# Compile the entire project
make all

# Compile specific tests
make test_match_girl_phase3_4
make simple_match_girl_test
make minimal_real_test
```

### Manual Compilation
You can also compile individual files using GCC:

```bash
gcc -g src/<file>.c -o <output_name>
```

### Running Tests
There are several test scripts included to verify functionality:

```bash
# Run card data tests
./run_carddata_tests.sh

# Run specific test executables
./simple_match_girl_test
./test_match_girl_phase3_4
./minimal_real_test
```

## Usage Guide

### Game Structure
The game follows a turn-based structure with the following phases:
1. Draw Phase
2. Main Phase
3. Attack Phase
4. End Phase

Each character has unique abilities and passive effects that can influence gameplay during these phases.

### Playing the Game
1. Start the game by running the compiled executable:
```bash
./tui_test
```

2. Navigate through the text interface using keyboard commands:
   - Use arrow keys or WASD for navigation
   - Enter/Space to select cards or actions
   - Q to quit or return to previous menu

3. During your turn:
   - Draw cards in the Draw Phase
   - Play cards from your hand during the Main Phase
   - Attack opponent's characters or directly during Attack Phase
   - End your turn to proceed to opponent's turn

### Character Abilities
Each character has unique abilities:
- **Match Girl**: Fire-based abilities and passive heat generation
- **Mermaid**: Water manipulation and mobility effects
- **Alice**: Defense mechanisms and reality-altering cards

### Debugging and Logs
The game produces several log files that can be useful for debugging:
- `engine.log` - Core game engine logs
- `card_debug.log` - Card interaction details
- `hand_debug.log` - Hand management operations
- `tui.log` - Interface events

## Project Architecture

The codebase is organized into several key components:
- `API/` - Core interfaces and data structures
- `src/` - Main source code for game mechanics
- `assets/` - Game data files including card information

For detailed technical information about the game's implementation, refer to the documentation files in the `log/` directory.

## Contributing
Please refer to the development roadmaps and implementation plans in the `log/` directory for information on ongoing development and future plans.

## License
[License information]
