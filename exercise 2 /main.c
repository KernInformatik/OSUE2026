#include <assert.h>
#include <complex.h>
#include <err.h>
#include <errno.h>
#include <error.h>
#include <limits.h>
#include <math.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

volatile sig_atomic_t quit = 0;
char *program;
void handler(int signo, siginfo_t *info, void *context)
{
    struct sigaction oldact;

    if (sigaction(SIGSEGV, NULL, &oldact) == -1 || sigaction(SIGTERM, NULL, &oldact) == -1 ||
        sigaction(SIGINT, NULL, &oldact) == -1 || sigaction(SIGCHLD, NULL, &oldact) == -1)
    {
        exit(EXIT_FAILURE);
    }
    quit = 1;
}

void initSignal()
{
    // Signals
    struct sigaction act = {0};
    act.sa_flags = SA_SIGINFO;
    act.sa_sigaction = &handler;
    if (sigaction(SIGSEGV, &act, NULL) == -1)
    {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }
    if (sigaction(SIGINT, &act, NULL) == -1)
    {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }
    if (sigaction(SIGTERM, &act, NULL) == -1)
    {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }
    if (sigaction(SIGCHLD, &act, NULL) == -1)
    {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }
    // raise(SIGSEGV);
    // raise(SIGINT);
    // raise(SIGCHLD);
    // raise(SIGTERM);
}
typedef struct arguments
{
    float goal_x;
    float goal_y;
    float distance;
    float min_x;
    float max_x;
    float min_y;
    float max_y;
} args;

int quadtrant(float x, float y, float mid_x, float mid_y)
{
    return (x >= mid_x && y <= mid_y)
               ? 0
               : ((x <= mid_x && y <= mid_y)
                      ? 1
                      : ((x <= mid_x && y >= mid_y) ? 2 : ((x >= mid_x && y >= mid_y) ? 3 : -1)));
}

static inline float stringToFloat(char *s)
{
    if (s == NULL)
    {
        perror("strtof");
        fprintf(stderr, "%s", strerror(errno));
        exit(EXIT_FAILURE);
    }
    errno = 0;
    float rv = 0.0;
    char *end;
    rv = strtof(s, &end);
    if (errno != 0 || *end != '\0' || end == s)
    {
        perror("strtof");
        fprintf(stderr, "%s", strerror(errno));
        exit(EXIT_FAILURE);
    }
    return rv;
}
static inline void parseCordinates(char *s, float *x, float *y)
{
    if (s == NULL)
    {
        // perror("strtof");
        fprintf(stderr, "%s", strerror(errno));
        exit(EXIT_FAILURE);
    }

    char *end_x, *end_y;

    errno = 0;
    int x_local = strtof(s, &end_x);
    if (errno != 0 || end_x == s || *end_x != ',')
    {
        error(EXIT_FAILURE, 0, "Error occured! strtof x\n");
    }
    *x = x_local;

    int y_local = strtof(end_x + 1, &end_y);

    if (errno != 0 || end_y == end_x || *end_y != '\0')
    {
        // perror("strtol");
        //  fprintf(stderr, "%s", strerror(errno));
        error(EXIT_FAILURE, 0, "Error occured! strtof y\n");
    }
    *y = y_local;
}

static inline void parseValues(char *s, args *arg)
{
    parseCordinates(s, &arg->goal_x, &arg->goal_y);
}

static inline void parseArgs(int argc, char **argv, args *arguments)
{
    if (argc != 7)
    {
        exit(EXIT_FAILURE);
    }
    parseValues(argv[1], arguments);
    arguments->distance = stringToFloat(argv[2]);
    arguments->min_x = (int)stringToFloat(argv[3]);
    arguments->max_x = (int)stringToFloat(argv[4]);
    arguments->min_y = (int)stringToFloat(argv[5]);
    arguments->max_y = (int)stringToFloat(argv[6]);

    // Debug
    // printf("#### BEGIN ####\nParsed args struct:\n%f\n%f\n%f\n%f\n%f\n%f\n%f\n#### END ####\n", arguments->goal_x,
    //       arguments->goal_y, arguments->distance, arguments->min_x, arguments->max_x, arguments->min_y,
    //      arguments->max_y);
}

static inline int startChildren(float values[], int i, char *goal, char *distance, int to[4], int from[4],
                                pid_t children[4])
{
    int pipe1[2], pipe2[2];
    if ((pipe(pipe1) == -1) || (pipe(pipe2) == -1))
    {
        //  perror("pipe\n");
        return -1;
    }
    fflush(stdout);
    pid_t child = fork();

    to[i] = pipe1[1];
    from[i] = pipe2[0];
    children[i] = child;

    if (child == -1)
    {
        return -1;
    }
    if (child == 0) // what the child should do
    {
        fprintf(stderr, "Child PID is %jd\n", (long)getpid());
        // redirect stdin and stdout

        // stdin
        close(pipe1[1]);
        dup2(pipe1[0], STDIN_FILENO);
        close(pipe1[0]);

        // stdoutls
        close(pipe2[0]);
        dup2(pipe2[1], STDOUT_FILENO);
        close(pipe2[1]);

        char s[4][128];
        for (int k = 0; k < 4; ++k)
        {
            snprintf(s[k], sizeof(s[k]), "%d", (int)values[k]);
        }

        for (int k = 0; k < i; ++k)
        {
            close(to[k]);
            close(from[k]);
        }

        execlp(program, program, goal, distance, s[0], s[1], s[2], s[3], (char *)NULL);
        exit(EXIT_FAILURE);
    }
    else // parent
    {
        // close the shit I opened
        close(pipe1[0]);
        close(pipe2[1]);
        // do
        // {
        //     w = waitpid(child, &wstatus, WUNTRACED | WCONTINUED);
        //     if (w == -1)
        //     {
        //         perror("waitpid");
        //         exit(EXIT_FAILURE);
        //     }

        //     if (WIFEXITED(wstatus))
        //     {
        //         printf("exited, status=%d\n", WEXITSTATUS(wstatus));
        //     }
        //     else if (WIFSIGNALED(wstatus))
        //     {
        //         printf("killed by signal %d\n", WTERMSIG(wstatus));
        //     }
        //     else if (WIFSTOPPED(wstatus))
        //     {
        //         printf("stopped by signal %d\n", WSTOPSIG(wstatus));
        //     }
        //     else if (WIFCONTINUED(wstatus))
        //     {
        //         printf("continued\n");
        //     }
        // } while (!WIFEXITED(wstatus) && !WIFSIGNALED(wstatus));
        return 0;
    }

    return 0;
}

double distanceToGoal(float x, float y, float goal_x, float goal_y)
{
    double dx = (double)x - goal_x;
    double dy = (double)y - goal_y;
    return sqrt(dx * dx + dy * dy);
}
void removeNewLineFromString(char *s)
{
    assert(s != NULL);
    char *p = strchr(s, '\n');
    if (p == NULL)
    {
        fprintf(stderr, "Character not found in given string,%s", __func__);
        return;
    }
    *p = '\0';
}

int main(int argc, char **argv)
{
    if (argc != 7)
    {
        fprintf(stderr, "invalid number of args");
        exit(EXIT_FAILURE);
    }
    program = argv[0];
    args arguments = {0};
    parseArgs(argc, argv, &arguments);
    initSignal();
    float mid_x, mid_y, min_x = 0, max_x = 0, min_y = 0, max_y = 0;
    min_x = arguments.min_x;
    max_x = arguments.max_x;
    min_y = arguments.min_y;
    max_y = arguments.max_y;
    mid_x = (min_x + max_x) / 2;
    mid_y = (min_y + max_y) / 2;

    // fprintf(stderr, "mid:%d\nmid:%d\n%d\n%d\n%d\n%d\n", mid_x, mid_y, quadtrant(1, -1), quadtrant(-2,
    // -1),quadtrant(-2, 1), quadtrant(2, 1));

    char *line = NULL, *first_line = NULL;
    float first_x = 0, first_y = 0;
    float x = 0, y = 0;
    size_t size = 0;
    ssize_t nread;
    float values[4][4] = {
        {min_x, mid_x, min_y, mid_y}, /* 0 bottom left  */
        {mid_x, max_x, min_y, mid_y}, /* 1 bottom right */
        {min_x, mid_x, mid_y, max_y}, /* 2 top    left  */
        {mid_x, max_x, mid_y, max_y}  /* 3 top    right */
    };

    int started = 0;
    int to[4], form[4];
    pid_t children[4];

    while ((nread = getline(&line, &size, stdin)) != -1)
    {
        removeNewLineFromString(line);
        if (first_line == NULL)
        {
            first_line = strdup(line);
            if (first_line != NULL)
            {
                parseCordinates(first_line, &first_x, &first_y);
                // fprintf(stderr, "Line: %s x:%f y:%f\n", first_line, first_x, first_y);
            }
        }

        if (strcmp(line, first_line) == 0)
        {
            continue;
        }
        parseCordinates(line, &x, &y);

        if (!started)
        {
            started = 1;
            for (int i = 0; i < 4; ++i)
            {
                if (startChildren(values[i], i, argv[1], argv[2], to, form, children) == -1)
                {
                    fprintf(stderr, "Error occured in startChildren()!");
                }
            }
            dprintf(to[quadtrant(first_x, first_y, mid_x, mid_y)], "%s\n", first_line);
        }

        dprintf(to[quadtrant(x, y, mid_x, mid_y)], "%s\n", line);

        // printf("Retrieved line of length %zd:\n", nread);
        // printf("%s\n", line);
    }
    char buff[1024];
    if (started == 0 && first_line != NULL)
    {
        if (distanceToGoal(first_x, first_y, arguments.goal_x, arguments.goal_y) <= arguments.distance)
        {
            fprintf(stdout, "%.3f: %s\n", distanceToGoal(first_x, first_y, arguments.goal_x, arguments.goal_y),
                    first_line);
        }
    }
    else if (first_line == NULL)
    {
        exit(EXIT_SUCCESS);
    }
    int status;
    if (started)
    {
        for (int i = 0; i < 4; ++i)
        {
            close(to[i]);
            // close(form[i]);
            while (read(form[i], buff, sizeof(form[i])) != 0)
            {
                write(STDOUT_FILENO, buff, sizeof(buff));
            }
            waitpid(children[i], &status, 0);
            if (WEXITSTATUS(status) != 0 || !WIFEXITED(status))
            {
                exit(EXIT_FAILURE);
            }
        }
    }
    free(line);
    free(first_line);
    exit(EXIT_SUCCESS);
}