// Gavyn Mathes
// Date: 2/15/2023
// The purpose of this project was to understand and use bitwise operations.
// It also forced practice using GDB to inspect what is actually happening
// with SINT values and bit manipulations.

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>

#define SINT short int      // Alias for short int (used for 16-bit values)
#define MAX_CHARS 64        // Max length for messages / arrays

/* -------------------------------------------------------------------------- */
/*  Utility Functions                                                         */
/* -------------------------------------------------------------------------- */

/*
 * clear()
 *  Purpose:
 *      Consume leftover characters in stdin until a newline is hit.
 *      Used to clean up after scanf() so the next input is clean.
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
 * cpyString()
 *  Purpose:
 *      Clean up a string read from input and copy only letters A–Z into
 *      the "message" buffer. Lowercase letters are converted to uppercase.
 *
 *      - Non-letters are discarded.
 *      - Lowercase letters (normally 'a'..'z') are converted to uppercase.
 *      - Only uppercase A..Z are kept in the output.
 *
 *  Arguments:
 *      input[256] - the raw input string (e.g., from fgets)
 *      message    - destination buffer (already allocated by caller)
 *
 *  Returns:
 *      Nothing (writes directly into 'message')
 *
 *  NOTE:
 *      The range checks use '>' and '<', so they exclude 'a', 'z', 'A', 'Z'.
 *      That means 'a' and 'z' are not converted, and 'A' and 'Z' are not copied.
 *      This is a subtle quirk in the code.
 */
void cpyString(char input[256], char *message) {
    int length = (int)strlen(input);
    int count  = 0;

    for (int i = 0; i < length; i++) {
        // Convert lowercase to uppercase if in ASCII > 97 (b) and < 122 (y).
        if (input[i] > 97 && input[i] < 122) {
            input[i] -= 32;  // convert to uppercase (ASCII)
        }

        // Keep only characters strictly between 'A'(65) and 'Z'(90),
        // i.e., B..Y. This excludes 'A' and 'Z' themselves.
        if (input[i] > 64 && input[i] < 90) {
            message[count] = input[i];
            count++;
        }
    }
}

/* -------------------------------------------------------------------------- */
/*  Encoding                                                                 */
/* -------------------------------------------------------------------------- */

/*
 * encode()
 *  Purpose:
 *      Encode a message (letters A–Z plus '[' as end marker) into an array
 *      of SINTs using a Huffman-like code table.
 *
 *      - Each letter's Huffman code is stored in 'huffman[huffmanIndex]'.
 *      - bitsRead[huffmanIndex] stores how many bits that code uses.
 *      - Bits are packed into SINTs left-to-right (from bit 15 down).
 *      - binary[0] stores the number of SINTs used (excluding binary[0] itself).
 *
 *  Arguments:
 *      message   - null-terminated string of codes (A..Z + '[' for end)
 *      binary    - output array of SINTs to hold encoded bits
 *      huffman   - table mapping letters to Huffman codes
 *      bitsRead  - table of bit-lengths for each Huffman code
 *
 *  Returns:
 *      Nothing (writes encoded data into 'binary')
 */
void encode(char message[], SINT *binary, const int *huffman, const SINT *bitsRead) {
    int cursor      = 15;  // bit position in current SINT (15 down to 0)
    int rowLocation = 1;   // index into binary[] (binary[0] is reserved)
    unsigned int temp;
    int length = (int)strlen(message);

    // Encode each character in the message
    for (int j = 0; j < length; j++) {
        int huffmanPlace = message[j] - 65;  // map 'A'..'Z','[' to 0..26

        // For each bit in this character's Huffman code
        for (int i = 0; i < bitsRead[huffmanPlace]; i++) {
            temp = (unsigned int)huffman[huffmanPlace];

            // Isolate the i-th bit of the Huffman code (from MSB side)
            temp <<= (15 - (bitsRead[huffmanPlace] - 1 - i));
            temp >>= 15;

            // Position that bit at the current cursor position
            temp <<= cursor;

            // OR it into the current SINT
            binary[rowLocation] |= (SINT)temp;

            cursor--;

            // If we've filled up this SINT, move to the next one
            if (cursor == -1) {
                cursor = 15;
                rowLocation++;
            }
        }
    }

    // If we used some bits in the last SINT, but it wasn't fully filled,
    // we still count that SINT.
    if (cursor != 15) {
        rowLocation++;
    }

    // Store how many SINTs of data we used (excluding index 0)
    binary[0] = (SINT)(rowLocation - 1);
}

/* -------------------------------------------------------------------------- */
/*  Decoding                                                                 */
/* -------------------------------------------------------------------------- */

/*
 * decode()
 *  Purpose:
 *      Decode a hex string representing encoded bits back into a message.
 *
 *      Steps:
 *        1. Convert hex characters into bits, pack into SINT array.
 *        2. Walk bit-by-bit, reconstruct Huffman codes into 'temp'.
 *        3. When 'timesThrough' matches bitsRead[j], compare 'temp' against
 *           the Huffman code huffman[j]. If it matches:
 *             - Append 'A' + j to decodedMessage.
 *             - If j == 26 ('[') -> treat it as end-of-message and return true.
 *
 *  Arguments:
 *      message        - hex string (0-9, A-F) to be decoded
 *      decodedMessage - output buffer to hold decoded letters
 *      hexToBinary    - table mapping hex digit 0..F to nibble values
 *      bitsRead       - Huffman code lengths
 *      huffman        - Huffman codes
 *
 *  Returns:
 *      true  if end-of-string marker '[' was found and decoded
 *      false otherwise (e.g., no '[' found, or incomplete/bad data)
 *
 *  NOTE:
 *      - Uses SINT as a bit container.
 *      - compareTemp is compared with huffman[j] via memcmp() on 2 bytes,
 *        which is a bit unusual but works with SINT / int sizes assumed.
 */
bool decode(char message[],
            char decodedMessage[64],
            const int *hexToBinary,
            const SINT *bitsRead,
            const int *huffman)
{
    int length = (int)strlen(message);
    SINT decodeBinary[MAX_CHARS];     // Holds bits extracted from hex
    int cursor      = 0;              // bit index within a SINT (0..15)
    int rowLocation = 0;              // index in decodeBinary[]
    unsigned SINT temp;
    int count = length * 4;           // total bits (each hex char = 4 bits)

    // Initialize decodeBinary to all zeros.
    // NOTE: This zeros sizeof(SINT) * MAX_CHARS bytes.
    memset(&decodeBinary, '\0', MAX_CHARS - 1);

    /* --- Convert hex string into bits stored in decodeBinary[] --- */
    for (int i = 0; i < length; i++) {
        int cmpChar = message[i];

        // Map '0'..'9' to 0..9
        if (cmpChar > '/' && cmpChar < ':') {
            cmpChar -= 48;
        } else {
            // Map 'A'..'F' to 10..15 by subtracting 55
            cmpChar -= 55;
        }

        // Each hex digit has 4 bits: process from MSB to LSB
        for (int j = 0; j < 4; j++) {
            temp = (unsigned SINT)hexToBinary[cmpChar];

            // Shift to isolate the j-th bit
            temp <<= (16 - (4 - j));
            temp >>= 15;

            // Place that single bit into decodeBinary at current cursor
            decodeBinary[rowLocation] |= (SINT)(temp << cursor);
            cursor++;
        }

        // If we've filled 16 bits, move to next SINT
        if (cursor == 16) {
            cursor = 0;
            rowLocation++;
        }
    }

    /* --- Walk through the bits in decodeBinary[] to reconstruct symbols --- */
    cursor      = 15;  // Start from MSB of first SINT
    temp        = 0;   // Accumulator for current Huffman code bits
    rowLocation = 0;

    int  tempCursor   = 15;   // bit position in temp
    char tempStr[]    = "\0\0";
    unsigned SINT tempDecodeBinary;
    int  timesThrough = 0;    // how many bits we've collected into 'temp'
    unsigned SINT compareTemp = 0;

    for (int i = 0; i < count; i++) {
        tempDecodeBinary = (unsigned SINT)decodeBinary[rowLocation];

        // Isolate one bit from decodeBinary
        tempDecodeBinary <<= (15 - cursor);
        tempDecodeBinary >>= 15;

        // Shift it into 'temp' (build Huffman code bit by bit)
        temp |= tempDecodeBinary << tempCursor;

        cursor--;
        tempCursor--;
        timesThrough++;

        // Check if we have enough bits to match any Huffman code
        for (int j = 0; j < 27; j++) {
            if (timesThrough == bitsRead[j]) {
                compareTemp = (temp >> (15 - timesThrough + 1));

                // Compare the code in 'temp' to huffman[j]
                if (memcmp(&compareTemp, &huffman[j], 2) == 0) {
                    if (j != 26) {
                        // Normal letter A..Z
                        tempStr[0] = (char)(j + 65); // 'A' + index
                        j = 100;                     // break out of inner loop
                        strcat(decodedMessage, tempStr);

                        // Reset for next character
                        temp        = 0;
                        tempCursor  = 15;
                        timesThrough = 0;
                    } else {
                        // index 26 is '[' -> end-of-message marker
                        tempStr[0] = (char)(j + 65);
                        strcat(decodedMessage, tempStr);
                        return true;  // signal that end marker was found
                    }
                }
            }
        }

        // Move to next SINT when we've drained current one
        if (cursor == -1) {
            rowLocation++;
            cursor = 15;
        }
    }

    // If we get here without finding '[', decoding is considered incomplete/invalid
    return false;
}

/* -------------------------------------------------------------------------- */
/*  main()                                                                    */
/* -------------------------------------------------------------------------- */

int main() {
    // Huffman codes for A..Z and '['
    const int huffman[27] = {
        0x1   /*A*/, 0x0F  /*B*/, 0x16  /*C*/, 0x00  /*D*/,
        0x3   /*E*/, 0x1B  /*F*/, 0x0C  /*G*/, 0x9   /*H*/,
        0x4   /*I*/, 0xCB  /*J*/, 0x64  /*K*/, 0x01  /*L*/,
        0x18  /*M*/, 0x5   /*N*/, 0x2   /*O*/, 0x0E  /*P*/,
        0x328 /*Q*/, 0xA   /*R*/, 0x8   /*S*/, 0x7   /*T*/,
        0x17  /*U*/, 0x33  /*V*/, 0x1A  /*W*/, 0x329 /*X*/,
        0x0D  /*Y*/, 0x32A /*Z*/, 0x32B /*[*/
    };
    const int *huffmanPtr = &huffman[0];

    // Bit lengths for each Huffman code
    const SINT bitsRead[27] = {
        4  /*A*/, 6  /*B*/, 5  /*C*/, 5  /*D*/,
        3  /*E*/, 5  /*F*/, 6  /*G*/, 4  /*H*/,
        4  /*I*/, 8  /*J*/, 7  /*K*/, 5  /*L*/, 
        5  /*M*/, 4  /*N*/, 4  /*O*/, 6  /*P*/,
        10 /*Q*/, 4  /*R*/, 4  /*S*/, 3  /*T*/,
        5  /*U*/, 6  /*V*/, 5  /*W*/, 10 /*X*/,
        6  /*Y*/, 10 /*Z*/, 10 /*[*/
    };
    const SINT *bitsReadPtr = &bitsRead[0];

    // Maps hex digits 0..F to their numeric values (0..15)
    const int hexToBinary[16] = {
        0x0, 0x1, 0x2, 0x3,
        0x4, 0x5, 0x6, 0x7,
        0x8, 0x9, 0xA, 0xB,
        0xC, 0xD, 0xE, 0xF
    };
    const int *hexToBinaryPtr = &hexToBinary[0];

    char input[256];
    char inputChar;

    /* --- Menu: choose encode, decode, or quit --- */
    do {
        printf("Select an option.\n");
        printf("1 - Encode\n");
        printf("2 - Decode\n");
        printf("3 - Quit\n");
        printf("First letter will only be accepted.\n");

        // scanf into 'input' (char array), but only first char is used
        scanf("%c", input);
        clear();
        inputChar = input[0];
    } while (inputChar != '1' && inputChar != '2' && inputChar != '3');

    /* ---------------------------------------------------------------------- */
    /*  Encode Path                                                           */
    /* ---------------------------------------------------------------------- */
    if (inputChar == '1') {
        do {
            printf("You have decided to encode.\n");
            printf("Please input a string with less than 64 characters.\n");
            fgets(input, 256, stdin);
        } while (strlen(input) > 63);

        // Prepare message buffer
        char message[64];
        char *messagePtr = &message[0];

        // Zero out first 63 bytes (leave last possibly as 0)
        memset(&message, '\0', 63);

        // Copy only cleaned/uppercase letters A..Z into message
        cpyString(input, messagePtr);

        int length = (int)strlen(message);

        // Append '[' (ASCII 91) as end-of-message marker
        message[length] = 91;

        // Prepare encoded binary buffer
        SINT encodeBinary[MAX_CHARS];
        memset(&encodeBinary, '\0', MAX_CHARS - 1);  // zero a portion of it
        SINT *encodeBinaryPtr = encodeBinary;

        // Encode the cleaned-up message into SINTs
        encode(message, encodeBinaryPtr, huffmanPtr, bitsReadPtr);

        // Print out the encoded bits.
        // encodeBinary[0] = number of SINTs that follow
        for (int j = 0; j < encodeBinary[0] + 1; j++) {
            if (j == 0) {
                // First element is just the count
                printf("%d", encodeBinary[j]);
            } else {
                // Print each bit of the SINT (LSB first)
                for (int i = 0; i < 16; i++) {
                    printf("%d", (encodeBinary[j] & (0x00000001 << i)) ? 1 : 0);
                }
            }
            printf("\n");
        }

    /* ---------------------------------------------------------------------- */
    /*  Decode Path                                                           */
    /* ---------------------------------------------------------------------- */
    } else if (inputChar == '2') {
        bool readEndline = false;
        char fullyDecodedMessage[64];

        do {
            do {
                printf("You have decided to decode.\n");
                printf("Please input hex with less than 64 places.\n");
                printf("If you make a mistake only the letters read up to the mistake will be accepted.\n");
                printf("Make sure to put end of line character! ('[')\n");
                fgets(input, 256, stdin);
            } while (strlen(input) > 63);  // quick and easy validation check

            // Clear decoded output buffer
            memset(&fullyDecodedMessage, '\0', 63);
            char *fullyDecodedMessagePtr = &fullyDecodedMessage[0];

            // Temporary buffer for just the valid hex portion
            char decodeMessage[64];
            memset(&decodeMessage, '\0', 63);

            // Count how many leading characters are valid hex
            int difference = (int)strspn(input, "0123456789ABCDEF");

            // Copy that many characters into decodeMessage
            strncpy(decodeMessage, input, difference);

            // Attempt to decode; returns true if '[' end marker was found
            readEndline = decode(decodeMessage,
                                 fullyDecodedMessagePtr,
                                 hexToBinaryPtr,
                                 bitsReadPtr,
                                 huffmanPtr);

            if (readEndline == false) {
                printf("You did not enter the end of character string ('[') or your input was flawed!\n");
                printf("Try again.\n");
            }
        } while (readEndline == false);

        // Remove '[' from end of decoded message
        int length = (int)strlen(fullyDecodedMessage);
        fullyDecodedMessage[length - 1] = '\0';

        printf("%s\n", fullyDecodedMessage);
    }

    return 0;
}
