/*
    Name: Gavyn Mathes
    Project: 2
    Class: ECE 2220
    Purpose: The goal is to create a program that outputs a menu then you input the information for the company/shipment/egg.
             It is for tracking shipments
    Assumptions: Assumes the entire the valid data type. Most occurences have a valid validation check. Only two bugs with respect to that
    Known Bugs: See Inline Comments
*/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>

struct companyShipments { // Track common variables
    char companyName[33];
    int companyState;
    int shipmentNumber;
    char shipmentDate[11];
    float shipmentCost;
    char eggGrade[3];
    int eggSize;
    float eggCost;
};

struct states { // Easily stores the states and abbr in sorted ways.
    char name[51][32];
    char abbreviation[51][5];
};

void clear() {
    while (getchar() != '\n');
}

bool validateCompanyName(char companyName[], int size) { // Validates the company's name
    for(int i = 0; companyName[i] != '\0'; i++) {
        if(i == size)
            return true;
    }
    return false;
}

int printMenuAndSelection() { // Prints menu and validates it
    char selection;
    char input[256];
    printf("\nSelect an Option Below\n");
    printf("1. Enter Company Information\n");
    printf("2. Enter Shipment Information\n");
    printf("3. Enter Egg Information\n");
    printf("4. Display All Data\n");
    printf("5. Clear All Data\n");
    printf("6. Quit\n");
    printf("Please enter the number corresponding to your choice. Do not type in multiple characters.\nYour first character will be read and no other character will be read.\n");
    scanf("%s", input);
    fflush(stdin);
    selection = input[0];
    while (selection < 49 || selection > 54) {
        printf("PLEASE ENTER A VALID NUMBER!\n");
        scanf("%s", input);
        fflush(stdin);
        selection = input[0];
    }
    return selection;
}

bool validateLetterForState(char stateLetter) { // Validates letter to see if it is a Letter
    if(stateLetter >= 'A' && stateLetter <= 'Z')
        return false;
    return true;
}

void initializeStateStr(struct states *statesStr, char states[50][256]) { // Initializes the structure for states
    int j = 1;
    strcpy(states[0], "NULL");
    for(int i = 1; i < 51; i++) {
        while(states[i][j] != states[i][0])
            j++;
        strncpy(statesStr->name[i], states[i], j-1);
        statesStr->abbreviation[i][0] = states[i][j];
        statesStr->abbreviation[i][1] = states[i][j+1];
        j = 1;
    }
}

void companyInformation(struct companyShipments *company, struct states *states) { // Does all of option 1 within this function
    char input[256];
    char stateLetter;
    char abbr[3];
    int locations[51];
    int count = 0;
    
    clear();
    printf("Please enter company name.\nIt must be 32 characters or less.\n");
    fgets(input, 34, stdin);
    input[strcspn(input, "\n")] = 0;
    fflush(stdin);
    while (validateCompanyName(input, 32)) {
        printf("PLEASE ENTER A COMPANY WITH 32 CHARACTERS OR LESS.\n");
        scanf(" %s", input);
        fflush(stdin);
    }
    strcpy(company->companyName, input);
    fflush(stdin);
    printf("Please enter the letter the state starts with.\nOnly the first letter will be read.\n"); 
    stateLetter = getchar();
    fflush(stdin);
    if(stateLetter < 'z' && stateLetter > 'a') 
        stateLetter -= 32;
    bool pruneStatesCheck = true;
    while(pruneStatesCheck) {
            while (validateLetterForState(stateLetter)) {
            printf("PLEASE ENTER A VALID LETTER.\nONLY THE FIRST WILL BE READ!\n");
            stateLetter = getchar();
            clear();
        }
        bool flag = false;
        for(int i = 1; i < 51; i++) {
            if(states->name[i][0] == stateLetter) {
                locations[count] = i;
                count++;
                flag = true;
                printf("%s for %s.\n", states->abbreviation[i], states->name[i]);
            }
        }
        if (flag == false) {
            printf("You did not enter a letter that a state starts with.\nTry again.\n");
            pruneStatesCheck = true;
        }
        pruneStatesCheck = false;
    };

    bool validationCheck = true;

    printf("Type in the abbrevation for the state.\nOnly the first two letter will be read.\nMake sure to capitalize your input.\n");
    scanf("%s", input);
    clear();
    strncpy(abbr, input, 2);
    abbr[2] = '\0';
    for(int i = 0; i < count; i++) {
        if (!(strcmp(abbr, states->abbreviation[locations[i]]))) {
            validationCheck = false;
            company->companyState = locations[i];
        }
    }
    while(validationCheck) {
        printf("PLEASE SELECT A VALID ABBR!\n");
        for(int i = 0; i < count; i++)
            printf("%s for %s.\n", states->abbreviation[locations[i]], states->name[locations[i]]);
        scanf("%s", input);
        clear();
        strncpy(abbr, input, 2);
        abbr[2] = '\0';
        for(int i = 0; i < count; i++) {
            if(!(strcmp(abbr, states->abbreviation[locations[i]]))) {
                validationCheck = false;
                company->companyState = locations[i];
            }
        }
    }
}

void clearCompany(struct companyShipments *company) { // Clears the company data
    company->companyName[0] = '\0';
    company->companyState = 0;
    company->shipmentNumber = 0;
    company->shipmentDate[0] = '\0';
    company->shipmentCost = 0;
    company->eggGrade[0] = '\0';
    company->eggSize = 0;
    company->eggCost = 0;
}

bool validateInputShipping(char input[256]) { // validates shipping number variable
    int length = strlen(input);
    if(length > 9)
        return true;
    
    for(int i = 0; i < length; i++) {
        if(input[i] < 48 || input[i] > 71) {
            return true;
        }
    }
    return false;
}

int convertStringToNumber(char input[256]) { // converts the shipping number into a int 
    int tempInt;
    int length = strlen(input);
    int returnInt = 0;
    for(int i = 0; i < length; i++) {
        tempInt = input[length-i-1] - 48;
        returnInt = (pow(10,i) * tempInt) + returnInt;
    }
    return returnInt;
}

bool validateShippingDate(char input[256], int length) { // validates shipping date
    for (int i = 0; i < 10; i++) {
        if(i == 2 || i == 5) {
            i++;
        }
        if (input[i] < '0' || input[i] > '9') {
            return true;
        }
    }
    if(input[2] != '-' && input[5] != '-')
        return true;
    return false;
}

float validateShippingCost(float inputF) { // validates shipping cost
    if(!(inputF >= 0 && inputF < 10000000000000.00))
        return true;
    return false;
}

void shipmentInformation(struct companyShipments *company) { // does all of option 2 within this function
    char input[256];
    float inputF = 0.0;
    printf("How many eggs are you shipping? Enter a number between 1 and 999999999.\n");
    scanf(" %s", input);
    fflush(stdin);
    while(validateInputShipping(input)) {
        printf("PLEASE ENTER A NUMBER BETWEEN 1 AND 999999999.\n");
        scanf(" %s", input);
    }
    company->shipmentNumber = convertStringToNumber(input);

    printf("When is it shipping out. Enter as 'mm-dd-yyyy'.\n");
    scanf(" %s", input);
    int length = strlen(input);
    fflush(stdin);
    while(validateShippingDate(input, length)) { // Assumption: Enters the correct date length.
        printf("ENTER A VALID DATE.\n");
        scanf(" %s", input);
        length = strlen(input);
        fflush(stdin);
    }
    strcpy(company->shipmentDate, input);

    printf("Enter how much the shipment will cost between $0.00 and $9,999,999,999,999.99.\n"); // Known Bug: If you do not enter a number it bugs out
    scanf(" %f", &inputF);
    while(validateShippingCost(inputF)) {
        printf("ENTER A VALID AMOUNT.\n");
        scanf(" %f", &inputF);
    }
    company->shipmentCost = inputF;
}

bool validateGrade(char input[256]) { // validates egggrade
    if(input[0] == 'A' || input[0] == 'B')
        return false;
    else if (input[0] == 'A' && input[1] == 'A')
        return false;
    return true;
}

bool validateSize(int input) { // validates eggsize
    if (input < 1 || input > 5)
        return true;
    return false;
}

bool validateCost(float input) { // validates eggcost
    if (input < .01 || input > 999999.99)
        return true;
    return false;
}

void eggInformation(struct companyShipments *company) { // does all of option 3
    char input[256];
    int inputI;
    float inputF;

    printf("Enter the grade of the eggs. Options are\n1. \"AA\"\n2. \"A\"\n3. \"B\"\nPlease type in the grade you have.\n");
    scanf("%s", input);
    fflush(stdin);
    while(validateGrade(input)) {
        printf("ENTER A VALID OPTION!\n");
        scanf("%s", input);
        fflush(stdin);
    }
    strcpy(company->eggGrade, input);
    printf("Select the size of the egg.\n1 - Small\n2 - Medium\n3 - Large\n4 - Extra-Large\n5 - Jumbo\nSelect the number corresponding to the size. The first number will be the only one accepted.\n");
    scanf("%s", input);
    fflush(stdin);
    inputI = input[0] - 48;
    while(validateSize(inputI)) {
        printf("ENTER A VALID NUMBER!\n1 - Small\n2 - Medium\n3 - Large\n4 - Extra-Large\n5 - Jumbo\nSelect the number corresponding to the size. The first number will be the only one accepted.\n");
        scanf("%s", input);
        fflush(stdin);
        inputI = input[0] - 48;
    }
    company->eggSize = inputI;
    
    printf("How much is the individual egg cost?\nPlease enter a decimal number between $0.01 and $999,999.99.\n"); // breaks if you do not enter a decimal number
    scanf("%f", &inputF);
    fflush(stdin);
    while(validateCost(inputF)) {
        printf("PLEASE ENTER A VALID NUMBER!\n");
        scanf("%f", &inputF);
        fflush(stdin);
    }
    company->eggCost = inputF;
}

int main() {
    char states[50][256];
    char line[256];
    int initalizeStatesCount = 0;
    int length[50];
    int selection;
    struct companyShipments company = {0};
    struct companyShipments *companyPtr;
    companyPtr = &company;
    struct states strStates = {0};
    struct states *strStatesPtr;
    strStatesPtr = &strStates; 

    FILE *in_file = fopen("StateAbbreviations.txt", "r");
    if (in_file == NULL) {
        printf("Error! Could not open file.\n");
        exit(-1);
    }

    while(fgets(line, 256, in_file) != NULL) {
        strcpy(states[initalizeStatesCount] ,line);
        length[initalizeStatesCount] = strlen(states[initalizeStatesCount]);
        if(initalizeStatesCount != 49) {
            length[initalizeStatesCount] -= 1;
            states[initalizeStatesCount][length[initalizeStatesCount]] = '\0';
        }
        initalizeStatesCount++;
    }

    initializeStateStr(strStatesPtr, states);
    char *eggSize[] = {"NULL", "Small", "Medium", "Large", "Extra-Large", "Jumbo"};
    printf("\nNull value is 0.\n");

    do {
        selection = printMenuAndSelection();
        if(selection == '1') {
            companyInformation(companyPtr, strStatesPtr);
        } else if (selection == '2') {
            shipmentInformation(companyPtr);
        } else if (selection == '3') {
            eggInformation(companyPtr);
        } else if(selection == '4') {
            printf("Name: %s\n", company.companyName);
            printf("Location: %s\n", strStates.abbreviation[company.companyState]);
            printf("Amount Shipped: %i\n", company.shipmentNumber);
            printf("Shipment Date: %s\n", company.shipmentDate);
            printf("Shipment Cost: $%.2f\n", company.shipmentCost);
            printf("Egg Grade: %s\n", company.eggGrade);
            printf("Egg Size: %s\n", eggSize[company.eggSize]);
            printf("Individual Egg Cost: $%.2f\n", company.eggCost);
        } else if (selection == '5') { 
            clearCompany(companyPtr);
        } else if (selection != '6') {
            printf("Invalid Option Reselect\n");
        }
    } while(selection != '6');

    return 0;
}