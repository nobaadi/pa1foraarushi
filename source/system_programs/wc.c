#include "system_program.h"

// counts lines words and chars in a file, prints them out like unix wc
int execute(char **args)
{
    if (args[1] == NULL)
    {
        printf("usage: wc <file>\n");
        return 1;
    }

    FILE *f = fopen(args[1], "r");
    if (!f)
    {
        fprintf(stderr, "wc: %s: %s\n", args[1], strerror(errno));
        return 1;
    }

    long lines = 0, words = 0, chars = 0;
    int in_word = 0;
    int c;

    while ((c = fgetc(f)) != EOF)
    {
        chars++;
        if (c == '\n')
            lines++;
        // track when we enter/exit a word
        if (isspace(c))
            in_word = 0;
        else if (!in_word)
        {
            in_word = 1;
            words++;
        }
    }

    fclose(f);
    printf("%ld %ld %ld %s\n", lines, words, chars, args[1]);
    return 0;
}

int main(int argc, char **args)
{
    return execute(args);
}
