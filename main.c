/* main.c - the MANAGER: checks the command line, calls each stage, cleans up.
   Build (Linux/macOS/MSYS2):  cc -std=c99 -Wall -Wextra -o p3conv main.c ppm.c bmp.c
   Build (Visual Studio):      cl /W4 main.c ppm.c bmp.c /Fe:p3conv.exe
   Run:                        ./p3conv sample.ppm out.bmp                          */
#include <stdio.h>
#include <stdlib.h>
#include "ppm.h"
#include "bmp.h"

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s input.ppm output.bmp\n", argv[0]);
        return 1;
    }

    Image img = {0};
    int ok = read_ppm_file(argv[1], &img)      /* reader */
          && write_bmp(argv[2], &img);         /* writer: only runs if reading worked */

    if (ok)
        printf("wrote %s (%dx%d)\n", argv[2], img.width, img.height);

    free(img.pixels);   /* main frees, on every path; free(NULL) is safe */
    return ok ? 0 : 1;
}