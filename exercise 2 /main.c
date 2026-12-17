#include <assert.h>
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
    int goal_x;
    int goal_y;
    float distance;
    int min_x;
    int max_x;
    int min_y;
    int max_y;
} args;

typedef struct coordinates
{
    int *bottom_right;
    int *bottom_left;
    int *top_left;
    int *top_right;

} cords;

int quadtrant(int x, int y)
{
    return (x > 0 && y < 0) ? 0 : ((x < 0 && y < 0) ? 1 : (x < 0 && y > 0) ? 2 : (x > 0 && y > 0) ? 3 : -1);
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
static inline void parseCordinates(char *s, int *x, int *y)
{
    if (s == NULL)
    {
        // perror("strtof");
        fprintf(stderr, "%s", strerror(errno));
        exit(EXIT_FAILURE);
    }

    char *end_x, *end_y;

    errno = 0;
    int x_local = strtol(s, &end_x, 10);
    if (errno != 0 || end_x == s || *end_x != ',')
    {
        error(EXIT_FAILURE, 0, "Error occured! strtol x\n");
    }
    *x = x_local;

    int y_local = strtol(end_x + 1, &end_y, 10);

    if (errno != 0 || end_y == end_x || *end_y != '\0')
    {
        // perror("strtol");
        //  fprintf(stderr, "%s", strerror(errno));
        error(EXIT_FAILURE, 0, "Error occured! strtol y\n");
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
    printf("#### BEGIN ####\nParsed args struct:\n%d\n%d\n%f\n%d\n%d\n%d\n%d\n#### END ####\n", arguments->goal_x,
           arguments->goal_y, arguments->distance, arguments->min_x, arguments->max_x, arguments->min_y,
           arguments->max_y);
}
/**
 * @brief parse the arguments into the local struct
 *
 * @param arguments
 * @param s
 * @return cords*
 * @deprecated DO NOT USE I REPEAT DO NOT USE UNLESS 64GB OF MEMORY EACH QUADRANT ALLOCATES 16GiB OF MEMORY DO NOT USE!
 */

cords *allocateCords(args *arguments, char *s)
{
    cords *rv = NULL;
    errno = 0;
    rv = (cords *)malloc(sizeof(cords));

    rv->bottom_left = malloc(((uint)arguments->min_x * (uint)arguments->min_y) * sizeof(int));
    if (rv->bottom_left == NULL)
    {
        free(rv);
        fprintf(stderr, "%s", strerror(errno));
        exit(EXIT_FAILURE);
    }

    rv->bottom_right = malloc(((uint)arguments->max_x * (uint)arguments->min_y) * sizeof(int));
    if (rv->bottom_right == NULL)
    {
        free(rv->bottom_right);
        free(rv);
        fprintf(stderr, "%s", strerror(errno));
        exit(EXIT_FAILURE);
    }

    rv->top_left = malloc(((uint)arguments->min_x * (uint)arguments->max_y) * sizeof(int));
    if (rv->top_left == NULL)
    {
        free(rv->bottom_right);
        free(rv->bottom_left);
        free(rv);
        fprintf(stderr, "%s", strerror(errno));
        exit(EXIT_FAILURE);
    }

    rv->top_right = malloc(((uint)arguments->max_x * (uint)arguments->max_y) * sizeof(int));
    if (rv->top_right == NULL)
    {
        free(rv->top_left);
        free(rv->bottom_right);
        free(rv->bottom_left);
        free(rv);
        fprintf(stderr, "%s", strerror(errno));
        exit(EXIT_FAILURE);
    }

    int x = 0, y = 0;

    return rv;
}

void deallocateCords(cords *data)
{
    assert(data != NULL);
    free(data->top_left);
    free(data->bottom_right);
    free(data->bottom_left);
    free(data->bottom_right);
    free(data);
}

static inline int startChildren()
{
    int pipe1[2], pipe2[2], wstatus;
    if ((pipe(pipe1) == -1) || (pipe(pipe2) == -1))
    {
        perror("pipe\n");
        return -1;
    }

    pid_t w, child = fork();

    if (child == -1)
    {
        return -1;
    }
    if (child == 0) // what the child should do
    {
        printf("Child PID is %jd\n", (long)getpid());
        // redirect stdin and stdout

        // stdin
        close(pipe1[1]);
        dup2(pipe1[0], STDIN_FILENO);
        close(pipe1[0]);

        // stdoutls
        close(pipe2[0]);
        dup2(pipe2[1], STDOUT_FILENO);
        close(pipe2[1]);

        // execlp();
        exit(EXIT_FAILURE);
    }
    else // parent
    {
        close(pipe1[0]);
        // close(pipe1[1]);
        // close(pipe2[0]);
        close(pipe2[1]);
        do
        {
            w = waitpid(child, &wstatus, WUNTRACED | WCONTINUED);
            if (w == -1)
            {
                perror("waitpid");
                exit(EXIT_FAILURE);
            }

            if (WIFEXITED(wstatus))
            {
                printf("exited, status=%d\n", WEXITSTATUS(wstatus));
            }
            else if (WIFSIGNALED(wstatus))
            {
                printf("killed by signal %d\n", WTERMSIG(wstatus));
            }
            else if (WIFSTOPPED(wstatus))
            {
                printf("stopped by signal %d\n", WSTOPSIG(wstatus));
            }
            else if (WIFCONTINUED(wstatus))
            {
                printf("continued\n");
            }
        } while (!WIFEXITED(wstatus) && !WIFSIGNALED(wstatus));
        return 0;
    }

    return 0;
}

void removeNewLineFromString(char *s)
{
    assert(s != NULL);
    char *p = strchr(s, '\n');
    if (p == NULL)
    {
        fprintf(stderr, "Character not found in given string,%s", __func__);
    }
    *p = '\0';
}

int main(int argc, char **argv)
{
    program = argv[0];
    printf("%d", (uint)(-10 * -10));
    args arguments = {0};
    parseArgs(argc, argv, &arguments);
    initSignal();
    int mid_x, mid_y, min_x = 0, max_x = 0, min_y = 0, max_y = 0;
    min_x = arguments.min_x;
    max_x = arguments.max_x;
    min_y = arguments.min_y;
    max_y = arguments.max_y;
    mid_x = (min_x + max_x) / 2;
    mid_y = (min_y + max_y) / 2;

    printf("mid:%d\nmid:%d\n%d\n%d\n%d\n%d\n", mid_x, mid_y, quadtrant(1, -1), quadtrant(-2, -1), quadtrant(-2, 1),
           quadtrant(2, 1));

    char *line = NULL, *first_line = NULL;
    int first_x = 0, first_y = 0;
    int x = 0, y = 0;
    size_t size = 0;
    ssize_t nread;
    float values[4][4] = {
        {min_x, mid_x, min_y, mid_y}, /* 0 bottom left  */
        {mid_x, max_x, min_y, mid_y}, /* 1 bottom right */
        {min_x, mid_x, mid_y, max_y}, /* 2 top    left  */
        {mid_x, max_x, mid_y, max_y}  /* 3 top    right */
    };
    while ((nread = getline(&line, &size, stdin)) != -1)
    {
        removeNewLineFromString(line);
        if (first_line == NULL)
        {
            first_line = strdup(line);
            if (first_line != NULL)
            {
                parseCordinates(first_line, &first_x, &first_y);
                printf("Line: %s x:%d y:%d\n", first_line, first_x, first_y);
            }
        }

        if (strcmp(line, first_line) == 0)
        {
            continue;
        }
        parseCordinates(line, &x, &y);

        for (int i = 0; i < 4; ++i)
        {
            startChildren();
        }

        printf("Retrieved line of length %zd:\n", nread);
        printf("%s\n", line);
    }

    free(line);
    free(first_line);
    exit(EXIT_SUCCESS);
}