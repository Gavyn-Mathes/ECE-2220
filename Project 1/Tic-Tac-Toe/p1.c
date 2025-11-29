#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>

/*
 * Prints the current tic-tac-toe grid in a nice formatted layout.
 * Expects a 3x3 char array representing the board.
 */
void printGrid(char mat[3][3]) {
    printf("-------------\n");
    printf("| %c | %c | %c |\n", mat[0][0], mat[0][1], mat[0][2]);
    printf("-------------\n");
    printf("| %c | %c | %c |\n", mat[1][0], mat[1][1], mat[1][2]);
    printf("-------------\n");
    printf("| %c | %c | %c |\n", mat[2][0], mat[2][1], mat[2][2]);
    printf("-------------\n");
}

/*
 * Replaces a specific character (pick) on the board with the given letter.
 * Used to turn a numbered square into either 'C' (player) or 'U' (computer).
 */
void changePlace(char mat[3][3], char pick, char letter) {
    for (int column = 0; column < 3; column++) {
        for (int row = 0; row < 3; row++) {
            if (mat[row][column] == pick) {
                mat[row][column] = letter;
            }
        }
    }
}

/*
 * Populates the grid with characters '1' through '9'.
 * This flattens the 3x3 matrix as a 1D array using a char* pointer.
 */
void populateGrid(char *mat) {
    char count = '1';
    for (int total = 0; total < 9; total++) {
        mat[total] = count;
        count++;
    }
}

/*
 * Validates the user's choice against the current board.
 *
 * NOTE: The return logic is inverted from what the name might suggest:
 *  - Returns false if the choice matches a current cell (i.e., valid move).
 *  - Returns false if the choice is 'Q' or 'q' (quit request).
 *  - Returns true otherwise (i.e., invalid input).
 *
 * This is why the rest of the code uses it in a while(...) loop for re-prompting.
 */
bool validateInput(char choice, char mat[3][3]) {
    for (int column = 0; column < 3; column++) {
        for (int row = 0; row < 3; row++) {
            if (choice == mat[row][column])
                return false;   // valid move (square exists and is free)
        }
    }
    if (choice == 'Q' || choice == 'q')
        return false;           // quitting is also treated as "not invalid" here

    return true;                // invalid input
}

/*
 * Checks the board for a winner or tie.
 *
 * Parameters:
 *  - mat: the current game board
 *  - reset: if 'T', reset the static move counter and return 'A' (no winner)
 *
 * Returns:
 *  - 'C' if the player wins
 *  - 'U' if the computer wins
 *  - 'T' if the game is a tie
 *  - 'A' if there is no winner yet (game still active)
 *
 * Uses a static counter to track number of moves for detecting ties.
 */
char checkForWinner(char mat[3][3], char reset) {
    static int count = 0;   // counts how many checks/moves have occurred

    count++;
    if (reset == 'T') {
        count = 0;          // reset move count between games
        return 'A';
    }

    // Check rows and columns
    for (int i = 0; i < 3; i++) {
        // Check row i
        if (mat[i][0] == mat[i][1] && mat[i][0] == mat[i][2] && mat[i][1] == mat[i][2])
            return mat[i][0];

        // Check column i
        else if (mat[0][i] == mat[1][i] && mat[0][i] == mat[2][i] && mat[1][i] == mat[2][i])
            return mat[0][i];
    }

    // Check main diagonal
    if (mat[0][0] == mat[1][1] && mat[0][0] == mat[2][2] && mat[1][1] == mat[2][2])
        return mat[0][0];

    // Check anti-diagonal
    else if (mat[0][2] == mat[1][1] && mat[0][2] == mat[2][0] && mat[1][1] == mat[2][0])
        return mat[0][2];

    // If 9 moves have occurred and no winner, it's a tie
    else if (count == 9)
        return 'T';

    // No winner and no tie yet
    return 'A';
}

/*
 * Computer randomly picks an available square.
 *
 * Generates a random number from 1 to 9, converts to a char, and checks if it's
 * a valid move by using validateInput. Repeats until a valid square is found.
 */
void computerPick(char mat[3][3]) {
    int pick;
    char cPick;

    // Random initial choice from 1 to 9
    pick = rand() % 9 + 1;
    cPick = pick + '0';

    // While the choice is invalid, keep picking new squares
    while (validateInput(cPick, mat)) {
        pick = rand() % 9 + 1;
        cPick = pick + '0';
    }

    // Mark the square with 'U' (computer)
    changePlace(mat, cPick, 'U');
    printf("The computer chose the square %c.\n", cPick);
}

int main() {
    char mat[3][3];              // 3x3 tic-tac-toe board
    char *pMat;                  // pointer to the first element of the board
    pMat = &mat[0][0];

    char input[10000] = "";      // buffer for user input (only first char is used)
    char selection = '0';        // user's chosen square or quit command
    char winner = 'A';           // 'C', 'U', 'T', or 'A' (no winner yet)

    int computerWinCount = 0;    // number of games the computer has won
    int playerWinCount = 0;      // number of games the player has won
    int ties = 0;                // number of tied games

    // Outer loop: repeat entire games until user quits
    do {
        // Initialize board with '1' to '9'
        populateGrid(pMat);

        // Inner loop: a single game, runs until win/tie/quit
        do {
            printGrid(mat);
            printf("Enter a number to select what square to put your 'C' in.\n"
                   "It must be one letter, if you enter more than one the first letter will be the only one read.\n"
                   "If you want to quit input Q/q.\n");

            // Read user input as a string, use only the first character
            scanf(" %s", input);
            selection = input[0];

            // While selection is invalid (not a current board digit, not Q/q), re-prompt
            while (validateInput(selection, mat)) {
                printf("Enter a valid number!!!\n");
                scanf(" %s", input);
                selection = input[0];
            }

            // If the user didn't choose to quit, place their move
            if (selection != 'q' && selection != 'Q') {
                changePlace(mat, selection, 'C');   // player is 'C'
                printGrid(mat);
                winner = checkForWinner(mat, 'F');  // check for winner after player's move

                // If no winner yet, let computer move
                if ((winner != 'C' && winner != 'U' && winner != 'T')) {
                    computerPick(mat);
                    winner = checkForWinner(mat, 'F');  // check again after computer's move
                }
            }
        } while (winner != 'C' && winner != 'U' && winner != 'T' &&
                 selection != 'Q' && selection != 'q');

        // Announce the outcome of the game
        if (winner == 'C') {
            printf("Congratulations! You won with this board!\n");
            printGrid(mat);
            playerWinCount++;
        } else if (winner == 'U') {
            printf("Too bad you lose! You lost with this board!\n");
            printGrid(mat);
            computerWinCount++;
        } else if (winner == 'T') {
            printf("You tied with this board!\n");
            printGrid(mat);
            ties++;
        }

        // If user didn't quit mid-game, show stats and ask if they want to play again
        if (selection != 'Q' && selection != 'q') {
            printf("You have won %i game(s).\n", playerWinCount);
            printf("The computer has won %i game(s).\n", computerWinCount);
            printf("Y'all have tied %i game(s).\n", ties);
            printf("If you would like to quit press Q/q.\n"
                   "Otherwise all other inputs will allow you to play another game.\n");

            scanf(" %s", input);
            selection = input[0];    // first character decides whether to quit or play again
        }

        // Reset winner state and move count by calling with reset flag 'T'
        winner = checkForWinner(mat, 'T');

    } while (selection != 'Q' && selection != 'q'); // Quit condition

    printf("Shutting down program.");

    return 0;
}
