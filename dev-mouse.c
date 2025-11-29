/* This Program Demonstrates Reading Bytes from a Mouse
   by Opening Device File 
*/

#include <stdio.h>
#include <stdlib.h>

#define MICE 2

const char *sFile[MICE] = {"/dev/psaux", "/dev/input/mice"};

void main(void)
{ int i, n, buf[30];
  char c;
  FILE *fpt;

  for (i=0; i<MICE; i++)
  { n = 0;
    fpt = fopen(sFile[i],"r");
    if (fpt == NULL)
    { printf("Cannot open input file \"%s\"\n", sFile[i]);
    }
    else
    {
      while (!feof(fpt))
      { c = fread(&buf[n], 4, 1, fpt);
        printf("Read %d bytes:  %d\n", c, buf[n++]);
      }
      fclose(fpt);
    }
  }
}

