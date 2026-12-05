/* p3conv - step 1 skeleton. Build: cc -std=c99 -Wall -Wextra -o p3conv main.c */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h> 

typedef struct {
    int width;
    int height;
    int maxval;            /* 1..65535 per the Netpbm spec */
    unsigned char *pixels; /* width*height*3 bytes, R,G,B order, scaled to 0..255 */
} Image;

/* TODO (step 2): read the next whitespace-separated token, skipping # comments.
   Return 1 on success, 0 at end of file. */
static int next_token(FILE *f, char *buf, size_t bufsize);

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