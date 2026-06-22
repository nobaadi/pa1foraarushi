#include "system_program.h"

// writes to the log file periodically to show the daemon is alive
static void daemon_work(const char *log_path)
{
    int i = 0;
    FILE *f;

    f = fopen(log_path, "a");
    if (f == NULL)
        return;

    fprintf(f, "dspawn started: pid=%d ppid=%d\n", getpid(), getppid());
    fclose(f);

    while (i < 10)
    {
        sleep(10);
        f = fopen(log_path, "a");
        if (f != NULL)
        {
            fprintf(f, "dspawn running: pid=%d count=%d\n", getpid(), i + 1);
            fclose(f);
        }
        i++;
    }
}

int main(void)
{
    // save the log path now before we chdir away later
    char log_path[PATH_MAX];
    if (getcwd(log_path, sizeof(log_path)) == NULL)
    {
        perror("getcwd failed");
        return 1;
    }
    strcat(log_path, "/dspawn.log");

    // first fork - parent exits immediately so the shell isnt blocked
    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork failed");
        return 1;
    }
    if (pid > 0)
        exit(0);

    // create a new session so the process detaches from the terminal
    if (setsid() < 0)
    {
        perror("setsid failed");
        exit(1);
    }

    // second fork so the daemon cant accidentally reacquire a terminal
    pid = fork();
    if (pid < 0)
    {
        perror("fork failed");
        exit(1);
    }
    if (pid > 0)
        exit(0);

    umask(0);
    chdir("/");

    // redirect io to /dev/null since theres no terminal anymore
    int null_fd = open("/dev/null", O_RDWR);
    if (null_fd >= 0)
    {
        dup2(null_fd, STDIN_FILENO);
        dup2(null_fd, STDOUT_FILENO);
        dup2(null_fd, STDERR_FILENO);
        close(null_fd);
    }

    daemon_work(log_path);
    return 0;
}
