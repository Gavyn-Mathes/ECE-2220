/*
    Needs -Incurses command to compile
    Gavyn Mathes
    Date: 2/15/2023
    The purpose of this program was to create the famous game 2048
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ncurses.h>

//  Arguments:  None
//  Return:     None
//  Purpose:    Clears buffer from terminal
void clearScreen() {
    while(getchar() != '\n');
}

//  Arguments:  int grid[4][4] (the actual board being printed out), 
//              int type (when 0 prints to the terminal. when 1 prints to the created game window)
//  Return:     None
//  Purpose:    Prints the board
void drawGrid(int grid[4][4], int type) {
    if (type == 0) {
        for (int rows = 0; rows < 4; rows++) {
            printf("-----------------------------\n");
            printf("|");
            for (int col = 0; col < 4; col++) {
                if(grid[rows][col] == 0) 
                    printf("      |");
                else
                    printf("%4d  |", grid[rows][col]); 
            }
            printf("\n");
        }
        printf("-----------------------------\n");
    } else if (type == 1) {
        for (int rows = 0; rows < 4; rows++) {
            printw("-----------------------------\n");
            printw("|");
            for (int col = 0; col < 4; col++) {
                if(grid[rows][col] == 0) 
                    printw("      |");
                else
                    printw("%4d  |", grid[rows][col]); 
            }
            printw("\n");
        }
        printw("-----------------------------\n");
    }
}

//  Arguments:  None
//  Return:     an int that is 2 or 4
//  Purpose:    Picks what new number is spawning
int selectNumber() {
    int chance = rand() % 10 + 1;
    if (chance == 10)
        return 4;
    return 2;
}

//  Arguments:  int *grid (pointer to the grid so that we can create and initialize the grid)
//  Return:     None
//  Purpose:    Puts a two or four in a random position and sets other values to 0 
void createGrid(int *grid) {
    memset(grid, 0, 16*sizeof(int)); // quickly set everything to 0
    int box = 0;
    for (int i = 0; i < 2; i++) {
        box = rand() % 16;
        grid[box] = selectNumber();
    }
}

//  Arguments:  int *grid (a pointer so that we can spawn a new number in the grid)
//  Return:     None
//  Purpose:    Puts a two or four in a random position that is set to 0
void spawnNewNumber(int *grid) {
    int valueAtSquare = 12;
    int randomSquare;
    while (valueAtSquare != 0) {
        randomSquare = rand() % 16;
        valueAtSquare = grid[randomSquare];
    }
    grid[randomSquare] = selectNumber();
}

//  Arguments:  int *grid (a pointer so we can edit the grid),
//              bool *legalMove (a boolean pointer so we can see if it is a legalMove)
//              int *score (a int pointer so that we can update the score)
//  Return:     None
//  Purpose:    The right move in the game 2048. Combines like numbers next to each other then
//              Slides everything to the right.
void rightMove(int *grid, bool *legalMove, int *score) {
    // add all like terms together first
    int cursor;
    for (int row = 0; row < 4; row++) {
        cursor = row*4 + 3;
        for (int col = 3; col >= 0; col--) {
            if (grid[cursor] == 0) {
                cursor--;
            } else if (grid[row*4+col] != 0) {
                if (cursor != row*4+col) {
                    if (grid[cursor] == grid[row*4+col]) {
                        grid[cursor] += grid[row*4+col];
                        if (score != 0) {
                            *score += grid[cursor];
                        }
                        grid[row*4+col] = 0;
                        cursor = row*4+col - 1;
                        *legalMove = (bool)true;
                    } else {
                        cursor = row*4+col;
                    }
                }
            }
        }
    }
    // move right
    for (int row = 0; row < 4; row++) {
        for (int col = 3; col >= 1; col--) {
            if (grid[row*4+col] == 0) {
                for (int i = col; i >= 0; i--) {
                    if (grid[row*4+i] != 0) {
                        grid[row*4+col] = grid[row*4+i];
                        grid[row*4+i] = 0;
                        i = -1;
                        *legalMove = (bool)true;
                    }
                }
            }
        }
    }
}

//  Arguments:  int *grid (a pointer so we can edit the grid),
//              bool *legalMove (a boolean pointer so we can see if it is a legalMove)
//              int *score (a int pointer so that we can update the score)
//  Return:     None
//  Purpose:    The left move in the game 2048. Combines like numbers next to each other then
//              Slides everything to the left
void leftMove(int *grid, bool *legalMove, int *score) {
    // add all like terms together
    int cursor;
    for (int row = 0; row < 4; row++) {
        cursor = row*4;
        for (int col = 0; col < 4; col++) {
            if(grid[cursor] == 0) {
                cursor++;
            } else if (grid[row*4+col] != 0) {
                if (cursor != row*4 + col) {
                    if (grid[cursor] == grid[row*4+col]) {
                        grid[cursor] += grid[row*4+col];
                        if (score != 0) {
                            *score += grid[cursor];
                        }
                        grid[row*4+col] = 0;
                        cursor = row*4+col + 1;
                        *legalMove = (bool)true;
                    } else {
                        cursor = row*4+col;
                    }
                } 
            }
        }
    }

    // To move everything left
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 3; col++) {
            if(grid[row*4+col] == 0) {
                for (int i = col; i < 4; i++) {
                    if (grid[row*4+i] != 0) {
                        grid[row*4+col] = grid[row*4+i];
                        grid[row*4+i] = 0;
                        i = 5;
                        *legalMove = (bool)true;
                    }
                }
            }
        }
    }
}

//  Arguments:  int *grid (a pointer so we can edit the grid),
//              bool *legalMove (a boolean pointer so we can see if it is a legalMove)
//              int *score (a int pointer so that we can update the score)
//  Return:     None
//  Purpose:    The down move in the game 2048. Combines like numbers next to each other then
//              Slides everything to the down
void downMove(int *grid, bool *legalMove, int *score) {
    // add all like terms first
    int cursor;
    for (int col = 0; col < 4; col++) {
        cursor = 12 + col;
        for (int row = 3; row >= 0; row--) {
            if (grid[cursor] == 0) {
                cursor -= 4;
            } else if (grid[row*4+col] != 0) {
                if (cursor != row*4+col) {
                    if (grid[cursor] == grid[row*4+col]) {
                        grid[cursor] += grid[row*4+col];
                        if (score != 0) {
                            *score += grid[cursor];
                        }
                        grid[row*4+col] = 0;
                        cursor = row*4+col - 4;
                        *legalMove = (bool)true;
                    } else {
                        cursor = row*4+col;
                    }
                }
            }
        }
    }
    // Move down
    for (int col = 0; col < 4; col++) {
        for (int row = 3; row >= 1; row--) {
            if (grid[row*4+col] == 0) {
                for (int i = row; i >= 0; i--) {
                    if (grid[i*4+col] != 0) {
                        grid[row*4+col] = grid[i*4+col];
                        grid[i*4+col] = 0;
                        i = -1;
                        *legalMove = (bool)true;
                    }
                }
            }
        }
    }
}

//  Arguments:  int *grid (a pointer so we can edit the grid),
//              bool *legalMove (a boolean pointer so we can see if it is a legalMove)
//              int *score (a int pointer so that we can update the score)
//  Return:     None
//  Purpose:    The up move in the game 2048. Combines like numbers next to each other then
//              Slides everything to the up
void upMove(int *grid, bool *legalMove, int *score) {
    // add all like terms together
    int cursor;
    for (int col = 0; col < 4; col++) {
        cursor = col;
        for (int row = 0; row < 4; row++) {
            if(grid[cursor] == 0) {
                cursor += 4;
            } else if (grid[row*4+col] != 0) {
                if (cursor != row*4 + col) {
                    if (grid[cursor] == grid[row*4+col]) {
                        grid[cursor] += grid[row*4+col];
                        if (score != 0) {
                            *score += grid[cursor];
                        }
                        grid[row*4+col] = 0;
                        cursor = row*4+col + 4;
                        *legalMove = (bool)true;
                    } else {
                        cursor = row*4+col;
                    }
                }
            }
        }
    }
    // Move them up
    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 3; row++) {
            if (grid[row*4+col] == 0) {
                for (int i = row; i < 4; i++) {
                    if (grid[i*4+col] != 0) {
                        grid[row*4+col] = grid[i*4+col];
                        grid[i*4+col] = 0;
                        i = 5;
                        *legalMove = (bool)true;
                    }
                }
            }
        }
    }
}

//  Arguments:  int grid[4][4] (the grid to see if the game is over), bool *legalMove (checks to see if the entire board as any legal moves)
//  Return:     None
//  Purpose:    To check if the game is over. If legalmove is true at the end that mean the game is over. 
//              If legalmove is false the game is not over.
void gameOverCheck(int grid[4][4], bool *legalMove) {
    int tempGrid[4][4];
    memmove(tempGrid, grid, 16*sizeof(int));
    int *gridPtr = &tempGrid[0][0];
    rightMove(gridPtr, legalMove, 0);
    memmove(tempGrid, grid, 16*sizeof(int));
    leftMove(gridPtr, legalMove, 0);
    memmove(tempGrid, grid, 16*sizeof(int));
    downMove(gridPtr, legalMove, 0);
    memmove(tempGrid, grid, sizeof(int));
    upMove(gridPtr, legalMove, 0);
    // IF Any of these has a legalmove it becomes true. Therefore we need to do NOT legalMove.
    // Because if it is true it needs to flip to be false so that the GameOver is still false.
    // But if legalMove is false that means nothing can be moved and GameOver needs to be true
    *legalMove = !*legalMove;
}

//  Arguments:  int grid[4][4] (the grid to see how many squares are full)
//  Return:     Returns count (the amount of squares that have a number in it)
//  Purpose:    To see how many squares are full with a number 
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

//  Arguments:  int grid[4][4] (the grid to see what the highest number is)
//  Return:     Returns highest (highest number)
//  Purpose:    To see what the highest number is in the square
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

int main(void) {
    int grid[4][4];
    int *gridPtr = &grid[0][0];
    bool legalMove = false;
    bool *legalMovePtr = &legalMove; 
    bool gameOver = false;
    bool *gameOverPtr = &gameOver;
    int score = 0;
    int *scorePtr = &score;
    int highestScore = 0;
    char selection = 0;
    bool onceThrough = false;
    bool gameWon = false;
    char exitSelection = 0;
    char playAgain = 0;
    // Start the screen
    initscr();
    noecho();
    do {
        // reset/start everything as they reenter the loop
        createGrid(gridPtr);
        score = 0;
        onceThrough = false;
        gameOver = false;
        gameWon = false;
        selection = 0;
        exitSelection = 0;
        playAgain = 0;
        legalMove = false;
        onceThrough = false;
        do {
            do {
                // refresh the grid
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
                // 27 is the escape code in the linux machine. Need to verify input
                while (selection != 27 && selection != 'q' && selection != 'Q') {
                    printw("Please select a valid direction.\n");
                    selection = getch();
                }
                // if 27 discards the extra character then grabs the actual value
                if (selection == 27) {
                    getch();
                    selection = getch();
                }
                clear();
                if (selection == 'A') {
                    upMove(gridPtr, legalMovePtr, scorePtr);
                } else if (selection == 'B') {
                    downMove(gridPtr, legalMovePtr, scorePtr);
                } else if (selection == 'C') {
                    rightMove(gridPtr, legalMovePtr, scorePtr);
                } else if (selection == 'D') {
                    leftMove(gridPtr, legalMovePtr, scorePtr);
                }
                if (score > highestScore) 
                    highestScore = score;
                if (onceThrough == false) 
                    onceThrough = true;
            } while (legalMove == false);
            // if checkHighest is  2048 and you haven't won the game yet this will trigger this so you can see that you did win
            if (checkHighest(grid) == 2048 && gameWon == false) {
                endwin();
                // set flag to true so this if will not run again
                gameWon = true;
                printf("Congratulations you got to 2048 and won with a score of %d!\n", score);
                printf("If you want to keep playing press any letter. If not press q or Q. Only the first letter will be checked\n");
                exitSelection = getchar();
                clearScreen();
                while (!((exitSelection > 64 && exitSelection < 91) || (exitSelection > 96 && exitSelection < 123))) {
                    printf("Please enter a valid input!\n");
                    exitSelection = getchar();
                    clearScreen();
                }
            }
            // exit clauses
            if (exitSelection == 'q' || exitSelection == 'Q') {
                gameOver = true;
            } else if (selection == 'q' || selection == 'Q') {
                endwin();
                gameOver = true;
            } else {
                legalMove = false;
                onceThrough = false;
                spawnNewNumber(gridPtr);
                if (squares(grid) == 16) {
                    gameOverCheck(grid, gameOverPtr);
                }
                if (gameOver) {
                    endwin();
                }
            }
        } while (gameOver == false);
        // Misc. Information about the games
        printf("Game Over!\n");
        printf("You ended with this board.\n");
        drawGrid(grid, 0);
        printf("Your score was %d points.\n", score);
        printf("Your highest score of all games was %d points.\n", highestScore);
        printf("Would you like to play again? (Y/N)\nOnly the first character will be accepted.\n");
        playAgain = getchar();
        clearScreen();
        while (playAgain != 'Y' && playAgain != 'y' && playAgain != 'N' && playAgain != 'n') {
            printf("Please enter a Y for yes or an N for no!\n");
            playAgain = getchar();
            clearScreen();
        }
    } while (playAgain == 'Y' || playAgain == 'y');

    return 0;
}