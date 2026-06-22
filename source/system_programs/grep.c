#include "system_program.h"

// searches for a pattern in a file and prints lines that match
int execute(char **args)
{
    if (args[1] == NULL || args[2] == NULL)
    {
        printf("usage: grep <pattern> <file>\n");
        return 1;
    }

    FILE *f = fopen(args[2], "r");
    if (!f)
    {
        fprintf(stderr, "grep: %s: %s\n", args[2], strerror(errno));
        return 1;
    }

    char line[4096];
    int found = 0;
    while (fgets(line, sizeof(line), f) != NULL)
    {
        if (strstr(line, args[1]) != NULL)
        {
            printf("%s", line);
            found = 1;
        }
    }

    fclose(f);
    return found ? 0 : 1;
}

int main(int argc, char **args)
{
    return execute(args);
}
