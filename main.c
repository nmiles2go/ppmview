/* p3conv - step 1 skeleton. Build: cc -std=c99 -Wall -Wextra -o p3conv main.c */
#include <ctype.h>
#include <limits.h> 
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int width;
    int height;
    int maxval;            /* 1..65535 per the Netpbm spec */
    unsigned char *pixels; /* width*height*3 bytes, R,G,B order, scaled to 0..255 */
} Image;

/* TODO (step 2): read the next whitespace-separated token, skipping # comments.
   Return 1 on success, 0 at end of file. */
static int next_token(FILE *f, char *buf, size_t bufsize);
static int read_header(FILE *f, Image *image);
static int read_pixels(FILE *f, Image *image);
static void put_u32(FILE *f, uint32_t value);
static void put_u16(FILE *f, uint16_t value);


int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s input.ppm output.png\n", argv[0]);
        return 1;
    }
    
    FILE *in = fopen(argv[1], "r");
    if (!in) 
    { 
        perror(argv[1]); 
        return 1; 
    }

    /* Step 1 exercise: just print every token so you can see what the parser sees. */
    char tok[64];
    while (next_token(in, tok, sizeof tok))
    {
        printf("[%s]\n", tok);
    }

    fclose(in);
    return 0;
}


static int next_token(FILE *f, char *buf, size_t bufsize)
{
    int c;

    /* A. skip whitespace and # comments */
    for (;;) 
    {
        c = fgetc(f);
        if (c == EOF) return 0;            /* no token left */
        if (isspace(c)) continue;          /* skip spaces/newlines */
        if (c == '#') 
        {
            do 
            {
                c = fgetc(f);
            } 
            while (c != '\n' || c == EOF);

            continue;
        }
        break;                             /* c is the first char of a token */
    }

    /* B. copy the token into buf */
    size_t n = 0;
    while (c != EOF && !isspace(c)) 
    {
        if (n < bufsize - 1) buf[n++] = (char)c;
        c = fgetc(f);
    }
    buf[n] = '\0';                          /* end the C string */
    return 1;
}

/* Returns 1 and stores the number in *out on success, 0 if the token is not a number. */
static int parse_int(const char *s, int *out)
{
    int value = 0;
    if (s[0] == '\0') return 0;              /* empty string: not a number */
    
    for (int i = 0; s[i] != '\0'; i++) 
    {
        if (!isdigit((unsigned char)s[i])) return 0;   /* found a non-digit: reject */
        
        int digit_value = s[i] - '0';
        if(value * 10 + s[i]- '0' > INT_MAX)
        {
            return 0;
        }
        value = value * 10 + s[i] - '0' ;
    }
    *out = value;
    return 1;
}

static int read_header(FILE *f, Image *image)
{
    char tok[64];

    /* token 1: must be "P3" */
    if (!next_token(f, tok, sizeof tok) || strcmp(tok, "P3") != 0) {
        fprintf(stderr, "error: not a P3 file\n");
        return 0;
    }
    /* token 2: width */
    if (!next_token(f, tok, sizeof tok) || !parse_int(tok, &image->width)) {
        fprintf(stderr, "error: missing or invalid width\n");
        return 0;
    }
    /* token 3: height */
    if (!next_token(f, tok, sizeof tok) || !parse_int(tok, &image->height)) {
        fprintf(stderr, "error: missing or invalid height\n");
        return 0;
    }
    /* token 4: maxval */
    if (!next_token(f, tok, sizeof tok) || !parse_int(tok, &image->maxval)) {
        fprintf(stderr, "error: missing or invalid maxval\n");
        return 0;
    }

    /* ---- range checks ---- */
    
    if (image->maxval < 1 || image->maxval > 65535) 
    {
        fprintf(stderr, "error: maxval %d is out of range (1..65535)\n", image->maxval);
        return 0; 
    }

    if(image->height < 1 || image->height > 16384)
    {
        fprintf(stderr, "error: height %d is out of range (1..16384)\n", image->height);
        return 0;
    }

    if(image->width < 1 || image->width > 16384)
    {
        fprintf(stderr, "error: width %d is out of range (1..16384)\n", image->width);
        return 0;
    }


    return 1;   /* header is OK */
}

/* Allocates image->pixels. The CALLER (main) frees it, on success and on failure. */
static int read_pixels(FILE *f, Image *image)
{
    char tok[64];

    /* 1. make room: 3 bytes (R, G, B) per pixel */
    size_t count = (size_t)image->width * image->height * 3;
    image->pixels = malloc(count);

    if (!image->pixels) 
    {
        fprintf(stderr, "error: not enough memory for %dx%d image\n", image->width, image->height);
        return 0;
    }

    /* 2. read one colour value per loop pass */
    static const char *colour_names[3] = { "red", "green", "blue" };

    for (size_t i = 0; i < count; i++) 
    {
        int value;

        /* where are we? used only to make error messages helpful */
        size_t pixel = i / 3;                                  /* which pixel, counting from 0 */
        int x = (int)(pixel % (size_t)image->width);           /* column */
        int y = (int)(pixel / (size_t)image->width);           /* row    */
        const char *colour = colour_names[i % 3];              /* red, green or blue */

        /* 2a. get the next token; the file must not end early */
        if (!next_token(f, tok, sizeof tok)) 
        {
            fprintf(stderr, "error: file ended early at pixel (%d, %d), %s value: "
                            "expected %zu values, found %zu\n", x, y, colour, count, i);
            return 0;
        }

        /* 2b. text -> number */
        if (!parse_int(tok, &value)) 
        {
            fprintf(stderr, "error: pixel (%d, %d), %s value \"%s\" is not a number\n",
                    x, y, colour, tok);
            return 0;
        }

        /* 2c. range check (parse_int never gives negatives, so only the top is checked) */
        if (value > image->maxval) 
        {
            fprintf(stderr, "error: pixel (%d, %d), %s value %d is out of range (0..%d)\n",
                    x, y, colour, value, image->maxval);
            return 0;
        }

        /* 2d. scale 0..maxval -> 0..255 (rounded), 2e. store */
        image->pixels[i] = (unsigned char)((value * 255 + image->maxval / 2) / image->maxval);
    }
    return 1;
}

static void put_u32(FILE *f, uint32_t value)
{
    fputc(value % 256, f);   /* write the lowest byte       */
    value = value / 256;     /* slide right: drop that byte */

    fputc(value % 256, f);   /* write the (new) lowest byte */
    value = value / 256;     /* slide right again           */

    fputc(value % 256, f);
    value = value / 256;

    fputc(value % 256, f);   /* last byte                   */
}

static void put_u16(FILE *f, uint16_t value)
{
    fputc(value % 256, f);   /* write the lowest byte       */
    value = value / 256;     /* slide right: drop that byte */

    fputc(value % 256, f);   /* write the (new) lowest byte */
    
}