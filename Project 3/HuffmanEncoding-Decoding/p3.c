// Gavyn Mathes
// Date: 2/15/2023
// The purpose of this project was to understand and use BitWise operations
// Something else this project for sure taught us to do was to use GDB to see what is actually happening with the SINTs.

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>
#define SINT short int
#define MAX_CHARS 64

// Arguments: None
// Return: None
// Purpose: Clear return character from fgets()
void clear() { 
    while (getchar() != '\n');
}

// Arguments: char input[256] (message to gather your desired input from) char * message (desired input)
// Return: None but edits message outside the function
// Just gets the input clean for encoding
void cpyString(char input[256], char *message) {
    int length = strlen(input);
    int count = 0;
    for (int i = 0; i < length; i++) {
        if (input[i] > 97 && input[i] < 122) {
            input[i] -= 32;
        }
        if (input[i] > 64 && input[i] < 90) {
            message[count] = input[i];
            count++;
        }
    }
}

// Arguments: char message[] (the message you want to encode), SINT *binary (the encoded message), const int *huffman, const SINT *bitsRead
// Return: None, but edits binary outside the function to store the bitwise changes
// Encodes the entire message into huffman
void encode(char message[], SINT *binary, const int *huffman, const SINT *bitsRead) {
    int cursor = 15;
    int rowLocation = 1;
    unsigned int temp;
    int length = strlen(message);
    for(int j = 0; j < length; j++) {
        int huffmanPlace = message[j] - 65;
        for(int i = 0; i < bitsRead[huffmanPlace]; i++) {
            temp = huffman[huffmanPlace];
            temp <<= (15 - (bitsRead[huffmanPlace]-1-i));
            temp >>= 15;
            temp <<= cursor;
            binary[rowLocation] |= temp;
            cursor--;
            if (cursor == -1) {
                cursor = 15;
                rowLocation++;
            }
        }
    }
    if (cursor != 15) {
        rowLocation++;
    }
    binary[0] = rowLocation - 1;
}

// Arguments: char message (the message you want to decode), char decodedMessage (the decodedMessage), const int *hexToBinary, const SINT *bitsRead, const int *huffman
// Return: Bool to check to see if the end character was inputed
// Decodes the entire message from huffman
bool decode(char message[], char decodedMessage[64], const int *hexToBinary, const SINT *bitsRead, const int *huffman) {
    int length = strlen(message);
    SINT decodeBinary[MAX_CHARS];
    int cursor = 0;
    int rowLocation = 0;
    unsigned SINT temp;
    int count = length * 4;
    memset(&decodeBinary, '\0', MAX_CHARS - 1);
    for (int i = 0; i < length; i++) {
        int cmpChar = message[i];
        if(cmpChar > '/' && cmpChar < ':') {
            cmpChar -= 48;
        } else {
            cmpChar -= 55;
        }
        for (int j = 0; j < 4; j++) {
            temp = hexToBinary[cmpChar];
            temp <<= (16 - (4 - j));
            temp >>= 15;
            decodeBinary[rowLocation] |= (temp << cursor);
            cursor++;
        }
        if (cursor == 16) {
            cursor = 0;
            rowLocation++;
        }
    }

    cursor = 15;
    temp = 0;
    rowLocation = 0;
    int tempCursor = 15;
    char tempStr[] = "\0\0";
    unsigned SINT tempDecodeBinary;
    int timesThrough = 0;
    unsigned SINT compareTemp = 0;
    for (int i = 0; i < count; i++) {
        tempDecodeBinary = decodeBinary[rowLocation];
        tempDecodeBinary <<= (15 - cursor);
        tempDecodeBinary >>= 15;
        temp |= tempDecodeBinary << tempCursor;
        cursor--;
        tempCursor--;
        timesThrough++;
        for (int j = 0; j < 27; j++) {
            if (timesThrough == bitsRead[j]) {
                compareTemp = (temp >> (15 - timesThrough + 1));
                if(memcmp(&compareTemp, &huffman[j], 2) == 0) {
                    if (j != 26) {
                        tempStr[0] = j + 65;
                        j = 100;
                        strcat(decodedMessage, tempStr);
                        temp = 0;
                        tempCursor = 15;
                        timesThrough = 0;
                    } else {
                        tempStr[0] = j + 65;
                        strcat(decodedMessage, tempStr);
                        return true;
                    }
                }
            }
        }
        if (cursor == -1) {
            rowLocation++;
            cursor = 15;
        }
    }
    return false;
}

int main() {
    const int huffman[27] = {
        0x1 /*A*/, 0x0F /*B*/, 0x16 /*C*/, 0x00 /*D*/, 0x3 /*E*/, 0x1B /*F*/, 0x0C /*G*/, 0x9 /*H*/,
        0x4 /*I*/, 0xCB /*J*/, 0x64 /*K*/, 0x01 /*L*/, 0x18 /*M*/, 0x5 /*N*/, 0x2 /*O*/, 0x0E /*P*/,
        0x328 /*Q*/, 0xA /*R*/, 0x8 /*S*/, 0x7 /*T*/, 0x17 /*U*/, 0x33 /*V*/, 0x1A /*W*/, 0x329 /*X*/,
        0x0D /*Y*/, 0x32A /*Z*/, 0x32B /*[*/
    };
    const int *huffmanPtr = &huffman[0];

    const SINT bitsRead[27] = {
        4 /*A*/, 6 /*B*/, 5 /*C*/, 5 /*D*/,
        3 /*E*/, 5 /*F*/, 6 /*G*/, 4 /*H*/,
        4 /*I*/, 8 /*J*/, 7 /*K*/, 5 /*L*/, 
        5 /*M*/, 4 /*N*/, 4 /*O*/, 6 /*P*/,
        10/*Q*/, 4 /*R*/, 4 /*S*/, 3 /*T*/,
        5 /*U*/, 6 /*V*/, 5 /*W*/, 10/*X*/,
        6 /*Y*/, 10/*Z*/, 10/*[*/
    };
    const SINT *bitsReadPtr = &bitsRead[0];

    const int hexToBinary[16] = {
        0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7,
        0x8, 0x9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF
    };
    const int *hexToBinaryPtr = &hexToBinary[0];

    char input[256];
    char inputChar;

    do { // Allows for user to pick what they want
        printf("Select an option.\n1 - Encode\n2 - Decode\n3 - Quit\nFirst letter will only be accepted.\n");
        scanf("%c", input);
        clear();
        inputChar = input[0];
    } while (inputChar != '1' && inputChar != '2' && inputChar != '3');

    if (inputChar == '1') { // If they want to encode
        do {
            printf("You have decided to encode. Please input a string with less than 64 characters.\n");
            fgets(input, 256, stdin);
        } while(strlen(input) > 63);

        // safety and memory management
        char message[64];
        char *messagePtr = &message[0];
        memset(&message, '\0', 63);
        cpyString(input, messagePtr);
        int length = strlen(message);
        message[length] = 91;

        SINT encodeBinary[MAX_CHARS];
        memset(&encodeBinary, '\0', MAX_CHARS - 1);
        SINT *encodeBinaryPtr = encodeBinary;

        encode(message, encodeBinaryPtr, huffmanPtr, bitsReadPtr);

        // Prints out the bits. Could've made it a function but only used once.
        for(int j = 0; j < encodeBinary[0] + 1; j++) {
            if (j == 0) {
                printf("%d", encodeBinary[j]);
            } else {
                for (int i = 0; i < 16; i++) {
                    printf("%d", encodeBinary[j] & (0x00000001 << i) ? 1 : 0);
                }
            }
            printf("\n");
        }
    } else if (inputChar == '2') { // If they chose to decode
        bool readEndline = false;
        char fullyDecodedMessage[64];
        do {
            do {
                printf("You have decided to decode. Please input hex with less than 64 places.\nIf you make a mistake only the letters read up to the mistake will be accepted.\nMake sure to put end of line character!\n");
                fgets(input, 256, stdin);
            } while(strlen(input) > 63); // quick and easy validation check
            // memory and safety management
            memset(&fullyDecodedMessage, '\0', 63);
            char *fullyDecodedMessagePtr = &fullyDecodedMessage[0];
            char decodeMessage[64];
            memset(&decodeMessage, '\0', 63);
            int difference = strspn(input, "0123456789ABCDEF");
            strncpy(decodeMessage, input, difference);
            readEndline = decode(decodeMessage, fullyDecodedMessagePtr, hexToBinaryPtr, bitsReadPtr, huffmanPtr);
            if (readEndline == false) {
                printf("You did not enter the end of character string ('[') or your input was flawed!\nTry again.\n");
            }
        } while(readEndline == false);
        int length = strlen(fullyDecodedMessage);
        fullyDecodedMessage[length - 1] = '\0';
        printf("%s\n", fullyDecodedMessage);
    }

    return 0;
}
