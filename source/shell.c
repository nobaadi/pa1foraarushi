#include "shell.h"

// reads a line from stdin and splits it into tokens stored in cmd
// returns number of args, or -1 on EOF
int read_command(char **cmd)
{
    static char line[MAX_LINE];
    char *token;
    int argc = 0;

    if (fgets(line, sizeof(line), stdin) == NULL)
        return -1;

    line[strcspn(line, "\n")] = '\0';

    token = strtok(line, " \t");
    while (token != NULL && argc < MAX_ARGS - 1)
    {
        cmd[argc++] = token;
        token = strtok(NULL, " \t");
    }
    cmd[argc] = NULL;

    return argc;
}

void type_prompt()
{
    printf("$$ ");
    fflush(stdout);
}
