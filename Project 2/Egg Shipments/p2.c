/*
    Name: Gavyn Mathes
    Project: 2
    Class: ECE 2220
    Purpose:
        The goal is to create a program that:
          - Displays a menu
          - Accepts input for company / shipment / egg information
          - Tracks and prints a shipment record

    Assumptions:
        - User generally enters the correct data type (e.g., numbers for numeric prompts)
        - Some validation exists, but not all invalid entries are handled (see Known Bugs).

    Known Bugs:
        - Some scanf() calls for floats will misbehave if the user types non-numeric data.
        - See inline comments where behavior is fragile.
*/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>

/* -------------------------------------------------------------------------- */
/*  Struct Definitions                                                        */
/* -------------------------------------------------------------------------- */

/*
 * Holds all information about a single company's shipment.
 */
struct companyShipments {
    char  companyName[33];  // Up to 32 chars + null terminator
    int   companyState;     // Index into the states struct
    int   shipmentNumber;   // Number of eggs in the shipment
    char  shipmentDate[11]; // "mm-dd-yyyy" + null
    float shipmentCost;     // Total shipment cost

    char  eggGrade[3];      // "AA", "A", "B"
    int   eggSize;          // 1..5 (maps to size strings)
    float eggCost;          // Cost per egg
};

/*
 * Stores state names and abbreviations in parallel arrays.
 * Index 0 is treated as "NULL" / unused.
 */
struct states {
    char name[51][32];        // state name strings
    char abbreviation[51][5]; // state abbreviations
};

/* -------------------------------------------------------------------------- */
/*  Utility Functions                                                        */
/* -------------------------------------------------------------------------- */

/*
 * clear()
 *  Consume leftover characters in stdin until a newline is found.
 *  Used after scanf() to clear the input buffer.
 */
void clear() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/*
 * validateCompanyName()
 *  Checks whether the company name exceeds a given size.
 *
 * Parameters:
 *  - companyName: input string
 *  - size: maximum allowed length
 *
 * Returns:
 *  - true  if the name is TOO LONG (invalid)
 *  - false if the length is <= size (valid)
 */
bool validateCompanyName(char companyName[], int size) {
    for (int i = 0; companyName[i] != '\0'; i++) {
        if (i == size)
            return true;  // exceeded length
    }
    return false; // length <= size
}

/*
 * printMenuAndSelection()
 *  Prints the main menu and reads a single-character selection.
 *  Only the first character of the user’s input is considered.
 *
 * Returns:
 *  - a char value '1' through '6'
 *    (but the function is typed as int and used as an int).
 */
int printMenuAndSelection() {
    char selection;
    char input[256];

    printf("\nSelect an Option Below\n");
    printf("1. Enter Company Information\n");
    printf("2. Enter Shipment Information\n");
    printf("3. Enter Egg Information\n");
    printf("4. Display All Data\n");
    printf("5. Clear All Data\n");
    printf("6. Quit\n");
    printf("Please enter the number corresponding to your choice.\n");
    printf("Do not type in multiple characters. Your first character will be the only one read.\n");

    scanf("%255s", input);
    fflush(stdin);  // Non-standard; works in some compilers; clear() would be more portable.
    selection = input[0];

    // Ensure selection is between '1' (49) and '6' (54)
    while (selection < '1' || selection > '6') {
        printf("PLEASE ENTER A VALID NUMBER!\n");
        scanf("%255s", input);
        fflush(stdin);
        selection = input[0];
    }
    return selection;
}

/*
 * validateLetterForState()
 *  Checks if the given character is a valid uppercase letter.
 *
 * Returns:
 *  - false if it IS a valid uppercase letter (A–Z)
 *  - true  otherwise (invalid)
 *
 * NOTE: The naming and boolean sense are inverted:
 *       'validateXXX' returns true when INVALID.
 */
bool validateLetterForState(char stateLetter) {
    if (stateLetter >= 'A' && stateLetter <= 'Z')
        return false;  // valid
    return true;       // invalid
}

/*
 * initializeStateStr()
 *  Initializes the 'states' struct from a raw array of strings read from file.
 *
 *  states[i] is expected to contain something like:
 *      "StateNameXY" where XY are the abbreviation letters.
 *
 *  This function:
 *    - Puts "NULL" at index 0
 *    - Fills statesStr->name[i] and statesStr->abbreviation[i]
 *
 *  NOTE:
 *    The parsing logic is a bit fragile and assumes a very specific file format.
 */
void initializeStateStr(struct states *statesStr, char states[50][256]) {
    int j = 1;

    // Set index 0 to "NULL" (unused)
    strcpy(states[0], "NULL");

    for (int i = 1; i < 51; i++) {
        // Find a repeated character equal to the first char (format-dependent)
        while (states[i][j] != states[i][0])
            j++;

        // Copy the state name from position 0 up to (j-1)
        strncpy(statesStr->name[i], states[i], j - 1);
        statesStr->name[i][j - 1] = '\0';

        // The abbreviation is assumed to be at positions j and j+1
        statesStr->abbreviation[i][0] = states[i][j];
        statesStr->abbreviation[i][1] = states[i][j + 1];
        statesStr->abbreviation[i][2] = '\0';

        j = 1;
    }
}

/* -------------------------------------------------------------------------- */
/*  Company Information Input                                                 */
/* -------------------------------------------------------------------------- */

/*
 * companyInformation()
 *  Handles menu option 1:
 *    - Gets the company name (<= 32 chars)
 *    - Prompts for first letter of state
 *    - Shows matching states
 *    - Prompts for state abbreviation and validates it
 */
void companyInformation(struct companyShipments *company, struct states *states) {
    char input[256];
    char stateLetter;
    char abbr[3];
    int  locations[51];  // indices of states that match first letter
    int  count = 0;

    clear();  // Clear leftover newline from previous input

    /* --- Company Name --- */
    printf("Please enter company name.\nIt must be 32 characters or less.\n");
    fgets(input, 34, stdin);
    input[strcspn(input, "\n")] = '\0'; // remove trailing newline
    fflush(stdin);

    while (validateCompanyName(input, 32)) {
        printf("PLEASE ENTER A COMPANY WITH 32 CHARACTERS OR LESS.\n");
        scanf(" %255s", input);
        fflush(stdin);
    }
    strcpy(company->companyName, input);
    fflush(stdin);

    /* --- State First Letter --- */
    printf("Please enter the letter the state starts with.\nOnly the first letter will be read.\n");
    stateLetter = getchar();
    fflush(stdin);

    // Convert lowercase to uppercase if needed
    if (stateLetter < 'Z' && stateLetter > 'a')
        stateLetter -= 32;

    bool pruneStatesCheck = true;

    while (pruneStatesCheck) {
        // Validate it's a letter
        while (validateLetterForState(stateLetter)) {
            printf("PLEASE ENTER A VALID LETTER.\nONLY THE FIRST WILL BE READ!\n");
            stateLetter = getchar();
            clear();
        }

        bool flag = false;
        count = 0;

        // Collect all states starting with this letter
        for (int i = 1; i < 51; i++) {
            if (states->name[i][0] == stateLetter) {
                locations[count] = i;
                count++;
                flag = true;
                printf("%s for %s.\n", states->abbreviation[i], states->name[i]);
            }
        }

        if (!flag) {
            printf("You did not enter a letter that a state starts with.\nTry again.\n");
            pruneStatesCheck = true;
        }
        pruneStatesCheck = false;
    }

    /* --- Abbreviation Selection --- */
    bool validationCheck = true;

    printf("Type in the abbreviation for the state.\n");
    printf("Only the first two letters will be read.\nMake sure to capitalize your input.\n");
    scanf("%255s", input);
    clear();

    strncpy(abbr, input, 2);
    abbr[2] = '\0';

    // Check if abbreviation matches one of the listed states
    for (int i = 0; i < count; i++) {
        if (!(strcmp(abbr, states->abbreviation[locations[i]]))) {
            validationCheck = false;
            company->companyState = locations[i];
        }
    }

    // Re-prompt until valid abbreviation is entered
    while (validationCheck) {
        printf("PLEASE SELECT A VALID ABBR!\n");
        for (int i = 0; i < count; i++)
            printf("%s for %s.\n",
                   states->abbreviation[locations[i]],
                   states->name[locations[i]]);
        scanf("%255s", input);
        clear();

        strncpy(abbr, input, 2);
        abbr[2] = '\0';

        for (int i = 0; i < count; i++) {
            if (!(strcmp(abbr, states->abbreviation[locations[i]]))) {
                validationCheck = false;
                company->companyState = locations[i];
            }
        }
    }
}

/*
 * clearCompany()
 *  Resets all fields in the companyShipments struct to default / empty values.
 */
void clearCompany(struct companyShipments *company) {
    company->companyName[0] = '\0';
    company->companyState   = 0;
    company->shipmentNumber = 0;
    company->shipmentDate[0] = '\0';
    company->shipmentCost   = 0.0f;
    company->eggGrade[0]    = '\0';
    company->eggSize        = 0;
    company->eggCost        = 0.0f;
}

/* -------------------------------------------------------------------------- */
/*  Shipment Information Input                                                */
/* -------------------------------------------------------------------------- */

/*
 * validateInputShipping()
 *  Validates that the shipment number is:
 *    - At most 9 characters long
 *    - Each character is within a numeric-ish ASCII range
 *
 * Returns:
 *  - true  if INVALID
 *  - false if VALID
 *
 * NOTE: The check 'input[i] < 48 || input[i] > 71' allows more than just digits.
 *       This is slightly buggy and will treat some non-digit chars as valid.
 */
bool validateInputShipping(char input[256]) {
    int length = (int)strlen(input);

    if (length > 9)
        return true;

    for (int i = 0; i < length; i++) {
        if (input[i] < 48 || input[i] > 71) {
            return true;  // invalid character
        }
    }
    return false; // valid
}

/*
 * convertStringToNumber()
 *  Converts a numeric string into an integer without using atoi().
 *
 *  Example: "123" -> 123
 */
int convertStringToNumber(char input[256]) {
    int tempInt;
    int length = (int)strlen(input);
    int returnInt = 0;

    for (int i = 0; i < length; i++) {
        tempInt = input[length - i - 1] - 48;   // '0' is 48
        returnInt = (int)(pow(10, i) * tempInt) + returnInt;
    }
    return returnInt;
}

/*
 * validateShippingDate()
 *  Validates the shipping date in the format "mm-dd-yyyy".
 *
 * Conditions:
 *   - Characters at positions 0,1,3,4,6,7,8,9 must be digits
 *   - Characters at positions 2 and 5 must be '-'
 *
 * Returns:
 *  - true  if INVALID
 *  - false if VALID
 *
 * NOTE: length parameter is not used; the function assumes correct length is entered.
 */
bool validateShippingDate(char input[256], int length) {
    (void)length; // unused parameter

    for (int i = 0; i < 10; i++) {
        if (i == 2 || i == 5) {
            i++;
        }
        if (input[i] < '0' || input[i] > '9') {
            return true; // invalid
        }
    }
    if (input[2] != '-' && input[5] != '-')
        return true;
    return false;
}

/*
 * validateShippingCost()
 *  Validates shipping cost is within [0, 10^13).
 *
 * Returns:
 *  - true  if INVALID
 *  - false if VALID
 *
 * NOTE: Return type is float but is used as boolean (true/false),
 *       which is unusual but works due to implicit conversion.
 */
float validateShippingCost(float inputF) {
    if (!(inputF >= 0 && inputF < 10000000000000.00))
        return true;   // invalid
    return false;      // valid
}

/*
 * shipmentInformation()
 *  Handles menu option 2:
 *    - Asks how many eggs are being shipped
 *    - Asks for the shipping date
 *    - Asks for shipment cost
 */
void shipmentInformation(struct companyShipments *company) {
    char  input[256];
    float inputF = 0.0f;

    /* --- Shipment Number --- */
    printf("How many eggs are you shipping? Enter a number between 1 and 999999999.\n");
    scanf(" %255s", input);
    fflush(stdin);

    while (validateInputShipping(input)) {
        printf("PLEASE ENTER A NUMBER BETWEEN 1 AND 999999999.\n");
        scanf(" %255s", input);
    }
    company->shipmentNumber = convertStringToNumber(input);

    /* --- Shipment Date --- */
    printf("When is it shipping out? Enter as 'mm-dd-yyyy'.\n");
    scanf(" %255s", input);
    int length = (int)strlen(input);
    fflush(stdin);

    // Assumption: user enters a string of length 10
    while (validateShippingDate(input, length)) {
        printf("ENTER A VALID DATE.\n");
        scanf(" %255s", input);
        length = (int)strlen(input);
        fflush(stdin);
    }
    strcpy(company->shipmentDate, input);

    /* --- Shipment Cost --- */
    printf("Enter how much the shipment will cost between $0.00 and $9,999,999,999,999.99.\n");
    printf("// Known Bug: If you do not enter a number, this will misbehave.\n");
    scanf(" %f", &inputF);

    while (validateShippingCost(inputF)) {
        printf("ENTER A VALID AMOUNT.\n");
        scanf(" %f", &inputF);
    }
    company->shipmentCost = inputF;
}

/* -------------------------------------------------------------------------- */
/*  Egg Information Input                                                     */
/* -------------------------------------------------------------------------- */

/*
 * validateGrade()
 *  Checks if the egg grade is one of: "AA", "A", "B".
 *
 * Returns:
 *  - true  if INVALID
 *  - false if VALID
 *
 * NOTE: The logic here is slightly off:
 *       The second condition 'else if (input[0] == 'A' && input[1] == 'A')'
 *       is unreachable because the first 'if' already covers 'A' and 'B'.
 */
bool validateGrade(char input[256]) {
    if (input[0] == 'A' || input[0] == 'B')
        return false;
    else if (input[0] == 'A' && input[1] == 'A')
        return false;
    return true;
}

/*
 * validateSize()
 *  Ensures size is between 1 and 5 inclusive.
 *
 * Returns:
 *  - true  if INVALID
 *  - false if VALID
 */
bool validateSize(int input) {
    if (input < 1 || input > 5)
        return true;
    return false;
}

/*
 * validateCost()
 *  Ensures egg cost is within [0.01, 999999.99].
 *
 * Returns:
 *  - true  if INVALID
 *  - false if VALID
 */
bool validateCost(float input) {
    if (input < 0.01f || input > 999999.99f)
        return true;
    return false;
}

/*
 * eggInformation()
 *  Handles menu option 3:
 *    - Asks for egg grade (AA, A, B)
 *    - Asks for egg size (1..5)
 *    - Asks for egg cost
 */
void eggInformation(struct companyShipments *company) {
    char  input[256];
    int   inputI;
    float inputF;

    /* --- Egg Grade --- */
    printf("Enter the grade of the eggs. Options are\n");
    printf("1. \"AA\"\n2. \"A\"\n3. \"B\"\nPlease type in the grade you have.\n");
    scanf("%255s", input);
    fflush(stdin);

    while (validateGrade(input)) {
        printf("ENTER A VALID OPTION!\n");
        scanf("%255s", input);
        fflush(stdin);
    }
    strcpy(company->eggGrade, input);

    /* --- Egg Size --- */
    printf("Select the size of the egg.\n");
    printf("1 - Small\n2 - Medium\n3 - Large\n4 - Extra-Large\n5 - Jumbo\n");
    printf("Select the number corresponding to the size. The first number will be the only one accepted.\n");
    scanf("%255s", input);
    fflush(stdin);

    inputI = input[0] - '0';

    while (validateSize(inputI)) {
        printf("ENTER A VALID NUMBER!\n");
        printf("1 - Small\n2 - Medium\n3 - Large\n4 - Extra-Large\n5 - Jumbo\n");
        printf("Select the number corresponding to the size. The first number will be the only one accepted.\n");
        scanf("%255s", input);
        fflush(stdin);
        inputI = input[0] - '0';
    }
    company->eggSize = inputI;

    /* --- Egg Cost --- */
    printf("How much is the individual egg cost?\n");
    printf("Please enter a decimal number between $0.01 and $999,999.99.\n");
    printf("// Known Bug: If you do not enter a decimal number, this will break.\n");
    scanf("%f", &inputF);
    fflush(stdin);

    while (validateCost(inputF)) {
        printf("PLEASE ENTER A VALID NUMBER!\n");
        scanf("%f", &inputF);
        fflush(stdin);
    }
    company->eggCost = inputF;
}

/* -------------------------------------------------------------------------- */
/*  main()                                                                    */
/* -------------------------------------------------------------------------- */

int main() {
    char states[50][256];   // Raw lines read from file
    char line[256];
    int  initalizeStatesCount = 0;
    int  length[50];        // Length of each line (file input)

    int selection;

    struct companyShipments company = {0};
    struct companyShipments *companyPtr = &company;

    struct states strStates = {0};
    struct states *strStatesPtr = &strStates;

    /* --- Open state abbreviations file --- */
    FILE *in_file = fopen("StateAbbreviations.txt", "r");
    if (in_file == NULL) {
        printf("Error! Could not open file.\n");
        exit(-1);
    }

    /* --- Read states from file into 'states' array --- */
    while (fgets(line, 256, in_file) != NULL) {
        strcpy(states[initalizeStatesCount], line);
        length[initalizeStatesCount] = (int)strlen(states[initalizeStatesCount]);

        // Strip newline for all except last line (assumes 50 lines, index 0-49)
        if (initalizeStatesCount != 49) {
            length[initalizeStatesCount] -= 1;
            states[initalizeStatesCount][length[initalizeStatesCount]] = '\0';
        }
        initalizeStatesCount++;
    }

    fclose(in_file);

    // Initialize structured state array from raw states[] lines
    initializeStateStr(strStatesPtr, states);

    // Mapping of eggSize integers (1..5) to their textual descriptions
    char *eggSize[] = {"NULL", "Small", "Medium", "Large", "Extra-Large", "Jumbo"};
    printf("\nNull value is 0.\n");

    /* --- Main Menu Loop --- */
    do {
        selection = printMenuAndSelection();

        if (selection == '1') {
            companyInformation(companyPtr, strStatesPtr);
        } else if (selection == '2') {
            shipmentInformation(companyPtr);
        } else if (selection == '3') {
            eggInformation(companyPtr);
        } else if (selection == '4') {
            // Display all current data
            printf("Name: %s\n", company.companyName);
            printf("Location: %s\n", strStates.abbreviation[company.companyState]);
            printf("Amount Shipped: %i\n", company.shipmentNumber);
            printf("Shipment Date: %s\n", company.shipmentDate);
            printf("Shipment Cost: $%.2f\n", company.shipmentCost);
            printf("Egg Grade: %s\n", company.eggGrade);
            printf("Egg Size: %s\n", eggSize[company.eggSize]);
            printf("Individual Egg Cost: $%.2f\n", company.eggCost);
        } else if (selection == '5') {
            // Clear all company-related data
            clearCompany(companyPtr);
        } else if (selection != '6') {
            // Anything else (should not happen with validation) is invalid
            printf("Invalid Option Reselect\n");
        }

    } while (selection != '6');  // Quit on '6'

    return 0;
}
