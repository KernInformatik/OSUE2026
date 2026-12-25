/**
 * @file server.c
 * @author C
 * @brief  server
 * @version 0.1
 * @date 2026-12-24
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "common.h"
#include <asm-generic/socket.h>
#include <err.h>
#include <errno.h>
#include <limits.h>
#include <linux/limits.h>
#include <locale.h>
#include <netdb.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#define BUF_SIZE 500
volatile sig_atomic_t quit = 0;

void handler()
{
    struct sigaction oldact;

    if (sigaction(SIGTERM, NULL, &oldact) == -1 || sigaction(SIGINT, NULL, &oldact) == -1)
    {
        exit(EXIT_FAILURE);
    }
    quit = 1;
}

void initSignal(void)
{
    struct sigaction act = {0};

    act.sa_flags = SA_SIGINFO;
    act.sa_sigaction = &handler;
    if (sigaction(SIGTERM, &act, NULL) == -1)
    {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    if (sigaction(SIGINT, &act, NULL) == -1)
    {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }
}

typedef struct data
{
    uint port;
    char *port_char;
    char *index_html;
} data;

typedef struct arguments
{
    char *DOC_ROOT;
} arguments;

void usage(void)
{
    fprintf(stderr, "server [-p PORT] [-i INDEX] DOC_ROOT\n");
}

uint stringToUint(char *serverfd)
{
    errno = 0;
    if (serverfd == NULL)
    {
        usage();
        return -1;
    }
    char *endptr;
    long rv = strtol(serverfd, &endptr, 10);

    if (errno != 0 || *endptr != '\0' || endptr == serverfd || rv <= 0 || rv >= UINT_MAX || rv > 65535)
    {
        usage();
        return -1;
    }

    return (uint)rv;
}
void parseArguments(int argc, char **argv, arguments *args, data *server_data)
{
    int option;
    bool port_specified = false, index_specified = false;

    while ((option = getopt(argc, argv, ":p:i:")) != -1)
    {
        switch (option)
        {
        case 'p':
            if (port_specified)
            {
                usage();
                error_exit("Invalid input");
            }
            port_specified = true;

            if (optarg != NULL)
            {
                server_data->port = stringToUint(optarg);
                if (server_data->port == (uint)-1)
                {
                    usage();
                    error_exit("Invalid input");
                }
                server_data->port_char = optarg;
            }

            break;
        case 'i':
            if (index_specified)
            {
                usage();
                error_exit("Invalid input");
            }
            index_specified = true;
            if (optarg != NULL)
            {
                server_data->index_html = optarg;
            }
            break;
        case '?':
            usage();
            error_exit("Invalid input");
            break;
        case ':':
            usage();
            error_exit("Invalid input");
            break;
        default:
            usage();
            error_exit("Invalid input");
            break;
        }
    }

    if ((argc - optind) > 1)
    {
        usage();
        error_exit("Invalid input");
    }
    if (argc < optind)
    {
        usage();
        error_exit("Invalid input");
    }

    if (argc > optind)
    {
        args->DOC_ROOT = argv[optind];
    }
    else
    {
        usage();
        error_exit("Invalid input, please specify a DOC_ROOT");
    }

    if (!port_specified)
    {
        server_data->port = 8080;
        server_data->port_char = "8080";
    }
    if (!index_specified)
    {
        server_data->index_html = "index.html";
    }
}

/**
 * @brief Parses and validates the first line of an HTTP request.
 *
 * The line must consist of exactly three values separated by whitespace:
 * the request method, the path and the protocol version HTTP/1.1.
 * The format is checked before the method, so a malformed line always
 * results in 400, even if the method is unsupported.
 *
 * @param line Request line to parse, null-terminated. It is modified
 *             during parsing.
 * @param path Output parameter. Set to the requested path if 200 is returned,
 *             otherwise it must not be used. It points into @p line, so it is
 *             only valid as long as @p line is and must not be freed.
 *
 * @return 200 if the request is valid,
 *         400 if the line is malformed or the protocol is not HTTP/1.1,
 *         501 if the method is not GET.
 */
int parseRequest(char *line, char **path)
{
    char *saveptr;
    char *request = strtok_r(line, " \r\n", &saveptr);
    char *directoryToLookFor = strtok_r(NULL, " \r\n", &saveptr);
    char *HTTP = strtok_r(NULL, " \r\n", &saveptr);
    char *extra = strtok_r(NULL, " \r\n", &saveptr);

    if (request == NULL || directoryToLookFor == NULL || HTTP == NULL || extra != NULL)
    {
        return 400;
    }
    if (strcmp(HTTP, "HTTP/1.1") != 0)
    {
        return 400;
    }

    if (strcmp(request, "GET") != 0)
    {
        return 501;
    }
    *path = directoryToLookFor;
    return 200;
}

int main(int argc, char **argv)
{
    arguments arg = {0};
    data server_data = {0};
    parseArguments(argc, argv, &arg, &server_data);
    initSignal();
    int serverfd, cfd;
    struct addrinfo hints;
    struct addrinfo *result, *rp;
    struct sockaddr_storage peer_addr;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM; /* Datagram socket */
    hints.ai_flags = AI_PASSIVE;     /* For wildcard IP address */
    hints.ai_protocol = 0;           /* Any protocol */
    hints.ai_canonname = NULL;
    hints.ai_addr = NULL;
    hints.ai_next = NULL;

    serverfd = getaddrinfo(NULL, server_data.port_char, &hints, &result);
    if (serverfd != 0)
    {
        fprintf(stderr, "getaddrinfo: %s serverfd\n", gai_strerror(serverfd));
        exit(EXIT_FAILURE);
    }

    errno = 0;
    for (rp = result; rp != NULL; rp = rp->ai_next)
    {
        serverfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (serverfd == -1)
            continue;

        int optval = 1;
        int opt = setsockopt(serverfd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));

        if (opt == -1)
        {
            fprintf(stderr, "setsockopt: %s serverfd\n", strerror(errno));
            exit(EXIT_FAILURE);
        }

        if (bind(serverfd, rp->ai_addr, rp->ai_addrlen) == 0)
            break; /* Success */

        close(serverfd);
    }

    freeaddrinfo(result); /* No longer needed */

    if (rp == NULL)
    { /* No address succeeded */
        fprintf(stderr, "Could not bind\n");
        exit(EXIT_FAILURE);
    }

    // listen and accept
    if (listen(serverfd, 50) == -1)
    {
        fprintf(stderr, "Could not listen\n");
        exit(EXIT_FAILURE);
    }

    /* Code to deal with incoming connection(serverfd)... */
    while (!quit)
    {
        // TIME
        char time_buff[70];
        time_t t;
        struct tm *tmp;
        time(&t);
        tmp = gmtime(&t);
        strftime(time_buff, sizeof(time_buff), "%Y-%m-%d%t%T%z", tmp);
        printf("Formatted date & time : %s\n", time_buff);

        errno = 0;
        socklen_t peer_addr_size = sizeof(peer_addr);
        cfd = accept(serverfd, (struct sockaddr *)&peer_addr, &peer_addr_size);
        if (cfd == -1)
        {
            if (errno == EINTR)
            {
                continue;
            }

            fprintf(stderr, "Could not accept\n");
            exit(EXIT_FAILURE);
        }

        char readbuf[1028] = "";
        FILE *connection_sockfile = fdopen(cfd, "r+");
        if (connection_sockfile == NULL)
        {
            fprintf(stderr, "fdopen connection_sockfile\n");
            exit(EXIT_FAILURE);
        }
        if (fgets(readbuf, sizeof(readbuf), connection_sockfile) == NULL)
        {
            fclose(connection_sockfile);
            fprintf(stderr, "Could not get data from connection_sockfile\n");
            continue;
        }

        char headerbuf[1028] = "";
        while (1)
        {
            if (fgets(headerbuf, sizeof headerbuf, connection_sockfile) == NULL)
            {
                break;
            }
            else if (strcmp(headerbuf, "\r\n") == 0)
            {
                break;
            }
        }
        char fullPath[PATH_MAX];
        char *path = NULL;

        int cchek = 0;
        if ((cchek = parseRequest(readbuf, &path)) == -1)
        {
            fclose(connection_sockfile);
            fprintf(stderr, "parseRequest failed\n");
            exit(EXIT_FAILURE);
        }
        if (cchek != 200)
        {
            fprintf(stderr, "Bad request: %d\n", cchek);
            fclose(connection_sockfile);
            continue;
        }
        if (path[strlen(path) - 1] == '/')
        {
            snprintf(fullPath, sizeof(fullPath), "%s%s%s", arg.DOC_ROOT, path, server_data.index_html);
        }
        else
        {
            snprintf(fullPath, sizeof(fullPath), "%s%s", arg.DOC_ROOT, path);
        }

        errno = 0;
        FILE *f = fopen(fullPath, "r");
        if (f == NULL)
        {
            fclose(connection_sockfile);
            fprintf(stderr, "Couldnt open file %s\n%s\n", fullPath, strerror(errno));
            continue;
        }

        fprintf(stderr, "Path: %s\n", path);

        fprintf(connection_sockfile, "HTTP/1.1 200 OK\r\n\r\n");

        char printBuf[1028] = "";
        size_t n = 0;
        while ((n = fread(printBuf, 1, sizeof(printBuf), f)) != 0)
        {
            if (fwrite(printBuf, 1, n, connection_sockfile) != n)
            {
                fclose(connection_sockfile);
                fprintf(stderr, "Could not write data to connection_sockfile\n");
                break;
            }
        }
        fclose(f);
    }

    /* Code to deal with incoming connection(serverfd) END */

    if (close(serverfd) == -1)
    {
        fprintf(stderr, "Could not close serverfd\n");
        exit(EXIT_FAILURE);
    }

    exit(EXIT_SUCCESS);
}