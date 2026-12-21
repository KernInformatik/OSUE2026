#include "common.h"
#include <err.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct arguments
{
    uint port;
    char *file;
    char *path;
    char *url;
} args;

uint stringToUint(char *s)
{
    errno = 0;
    if (s == NULL)
    {
        error_exit("Input was NULL");
    }
    char *endptr;
    uint rv = strtol(s, &endptr, 10);

    if (errno != 0 || *endptr != '\0' || endptr == s)
    {
        error_exit("Invalid input ");
    }

    return rv;
}

bool checkURL(char *s)
{
    if (s == NULL)
    {

        fprintf(stderr, "string is null, checkURL!");
        error_exit("");
    }

    char *check = "http://";
    char *tmp = (char *)malloc(8);

    for (int i = 0; i < 8; ++i)
    {
        tmp[i] = s[i];
    }
    tmp[8] = '\0';
    bool rv = (strcmp(tmp, check) == 0 ? 1 : 0);
    free(tmp);
    return rv;
}

void parseArguments(int argc, char **argv, args *arguments)
{
    bool port_specified = false, file_specified = false, dir_specified = false;
    int option;
    arguments->path = "index.html";

    while ((option = getopt(argc, argv, ":p:o:d:")) != -1)
    {
        switch (option)
        {
        case 'p':

            if (port_specified)
            {
                error_exit("you already specified the port");
            }
            port_specified = true;
            if (optarg != NULL)
            {
                arguments->port = stringToUint(optarg);
            }
            break;

        case 'o':
            if (file_specified)
            {
                error_exit("you already specified the output");
            }
            file_specified = true;
            break;
            if (optarg != NULL)
            {
                arguments->file = optarg;
            }

        case 'd':
            if (dir_specified)
            {
                error_exit("you already specified the output");
            }
            dir_specified = true;

            if (optarg != NULL)
            {
                arguments->path = optarg;
            }

            break;
        case '?':
            error_exit("Invalid inpu!");
            break;
        case ':':
            error_exit("Invalid inpu!");
            break;
        default:
            error_exit("Invalid inpu!");
            break;
        }
    }

    if ((argc - optind) > 1)
    {
        arguments->url = argv[optind];
    }

    if (argc < optind)
    {
        error_exit("Invlid number of input");
    }

    if (!port_specified)
    {
        arguments->port = 80;
    }

    if (checkURL(argv[optind]))
    {
        arguments->url = argv[optind];
    }
    else
    {
        fprintf(stderr, "Invlaid URL; please specify a valid URL!");
        return;
    }
}

int main(int argc, char **argv)
{
    errno = 0;
    if (argc < 2)
    {
        fprintf(stderr, "Invalid number of args\n");
        exit(EXIT_FAILURE);
    }

    args arg = {0};

    exit(EXIT_SUCCESS);
}