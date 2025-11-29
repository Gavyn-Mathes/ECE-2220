/*
    Gavyn Mathes
    Date: 4/11/2023

    The purpose of this program is to read, manipulate, and alter bitmap data.
    It supports:
      - "read"  – dump BMP header, info header, and pixel data to a text file
      - "edge"  – edge-detect the input bitmap and save to a new BMP
      - "noise" – add Gaussian noise to the input bitmap and save to a new BMP

    Assumptions:
      - Not designed to be repeatedly called in a loop (one-shot utility).

    Known Bugs:
      - See comments inside edge() regarding convolution behavior near corners.
*/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

/* -------------------------------------------------------------------------- */
/*  BMP STRUCTS                                                               */
/* -------------------------------------------------------------------------- */

/*
 * HEADER: 14 bytes
 *  Type      - file type marker ("BM" for BMP)
 *  Size      - total file size in bytes
 *  Reserved1 - unused
 *  Reserved2 - unused
 *  Offset    - byte offset to the start of pixel data
 */
struct HEADER {
    unsigned short int Type;      /* Magic identifier ("BM") */
    unsigned int Size;            /* File size in bytes */
    unsigned short int Reserved1; /* Unused / reserved */
    unsigned short int Reserved2; /* Unused / reserved */
    unsigned int Offset;          /* Offset to pixel data */
};                                /* 14 bytes total */

/*
 * INFOHEADER: 40 bytes
 *  Size            - size of this header in bytes (usually 40)
 *  Width / Height  - dimensions of the bitmap in pixels
 *  Planes          - number of color planes (must be 1)
 *  Bits            - bits per pixel (e.g., 24)
 *  Compression     - compression method (0 = none for basic BMP)
 *  ImageSize       - size of image data in bytes (may be 0 for uncompressed)
 *  xResolution     - horizontal resolution (pixels per meter)
 *  yResolution     - vertical resolution (pixels per meter)
 *  Colors          - number of colors in color table (0 = default)
 *  ImportantColors - number of important colors (0 = all)
 */
struct INFOHEADER {
    unsigned int Size;
    int Width, Height;
    unsigned short int Planes;
    unsigned short int Bits;
    unsigned int Compression;
    unsigned int ImageSize;
    int xResolution, yResolution;
    unsigned int Colors;
    unsigned int ImportantColors;
};                                /* 40 bytes total */

/*
 * PIXEL: 3 bytes (24-bit RGB)
 *  Red, Green, Blue stored as unsigned char
 *  NOTE: BMP stores as B, G, R in file, but we keep them as R, G, B in memory.
 */
struct PIXEL {
    unsigned char Red;
    unsigned char Green;
    unsigned char Blue;
};

/*
 * MATRIX_EDGE:
 *  Edge detection convolution kernel (3x3).
 *  Represented as bytes, but functionally:
 *      [  0  -1   0 ]
 *      [ -1   4  -1 ]
 *      [  0  -1   0 ]
 *
 *  0xFF is used as -1 in 8-bit signed semantics.
 */
const static char MATRIX_EDGE[3][3] = {
    { 0x00, 0xFF, 0x00 },  //  0 -1  0
    { 0xFF, 0x04, 0xFF },  // -1  4 -1
    { 0x00, 0xFF, 0x00 }   //  0 -1  0
};

/* -------------------------------------------------------------------------- */
/*  RANDOM / NOISE HELPERS                                                    */
/* -------------------------------------------------------------------------- */

/*
 * UniformRV()
 *  Purpose:
 *      Generate a uniform random variable in [min, max).
 *
 *  Arguments:
 *      min, max - bounds of the interval
 *
 *  Returns:
 *      A double in [min, max) (or 0..1 if max <= min)
 */
double UniformRV(double min, double max) {
    double x = (double)rand() / ((double)(RAND_MAX) + 1.0);

    if (max > min) {
        x *= (max - min);
        x += min;
    }
    return x;
}

/*
 * GaussianRV()
 *  Purpose:
 *      Generate a Gaussian (normal) random variable with mean 0 and variance 1
 *      using the Box–Muller transform.
 *
 *  Returns:
 *      A normally distributed random variable N(0, 1)
 */
double GaussianRV(void) {
    double u1, u2, g;

    u1 = UniformRV(0, 1);
    u2 = UniformRV(0, 1);

    g = cos(8.0 * atan(1.0) * u2) * sqrt(-2.0 * log(u1));
    return g;
}

/* -------------------------------------------------------------------------- */
/*  FILE I/O: WRITE / READ HEADER INFO                                        */
/* -------------------------------------------------------------------------- */

/*
 * write()
 *  Purpose:
 *      Write BMP data in either:
 *        - human-readable text form (binary == 0)
 *        - binary BMP file (binary == 1)
 *
 *  Arguments:
 *      pixelBits  - 2D array [Height][Width] of PIXEL structs
 *      header     - BMP file header
 *      infoheader - BMP info header
 *      fOut       - output FILE pointer
 *      name       - name of the file (for text output)
 *      binary     - 0 = write text description, 1 = write binary BMP
 *
 *  Returns:
 *      Nothing (writes to the file)
 */
void write(struct PIXEL **pixelBits,
           struct HEADER header,
           struct INFOHEADER infoheader,
           FILE *fOut,
           char *name,
           int binary)
{
    int padding = infoheader.Width % 4;
    char discard = 0x00;

    if (binary == 0) {
        /* -------------------- TEXT OUTPUT MODE -------------------- */

        // Print header and infoheader field values
        fprintf(fOut, "\"%s\"\n", name);
        fprintf(fOut, "Header.Type = %c\n", header.Type & 0x00FF);           // LSB
        fprintf(fOut, "Header.Type = %c\n", (header.Type & 0xFF00) >> 8);    // MSB
        fprintf(fOut, "Header.Size %u\n", header.Size);
        fprintf(fOut, "Header.Offset %u\n", header.Offset);
        fprintf(fOut, "InfoHeader.Size = %u\n", infoheader.Size);
        fprintf(fOut, "InfoHeader.Width = %d\n", infoheader.Width);
        fprintf(fOut, "InfoHeader.Height = %d\n", infoheader.Height);
        fprintf(fOut, "InfoHeader.Planes = %u\n", infoheader.Planes);
        fprintf(fOut, "InfoHeader.Bits = %u\n", infoheader.Bits);
        fprintf(fOut, "InfoHeader.Compression = %u\n", infoheader.Compression);
        fprintf(fOut, "InfoHeader.ImageSize = %u\n", infoheader.ImageSize);
        fprintf(fOut, "InfoHeader.xResolution = %d\n", infoheader.xResolution);
        fprintf(fOut, "InfoHeader.yResolution = %d\n", infoheader.yResolution);
        fprintf(fOut, "InfoHeader.Colors = %u\n", infoheader.Colors);
        fprintf(fOut, "InfoHeader.ImportantColors = %u\n", infoheader.ImportantColors);

        // Print raw header/info bytes, broken down by byte index
        int i      = 0;
        int size   = sizeof(header.Type);
        int cursor = 0;

        // header.Type
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (header.Type & (0x00FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // header.Size
        size += sizeof(header.Size);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (header.Size & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // header.Reserved1
        size += sizeof(header.Reserved1);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (header.Reserved1 & (0x00FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // header.Reserved2
        size += sizeof(header.Reserved2);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (header.Reserved2 & (0x00FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // header.Offset
        size += sizeof(header.Offset);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (header.Offset & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // infoheader.Size
        size += sizeof(infoheader.Size);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (infoheader.Size & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // infoheader.Width
        size += sizeof(infoheader.Width);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (infoheader.Width & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // infoheader.Height
        size += sizeof(infoheader.Height);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (infoheader.Height & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // infoheader.Planes
        size += sizeof(infoheader.Planes);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (infoheader.Planes & (0x00FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // infoheader.Bits
        size += sizeof(infoheader.Bits);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (infoheader.Bits & (0x00FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // infoheader.Compression
        size += sizeof(infoheader.Compression);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (infoheader.Compression & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // infoheader.ImageSize
        size += sizeof(infoheader.ImageSize);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (infoheader.ImageSize & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // infoheader.xResolution
        size += sizeof(infoheader.xResolution);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (infoheader.xResolution & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // infoheader.yResolution
        size += sizeof(infoheader.yResolution);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (infoheader.yResolution & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // infoheader.Colors
        size += sizeof(infoheader.Colors);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (infoheader.Colors & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // infoheader.ImportantColors
        size += sizeof(infoheader.ImportantColors);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%d] = %.3u\n", i, (infoheader.ImportantColors & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // Print pixel data and padding
        for (int row = 0; row < infoheader.Height; row++) {
            for (int col = 0; col < infoheader.Width; col++) {
                fprintf(
                    fOut,
                    "RGB[%d][%d] = %.3u.%.3u.%.3u\n",
                    row,
                    col,
                    pixelBits[row][col].Red,
                    pixelBits[row][col].Green,
                    pixelBits[row][col].Blue
                );
            }
            fprintf(fOut, "Padding[%d] = ", row);
            for (int k = 0; k < padding; k++) {
                fprintf(fOut, "%.3u ", 0);
            }
            fprintf(fOut, "\n");
        }

    } else if (binary == 1) {
        /* -------------------- BINARY OUTPUT MODE -------------------- */

        // Write header & info header fields in order
        fwrite(&header.Type, sizeof(unsigned short int), 1, fOut);
        fwrite(&header.Size, sizeof(unsigned int), 1, fOut);
        fwrite(&header.Reserved1, sizeof(unsigned short int), 2, fOut);
        fwrite(&header.Offset, sizeof(unsigned int), 1, fOut);

        fwrite(&infoheader.Size, sizeof(unsigned int), 1, fOut);
        fwrite(&infoheader.Width, sizeof(int), 1, fOut);
        fwrite(&infoheader.Height, sizeof(int), 1, fOut);
        fwrite(&infoheader.Planes, sizeof(unsigned short int), 1, fOut);
        fwrite(&infoheader.Bits, sizeof(unsigned short int), 1, fOut);
        fwrite(&infoheader.Compression, sizeof(unsigned int), 1, fOut);
        fwrite(&infoheader.ImageSize, sizeof(unsigned int), 1, fOut);
        fwrite(&infoheader.xResolution, sizeof(int), 1, fOut);
        fwrite(&infoheader.yResolution, sizeof(int), 1, fOut);
        fwrite(&infoheader.Colors, sizeof(unsigned int), 1, fOut);
        fwrite(&infoheader.ImportantColors, sizeof(unsigned int), 1, fOut);

        // Write pixel data (B, G, R) and padding
        for (int row = 0; row < infoheader.Height; row++) {
            for (int col = 0; col < infoheader.Width; col++) {
                fwrite(&pixelBits[row][col].Blue, sizeof(char), 1, fOut);
                fwrite(&pixelBits[row][col].Green, sizeof(char), 1, fOut);
                fwrite(&pixelBits[row][col].Red, sizeof(char), 1, fOut);
            }
            for (int k = 0; k < padding; k++) {
                fwrite(&discard, sizeof(char), 1, fOut);
            }
        }
    }
}

/*
 * readHeaderInfo()
 *  Purpose:
 *      Read BMP header and info header from an open file.
 *
 *  Arguments:
 *      header     - pointer to HEADER struct to fill
 *      infoheader - pointer to INFOHEADER struct to fill
 *      fInp       - input FILE pointer opened in "rb" mode
 *
 *  Returns:
 *      Nothing; populates *header and *infoheader.
 */
void readHeaderInfo(struct HEADER *header,
                    struct INFOHEADER *infoheader,
                    FILE *fInp)
{
    fread(&header->Type, sizeof(unsigned short int), 1, fInp);
    fread(&header->Size, sizeof(unsigned int), 1, fInp);
    fread(&header->Reserved1, sizeof(unsigned short int), 1, fInp);
    fread(&header->Reserved2, sizeof(unsigned short int), 1, fInp);
    fread(&header->Offset, sizeof(char), 4, fInp);

    fread(&infoheader->Size, sizeof(unsigned int), 1, fInp);
    fread(&infoheader->Width, sizeof(int), 1, fInp);
    fread(&infoheader->Height, sizeof(int), 1, fInp);
    fread(&infoheader->Planes, sizeof(unsigned short int), 1, fInp);
    fread(&infoheader->Bits, sizeof(unsigned short int), 1, fInp);
    fread(&infoheader->Compression, sizeof(unsigned int), 1, fInp);
    fread(&infoheader->ImageSize, sizeof(unsigned int), 1, fInp);
    fread(&infoheader->xResolution, sizeof(int), 1, fInp);
    fread(&infoheader->yResolution, sizeof(int), 1, fInp);
    fread(&infoheader->Colors, sizeof(unsigned int), 1, fInp);
    fread(&infoheader->ImportantColors, sizeof(unsigned int), 1, fInp);
}

/* -------------------------------------------------------------------------- */
/*  IMAGE OPERATIONS: EDGE / NOISE                                            */
/* -------------------------------------------------------------------------- */

/*
 * edge()
 *  Purpose:
 *      Apply edge detection using MATRIX_EDGE as a 3x3 kernel.
 *      The result is written into tempPixelBits, leaving the original
 *      pixelBits unchanged.
 *
 *  Arguments:
 *      pixelBits     - original pixel data [Height][Width]
 *      tempPixelBits - destination pixel data [Height][Width]
 *      infoheader    - provides Width and Height
 *      header        - included for completeness (unused here)
 *
 *  Known Bug:
 *      There may be artifacts around the image borders/corners. The comments
 *      note that comparison with some references produced black images for a
 *      similar kernel; CU.bmp and USC.bmp show edges but corners might behave
 *      strangely.
 */
void edge(struct PIXEL **pixelBits,
          struct PIXEL **tempPixelBits,
          struct INFOHEADER infoheader,
          struct HEADER header)
{
    (void)header;  // header unused in current implementation

    int tempValue[3] = { 0, 0, 0 }; // [0] = Red, [1] = Green, [2] = Blue
    int tempCol;
    int tempRow;

    // Process only interior pixels (ignore the outer 1-pixel border)
    for (int row = 1; row < infoheader.Height - 1; row++) {
        for (int col = 1; col < infoheader.Width - 1; col++) {
            tempRow = row - 1;
            tempCol = col - 1;

            // Convolution with 3x3 kernel
            for (int iRow = 0; iRow < 3; iRow++) {
                for (int iCol = 0; iCol < 3; iCol++) {
                    tempValue[0] += pixelBits[tempRow][tempCol].Red   * MATRIX_EDGE[iRow][iCol];
                    tempValue[1] += pixelBits[tempRow][tempCol].Green * MATRIX_EDGE[iRow][iCol];
                    tempValue[2] += pixelBits[tempRow][tempCol].Blue  * MATRIX_EDGE[iRow][iCol];

                    tempCol++;
                }
                tempCol = col - 1;
                tempRow++;
            }

            tempPixelBits[row][col].Red   = (unsigned char)tempValue[0];
            tempPixelBits[row][col].Green = (unsigned char)tempValue[1];
            tempPixelBits[row][col].Blue  = (unsigned char)tempValue[2];

            // Reset accumulator for next pixel
            tempValue[0] = tempValue[1] = tempValue[2] = 0;
        }
    }
}

/*
 * noise()
 *  Purpose:
 *      Add Gaussian noise to each pixel. The user selects a standard
 *      deviation between 5 and 20.
 *
 *      For each channel:
 *          channel := channel + GaussianRV() * stdDev
 *
 *  Arguments:
 *      pixelBits  - pixel data [Height][Width], modified in-place
 *      infoheader - used for dimensions
 *
 *  Returns:
 *      Nothing; modifies pixelBits.
 */
void noise(struct PIXEL **pixelBits,
           struct INFOHEADER infoheader)
{
    char input[80];
    int intI;
    int size;

    // Ask user for noise standard deviation
    printf("Please input a number from 5-20 for the standard deviation of the noise.\n");
    printf("Only the first numbers will be read. If a letter is inputted all reading will stop.\n");

    scanf("%79s", input);
    size = (int)strspn(input, "0123456789");
    memset(&input[size], 0, (strlen(input) - size) * sizeof(char));
    intI = atoi(input);

    // Validate input range
    while (intI < 5 || intI > 20) {
        printf("Please input a number from 5-20 for the noise.\n");
        printf("Only the first numbers will be read. If a letter is inputted all reading will stop.\n");
        scanf("%79s", input);
        size = (int)strspn(input, "0123456789");
        memset(&input[size], 0, (strlen(input) - size) * sizeof(char));
        intI = atoi(input);
    }

    // Apply noise
    for (int r = 0; r < infoheader.Height; r++) {
        for (int c = 0; c < infoheader.Width; c++) {
            pixelBits[r][c].Red   = (unsigned char)(GaussianRV() * intI + pixelBits[r][c].Red);
            pixelBits[r][c].Green = (unsigned char)(GaussianRV() * intI + pixelBits[r][c].Green);
            pixelBits[r][c].Blue  = (unsigned char)(GaussianRV() * intI + pixelBits[r][c].Blue);
        }
    }
}

/* -------------------------------------------------------------------------- */
/*  main()                                                                    */
/* -------------------------------------------------------------------------- */

int main(int argc, char *argv[]) {
    // Program expects:
    //   ./p6 read  <input.bmp> <output.txt>
    //   ./p6 edge  <input.bmp>
    //   ./p6 noise <input.bmp>
    if (argc == 4 || argc == 3) {
        // Local variables
        char random[256];
        memset(random, 0, sizeof(random));

        struct HEADER header;
        struct HEADER *headerPtr = &header;

        struct INFOHEADER infoheader;
        struct INFOHEADER *infoheaderPtr = &infoheader;

        FILE *fInp  = NULL;
        FILE *fOut  = NULL;

        // Open input BMP file
        fInp = fopen(argv[2], "rb");
        if (fInp == NULL) {
            printf("Failed to open input file.\nTry again.\n");
            exit(0);
        }

        // Read BMP header and info header from file
        readHeaderInfo(headerPtr, infoheaderPtr, fInp);

        // BMP row padding: each row is padded to a multiple of 4 bytes
        int padding = infoheader.Width % 4;

        // Dummy variable used for discarding padding bytes
        int discard;

        // Allocate 2D arrays for temporary and original pixel data
        struct PIXEL **tempPixelBits = (struct PIXEL **)malloc(infoheader.Height * sizeof(struct PIXEL *));
        for (int i = 0; i < infoheader.Height; i++)
            tempPixelBits[i] = (struct PIXEL *)calloc(infoheader.Width, sizeof(struct PIXEL));

        struct PIXEL **pixelBits = (struct PIXEL **)malloc(infoheader.Height * sizeof(struct PIXEL *));
        for (int i = 0; i < infoheader.Height; i++)
            pixelBits[i] = (struct PIXEL *)calloc(infoheader.Width, sizeof(struct PIXEL));

        // Read pixel data from BMP file into pixelBits
        for (int height = 0; height < infoheader.Height; height++) {
            for (int col = 0; col < infoheader.Width; col++) {
                fread(&pixelBits[height][col].Blue, sizeof(unsigned char), 1, fInp);
                fread(&pixelBits[height][col].Green, sizeof(unsigned char), 1, fInp);
                fread(&pixelBits[height][col].Red, sizeof(unsigned char), 1, fInp);
            }
            // Skip padding bytes at end of each row
            for (int k = 0; k < padding; k++) {
                fread(&discard, sizeof(char), 1, fInp);
            }
        }

        fclose(fInp);

        /* -------------------- COMMAND: read -------------------- */

        if (strcmp(argv[1], "read") == 0 && argc == 4) {
            // ./p6 read input.bmp output.txt
            fOut = fopen(argv[3], "w");
            if (fOut == NULL) {
                printf("Failed to open output file.\nTry again.\n");
                exit(0);
            }

            write(pixelBits, header, infoheader, fOut, argv[2], 0);
            fclose(fOut);

        /* -------------------- COMMAND: edge -------------------- */

        } else if (strcmp(argv[1], "edge") == 0 && argc == 3) {
            // ./p6 edge input.bmp
            char newFileName[256];
            memset(newFileName, 0, sizeof(newFileName));

            // Replace ".bmp" with "-edge.bmp"
            strncpy(newFileName, argv[2], strlen(argv[2]) - 4);
            strcat(newFileName, "-edge.bmp");

            edge(pixelBits, tempPixelBits, infoheader, header);

            fOut = fopen(newFileName, "wb");
            if (fOut == NULL) {
                printf("Failed to open output file.\nTry again.\n");
                exit(0);
            }

            write(tempPixelBits, header, infoheader, fOut, newFileName, 1);
            fclose(fOut);

        /* -------------------- COMMAND: noise -------------------- */

        } else if (strcmp(argv[1], "noise") == 0 && argc == 3) {
            // ./p6 noise input.bmp
            char newFileName[256];
            memset(newFileName, 0, sizeof(newFileName));

            strncpy(newFileName, argv[2], strlen(argv[2]) - 4);
            strcat(newFileName, "-noise.bmp");

            noise(pixelBits, infoheader);

            fOut = fopen(newFileName, "wb");
            if (fOut == NULL) {
                printf("Failed to open output file.\nTry again.\n");
                exit(0);
            }

            write(pixelBits, header, infoheader, fOut, newFileName, 1);
            fclose(fOut);

        } else {
            // Invalid combination of command-line arguments
            printf("You did not run this program appropriately. Try again.\n");
        }

        // Free tempPixelBits
        for (int r = 0; r < infoheader.Height; r++) {
            free(tempPixelBits[r]);
        }
        free(tempPixelBits);

        // Free pixelBits
        for (int r = 0; r < infoheader.Height; r++) {
            free(pixelBits[r]);
        }
        free(pixelBits);

    } else {
        // Wrong argument count
        printf("You did not run this program appropriately. Try again.\n");
    }

    return 0;
}
