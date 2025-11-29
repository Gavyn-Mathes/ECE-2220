/*
    Gavyn Mathes
    Date: 3/29/2023
    The purpose of this program is to simulate WordHippo
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// A struct where
// words - the imported words
// legalWords - an array where it is either 0 or 1. 0 for not legal 1 if legal
// size - amount of imported words
struct dictionary {
    char** words;
    int* legalWords;
    int size;
};

//  Arguments:  None
//  Return:     None
//  Purpose:    Clears buffer from terminal
void clear() {
    while (getchar() != '\n');
}

//  Arguments:  char filterRequirements[7][32] (the array of user input)
//              int flags[7] (whether or not filterRequirements is null or not)
//  Return:     0, 1. 0 for they overlap. 1 for not overlapping.
//  Purpose:    Makes sure there are no overlapping characters in exclude and other places 
int checkForOverlapOfExclude(char filterRequirements[7][32], int flags[7]) {
    int lengthOfRequirement;
    int lengthOfExclude;
    if (flags[5] != 1) {
        return 1;
    } else {
        lengthOfExclude = strlen(filterRequirements[5]);
        for (int i = 0; i < 5; i++) {
            if (flags[i] == 1) {
                lengthOfRequirement = strlen(filterRequirements[i]);
                for (int j = 0; j < lengthOfRequirement; j++) {
                    for (int k = 0; k < lengthOfExclude; k++) {
                        if (filterRequirements[5][k] == filterRequirements[i][j])
                            return 0;
                    }
                }
            }
        }
    }
    return 1;
}

//  Arguments:  char* containingLetters
//  Return:     nothing but allows containingLetters to change
//  Purpose:    Option one which allows the user to request for any and all letters present.
void optionOne(char* containingLetters) {
    char input[256];
    int length; // about the size of input
    printf("Please input the letters that you wish are in each word.\nWill read in everything that is not a letter.\n");
    scanf("%s", input);
    while (strspn(input, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz") == 0) {
        printf("Invalid input. Try again.\n");
        scanf(" %s", input);
    }
    int difference = strspn(input, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz");
    length = strlen(input);
    memset(&input[difference], 0, length - difference);
    for (int i = 0; i < length; i++)
        input[i] = toupper(input[i]);
    for (int i = 0; i < length; i++) {
        for (int j = 0; j < length; j++) {
            if (input[i] == input[j] && i != j && input[i] != ';') {
                input[j] = ';';
            }
        }
    }
    for (int i = 0; i < length; i++) {
        if(input[i] != ';') {
            strncat(containingLetters, &input[i],1);
        }
    }
}

//  Arguments:  char* startWith
//  Return:     nothing but allows startWith to change
//  Purpose:    Option two which allows the user to request for what the word starts with.
void optionTwo(char* startWith) {
    printf("Please input the characters you wish for the words to start with.\n");
    scanf("%s", startWith);
    while (strspn(startWith, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz") == 0) {
        printf("Invalid input. Try again.\n");
        scanf(" %s", startWith);
    }
    int difference = strspn(startWith, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz");
    int length = strlen(startWith);
    memset(&startWith[difference], 0, length - difference);
    for (int i = 0; i < strlen(startWith); i++)
        startWith[i] = toupper(startWith[i]);
}

//  Arguments:  char* inTheMiddle
//  Return:     nothing but allows inTheMiddle to change
//  Purpose:    Option three which allows the user to request for certain patterns in the middle.
void optionThree(char* inTheMiddle) {
    printf("Please input the characters you wish for the words to have in the middle.\n");
    scanf("%s", inTheMiddle);
    while (strspn(inTheMiddle, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz") == 0) {
        printf("Invalid input. Try again.\n");
        scanf(" %s", inTheMiddle);
    }
    int difference = strspn(inTheMiddle, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz");
    int length = strlen(inTheMiddle);
    memset(&inTheMiddle[difference], 0, length - difference);
    for (int i = 0; i < strlen(inTheMiddle); i++)
        inTheMiddle[i] = toupper(inTheMiddle[i]);
}

//  Arguments:  char* endsWith
//  Return:     nothing but allows endsWith to change
//  Purpose:    Option four which allows the user to request for what the words end with.
void optionFour(char* endsWith) {
    printf("Please input the characters you wish for the words to end with.\n");
    scanf("%s", endsWith);
    while (strspn(endsWith, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz") == 0) {
        printf("Invalid input. Try again.\n");
        scanf(" %s", endsWith);
    }
    int difference = strspn(endsWith, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz");
    int length = strlen(endsWith);
    memset(&endsWith[difference], 0, length - difference);
    for (int i = 0; i < strlen(endsWith); i++)
        endsWith[i] = toupper(endsWith[i]);
}

//  Arguments:  char* anywhere
//  Return:     nothing but allows anywhere to change
//  Purpose:    Option five which allows the user to request for any string of letters anywhere in the word.
void optionFive(char* anywhere) {
    printf("Please input the characters you wish for the words to have in sequential order.\n");
    scanf("%s", anywhere);
    while (strspn(anywhere, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz") == 0) {
        printf("Invalid input. Try again.\n");
        scanf(" %s", anywhere);
    }
    int difference = strspn(anywhere, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz");
    int length = strlen(anywhere);
    memset(&anywhere[difference], 0, length - difference);
    for (int i = 0; i < strlen(anywhere); i++)
        anywhere[i] = toupper(anywhere[i]);
}

//  Arguments:  char* exclude
//  Return:     nothing but allows exclude to change
//  Purpose:    Option six which allows the user to request for any word to exclude any letters.
void optionSix(char* exclude) {
    char input[256];
    int length; // about the size of input
    printf("Please input the letters that you wish to exclude from each word.\n");
    scanf("%s", input);
    while (strspn(input, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz") == 0) {
        printf("Invalid input. Try again.\n");
        scanf(" %s", input);
    }
    int difference = strspn(input, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz");
    length = strlen(input);
    memset(&input[difference], 0, length - difference);
    for (int i = 0; i < length; i++)
        input[i] = toupper(input[i]);
    for (int i = 0; i < length; i++) {
        for (int j = 0; j < length; j++) {
            if (input[i] == input[j] && i != j && input[i] != ';') {
                input[j] = ';';
            }
        }
    }
    for (int i = 0; i < length; i++) {
        if(input[i] != ';') {
            strncat(exclude, &input[i],1);
        }
    }
}

//  Arguments:  char* length
//  Return:     nothing but allows length to change
//  Purpose:    Option seven which allows the user to request for any length.
void optionSeven(char* length) {
    printf("Please input the length you wish to have your words be.\n");
    printf("Invalid input example: A01234\nWe will read the numbers until a character is noticed.\n");
    scanf(" %s", length);
    while (strspn(length, "0123456789") == 0) {
        printf("Input invalid. Try again\n");
        scanf(" %s", length);
    }
    memset(&length[strspn(length, "0123456789")], 0, strlen(length)-strspn(length, "0123456789"));
}

//  Arguments:  struct dictionary *d (the dictionary. a pointer so that legalWord can change)
//              char filterRequirements[7][32] (the array of user input)
//              int filterFlags[7] (whether or not filterRequirements is null or not)
//  Return:     nothing but allows for legalWords to change
//  Purpose:    Filters for all options
void filter (struct dictionary* d, char filterRequirements[7][32], int filterFlags[7]) {
    int lengthOfCurrentWord;
    int flag = 0; // Some options need a way to realize it is true when testing multiple things. This is the flag that does that.
    for (int word = 0; word < d->size; word++) {
        if (filterFlags[0] == 1 && d->legalWords[word] == 1) { // Does option one!
            lengthOfCurrentWord = strlen(d->words[word]);
            for (int j = 0; j < lengthOfCurrentWord; j++) {
                for (int k = 0; k < strlen(filterRequirements[0]); k++) {
                    if (d->words[word][j] == filterRequirements[0][k]) {
                        flag = 1;
                        k = 0xFF;
                        j = 0xFF; 
                    }
                }
            }
            if (flag == 0) {
                d->legalWords[word] = 0;
            }
            flag = 0;
        }
        if (filterFlags[1] == 1 && d->legalWords[word] == 1) { // Does option two!
            if(strncmp(filterRequirements[1], d->words[word], strlen(filterRequirements[1])) != 0) {
                d->legalWords[word] = 0;
            }
        }
        if (filterFlags[2] == 1 && d->legalWords[word] == 1) { // Does option three!
            lengthOfCurrentWord = strlen(d->words[word]);
            for (int i = 1; i < lengthOfCurrentWord-1; i++) {
                if (lengthOfCurrentWord-i < strlen(filterRequirements[2]))
                    i = 0xFF;
                if (strncmp(filterRequirements[2], &d->words[word][i], strlen(filterRequirements[2])) == 0) {
                    flag = 1;
                    i = 0xFF;
                }
            }
            if (flag == 0) {
                d->legalWords[word] = 0;
            }
            flag = 0;
        }
        if (filterFlags[3] == 1 && d->legalWords[word] == 1) { // Does option four!
            lengthOfCurrentWord = strlen(d->words[word]);
            if (strncmp(filterRequirements[3], &d->words[word][lengthOfCurrentWord-strlen(filterRequirements[3])], strlen(filterRequirements[3])) != 0) {
                d->legalWords[word] = 0;
            }
        }
        if (filterFlags[4] == 1 && d->legalWords[word] == 1) { // Does option five!
            if (strstr(d->words[word], filterRequirements[4]) == 0) {
                d->legalWords[word] = 0;
            }
        }
        if (filterFlags[5] == 1 && d->legalWords[word] == 1) { // Does option six!
            if (strstr(d->words[word], filterRequirements[5]) != 0) {
                d->legalWords[word] = 0;
            }
        }
        if (filterFlags[6] == 1 && d->legalWords[word] == 1) { // Does option seven!
            if (strlen(d->words[word]) != atoi(filterRequirements[6])) {
                d->legalWords[word] = 0;
            }
        }
    }
}

int main (int argc, char *argv[]) {
    if (argc != 3) { // Checks to see if they have two arguments
        printf("You did not run the program correctly. Try again.\n");
        exit(0);
    }
    char string[50];
    int count = 0; // total amount of things in dictionary
    int timesThroughLoop = 0;
    int timesIncreased = 1; // total amount of times it has increased
    int strLength;
    struct dictionary d;
    d.words = (char**)malloc(10*sizeof(char*));
    if (d.words == NULL) {
        printf("Dictionary failed to allocate.\n");
        exit(0);
    }

    FILE *in_file = fopen(argv[1], "rt");
    while (!feof(in_file)) { // Reads in the words
        memset(string, 0, 50);
        fscanf(in_file, "%s ", string);
        strLength = strlen(string);
        for (int i = 0; i < strLength; i++)
            string[i] = toupper(string[i]);
        *(d.words+count) = (char*)malloc((strLength+1)*sizeof(char));
        strcpy(d.words[count],string);
        if (strcmp(d.words[count],string)) {
            printf("Failed.");
            exit(0);
        }
        count++;
        timesThroughLoop++;
        if (timesThroughLoop == 10) {
            d.words = (char**)realloc(d.words, (timesIncreased+1)*10*sizeof(char*));
            timesIncreased++;
            timesThroughLoop = 0;
        }
    }
    struct dictionary* dPtr = &d;
    // allows for as many legalWords as words in dictionary
    d.legalWords = (int *)malloc(count*sizeof(int));
    for (int i = 0; i < count; i++)
        d.legalWords[i] = 1;
    d.size = count;

    if (count == 1) {
        printf("Failed to run command correctly. You put the output file before the dictionary file.");
    }
    fclose(in_file);

    // create variable needed
    int cursor;
    char filterRequirements[7][32]; // the filter that has all user input index is menu option - 1
    char *filterRequirementsPtr = filterRequirements[0];
    memset(filterRequirements, 0, 7*32*sizeof(char)); 
    char input[256];
    memset(input, 0, 256*sizeof(char));
    int flags[7];
    memset(flags, 0, 7*sizeof(int));
    FILE * out_file = fopen(argv[2], "w+");
    fclose(out_file);
    int amountOfSearches = 0;
 
    for(;;) { // infinite loop making sure 9 is the only way to get out
        while (input[0] != 56 && input[0] != 57) {
            // menu
            printf("Select an option for sorting.\n");
            printf("1. Containing the Letters (if any and all of the letters are at all present). Current Value: %s\n", filterRequirements[0]);
            printf("2. Starts With. Current Value: %s\n", filterRequirements[1]);
            printf("3. In the Middle. Current Value: %s\n", filterRequirements[2]);
            printf("4. Ends With. Current Value: %s\n", filterRequirements[3]);
            printf("5. Anywhere (includes the string within the word). Current Value: %s\n", filterRequirements[4]);
            printf("6. Exclude. Current Value: %s\n", filterRequirements[5]);
            printf("7. Word Length. Current Value: %s\n", filterRequirements[6]);
            printf("8. Find the word.\n");
            printf("9. Exit Program.\n");
            printf("Only the first character will be read anything else will be ignored.\n");
            scanf(" %s", input);

            // data validation
            while (input[0] < 49 || input[0] > 57) {
                printf("Please enter a valid number!\n");
                scanf(" %s", input);
            }
            if (input[0] == 49) { // Import options
                strcpy(filterRequirements[0], "\0");
                optionOne(filterRequirementsPtr);
                flags[0] = 1;
            } else if (input[0] == 50) {
                strcpy(filterRequirements[1], "\0");
                optionTwo(filterRequirementsPtr+(32*1));
                flags[1] = 1;
            } else if (input[0] == 51) {
                strcpy(filterRequirements[2], "\0");
                optionThree(filterRequirementsPtr+(32*2));
                flags[2] = 1;
            } else if (input[0] == 52) {
                strcpy(filterRequirements[3], "\0");
                optionFour(filterRequirementsPtr+(32*3));
                flags[3] = 1;
            } else if (input[0] == 53) {
                strcpy(filterRequirements[4], "\0");
                optionFive(filterRequirementsPtr+(32*4));
                flags[4] = 1;
            } else if (input[0] == 54) {
                strcpy(filterRequirements[5], "\0");
                optionSix(filterRequirementsPtr+(32*5));
                flags[5] = 1;
            } else if (input[0] == 55) {
                strcpy(filterRequirements[6], "\0");
                optionSeven(filterRequirementsPtr+(32*6));
                flags[6] = 1;
            }
            if (checkForOverlapOfExclude(filterRequirements, flags) == 0 && input[0] != 57) { // make sure it does not overlap
                printf("Please do not have a letter in exclude you are searching for.\n");
                input[0] = 0;
            }
        }

        if (input[0] == 57) { // exit program and free pointers
            int i;
            printf("Exiting the program.\n");
            free(d.legalWords);
            for (i = 0; i < d.size; i++)
                free(*(d.words+i));
            free(d.words);
            return 0;
        } else { // print to output file
            amountOfSearches++;
            filter(dPtr, filterRequirements, flags);
            out_file = fopen(argv[2], "a+");
            fprintf(out_file, "Here are your words based off of your search %i.\n", amountOfSearches);
            cursor = 0;
            for (int i = 0; i < d.size; i++) {
                if(d.legalWords[i] == 1) {
                    cursor += strlen(d.words[i])+1;
                    if (cursor > 81) {
                        fprintf(out_file, "\n"); // stop column at 80
                        cursor = 0;
                        fprintf(out_file, "%s ",d.words[i]);
                        cursor += strlen(d.words[i])+1;
                    } else {
                        fprintf(out_file, "%s ",d.words[i]);
                    }
                }
            }
            fprintf(out_file, "\n");
            fclose(out_file);
        }
        // reset memory to 0
        cursor = 0;
        memset(filterRequirements, 0, 7*32*sizeof(char)); 
        memset(input, 0, 256*sizeof(char));
        memset(flags, 0, 7*sizeof(int));
        for (int i = 0; i < count; i++)
            d.legalWords[i] = 1;
    }
}