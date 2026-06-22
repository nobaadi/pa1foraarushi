#include "shell.h"
#include "libs/rc_parser.h"
#include <signal.h>
#include <sys/stat.h>
#include <fcntl.h>

extern char **environ;

#define MAX_DAEMONS 32

// simple struct to keep track of daemons we've started
typedef struct
{
    pid_t pid;
    char name[64];
    int used;
} daemon_entry_t;

static daemon_entry_t daemon_table[MAX_DAEMONS];

static void print_help(void)
{
    printf("Builtins: cd help exit usage env setenv unsetenv daemon\n");
}

static void print_usage(const char *command)
{
    if (command == NULL)
    {
        printf("usage: usage <command>\n");
        return;
    }

    if (strcmp(command, "cd") == 0)
        printf("usage: cd <directory>\n");
    else if (strcmp(command, "help") == 0)
        printf("usage: help\n");
    else if (strcmp(command, "exit") == 0)
        printf("usage: exit\n");
    else if (strcmp(command, "usage") == 0)
        printf("usage: usage <command>\n");
    else if (strcmp(command, "env") == 0)
        printf("usage: env\n");
    else if (strcmp(command, "setenv") == 0)
        printf("usage: setenv KEY=VALUE\n");
    else if (strcmp(command, "unsetenv") == 0)
        printf("usage: unsetenv KEY\n");
    else if (strcmp(command, "daemon") == 0)
        printf("usage: daemon start <name> | daemon list | daemon stop <name|pid>\n");
    else
        printf("Unknown command: %s\n", command);
}

// search the daemon table by name
static int daemon_slot_by_name(const char *name)
{
    int i;
    for (i = 0; i < MAX_DAEMONS; i++)
    {
        if (daemon_table[i].used && strcmp(daemon_table[i].name, name) == 0)
            return i;
    }
    return -1;
}

// search the daemon table by pid
static int daemon_slot_by_pid(pid_t pid)
{
    int i;
    for (i = 0; i < MAX_DAEMONS; i++)
    {
        if (daemon_table[i].used && daemon_table[i].pid == pid)
            return i;
    }
    return -1;
}

// find a free slot in the daemon table
static int next_daemon_slot(void)
{
    int i;
    for (i = 0; i < MAX_DAEMONS; i++)
    {
        if (!daemon_table[i].used)
            return i;
    }
    return -1;
}

// check if a daemon is still running
static int daemon_is_running(pid_t pid)
{
    if (pid <= 0)
        return 0;
    return kill(pid, 0) == 0;
}

// reap any zombie children so they don't pile up
static void reap_finished_children(void)
{
    int status;
    pid_t done_pid;

    while ((done_pid = waitpid(-1, &status, WNOHANG)) > 0)
    {
        int slot = daemon_slot_by_pid(done_pid);
        if (slot >= 0)
            daemon_table[slot].used = 0;
    }
}

static int start_daemon(const char *name)
{
    pid_t pid;
    int slot;

    if (name == NULL || name[0] == '\0')
    {
        printf("usage: daemon start <name>\n");
        return 1;
    }

    if (daemon_slot_by_name(name) >= 0)
    {
        printf("daemon with name '%s' already exists\n", name);
        return 1;
    }

    slot = next_daemon_slot();
    if (slot < 0)
    {
        printf("daemon table is full\n");
        return 1;
    }

    pid = fork();
    if (pid < 0)
    {
        printf("daemon fork failed: %s\n", strerror(errno));
        return 1;
    }

    if (pid == 0)
    {
        // child becomes the daemon
        // detach from the terminal using setsid
        if (setsid() < 0)
            _exit(1);

        umask(0);
        chdir("/");

        // ignore sigint but still respond to sigterm
        signal(SIGTERM, SIG_DFL);
        signal(SIGINT, SIG_IGN);

        // redirect stdin/stdout/stderr to /dev/null
        int null_fd = open("/dev/null", O_RDWR);
        if (null_fd >= 0)
        {
            dup2(null_fd, STDIN_FILENO);
            dup2(null_fd, STDOUT_FILENO);
            dup2(null_fd, STDERR_FILENO);
            close(null_fd);
        }

        // daemon just sleeps forever
        while (1)
            sleep(60);
    }

    // parent records the daemon
    daemon_table[slot].pid = pid;
    daemon_table[slot].used = 1;
    snprintf(daemon_table[slot].name, sizeof(daemon_table[slot].name), "%s", name);
    printf("daemon started: name=%s pid=%d\n", daemon_table[slot].name, daemon_table[slot].pid);
    return 1;
}

static int stop_daemon(const char *target)
{
    int slot = -1;

    if (target == NULL)
    {
        printf("usage: daemon stop <name|pid>\n");
        return 1;
    }

    // try to find by name first, then by pid
    slot = daemon_slot_by_name(target);
    if (slot < 0)
    {
        int pid_value = atoi(target);
        if (pid_value > 0)
            slot = daemon_slot_by_pid((pid_t)pid_value);
    }

    if (slot < 0)
    {
        printf("daemon not found: %s\n", target);
        return 1;
    }

    if (kill(daemon_table[slot].pid, SIGTERM) != 0)
    {
        printf("daemon stop failed: %s\n", strerror(errno));
        return 1;
    }

    printf("daemon stop requested: name=%s pid=%d\n", daemon_table[slot].name, daemon_table[slot].pid);
    return 1;
}

static int list_daemons(void)
{
    int i;
    int count = 0;

    for (i = 0; i < MAX_DAEMONS; i++)
    {
        if (!daemon_table[i].used)
            continue;

        printf("name=%s pid=%d state=%s\n",
               daemon_table[i].name,
               daemon_table[i].pid,
               daemon_is_running(daemon_table[i].pid) ? "running" : "stopped");
        count++;
    }

    if (count == 0)
        printf("no tracked daemons\n");

    return 1;
}

static int handle_daemon_builtin(char **cmd, int argc)
{
    if (argc < 2)
    {
        printf("usage: daemon start <name> | daemon list | daemon stop <name|pid>\n");
        return 1;
    }

    if (strcmp(cmd[1], "start") == 0)
    {
        if (argc < 3)
        {
            printf("usage: daemon start <name>\n");
            return 1;
        }
        return start_daemon(cmd[2]);
    }

    if (strcmp(cmd[1], "list") == 0)
        return list_daemons();

    if (strcmp(cmd[1], "stop") == 0)
    {
        if (argc < 3)
        {
            printf("usage: daemon stop <name|pid>\n");
            return 1;
        }
        return stop_daemon(cmd[2]);
    }

    printf("usage: daemon start <name> | daemon list | daemon stop <name|pid>\n");
    return 1;
}

// handle builtin commands, return 2 to exit, 1 if handled, 0 if not a builtin
static int run_builtin(char **cmd, int argc)
{
    char *equal_sign;

    if (strcmp(cmd[0], "exit") == 0)
        return 2;

    if (strcmp(cmd[0], "help") == 0)
    {
        print_help();
        return 1;
    }

    if (strcmp(cmd[0], "usage") == 0)
    {
        if (argc < 2)
            print_usage(NULL);
        else
            print_usage(cmd[1]);
        return 1;
    }

    if (strcmp(cmd[0], "cd") == 0)
    {
        const char *target;

        // cd with no args goes home
        if (argc < 2)
        {
            target = getenv("HOME");
            if (target == NULL)
                target = ".";
        }
        else
        {
            target = cmd[1];
        }

        if (chdir(target) != 0)
            printf("cd: %s\n", strerror(errno));
        return 1;
    }

    if (strcmp(cmd[0], "env") == 0)
    {
        int i = 0;
        while (environ[i] != NULL)
        {
            printf("%s\n", environ[i]);
            i++;
        }
        return 1;
    }

    if (strcmp(cmd[0], "setenv") == 0)
    {
        if (argc != 2)
        {
            printf("usage: setenv KEY=VALUE\n");
            return 1;
        }

        equal_sign = strchr(cmd[1], '=');
        if (equal_sign == NULL)
        {
            printf("usage: setenv KEY=VALUE\n");
            return 1;
        }

        // split on the = to get key and value
        *equal_sign = '\0';
        if (cmd[1][0] == '\0')
        {
            printf("usage: setenv KEY=VALUE\n");
            return 1;
        }

        if (setenv(cmd[1], equal_sign + 1, 1) != 0)
            printf("setenv: %s\n", strerror(errno));
        return 1;
    }

    if (strcmp(cmd[0], "unsetenv") == 0)
    {
        if (argc != 2)
        {
            printf("usage: unsetenv KEY\n");
            return 1;
        }

        if (unsetenv(cmd[1]) != 0)
            printf("unsetenv: %s\n", strerror(errno));
        return 1;
    }

    if (strcmp(cmd[0], "daemon") == 0)
        return handle_daemon_builtin(cmd, argc);

    return 0;
}

// fork and exec the command from bin/, fall back to PATH if not found there
static void run_external_command(char **cmd, const char *shell_root)
{
    char bin_path[PATH_MAX];

    snprintf(bin_path, sizeof(bin_path), "%s/bin/%s", shell_root, cmd[0]);
    execv(bin_path, cmd);

    // if that didnt work try the system PATH
    execvp(cmd[0], cmd);

    printf("Command %s not found\n", cmd[0]);
    exit(127);
}

// split a line into tokens and store them in cmd, return argc
static int tokenize_line(char *line, char **cmd)
{
    char *token;
    int argc = 0;

    token = strtok(line, " \t");
    while (token != NULL && argc < MAX_ARGS - 1)
    {
        cmd[argc++] = token;
        token = strtok(NULL, " \t");
    }
    cmd[argc] = NULL;

    return argc;
}

// run a command, fork for external ones
static int execute_command(char **cmd, int argc, const char *shell_root)
{
    int builtin_status;
    pid_t pid;
    int child_status;

    builtin_status = run_builtin(cmd, argc);
    if (builtin_status != 0)
        return builtin_status;

    pid = fork();
    if (pid < 0)
    {
        printf("fork failed: %s\n", strerror(errno));
        return 0;
    }

    if (pid == 0)
        run_external_command(cmd, shell_root);

    if (waitpid(pid, &child_status, 0) < 0)
        printf("waitpid failed: %s\n", strerror(errno));

    return 0;
}

// load and run the .cseshellrc file at startup
static void load_rc_file(const char *shell_root)
{
    char rc_path[PATH_MAX];
    FILE *rc_file;
    char line[MAX_LINE];

    snprintf(rc_path, sizeof(rc_path), "%s/.cseshellrc", shell_root);
    rc_file = fopen(rc_path, "r");
    if (rc_file == NULL)
    {
        // its fine if there is no rc file
        if (errno != ENOENT)
            printf("failed to read .cseshellrc: %s\n", strerror(errno));
        return;
    }

    while (fgets(line, sizeof(line), rc_file) != NULL)
    {
        const char *value = NULL;
        rc_line_type_t line_type;

        line[strcspn(line, "\n")] = '\0';
        line_type = classify_rc_line(line, &value);

        if (line_type == RC_LINE_EMPTY)
            continue;

        if (line_type == RC_LINE_PATH)
        {
            if (setenv("PATH", value, 1) != 0)
                printf("setenv PATH failed: %s\n", strerror(errno));
            continue;
        }

        if (line_type == RC_LINE_COMMAND)
        {
            int argc;
            char *cmd[MAX_ARGS];

            argc = tokenize_line((char *)value, cmd);
            if (argc == 0)
                continue;

            // dont let the rc file exit the shell
            if (strcmp(cmd[0], "exit") == 0)
                continue;

            (void)execute_command(cmd, argc, shell_root);
        }
    }

    fclose(rc_file);
}

int main(void)
{
    char *cmd[MAX_ARGS];
    char shell_root[PATH_MAX];

    // save the directory we started in so we can find bin/
    if (getcwd(shell_root, sizeof(shell_root)) == NULL)
    {
        printf("startup path error: %s\n", strerror(errno));
        exit(1);
    }

    load_rc_file(shell_root);

    while (1)
    {
        int argc;
        int run_status;

        // clean up any zombie daemon children before prompting
        reap_finished_children();

        type_prompt();
        argc = read_command(cmd);

        // EOF (ctrl+d)
        if (argc < 0)
        {
            printf("\n");
            break;
        }

        // empty line, just prompt again
        if (argc == 0)
            continue;

        run_status = execute_command(cmd, argc, shell_root);
        if (run_status == 2)
            break;
    }

    exit(0);
}
