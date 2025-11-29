/*
    Gavyn Mathes
    Date: 3/29/2023
    The purpose of this program is to simulate WordHippo-style word filtering.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* -------------------------------------------------------------------------- */
/*  Data Structures                                                           */
/* -------------------------------------------------------------------------- */

/*
 * struct dictionary
 *  words      - dynamically allocated array of strings (dictionary words, uppercase)
 *  legalWords - parallel array of int (1 = passes all filters, 0 = filtered out)
 *  size       - number of words currently stored in the dictionary
 */
struct dictionary {
    char **words;
    int  *legalWords;
    int   size;
};

/* -------------------------------------------------------------------------- */
/*  Utility Functions                                                         */
/* -------------------------------------------------------------------------- */

/*
 * clear()
 *  Purpose:
 *      Consume leftover characters in stdin up to and including the newline.
 *      Used after reading with getchar() so the next input starts clean.
 *
 *  Arguments:
 *      None
 *
 *  Returns:
 *      Nothing
 */
void clear() {
    while (getchar() != '\n')
        ;
}

/*
 * checkForOverlapOfExclude()
 *  Purpose:
 *      Ensure that exclude letters (option 6) do not overlap with any of:
 *        0 - containing letters
 *        1 - starts with
 *        2 - in the middle
 *        3 - ends with
 *        4 - anywhere
 *
 *      If a character appears in both the "exclude" set and any other active
 *      filter, the function reports overlap.
 *
 *  Arguments:
 *      filterRequirements[7][32] - all user-entered filter strings
 *                                  index = option number - 1
 *      flags[7]                  - 1 if the corresponding filter is active,
 *                                  0 if not.
 *                                  flags[5] corresponds to "exclude".
 *
 *  Returns:
 *      0 if an overlap was found (bad)
 *      1 if no overlap or exclude is not active
 */
int checkForOverlapOfExclude(char filterRequirements[7][32], int flags[7]) {
    int lengthOfRequirement;
    int lengthOfExclude;

    // If exclude is NOT active, we consider there to be no overlap issue.
    if (flags[5] != 1) {
        return 1;
    } else {
        lengthOfExclude = (int)strlen(filterRequirements[5]);

        // Compare exclude characters against each of the other filters (0..4)
        for (int i = 0; i < 5; i++) {
            if (flags[i] == 1) {
                lengthOfRequirement = (int)strlen(filterRequirements[i]);
                for (int j = 0; j < lengthOfRequirement; j++) {
                    for (int k = 0; k < lengthOfExclude; k++) {
                        if (filterRequirements[5][k] == filterRequirements[i][j])
                            return 0;  // overlap found
                    }
                }
            }
        }
    }
    return 1;  // no overlap
}

/* -------------------------------------------------------------------------- */
/*  Menu Option Handlers (1–7)                                                */
/* -------------------------------------------------------------------------- */

/*
 * optionOne()
 *  Purpose:
 *      Option 1 – "Containing the letters" anywhere.
 *      Allows the user to specify a set of letters that must appear at least
 *      once (anywhere in the word).
 *
 *      Input rules:
 *        - Reads a single token (no spaces).
 *        - Only alphabetic characters are considered.
 *        - Converts letters to uppercase.
 *        - Deduplicates letters before storing them in 'containingLetters'.
 *
 *  Arguments:
 *      containingLetters - pointer to a char buffer where the set of letters is stored
 *
 *  Returns:
 *      Nothing, but modifies containingLetters.
 */
void optionOne(char *containingLetters) {
    char input[256];
    int  length;

    printf("Please input the letters that you wish are in each word.\n");
    printf("Will read in everything that is not a letter.\n");

    scanf("%255s", input);
    while (strspn(input, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz") == 0) {
        printf("Invalid input. Try again.\n");
        scanf(" %255s", input);
    }

    int difference = (int)strspn(input, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz");
    length = (int)strlen(input);

    // Null-terminate right after the last valid alphabetic character
    memset(&input[difference], 0, length - difference);

    // Convert to uppercase
    for (int i = 0; i < length; i++)
        input[i] = (char)toupper((unsigned char)input[i]);

    // Deduplicate using ';' as a temporary "removed" marker
    for (int i = 0; i < length; i++) {
        for (int j = 0; j < length; j++) {
            if (input[i] == input[j] && i != j && input[i] != ';') {
                input[j] = ';';
            }
        }
    }

    // Append non-';' characters to containingLetters
    for (int i = 0; i < length; i++) {
        if (input[i] != ';') {
            strncat(containingLetters, &input[i], 1);
        }
    }
}

/*
 * optionTwo()
 *  Purpose:
 *      Option 2 – "Starts with".
 *      User provides a prefix that the word must start with.
 *
 *  Arguments:
 *      startWith - buffer where prefix is stored (modified in-place)
 *
 *  Returns:
 *      Nothing.
 */
void optionTwo(char *startWith) {
    printf("Please input the characters you wish for the words to start with.\n");
    scanf("%31s", startWith);

    while (strspn(startWith, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz") == 0) {
        printf("Invalid input. Try again.\n");
        scanf(" %31s", startWith);
    }

    int difference = (int)strspn(startWith, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz");
    int length    = (int)strlen(startWith);

    // Null-terminate after valid alpha sequence
    memset(&startWith[difference], 0, length - difference);

    // Uppercase
    for (int i = 0; i < (int)strlen(startWith); i++)
        startWith[i] = (char)toupper((unsigned char)startWith[i]);
}

/*
 * optionThree()
 *  Purpose:
 *      Option 3 – "In the middle".
 *      User provides a pattern that must appear in the middle (not at the first
 *      or last position).
 *
 *  Arguments:
 *      inTheMiddle - buffer where the "middle" pattern is stored
 *
 *  Returns:
 *      Nothing.
 */
void optionThree(char *inTheMiddle) {
    printf("Please input the characters you wish for the words to have in the middle.\n");
    scanf("%31s", inTheMiddle);

    while (strspn(inTheMiddle, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz") == 0) {
        printf("Invalid input. Try again.\n");
        scanf(" %31s", inTheMiddle);
    }

    int difference = (int)strspn(inTheMiddle, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz");
    int length    = (int)strlen(inTheMiddle);

    memset(&inTheMiddle[difference], 0, length - difference);

    for (int i = 0; i < (int)strlen(inTheMiddle); i++)
        inTheMiddle[i] = (char)toupper((unsigned char)inTheMiddle[i]);
}

/*
 * optionFour()
 *  Purpose:
 *      Option 4 – "Ends with".
 *      User provides a suffix that the word must end with.
 *
 *  Arguments:
 *      endsWith - buffer for suffix
 *
 *  Returns:
 *      Nothing.
 */
void optionFour(char *endsWith) {
    printf("Please input the characters you wish for the words to end with.\n");
    scanf("%31s", endsWith);

    while (strspn(endsWith, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz") == 0) {
        printf("Invalid input. Try again.\n");
        scanf(" %31s", endsWith);
    }

    int difference = (int)strspn(endsWith, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz");
    int length    = (int)strlen(endsWith);

    memset(&endsWith[difference], 0, length - difference);

    for (int i = 0; i < (int)strlen(endsWith); i++)
        endsWith[i] = (char)toupper((unsigned char)endsWith[i]);
}

/*
 * optionFive()
 *  Purpose:
 *      Option 5 – "Anywhere".
 *      User specifies a substring that must appear in the word in sequential
 *      order (anywhere).
 *
 *  Arguments:
 *      anywhere - buffer for substring
 *
 *  Returns:
 *      Nothing.
 */
void optionFive(char *anywhere) {
    printf("Please input the characters you wish for the words to have in sequential order.\n");
    scanf("%31s", anywhere);

    while (strspn(anywhere, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz") == 0) {
        printf("Invalid input. Try again.\n");
        scanf(" %31s", anywhere);
    }

    int difference = (int)strspn(anywhere, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz");
    int length    = (int)strlen(anywhere);

    memset(&anywhere[difference], 0, length - difference);

    for (int i = 0; i < (int)strlen(anywhere); i++)
        anywhere[i] = (char)toupper((unsigned char)anywhere[i]);
}

/*
 * optionSix()
 *  Purpose:
 *      Option 6 – "Exclude".
 *      User provides a set of letters that must NOT appear in the word.
 *
 *      Input rules are like optionOne:
 *        - Convert to uppercase
 *        - Deduplicate letters
 *
 *  Arguments:
 *      exclude - buffer to hold letters to exclude
 *
 *  Returns:
 *      Nothing.
 */
void optionSix(char *exclude) {
    char input[256];
    int  length;

    printf("Please input the letters that you wish to exclude from each word.\n");
    scanf("%255s", input);

    while (strspn(input, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz") == 0) {
        printf("Invalid input. Try again.\n");
        scanf(" %255s", input);
    }

    int difference = (int)strspn(input, "ABCDEFGHIJKLMNOPQRSTUVWYXZabcdefghijklmnopqrstuvwxyz");
    length = (int)strlen(input);

    memset(&input[difference], 0, length - difference);

    for (int i = 0; i < length; i++)
        input[i] = (char)toupper((unsigned char)input[i]);

    // Deduplicate letters (using ';' as a marker)
    for (int i = 0; i < length; i++) {
        for (int j = 0; j < length; j++) {
            if (input[i] == input[j] && i != j && input[i] != ';') {
                input[j] = ';';
            }
        }
    }

    for (int i = 0; i < length; i++) {
        if (input[i] != ';') {
            strncat(exclude, &input[i], 1);
        }
    }
}

/*
 * optionSeven()
 *  Purpose:
 *      Option 7 – Word length filter.
 *      User inputs a desired length; non-digit characters terminate reading.
 *
 *      Example invalid input: "A01234" – only "01234" is kept.
 *
 *  Arguments:
 *      lengthStr - buffer where length string is stored
 *
 *  Returns:
 *      Nothing.
 */
void optionSeven(char *lengthStr) {
    printf("Please input the length you wish to have your words be.\n");
    printf("Invalid input example: A01234\n");
    printf("We will read the numbers until a character is noticed.\n");

    scanf(" %31s", lengthStr);

    while (strspn(lengthStr, "0123456789") == 0) {
        printf("Input invalid. Try again\n");
        scanf(" %31s", lengthStr);
    }

    // Cut off at the first non-digit
    size_t numLen = strspn(lengthStr, "0123456789");
    memset(&lengthStr[numLen], 0, strlen(lengthStr) - numLen);
}

/* -------------------------------------------------------------------------- */
/*  Filtering                                                                 */
/* -------------------------------------------------------------------------- */

/*
 * filter()
 *  Purpose:
 *      Apply all active filters to the dictionary.
 *      If a word fails ANY active filter, legalWords[word] is set to 0.
 *
 *  Arguments:
 *      d                  - pointer to dictionary
 *      filterRequirements - filter strings for options 1..7
 *                           index = option number - 1
 *      filterFlags        - 1 if filter is active, 0 otherwise
 *
 *  Returns:
 *      Nothing; modifies d->legalWords in place.
 */
void filter(struct dictionary *d,
            char filterRequirements[7][32],
            int  filterFlags[7])
{
    int lengthOfCurrentWord;
    int flag = 0;  // Reused as a local "match found" flag

    for (int word = 0; word < d->size; word++) {

        // Option 1: Contains any of the specified letters
        if (filterFlags[0] == 1 && d->legalWords[word] == 1) {
            lengthOfCurrentWord = (int)strlen(d->words[word]);
            for (int j = 0; j < lengthOfCurrentWord; j++) {
                for (int k = 0; k < (int)strlen(filterRequirements[0]); k++) {
                    if (d->words[word][j] == filterRequirements[0][k]) {
                        flag = 1;  // found at least one letter
                        k = 0xFF; // break inner loop
                        j = 0xFF; // break outer loop
                    }
                }
            }
            if (flag == 0) {
                d->legalWords[word] = 0;
            }
            flag = 0;
        }

        // Option 2: Starts with prefix
        if (filterFlags[1] == 1 && d->legalWords[word] == 1) {
            if (strncmp(filterRequirements[1],
                        d->words[word],
                        strlen(filterRequirements[1])) != 0)
            {
                d->legalWords[word] = 0;
            }
        }

        // Option 3: Has substring in the middle (not at the edges)
        if (filterFlags[2] == 1 && d->legalWords[word] == 1) {
            lengthOfCurrentWord = (int)strlen(d->words[word]);

            for (int i = 1; i < lengthOfCurrentWord - 1; i++) {
                // If remaining characters are fewer than the pattern, stop
                if (lengthOfCurrentWord - i < (int)strlen(filterRequirements[2]))
                    i = 0xFF;  // break

                if (strncmp(filterRequirements[2],
                            &d->words[word][i],
                            strlen(filterRequirements[2])) == 0)
                {
                    flag = 1;
                    i = 0xFF; // break
                }
            }
            if (flag == 0) {
                d->legalWords[word] = 0;
            }
            flag = 0;
        }

        // Option 4: Ends with suffix
        if (filterFlags[3] == 1 && d->legalWords[word] == 1) {
            lengthOfCurrentWord = (int)strlen(d->words[word]);
            if (strncmp(filterRequirements[3],
                        &d->words[word][lengthOfCurrentWord - strlen(filterRequirements[3])],
                        strlen(filterRequirements[3])) != 0)
            {
                d->legalWords[word] = 0;
            }
        }

        // Option 5: Contains substring anywhere
        if (filterFlags[4] == 1 && d->legalWords[word] == 1) {
            if (strstr(d->words[word], filterRequirements[4]) == NULL) {
                d->legalWords[word] = 0;
            }
        }

        // Option 6: Exclude any words containing given letters
        if (filterFlags[5] == 1 && d->legalWords[word] == 1) {
            if (strstr(d->words[word], filterRequirements[5]) != NULL) {
                d->legalWords[word] = 0;
            }
        }

        // Option 7: Exact word length
        if (filterFlags[6] == 1 && d->legalWords[word] == 1) {
            if ((int)strlen(d->words[word]) != atoi(filterRequirements[6])) {
                d->legalWords[word] = 0;
            }
        }
    }
}

/* -------------------------------------------------------------------------- */
/*  main()                                                                    */
/* -------------------------------------------------------------------------- */

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("You did not run the program correctly. Try again.\n");
        printf("Usage: %s <dictionary_file> <output_file>\n", argv[0]);
        exit(0);
    }

    /* --- Read dictionary file into struct dictionary --- */

    char string[50];
    int  count            = 0;  // total number of words read
    int  timesThroughLoop = 0;  // count of words since last realloc
    int  timesIncreased   = 1;  // how many chunks of 10 we've allocated

    int  strLength;
    struct dictionary d;

    d.words = (char **)malloc(10 * sizeof(char *));
    if (d.words == NULL) {
        printf("Dictionary failed to allocate.\n");
        exit(0);
    }

    FILE *in_file = fopen(argv[1], "rt");
    if (!in_file) {
        printf("Failed to open dictionary file.\n");
        free(d.words);
        exit(0);
    }

    // NOTE: Using while(!feof(...)) is generally not recommended,
    // but we keep it to preserve original behavior.
    while (!feof(in_file)) {
        memset(string, 0, sizeof(string));

        fscanf(in_file, "%49s ", string);  // read one word
        if (string[0] == '\0')
            break;

        strLength = (int)strlen(string);

        // Convert to uppercase
        for (int i = 0; i < strLength; i++)
            string[i] = (char)toupper((unsigned char)string[i]);

        // Allocate space for this word
        d.words[count] = (char *)malloc((strLength + 1) * sizeof(char));
        strcpy(d.words[count], string);

        if (strcmp(d.words[count], string)) {
            printf("Failed.\n");
            exit(0);
        }

        count++;
        timesThroughLoop++;

        // Expand words array in chunks of 10
        if (timesThroughLoop == 10) {
            d.words = (char **)realloc(d.words, (timesIncreased + 1) * 10 * sizeof(char *));
            timesIncreased++;
            timesThroughLoop = 0;
        }
    }

    fclose(in_file);

    // Allocate and initialize legalWords array: initially all words are legal
    d.legalWords = (int *)malloc(count * sizeof(int));
    for (int i = 0; i < count; i++)
        d.legalWords[i] = 1;

    d.size = count;

    if (count == 1) {
        printf("Failed to run command correctly. You put the output file before the dictionary file.\n");
    }

    struct dictionary *dPtr = &d;

    /* --- Filtering context variables --- */

    int  cursor;
    char filterRequirements[7][32];  // filterRequirements[i] corresponds to option (i+1)
    char *filterRequirementsPtr = filterRequirements[0];

    memset(filterRequirements, 0, 7 * 32 * sizeof(char));

    char input[256];
    memset(input, 0, sizeof(input));

    int flags[7];  // 1 if filter is active, 0 if inactive
    memset(flags, 0, 7 * sizeof(int));

    // Initialize/clear output file
    FILE *out_file = fopen(argv[2], "w+");
    if (out_file)
        fclose(out_file);

    int amountOfSearches = 0;

    /* --- Main interaction loop --- */

    for (;;) {
        // Reset input for menu
        while (input[0] != '8' && input[0] != '9') {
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
            printf("Only the first character will be read; anything else will be ignored.\n");

            scanf(" %255s", input);

            // Data validation for menu
            while (input[0] < '1' || input[0] > '9') {
                printf("Please enter a valid number!\n");
                scanf(" %255s", input);
            }

            // Handle menu choices (1..7)
            if (input[0] == '1') {
                strcpy(filterRequirements[0], "\0");
                optionOne(filterRequirementsPtr);
                flags[0] = 1;
            } else if (input[0] == '2') {
                strcpy(filterRequirements[1], "\0");
                optionTwo(filterRequirementsPtr + (32 * 1));
                flags[1] = 1;
            } else if (input[0] == '3') {
                strcpy(filterRequirements[2], "\0");
                optionThree(filterRequirementsPtr + (32 * 2));
                flags[2] = 1;
            } else if (input[0] == '4') {
                strcpy(filterRequirements[3], "\0");
                optionFour(filterRequirementsPtr + (32 * 3));
                flags[3] = 1;
            } else if (input[0] == '5') {
                strcpy(filterRequirements[4], "\0");
                optionFive(filterRequirementsPtr + (32 * 4));
                flags[4] = 1;
            } else if (input[0] == '6') {
                strcpy(filterRequirements[5], "\0");
                optionSix(filterRequirementsPtr + (32 * 5));
                flags[5] = 1;
            } else if (input[0] == '7') {
                strcpy(filterRequirements[6], "\0");
                optionSeven(filterRequirementsPtr + (32 * 6));
                flags[6] = 1;
            }

            // Ensure exclude doesn't conflict with other filter requirements
            if (checkForOverlapOfExclude(filterRequirements, flags) == 0 && input[0] != '9') {
                printf("Please do not have a letter in exclude that you are also searching for.\n");
                input[0] = 0;  // force menu to be shown again
            }
        }

        // If user chose 9: exit and free memory
        if (input[0] == '9') {
            printf("Exiting the program.\n");

            free(d.legalWords);
            for (int i = 0; i < d.size; i++)
                free(d.words[i]);
            free(d.words);

            return 0;
        } else {
            // User chose 8: perform search and write to output file
            amountOfSearches++;

            filter(dPtr, filterRequirements, flags);

            out_file = fopen(argv[2], "a+");
            if (!out_file) {
                printf("Error opening output file.\n");
                break;
            }

            fprintf(out_file, "Here are your words based off of your search %i.\n", amountOfSearches);

            cursor = 0;
            for (int i = 0; i < d.size; i++) {
                if (d.legalWords[i] == 1) {
                    cursor += (int)strlen(d.words[i]) + 1;

                    // Keep line length to about 80 characters
                    if (cursor > 81) {
                        fprintf(out_file, "\n");
                        cursor = 0;
                        fprintf(out_file, "%s ", d.words[i]);
                        cursor += (int)strlen(d.words[i]) + 1;
                    } else {
                        fprintf(out_file, "%s ", d.words[i]);
                    }
                }
            }
            fprintf(out_file, "\n");
            fclose(out_file);
        }

        // Reset filters and legal flags for next search
        cursor = 0;
        memset(filterRequirements, 0, 7 * 32 * sizeof(char));
        memset(input, 0, 256 * sizeof(char));
        memset(flags, 0, 7 * sizeof(int));

        for (int i = 0; i < count; i++)
            d.legalWords[i] = 1;
    }
}
