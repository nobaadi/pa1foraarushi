// helper to classify lines in the .cseshellrc file
// used by main to figure out if a line is a PATH= setting, a command, or blank

#include "libs/rc_parser.h"

#include <ctype.h>
#include <string.h>

rc_line_type_t classify_rc_line(const char *line, const char **value)
{
    const char *p;

    if (value == NULL)
    {
        return RC_LINE_EMPTY;
    }

    *value = NULL;

    if (line == NULL)
    {
        return RC_LINE_EMPTY;
    }

    p = line;
    while (*p != '\0' && isspace((unsigned char)*p))
    {
        p++;
    }

    if (*p == '\0')
    {
        return RC_LINE_EMPTY;
    }

    if (strncmp(p, "PATH=", 5) == 0)
    {
        *value = p + 5;
        return RC_LINE_PATH;
    }

    *value = p;
    return RC_LINE_COMMAND;
}
