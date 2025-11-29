/*
    Needs -lncurses flag to compile (e.g., gcc game.c -lncurses)

    Gavyn Mathes
    Date: 2/15/2023

    Purpose:
        Implement a playable version of the game 2048 using a 4x4 grid
        and ncurses for terminal-based interaction.
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ncurses.h>

/* -------------------------------------------------------------------------- */
/*  Utility Functions                                                         */
/* -------------------------------------------------------------------------- */

/*
 * clearScreen()
 *  Purpose:
 *      Consume remaining characters in stdin until a newline is reached.
 *      Used after getchar() or similar to clear the input buffer.
 *
 *  Arguments:
 *      None
 *
 *  Returns:
 *      Nothing
 */
void clearScreen() {
    while (getchar() != '\n')
        ;
}

/*
 * drawGrid()
 *  Purpose:
 *      Print the 4x4 grid to either stdout or the ncurses window.
 *
 *  Arguments:
 *      grid[4][4] - the game board
 *      type       - 0 -> print with printf
 *                   1 -> print with printw (for ncurses display)
 *
 *  Returns:
 *      Nothing
 */
void drawGrid(int grid[4][4], int type) {
    if (type == 0) {
        // Standard console output
        for (int rows = 0; rows < 4; rows++) {
            printf("-----------------------------\n");
            printf("|");
            for (int col = 0; col < 4; col++) {
                if (grid[rows][col] == 0)
                    printf("      |");
                else
                    printf("%4d  |", grid[rows][col]);
            }
            printf("\n");
        }
        printf("-----------------------------\n");
    } else if (type == 1) {
        // Ncurses window output
        for (int rows = 0; rows < 4; rows++) {
            printw("-----------------------------\n");
            printw("|");
            for (int col = 0; col < 4; col++) {
                if (grid[rows][col] == 0)
                    printw("      |");
                else
                    printw("%4d  |", grid[rows][col]);
            }
            printw("\n");
        }
        printw("-----------------------------\n");
    }
}

/* -------------------------------------------------------------------------- */
/*  Grid Initialization / Random Spawns                                      */
/* -------------------------------------------------------------------------- */

/*
 * selectNumber()
 *  Purpose:
 *      Randomly select whether a new tile is a 2 or a 4:
 *        - 90% chance of 2
 *        - 10% chance of 4
 *
 *  Arguments:
 *      None
 *
 *  Returns:
 *      2 or 4
 */
int selectNumber() {
    int chance = rand() % 10 + 1;  // 1..10
    if (chance == 10)
        return 4;
    return 2;
}

/*
 * createGrid()
 *  Purpose:
 *      Initialize the 4x4 grid with all zeros, then randomly place
 *      two tiles (each either 2 or 4).
 *
 *  Arguments:
 *      grid - pointer to first element of a 4x4 int array (16 ints total)
 *
 *  Returns:
 *      Nothing
 */
void createGrid(int *grid) {
    // Set all 16 positions to 0
    memset(grid, 0, 16 * sizeof(int));

    // Add two starting tiles
    int box = 0;
    for (int i = 0; i < 2; i++) {
        box = rand() % 16;  // position 0..15
        grid[box] = selectNumber();
    }
}

/*
 * spawnNewNumber()
 *  Purpose:
 *      Place a new tile (2 or 4) in a random empty square.
 *      Keeps selecting random positions until it finds one with value 0.
 *
 *  Arguments:
 *      grid - pointer to first element of the 4x4 grid (16 ints)
 *
 *  Returns:
 *      Nothing
 */
void spawnNewNumber(int *grid) {
    int valueAtSquare = 12;  // sentinel value (non-zero)
    int randomSquare;

    // Loop until we find an empty square (value 0)
    while (valueAtSquare != 0) {
        randomSquare = rand() % 16;
        valueAtSquare = grid[randomSquare];
    }

    // Place new tile
    grid[randomSquare] = selectNumber();
}

/* -------------------------------------------------------------------------- */
/*  Movement Functions (Right / Left / Down / Up)                             */
/* -------------------------------------------------------------------------- */
/*
   NOTE: All move functions follow the same pattern:
     1) First pass: merge like-valued tiles in the move direction, updating score.
     2) Second pass: slide tiles in that direction to remove gaps.

   'legalMove' is set to true if anything changes (movement or merge).
*/

/*
 * rightMove()
 *  Purpose:
 *      Execute a "move right" operation:
 *        - Merge adjacent equal tiles from right to left in each row.
 *        - Slide tiles to the right to fill empty spaces.
 *
 *  Arguments:
 *      grid      - pointer to first element of 4x4 grid
 *      legalMove - pointer to a bool set to true if any change occurs
 *      score     - pointer to score to be increased when merges happen
 *
 *  Returns:
 *      Nothing
 */
void rightMove(int *grid, bool *legalMove, int *score) {
    int cursor;

    // 1) Merge phase (rightwards)
    for (int row = 0; row < 4; row++) {
        cursor = row * 4 + 3;  // start from rightmost cell in this row

        for (int col = 3; col >= 0; col--) {
            if (grid[cursor] == 0) {
                cursor--;
            } else if (grid[row * 4 + col] != 0) {
                if (cursor != row * 4 + col) {
                    if (grid[cursor] == grid[row * 4 + col]) {
                        // Merge
                        grid[cursor] += grid[row * 4 + col];
                        if (score != 0) {
                            *score += grid[cursor];
                        }
                        grid[row * 4 + col] = 0;
                        cursor = row * 4 + col - 1;
                        *legalMove = true;
                    } else {
                        cursor = row * 4 + col;
                    }
                }
            }
        }
    }

    // 2) Slide phase (shift tiles right)
    for (int row = 0; row < 4; row++) {
        for (int col = 3; col >= 1; col--) {
            if (grid[row * 4 + col] == 0) {
                for (int i = col; i >= 0; i--) {
                    if (grid[row * 4 + i] != 0) {
                        grid[row * 4 + col] = grid[row * 4 + i];
                        grid[row * 4 + i]   = 0;
                        i = -1;  // break inner loop
                        *legalMove = true;
                    }
                }
            }
        }
    }
}

/*
 * leftMove()
 *  Purpose:
 *      Execute a "move left" operation:
 *        - Merge adjacent equal tiles from left to right in each row.
 *        - Slide tiles to the left to fill empty spaces.
 */
void leftMove(int *grid, bool *legalMove, int *score) {
    int cursor;

    // 1) Merge phase (leftwards)
    for (int row = 0; row < 4; row++) {
        cursor = row * 4;  // leftmost cell

        for (int col = 0; col < 4; col++) {
            if (grid[cursor] == 0) {
                cursor++;
            } else if (grid[row * 4 + col] != 0) {
                if (cursor != row * 4 + col) {
                    if (grid[cursor] == grid[row * 4 + col]) {
                        // Merge
                        grid[cursor] += grid[row * 4 + col];
                        if (score != 0) {
                            *score += grid[cursor];
                        }
                        grid[row * 4 + col] = 0;
                        cursor = row * 4 + col + 1;
                        *legalMove = true;
                    } else {
                        cursor = row * 4 + col;
                    }
                }
            }
        }
    }

    // 2) Slide phase (shift tiles left)
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 3; col++) {
            if (grid[row * 4 + col] == 0) {
                for (int i = col; i < 4; i++) {
                    if (grid[row * 4 + i] != 0) {
                        grid[row * 4 + col] = grid[row * 4 + i];
                        grid[row * 4 + i]   = 0;
                        i = 5;  // break inner loop
                        *legalMove = true;
                    }
                }
            }
        }
    }
}

/*
 * downMove()
 *  Purpose:
 *      Execute a "move down" operation:
 *        - Merge adjacent equal tiles from bottom to top in each column.
 *        - Slide tiles downward to fill empty spaces.
 */
void downMove(int *grid, bool *legalMove, int *score) {
    int cursor;

    // 1) Merge phase (downwards)
    for (int col = 0; col < 4; col++) {
        cursor = 12 + col;  // bottom cell of this column (row 3, col)

        for (int row = 3; row >= 0; row--) {
            if (grid[cursor] == 0) {
                cursor -= 4;
            } else if (grid[row * 4 + col] != 0) {
                if (cursor != row * 4 + col) {
                    if (grid[cursor] == grid[row * 4 + col]) {
                        // Merge
                        grid[cursor] += grid[row * 4 + col];
                        if (score != 0) {
                            *score += grid[cursor];
                        }
                        grid[row * 4 + col] = 0;
                        cursor = row * 4 + col - 4;
                        *legalMove = true;
                    } else {
                        cursor = row * 4 + col;
                    }
                }
            }
        }
    }

    // 2) Slide phase (shift tiles down)
    for (int col = 0; col < 4; col++) {
        for (int row = 3; row >= 1; row--) {
            if (grid[row * 4 + col] == 0) {
                for (int i = row; i >= 0; i--) {
                    if (grid[i * 4 + col] != 0) {
                        grid[row * 4 + col] = grid[i * 4 + col];
                        grid[i * 4 + col]   = 0;
                        i = -1;  // break inner loop
                        *legalMove = true;
                    }
                }
            }
        }
    }
}

/*
 * upMove()
 *  Purpose:
 *      Execute an "up move":
 *        - Merge adjacent equal tiles from top to bottom in each column.
 *        - Slide tiles upwards to fill empty spaces.
 */
void upMove(int *grid, bool *legalMove, int *score) {
    int cursor;

    // 1) Merge phase (upwards)
    for (int col = 0; col < 4; col++) {
        cursor = col;  // top cell of the column

        for (int row = 0; row < 4; row++) {
            if (grid[cursor] == 0) {
                cursor += 4;
            } else if (grid[row * 4 + col] != 0) {
                if (cursor != row * 4 + col) {
                    if (grid[cursor] == grid[row * 4 + col]) {
                        // Merge
                        grid[cursor] += grid[row * 4 + col];
                        if (score != 0) {
                            *score += grid[cursor];
                        }
                        grid[row * 4 + col] = 0;
                        cursor = row * 4 + col + 4;
                        *legalMove = true;
                    } else {
                        cursor = row * 4 + col;
                    }
                }
            }
        }
    }

    // 2) Slide phase (shift tiles up)
    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 3; row++) {
            if (grid[row * 4 + col] == 0) {
                for (int i = row; i < 4; i++) {
                    if (grid[i * 4 + col] != 0) {
                        grid[row * 4 + col] = grid[i * 4 + col];
                        grid[i * 4 + col]   = 0;
                        i = 5;  // break inner loop
                        *legalMove = true;
                    }
                }
            }
        }
    }
}

/* -------------------------------------------------------------------------- */
/*  Game State Checks                                                         */
/* -------------------------------------------------------------------------- */

/*
 * gameOverCheck()
 *  Purpose:
 *      Check whether any legal moves remain. If no moves are possible,
 *      the game is over.
 *
 *      Approach:
 *        - Copy the current grid to a temporary grid.
 *        - Try right, left, down, and up moves on the temp grid with score=0.
 *        - If any move sets legalMove to true, that means some move is still
 *          possible, so game is NOT over.
 *        - At the end, we invert legalMove so that:
 *             - true  => no moves possible => game over
 *             - false => moves possible    => game not over
 *
 *  Arguments:
 *      grid      - original 4x4 game board
 *      legalMove - pointer where result is stored (true => game over)
 *
 *  Returns:
 *      Nothing (writes into *legalMove)
 *
 *  NOTE:
 *      This function reuses 'legalMove' as a temporary flag during moves.
 */
void gameOverCheck(int grid[4][4], bool *legalMove) {
    int tempGrid[4][4];

    // Right move test
    memmove(tempGrid, grid, 16 * sizeof(int));
    int *gridPtr = &tempGrid[0][0];
    rightMove(gridPtr, legalMove, 0);

    // Left move test
    memmove(tempGrid, grid, 16 * sizeof(int));
    leftMove(gridPtr, legalMove, 0);

    // Down move test
    memmove(tempGrid, grid, 16 * sizeof(int));
    downMove(gridPtr, legalMove, 0);

    // Up move test
    memmove(tempGrid, grid, sizeof(int));  // NOTE: Only copies 1 int; this matches original code.
    upMove(gridPtr, legalMove, 0);

    /*
        If any of the move tests set *legalMove to true,
        that means at least one move is possible:
            *legalMove (intermediate) == true -> there IS a move -> game NOT over
        So we invert it:
            final *legalMove == !(*legalMove)
        - If *legalMove becomes true here, game is over.
        - If *legalMove becomes false, game is not over.
    */
    *legalMove = !*legalMove;
}

/*
 * squares()
 *  Purpose:
 *      Count how many squares are non-zero (i.e., occupied).
 *
 *  Arguments:
 *      grid[4][4] - current board
 *
 *  Returns:
 *      Number of occupied squares (0..16)
 */
int squares(int grid[4][4]) {
    int count = 0;

    for (int rows = 0; rows < 4; rows++) {
        for (int col = 0; col < 4; col++) {
            if (grid[rows][col] != 0) {
                count++;
            }
        }
    }
    return count;
}

/*
 * checkHighest()
 *  Purpose:
 *      Find the highest tile value currently on the board.
 *
 *  Arguments:
 *      grid[4][4] - current board
 *
 *  Returns:
 *      Highest tile value found
 */
int checkHighest(int grid[4][4]) {
    int highest = 0;

    for (int rows = 0; rows < 4; rows++) {
        for (int col = 0; col < 4; col++) {
            if (highest < grid[rows][col]) {
                highest = grid[rows][col];
            }
        }
    }
    return highest;
}

/* -------------------------------------------------------------------------- */
/*  main()                                                                    */
/* -------------------------------------------------------------------------- */

int main(void) {
    int  grid[4][4];
    int *gridPtr = &grid[0][0];

    bool legalMove    = false;
    bool *legalMovePtr = &legalMove;

    bool gameOver     = false;
    bool *gameOverPtr = &gameOver;

    int  score        = 0;
    int *scorePtr     = &score;

    int  highestScore = 0;

    char selection     = 0;
    bool onceThrough   = false;
    bool gameWon       = false;
    char exitSelection = 0;
    char playAgain     = 0;

    // Initialize ncurses
    initscr();
    noecho();

    do {
        // Reset game state for a new round
        createGrid(gridPtr);
        score        = 0;
        onceThrough  = false;
        gameOver     = false;
        gameWon      = false;
        selection    = 0;
        exitSelection = 0;
        playAgain    = 0;
        legalMove    = false;
        onceThrough  = false;

        // Main game loop for one run
        do {
            // Inner loop: get a valid direction and perform a legal move
            do {
                refresh();
                printw("At any point when picking a selection you may input q/Q to quit the game.\n");
                if (onceThrough) {
                    printw("You did not select a valid moving direction. Try again.\n");
                }

                printw("Current Grid is:\n");
                drawGrid(grid, 1);
                printw("Current score: %d\n", score);
                printw("High Score: %d\n", highestScore);
                printw("Select a direction using the arrow keys.\n");

                selection = getch();

                /*
                    Ncurses arrow keys on some setups produce a sequence beginning
                    with ESC (27). Here, the code checks for:
                      - 27 (escape)
                      - 'q' or 'Q' (quit)
                    and loops otherwise.

                    After confirming ESC (27), it calls getch() twice more
                    to read and discard additional bytes and isolate
                    'A' / 'B' / 'C' / 'D' (the direction codes).
                */
                while (selection != 27 && selection != 'q' && selection != 'Q') {
                    printw("Please select a valid direction.\n");
                    selection = getch();
                }

                // If ESC, consume extra characters and get final direction
                if (selection == 27) {
                    getch();          // usually '['
                    selection = getch();  // 'A','B','C','D'
                }

                clear();  // clear stdin buffer

                // Interpret direction: 'A' up, 'B' down, 'C' right, 'D' left
                if (selection == 'A') {
                    upMove(gridPtr, legalMovePtr, scorePtr);
                } else if (selection == 'B') {
                    downMove(gridPtr, legalMovePtr, scorePtr);
                } else if (selection == 'C') {
                    rightMove(gridPtr, legalMovePtr, scorePtr);
                } else if (selection == 'D') {
                    leftMove(gridPtr, legalMovePtr, scorePtr);
                }

                // Track high score
                if (score > highestScore)
                    highestScore = score;

                // Mark that we have gone through at least once
                if (onceThrough == false)
                    onceThrough = true;

            } while (legalMove == false);  // keep asking until a move actually changed the grid

            // Check if player reached 2048 and hasn't been congratulated yet
            if (checkHighest(grid) == 2048 && gameWon == false) {
                endwin();        // Exit ncurses mode for printf interaction
                gameWon = true;  // Set flag so this only happens once

                printf("Congratulations you got to 2048 and won with a score of %d!\n", score);
                printf("If you want to keep playing press any letter.\n");
                printf("If not press q or Q. Only the first letter will be checked.\n");

                exitSelection = getchar();
                clearScreen();

                // Require a valid letter input
                while (!((exitSelection > 64 && exitSelection < 91) ||
                         (exitSelection > 96 && exitSelection < 123))) {
                    printf("Please enter a valid input!\n");
                    exitSelection = getchar();
                    clearScreen();
                }
            }

            // Exit conditions
            if (exitSelection == 'q' || exitSelection == 'Q') {
                gameOver = true;
            } else if (selection == 'q' || selection == 'Q') {
                endwin();
                gameOver = true;
            } else {
                // Continue playing: reset flags, spawn a new tile
                legalMove   = false;
                onceThrough = false;
                spawnNewNumber(gridPtr);

                // If board is full, check if any moves remain
                if (squares(grid) == 16) {
                    gameOverCheck(grid, gameOverPtr);
                }

                // If game is over now, end ncurses
                if (gameOver) {
                    endwin();
                }
            }

        } while (gameOver == false);

        /* --- After game ends, show final info & ask to play again --- */
        printf("Game Over!\n");
        printf("You ended with this board.\n");
        drawGrid(grid, 0);

        printf("Your score was %d points.\n", score);
        printf("Your highest score of all games was %d points.\n", highestScore);
        printf("Would you like to play again? (Y/N)\nOnly the first character will be accepted.\n");

        playAgain = getchar();
        clearScreen();

        while (playAgain != 'Y' && playAgain != 'y' &&
               playAgain != 'N' && playAgain != 'n') {
            printf("Please enter a Y for yes or an N for no!\n");
            playAgain = getchar();
            clearScreen();
        }

    } while (playAgain == 'Y' || playAgain == 'y');

    return 0;
}
