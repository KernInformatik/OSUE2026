#include <errno.h>
#include <error.h>
#include <math.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

volatile sig_atomic_t quit = 0;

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

static inline void parseCordinates(char *s, args *arg)
{
    if (s == NULL)
    {
        // perror("strtof");
        fprintf(stderr, "%s", strerror(errno));
        exit(EXIT_FAILURE);
    }

    char *end_x, *end_y;

    errno = 0;

    arg->goal_x = strtol(s, &end_x, 10);
    if (errno != 0 || end_x == s || *end_x != ',')
    {
        error(EXIT_FAILURE, 0, "Error occured!\n");
    }

    arg->goal_y = strtol(end_x + 1, &end_y, 10);
    if (errno != 0 || end_y == end_x || *end_y != '\0')
    {
        perror("strtol");
        fprintf(stderr, "%s", strerror(errno));
        exit(EXIT_FAILURE);
    }
}

static inline void parseArgs(int argc, char **argv, args *arguments)
{
    if (argc != 7)
    {
        exit(EXIT_FAILURE);
    }
    parseCordinates(argv[1], arguments);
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

int quadtrant(int x, int y)
{
    return (x > 0 && y < 0) ? 0 : ((x < 0 && y < 0) ? 1 : (x < 0 && y > 0) ? 2 : (x > 0 && y > 0) ? 3 : -1);
}

static inline int startChildren()
{
    int pipe1[2], pipe2[2];
    if ((pipe(pipe1) == -1) || (pipe(pipe2) == -1))
    {
        perror("pipe");
        return -1;
    }

    pid_t child = fork();

    if (child == -1)
    {
        return -1;
    }
    if (child == 0) // what the child should do
    {
        // redirect stdin and stdout

        // stdin
        close(pipe1[1]);
        dup2(pipe1[0], STDIN_FILENO);
        close(pipe1[0]);

        // stdout
        close(pipe2[0]);
        dup2(pipe2[1], STDOUT_FILENO);
        close(pipe2[1]);
    }
    else // parent
    {
        return 0;
    }

    return 0;
}

static inline void killChildren()
{
}

int main(int argc, char **argv)
{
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

    char *line = NULL;
    size_t size = 0;
    ssize_t nread;

    while ((nread = getline(&line, &size, stdin)) != -1)
    {
        printf("Retrieved line of length %zd:\n", nread);
        fwrite(line, nread, 1, stdout);
    }

    exit(EXIT_SUCCESS);
}