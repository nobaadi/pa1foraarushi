#include "system_program.h"

// prints the contents of a file to stdout
int execute(char **args)
{
    if (args[1] == NULL)
    {
        printf("usage: cat <file>\n");
        return 1;
    }

    FILE *f = fopen(args[1], "r");
    if (!f)
    {
        fprintf(stderr, "cat: %s: %s\n", args[1], strerror(errno));
        return 1;
    }

    int c;
    while ((c = fgetc(f)) != EOF)
        putchar(c);

    fclose(f);
    return 0;
}

int main(int argc, char **args)
{
    return execute(args);
}
