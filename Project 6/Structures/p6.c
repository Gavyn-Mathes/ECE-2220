/*
    Gavyn Mathes
    Date: 4/11/2023
    The purpose of this program is to be able to read, manipulate, and alter data of a bitmap.
    Assumptions: Not to be repeated in a loop.
    Known Bugs: See comment in Edge
*/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

// HEADER is a struct with 14 Bytes
// Type - (unsigned short int) that tells the program what file type it is
// Size - (unsigned int) the amount of bytes in the file
// Reserved1, Reserved2 - (unsigned short int) Junk not needed for this project
// Offset - (unsigned int) the amount of bytes you need to add to actually see the data in the file
struct HEADER { 
    unsigned short int Type;                    /* Magic identifier */
    unsigned int Size;                          /* File size in bytes */
    unsigned short int Reserved1;               /* Junk???  */
    unsigned short int Reserved2;               /* Junk???  */
    unsigned int Offset;                        /* Offset to data in Bytes */
};                                              /* -- 14 Bytes -- */

// INFOHEADER is a struct with 40 bytes
// Size - (unsigned int) the size of Infoheader
// Width - (int) width of the image (columns)
// Height - (int) the height of the image (rows)
// Planes - (unsigned short int) number of color planes
// Bits - (unsigned int) bits per pixel
// Compression - (unsigned int) compression types
// ImageSize - (unsigned int) image size in bytes
// xResolution yResolution - (int) pixels per meter
// Colors - (unsigned int) number of colors
// ImportantColors - (unsigned int) Important colors
struct INFOHEADER {
    unsigned int Size;                          /* Header size in bytes */
    int Width, Height;                          /* Width / Height of image */
    unsigned short int Planes;                  /* Number of color planes */
    unsigned short int Bits;                    /* Bits per pixel */
    unsigned int Compression;                   /* Compression type */
    unsigned int ImageSize;                     /* Image size in bytes */
    int xResolution, yResolution;               /* Pixels per meter */
    unsigned int Colors;                        /* Number of colors */
    unsigned int ImportantColors;               /* Important colors */
};                                              /* -- 40 Bytes -- */

// PIXEL is a struct with 3 bytes
// Red - (unsigned char) red
// Green - (unsigned char) green
// Blue - (unsigned char) blue
struct PIXEL {
    unsigned char Red, Green, Blue;
};

// MARTIX_EDGE
// Could have used define however allows you to easily change
// how you want to do edge detection 
const static char MATRIX_EDGE[3][3] = {
    {  0x00,  0xFF,  0x00 }, //  0 -1  0
    {  0xFF,  0x04,  0xFF }, // -1  4 -1
    {  0x00,  0xFF,  0x00 }  //  0 -1  0
};

//  Arguments:  double min, double max
//  Return:     double x
//  Purpose:    returns a value in the gaussian curve
double UniformRV(double min, double max) {
    double x;
    x = (double)rand()/((double)(RAND_MAX)+1.0);
    if (max > min) {
        x *= max - min;
        x += min;
    }
    return x;
}

//  Arguments:  None
//  Return:     double g
//  Purpose:    returns a number in the Box Muller transformation
double GaussianRV(void) {
    double u1, u2, g;
    u1 = UniformRV(0, 1);
    u2 = UniformRV(0, 1);
    g = cos(8.0*atan(1.0)*u2)*sqrt(-2.0*log(u1));
    return g; 
}

//  Arguments:  struct PIXEL** pixelBits (the array you want to write to a file)
//              struct HEADER header (the header to print to a file)
//              struct INFOHEADER infoheader (the infoheader to print to a file)
//              FILE* fOut (the file you want to print to)
//              char* name (the name of the file)
//              int binary (if 1 print as a binary file. if 0 print as a text file)
//  Return:     None, but does create data in the written file
//  Purpose:    Write information to a file
void write(struct PIXEL** pixelBits, struct HEADER header, struct INFOHEADER infoheader, FILE* fOut, char* name, int binary) {
    int padding = infoheader.Width%4;
    char discard = 0x00;
    if (binary == 0) {
        // writes out the name of the file then all the info within the header and infoheader
        fprintf(fOut, "\"%s\"\n", name);
        fprintf(fOut, "Header.Type = %c\n", header.Type & 0x00FF); // prints the least significant byte of header
        fprintf(fOut, "Header.Type = %c\n", (header.Type & 0xFF00)>>8); // prints most significant byte of header
        fprintf(fOut, "Header.Size %i\n", header.Size);
        fprintf(fOut, "Header.Offset %i\n", header.Offset);
        fprintf(fOut, "InfoHeader.Size = %i\n", infoheader.Size);
        fprintf(fOut, "InfoHeader.Width = %i\n", infoheader.Width);
        fprintf(fOut, "InfoHeader.Height = %i\n", infoheader.Height);
        fprintf(fOut, "InfoHeader.Planes = %i\n", infoheader.Planes);
        fprintf(fOut, "InfoHeader.Bits = %i\n", infoheader.Bits);
        fprintf(fOut, "InfoHeader.Compression = %i\n", infoheader.Compression);
        fprintf(fOut, "InfoHeader.ImageSize = %i\n", infoheader.ImageSize);
        fprintf(fOut, "InfoHeader.xResolution = %i\n", infoheader.xResolution);
        fprintf(fOut, "InfoHeader.yResolution = %i\n", infoheader.yResolution);
        fprintf(fOut, "InfoHeader.Colors = %i\n", infoheader.Colors);
        fprintf(fOut, "InfoHeader.ImportantColors = %i\n", infoheader.ImportantColors);
        
        // read in Bytes
        int i = 0;
        int size = sizeof(header.Type);
        int cursor = 0;
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (header.Type & (0x00FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(header.Size);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (header.Size & 0x000000FF << cursor) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(header.Reserved1);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (header.Reserved1 & (0x00FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(header.Reserved2);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (header.Reserved2 & (0x00FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(header.Offset);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (header.Offset & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(infoheader.Size);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (infoheader.Size & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(infoheader.Width);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (infoheader.Width & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(infoheader.Height);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (infoheader.Height & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(infoheader.Planes);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (infoheader.Planes & 0x00FF << cursor) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(infoheader.Bits);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (infoheader.Bits & 0x00FF << cursor) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(infoheader.Compression);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (infoheader.Compression & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(infoheader.ImageSize);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (infoheader.ImageSize & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(infoheader.xResolution);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (infoheader.xResolution & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(infoheader.yResolution);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (infoheader.yResolution & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(infoheader.Colors);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (infoheader.Colors & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        size += sizeof(infoheader.ImportantColors);
        for (; i < size; i++) {
            fprintf(fOut, "Byte[%i] = %.3i\n", i, (infoheader.ImportantColors & (0x000000FF << cursor)) >> cursor);
            cursor += 8;
        }
        cursor = 0;

        // print pixels and padding
        for (int i = 0; i < infoheader.Height; i++) {
            for (int j = 0; j < infoheader.Width; j++) {
                fprintf(fOut, "RGB[%i][%i] = %.3i.%.3i.%.3i\n", i, j, (pixelBits)[i][j].Red, (pixelBits)[i][j].Green, (pixelBits)[i][j].Blue);
            }
            fprintf(fOut, "Padding[%i] = ", i);
            for (int k = 0; k < padding; k++) {
                fprintf(fOut, "%.3i ", 0);
            }
            fprintf(fOut, "\n");
        }
    } else if (binary == 1) {
        // write all the bytes to a binary file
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
        for (int row = 0; row < infoheader.Height; row++) {
            for (int col = 0; col < infoheader.Width; col++) {
                fwrite(&(pixelBits)[row][col].Blue, sizeof(char), 1, fOut);
                fwrite(&(pixelBits)[row][col].Green, sizeof(char), 1, fOut);
                fwrite(&(pixelBits)[row][col].Red, sizeof(char), 1, fOut);
            }
            for (int k = 0; k < padding; k++) {
                fwrite(&discard, sizeof(char), 1, fOut);
            }
        }
    }
}

//  Arguments:  struct HEADER* header (the header to read info from)
//              struct INFOHEADER* infoheader (the infoheader to read info from)
//              FILE* fInp (input file that those two structs gather their data from)
//  Return:     None, but allows header and infoheader to change to be read later
//  Purpose:    read in the header info from input file
void readHeaderInfo(struct HEADER* header, struct INFOHEADER* infoheader, FILE* fInp) {
    // read in everything to specific addresses
    fread(&(*header).Type, sizeof(unsigned short int), 1, fInp);
    fread(&(*header).Size, sizeof(unsigned int), 1, fInp);
    fread(&(*header).Reserved1, sizeof(unsigned short int), 1, fInp);
    fread(&(*header).Reserved2, sizeof(unsigned short int), 1, fInp);
    fread(&(*header).Offset, sizeof(char), 4, fInp);
    fread(&(*infoheader).Size, sizeof(unsigned int), 1, fInp);
    fread(&(*infoheader).Width, sizeof(int), 1, fInp);
    fread(&(*infoheader).Height, sizeof(int), 1, fInp);
    fread(&(*infoheader).Planes, sizeof(unsigned short int), 1, fInp);
    fread(&(*infoheader).Bits, sizeof(unsigned short int), 1, fInp);
    fread(&(*infoheader).Compression, sizeof(unsigned int), 1, fInp);
    fread(&(*infoheader).ImageSize, sizeof(unsigned int), 1, fInp);
    fread(&(*infoheader).xResolution, sizeof(int), 1, fInp);
    fread(&(*infoheader).yResolution, sizeof(int), 1, fInp);
    fread(&(*infoheader).Colors, sizeof(unsigned int), 1, fInp);
    fread(&(*infoheader).ImportantColors, sizeof(unsigned int), 1, fInp);
}

//  Arguments:  struct PIXEL** pixelBits (the bits that you want to alter)
//              struct PIXEL** tempPixelBits (the bits you altered)
//              struct INFOHEADER infoheader (the data that allows you to know how pixels are in the image)
//  Return:     None, but does alter tempPixelBits to be the new image
//  Purpose:    Uses edge detection on pixelBits and stores it in tempPixelBits
void edge(struct PIXEL** pixelBits, struct PIXEL** tempPixelBits, struct INFOHEADER infoheader, struct HEADER header) {
    int tempValue[3] = {0,0,0}; // tempValue[0] = Red tempValue[1] = Green tempValue[2] = Blue
    int tempCol;
    int tempRow;

    // edits all the pixels for edge detection
    // a known bug may be here. I couldn't figure out if it was or not because I didn't know what the final images look like.
    // I also don't know if there is a bug here because i looked online for edge detection with the specific convolution matrix
    // and it would just create a black screen
    // so I don't know what the final image looks like but for the CU.bmp and USC.bmp it for sure creates edges just the corners
    // may bug it out.
    for (int row = 1; row < infoheader.Height-1; row++) {
        for (int col = 1; col < infoheader.Width-1; col++) {
            tempRow = row - 1; 
            tempCol = col - 1; 

            for (int iRow = 0; iRow < 3; iRow++) {
                for (int iCol = 0; iCol < 3; iCol++) {
                    tempValue[0] = ((pixelBits)[tempRow][tempCol].Red * MATRIX_EDGE[iRow][iCol]) + tempValue[0];
                    tempValue[1] = ((pixelBits)[tempRow][tempCol].Green * MATRIX_EDGE[iRow][iCol]) + tempValue[1];
                    tempValue[2] = ((pixelBits)[tempRow][tempCol].Blue * MATRIX_EDGE[iRow][iCol]) + tempValue[2];
    
                    tempCol++;
                }
                tempCol = col - 1;
                tempRow++; 
            }
            (tempPixelBits)[row][col].Red = tempValue[0];
            (tempPixelBits)[row][col].Green = tempValue[1];
            (tempPixelBits)[row][col].Blue = tempValue[2];
            tempValue[0] = 0;
            tempValue[1] = 0;
            tempValue[2] = 0;
        }
    }
}

//  Arguments:  struct PIXEL** pixelBits(the bits that you want to alter)
//              struct INFOHEADER infoheader (the data that allows you to know how pixels are in the image)
//  Return:     None, but does alter pixelBits to be a new image
//  Purpose:    Uses box muller transformation to create a new file
void noise(struct PIXEL** pixelBits, struct INFOHEADER infoheader) {
    char input[80];
    int intI;
    int size;
    // ask for noise value
    printf("Please input a number from 5-20 for the standard deviation of the noise.\nOnly the first numbers will be read. If a letter is inputted all reading will stop.\n");
    scanf("%s", input);
    size = strspn(input, "0123456789");
    memset(&input[size], 0, (strlen(input)-size)*sizeof(char));
    intI = atoi(input);
    // validates input
    while (intI < 5 || intI > 20) {
        printf("Please input a number from 5-20 for the noise.\nOnly the first numbers will be read. If a letter is inputted all reading will stop.\n");
        scanf("%s", input);
        size = strspn(input, "0123456789");
        memset(&input[size], 0, (strlen(input)-size)*sizeof(char));
        intI = atoi(input);
    }
    // alters pixels
    for (int r = 0; r < infoheader.Height; r++) {
        for (int c = 0; c < infoheader.Width; c++) {
            (pixelBits)[r][c].Red = GaussianRV()*intI+ (pixelBits)[r][c].Red;
            (pixelBits)[r][c].Green = GaussianRV()*intI+ (pixelBits)[r][c].Green;
            (pixelBits)[r][c].Blue = GaussianRV()*intI+ (pixelBits)[r][c].Blue;
        }
    }
}

int main(int argc, char* argv[]) {
    // checks to make sure it actually can be ran
    if (argc == 4 || argc == 3) {
        // create variables you will need
        char random[256];
        memset(&random, 0, 256);
        struct HEADER header;
        struct HEADER *headerPtr = &header;
        struct INFOHEADER infoheader;
        struct INFOHEADER *infoheaderPtr = &infoheader;
        FILE *fInp;
        FILE *fOut;
        // open file
        fInp = fopen(argv[2], "rb");
        // if fails to open will exit
        if (fInp == 0x0) {
            printf("Failed to open input file.\nTry again.\n");
            exit(0);
        }

        // read in the info
        readHeaderInfo(headerPtr, infoheaderPtr, fInp);
        // padding is needed because bitmaps dislike images that are not in fours
        int padding = infoheader.Width%4;
        // discard is where we are discarding the extra padding
        int discard;

        // allocate memory for tempPixelBits
        struct PIXEL **tempPixelBits = (struct PIXEL **)malloc(infoheader.Height*sizeof(struct PIXEL *));
        for (int i = 0; i < infoheader.Height; i++)
            tempPixelBits[i] = (struct PIXEL*)calloc(infoheader.Width, sizeof(struct PIXEL));

        // allocate memory for pixelBits
        struct PIXEL **pixelBits = (struct PIXEL**)malloc(infoheader.Height*sizeof(struct PIXEL*));
        for (int i = 0; i < infoheader.Height; i++)
            pixelBits[i] = (struct PIXEL*)calloc(infoheader.Width, sizeof(struct PIXEL));

        // read in pixelBits
        for (int height = 0; height < infoheader.Height; height++) {
            for (int j = 0; j < infoheader.Width; j++) {
                fread(&pixelBits[height][j].Blue, sizeof(unsigned char), 1, fInp);
                fread(&pixelBits[height][j].Green, sizeof(unsigned char), 1, fInp);
                fread(&pixelBits[height][j].Red, sizeof(unsigned char), 1, fInp);
            }
            for (int k = 0; k < padding; k++) {
                fread(&discard, sizeof(char), 1, fInp);
            }
        }
        // close file
        fclose(fInp);

        if (strcmp(argv[1], "read") == 0 && argc == 4) { // if form of .\p6.exe read (BMP file) (txt file)
            // open file
            fOut = fopen(argv[3], "w");
            // if failed to open
            if (fOut == 0x0) {
                printf("Failed to open output file.\nTry again.\n");
                exit(0);
            }
            // write to file
            write(pixelBits, header, infoheader, fOut, argv[2], 0);
            // close file
            fclose(fOut);
        } else if (strcmp(argv[1], "edge") == 0 && argc == 3) { // if form of .\p6.exe edge (BMP file)
            // create an edge file name
            char newFileName[256];
            memset(newFileName, 0, 256*sizeof(char));
            strncpy(newFileName, argv[2], strlen(argv[2])-4);
            strcat(newFileName, "-edge.bmp");
                
            // do edge detection
            edge(pixelBits, tempPixelBits, infoheader, header);
            
            // open file
            fOut = fopen(newFileName, "wb");
            // if failed
            if (fOut == 0x0) {
                printf("Failed to open output file.\nTry again.\n");
                exit(0);
            }
            // write to file
            write(tempPixelBits, header, infoheader, fOut, newFileName, 1);
            // close file
            fclose(fOut);

        } else if (strcmp(argv[1], "noise") == 0 && argc == 3) { // if form of .\p6.exe noise (BMP file)
            // create a noise file name
            char newFileName[256];
            memset(newFileName, 0, 256*sizeof(char));
            strncpy(newFileName, argv[2], strlen(argv[2])-4);
            strcat(newFileName, "-noise.bmp");
            // generate noise
            noise(pixelBits, infoheader);

            // open file
            fOut = fopen(newFileName, "wb");
            // if file failed to open 
            if (fOut == 0x0) {
                printf("Failed to open output file.\nTry again.\n");
                exit(0);
            }
            // write to file
            write(pixelBits, header, infoheader, fOut, newFileName, 1);
            // close file
            fclose(fOut);

        } else { // if incorrect inputs
            printf("You did not run this program appropriately. Try again.\n");
        }
        // free tempPixelBits
        for (int r = 0; r < infoheader.Height; r++) {
            free(tempPixelBits[r]);
        }
        free(tempPixelBits);
        // free pixelBits
        for (int r = 0; r < infoheader.Height; r++) {
            free(pixelBits[r]);
        }
        free(pixelBits);
    } else { // if incorrect inputs
        printf("You did not run this program appropriately. Try again.\n");
    }
    return 0;
}